/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* Ctl UI: a MIDI controller. Part of the unity build (after gfx.c, project.c and engine.c); the host
 * simulator includes it too.
 *
 *   keys          chromatic from F3; with a scale: white keys the scale's steps, black keys its chords
 *   KNOB 1-4      the page's four values (on Play: the knob bank's four controllers)
 *   SELECT the page's pages (Play: the banks; Sequencer: the tracks)  ALGORITHM MIDI channel
 *   PRESETS program change  (the tempo: Setup, KNOB 1)
 *   FX            the next knob bank (A..D); held on Play, KNOB 1-4 set the bank's controller numbers
 *   ARP           the Arp page (KNOB 1 there turns it on: Off / On / Latch)
 *   PLAY          start / stop (the sequencer, MIDI start / stop)    REC  panic (all notes off)
 *   ENV           sustain while held; a double tap locks it on (a press unlocks)    OCT- / OCT+  the octave (-3..+3)
 *   LFO           the mod wheel (CC 1): up over a sixteenth while held, back down after
 *   pages         one button each: HOME Play, SEL Keys, ARP Arp, SEQ Sequencer, EDIT Sound, GLO Setup
 *   SAVE          saves (it also saves by itself, a few seconds after a change)
 *
 * Touch (SELECT on Setup): velocity and aftertouch from the keys themselves (MONK-1's sensing, from Velo:
 * sense.c), each optional and off by default. On, the 20 keys on the matrix's analog rows (F3..C5) play
 * when sense.c has their velocity (a few ms after the contact), the seven above them (the PA6 row, no
 * converter) at the digital contact with the PA10 probe's velocity; aftertouch per note or the channel's.
 *
 * On the Sequencer page the keys edit instead of playing: white keys the selected track's 16 steps,
 * black keys 1-4 select a track, 5-8 mute one, 9 mutes all (or unmutes all), 10 clears every track (pressed
 * again straight after: the patterns back), 11 makes a new pattern on every track.
 *
 * Out: everything played goes to USB and Bluetooth. Thru: USB in -> Bluetooth, Bluetooth in -> USB,
 * the TRS jack in -> USB and Bluetooth. The USB-only build (FM1B_BLE 0) shows no Bluetooth. */

enum { V_PLAY, V_SCALE, V_ARP, V_SEQ, V_SOUND, V_SETUP, NVIEWS };
static const char *const VIEW_NAME[NVIEWS] = {"Play", "Keys", "Perform", "Sequencer", "MIDI", "Setup"};
static const uint8_t VIEW_BTN[NVIEWS] = {B_HOME, B_SEL, B_ARP, B_SEQ, B_EDIT, B_GLO};
static const char *const PORT_NAME[NPORTS] = {"USB", "BLE", "TRS"};
static const char *const NOTE_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
/* Key Mode's scales: ChoralRoot's (cr_scale_name) */
#define SCALE_NAME_OF(v) (CF_SCALES[(v) % CF_NSCALES].name)
static const char *const ARP_NAME[NARP] = {"Up", "Down", "Up-down", "Random", "As played", "Strum"};
/* the Arp page's Mode knob: Off, then the modes (PETAL) */
static const char *const RATE_NAME[NRATE] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
static const char *const CLOCK_NAME[NCLK] = {"Int", "Int, quiet", "Ext"};
static const char *const GLOW_NAME[3] = {"Off", "Low", "High"};
static const char *const AT_NAME[NAT] = {"Off", "Poly", "Channel"};
#include "fastmath.h"
#define FLASH_MS 120u                  /* a port's light after a message */

/* the FM-1's keys: 16 white, 11 black, as the keyboard runs F3..G5 */
static const uint8_t WHITE_K[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
static const uint8_t BLACK_K[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};

/* PETAL's screen colours, "Night Bloom": a deep plum ground, petal pink for what is played, mint for controllers
 * and connections (_T: their tints; K_COOL_D: mint for type). Every text colour is 4.5:1 or more on what it sits on
 * (WCAG); K_ON_HOT is the ink on petal pink, K_HOLD the deeper pink of a held white key and the scale's root dot */
/* the themes (GLO, page 3, KNOB 2): Graphite (the default), DAW-style greys and light, Midnight, and Petal's own plum and pink; every text colour 4.5:1 or more (WCAG) */
typedef struct { uint16_t bg, panel, line, dim, text, white, hot, on_hot, hot_t, cool, cool_t, cool_d, keyw, keyb, hold, beat, mute; } theme_t;
#define NTHEMES 5
static const char *const THEME_NAME[NTHEMES] = {"Graphite", "Slate", "Paper", "Midnight", "Petal"};
static const theme_t THEMES[NTHEMES] = {
    {RGB(30, 31, 33), RGB(43, 45, 48), RGB(60, 63, 67), RGB(162, 167, 173), RGB(236, 237, 238), RGB(255, 255, 255), RGB(255, 154, 69), RGB(42, 21, 5), RGB(74, 45, 23), RGB(127, 198, 238), RGB(28, 50, 65), RGB(114, 188, 230), RGB(220, 222, 224), RGB(43, 45, 48), RGB(201, 96, 31), RGB(62, 56, 51), RGB(124, 129, 135)},   /* Graphite */
    {RGB(58, 60, 63), RGB(70, 73, 76), RGB(87, 90, 94), RGB(195, 198, 202), RGB(244, 245, 246), RGB(255, 255, 255), RGB(255, 177, 92), RGB(44, 26, 6), RGB(90, 68, 48), RGB(154, 215, 242), RGB(47, 70, 81), RGB(154, 215, 242), RGB(228, 230, 232), RGB(46, 48, 51), RGB(210, 114, 37), RGB(79, 75, 71), RGB(142, 146, 151)},   /* Slate */
    {RGB(200, 202, 205), RGB(217, 219, 221), RGB(168, 171, 175), RGB(67, 71, 76), RGB(18, 19, 21), RGB(255, 255, 255), RGB(138, 50, 5), RGB(255, 255, 255), RGB(233, 207, 190), RGB(26, 79, 120), RGB(179, 199, 214), RGB(28, 85, 126), RGB(243, 244, 245), RGB(154, 157, 161), RGB(154, 58, 10), RGB(180, 172, 165), RGB(110, 114, 119)},   /* Paper */
    {RGB(18, 23, 34), RGB(27, 34, 49), RGB(43, 53, 73), RGB(147, 161, 185), RGB(231, 237, 246), RGB(255, 255, 255), RGB(255, 197, 77), RGB(42, 30, 4), RGB(63, 52, 24), RGB(106, 214, 169), RGB(22, 51, 39), RGB(92, 199, 154), RGB(221, 228, 239), RGB(27, 34, 49), RGB(201, 138, 20), RGB(40, 49, 69), RGB(111, 124, 147)},   /* Midnight */
    {RGB(27, 20, 36), RGB(42, 31, 54), RGB(64, 49, 78), RGB(166, 150, 186), RGB(246, 236, 244), RGB(255, 255, 255), RGB(255, 138, 176), RGB(43, 16, 32), RGB(74, 36, 60), RGB(150, 226, 200), RGB(31, 58, 56), RGB(126, 214, 184), RGB(236, 226, 236), RGB(36, 26, 46), RGB(176, 34, 104), RGB(96, 52, 84), RGB(140, 124, 160)},   /* Petal */
};
static const theme_t *theme_now(void) { return &THEMES[proj.theme < NTHEMES ? proj.theme : 0]; }
#define K_BG (theme_now()->bg)
#define K_PANEL (theme_now()->panel)
#define K_LINE (theme_now()->line)
#define K_DIM (theme_now()->dim)
#define K_TEXT (theme_now()->text)
#define K_WHITE (theme_now()->white)
#define K_HOT (theme_now()->hot)
#define K_ON_HOT (theme_now()->on_hot)
#define K_HOT_T (theme_now()->hot_t)
#define K_COOL (theme_now()->cool)
#define K_COOL_T (theme_now()->cool_t)
#define K_COOL_D (theme_now()->cool_d)
#define K_KEYW (theme_now()->keyw)
#define K_KEYB (theme_now()->keyb)
#define K_HOLD (theme_now()->hold)
#define K_STEP K_LINE                    /* the sequencer: an empty step, sunk into the ground */
#define K_BEAT (theme_now()->beat)              /* an empty step on the beat */
#define K_MUTE (theme_now()->mute)              /* a step on, on a muted track */
#include "logo_mask.h"
/* the start screen: PETAL's mark (four petals, one in the theme's accent), the name, the tagline */
static void petal_mark(int32_t x0, int32_t y0, uint16_t ink, uint16_t acc)
{
    int q, y, x;
    for (q = 0; q < 4; q++) {                    /* 0 top left, 1 top right (the accent), 2 bottom left, 3 bottom right */
        int fx = q & 1, fy = q >> 1;
        int32_t ox = x0 + fx * (LOGO_N + 4), oy = y0 + fy * (LOGO_N + 4);
        for (y = 0; y < LOGO_N; y++) {
            uint32_t r = LOGO_PETAL[fx != fy ? LOGO_N - 1 - y : y];   /* (the other diagonal: a petal mirrored) */
            int32_t yy = oy + (fy && fx == fy ? y : y);
            for (x = 0; x < LOGO_N; ) {
                int on = (int)(r >> x & 1u), x1 = x;
                while (x1 < LOGO_N && (int)(r >> x1 & 1u) == on)
                    x1++;
                if (on)
                    cv_rect(ox + x, yy, x1 - x, 1, q == 1 ? acc : ink);
                x = x1;
            }
        }
    }
}
void ui_splash(void)
{
    int32_t w;
    lcd_fill(0, 0, 240, 240, K_BG);
    cv_begin(240, 2 * LOGO_N + 4, K_BG);
    petal_mark(120 - LOGO_N - 2, 0, K_TEXT, K_HOT);
    cv_blit(0, 56);
    cv_begin(240, 64, K_BG);
    w = text_w(&FONT_L, APP_NAME);
    cv_text((240 - w) / 2, 0, &FONT_L, APP_NAME, K_TEXT);
    w = text_w(&FONT_S, APP_TAGLINE);
    cv_text((240 - w) / 2, 44, &FONT_S, APP_TAGLINE, K_DIM);
    cv_blit(0, 124);
}

enum { KM_NONE, KM_NOTES, KM_ARP, KM_PETAL, KM_SESSION };   /* what a held key did: sent notes, gave them to the arpeggiator,
                                                 * or is one of PETAL's held degrees / types (pt below) */
static struct {
    uint8_t view;
    uint8_t setup_pg;                  /* Setup's pages (SELECT): 0 the settings, 1 Touch, 2 Bluetooth */
    uint8_t kpage;                     /* Keys' pages (SELECT): 0 key and layout, 1 chord keys and voicing, 2 bass */
    uint8_t mpage;                     /* MIDI's pages (SELECT): 0 programs and channels, 1 Live, 2 the drums */
    uint8_t live_bank;                 /* Play: 0 the banks tab (A..D), else the Live tab's page: LV_DEVICE LIVE, LV_MIX,
                                        * LV_SESSION (FX switches the tabs, SELECT moves within one) */
    uint8_t live_last;                 /* the Live tab's page when last left (FX back to it) */
    uint8_t fx_elsewhere;              /* FX pressed on another page: its release only shows Play */
    uint8_t lfo_down, lfo_mod;         /* LFO: down since lfo_t; past LFO_HOLD_MS it is the mod wheel (else a tap: LOCK) */
    uint8_t rec_down, rec_held;        /* REC with the link On+PLAY: down since rec_t; past REC_HOLD_MS all notes off */
    uint8_t rec_arm;                   /* .. pressed in the LIVE bank: a tap arms the track selected */
    int8_t hold_b;                     /* Live link on: HOME, SEL, ARP or SEQ down since hold_t (held: Live's Undo, Redo,
                                        * Capture, Session Record; let go before: the page, as always) */
    uint8_t hold_done;
    uint32_t hold_t;
    uint32_t rec_t;
    uint32_t lfo_t;
    uint8_t last_vel;                  /* the last note's velocity from the keys (Touch shows it) */
    uint8_t track;                     /* the sequencer track the Sequencer page edits */
    uint8_t undo_ok;                   /* PETAL 0.8.6: CLEAR pressed again straight after: these patterns back */
    uint32_t undo_t, gen_rnd;
    uint16_t undo_pat[NTRACKS];
    uint8_t undo_hits[NTRACKS];
    uint32_t btn, keys;
    uint32_t enc_t[NE];
    uint8_t kmode[NKEYS], knotes[NKEYS][3], kn[NKEYS];   /* per held key: how, which notes */
    uint32_t heard[4];                 /* notes held from MIDI in (any port), for the key lights */
    uint8_t playing;
    uint8_t sustain;
    uint8_t sus_lock;                  /* ENV tapped twice: sustain stays on after the release */
    uint32_t env_t;                    /* when ENV last went down */
    uint32_t save_t;                   /* when SAVE went down; save_long: held long enough (Setup: Bluetooth) */
    uint8_t save_long;
    uint8_t fx_used;                   /* a knob turned while FX was held: no bank change at its release */
    uint32_t fx_t;                     /* when FX went down */
    uint8_t dirty;
    uint32_t act_t;
    int32_t master_raw;                /* the MASTER pot, smoothed, and the value last sent */
    int16_t master_sent;
    char last[24];                     /* the last message played here, in words */
    char msg[2][24];
    uint32_t msg_until;
    int8_t touched;                    /* the knob turned last (0..3), shown bright for a moment */
    uint32_t touch_until;
    uint32_t frame;
    uint32_t sig[4];                   /* what each band shows: redrawn when it changes */
} ui;

/* the screen reader (announce.c; the "screen reader" section below): what the key handlers did, said at the
 * next frame (text is built there, not in the handlers) */
#ifdef PLAT_HOST
#define SP_POOL
#else
#define SP_POOL __attribute__((section(".pool")))
#endif
enum { SE_NONE, SE_STEP, SE_STEP_OUT, SE_MUTE, SE_PANIC };
static struct {
    uint32_t ctx;                      /* the page, hashed: a change is said */
    int16_t val[4];                    /* the four knobs' values */
    uint8_t chan, playing, sus_lock, ble, started;
    uint32_t track;                    /* (Live's selected track's name, hashed: PRESETS) */
    uint32_t touch_until;              /* a knob turned (even when its value could not change) */
    uint8_t ev, ev_arg, ev_on;         /* the last key event: SE_* */
} sp SP_POOL;
static uint8_t sp_said;                /* a message went to the screen reader this frame: speak() leaves it be */
static void sp_event(int ev, int arg, int on)
{
    sp.ev = (uint8_t)ev;
    sp.ev_arg = (uint8_t)arg;
    sp.ev_on = (uint8_t)on;
}

static void msg_text(const char *a, const char *b, char *t)   /* the message as a reader says it: "a b" */
{
    uint32_t i, k = 0;
    for (i = 0; i < 23u && a && a[i]; i++)
        t[k++] = a[i];
    if (b && b[0])
        t[k++] = ' ';
    for (i = 0; i < 23u && b && b[i]; i++)
        t[k++] = b[i];
    while (k && t[k - 1] == '.')               /* "UPDATE MODE IN 3..": the dots are for the eye */
        k--;
    t[k] = 0;
}
/* a message on the top bar; flags: how a screen reader gets it (0: not at all, the page change says it) */
static void say_as(const char *a, const char *b, uint32_t flags)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    if (flags && ann_on()) {
        msg_text(a, b, t);
        ann_say(t, 0, flags);
        sp_said = 1;
    }
}
static void say(const char *a, const char *b) { say_as(a, b, ANN_NOW); }
/* something did not happen: a screen reader says it whole (what follows does not cut it off) */
static void warn(const char *a, const char *b) { say_as(a, b, ANN_NOW | ANN_KEEP); }
void ui_say(const char *a, const char *b) { say(a, b); }
int ui_dirty(void) { return ui.dirty != 0; }
static void mark_dirty(void) { ui.dirty = 1; }

static char *put_s(char *b, const char *s)
{
    while (*s)
        *b++ = *s++;
    *b = 0;
    return b;
}
static char *put_u(char *b, uint32_t v)
{
    char t[12];
    int n = 0;
    do {
        t[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    while (n)
        *b++ = t[--n];
    *b = 0;
    return b;
}
static char *put_note(char *b, int n)    /* C4 = 60 */
{
    b = put_s(b, NOTE_NAME[n % 12]);
    if (n < 12)
        return put_s(b, "-1");
    return put_u(b, (uint32_t)(n / 12 - 1));
}


/* ------------------------------------------------------------- MIDI --- */
static uint32_t pkt3(uint32_t st, uint32_t d1, uint32_t d2) { return (st >> 4) | st << 8 | d1 << 16 | d2 << 24; }
/* the onboard synth on the program shown (only there: the program goes out over MIDI when PRESETS turns) */

static void send(uint32_t pkt, uint32_t to) { ctl_send(pkt, to); }   /* (fm1-base counts each port's messages) */
static void play(uint32_t st, uint32_t d1, uint32_t d2) { send(pkt3(st | proj.chan, d1, d2), TO_USB | TO_BLE); }

static void cc(uint32_t num, uint32_t v)
{
    char *b;
    play(0xB0u, num, v);
    b = put_u(put_s(ui.last, "CC "), num);
    put_u(put_s(b, " = "), v);
}

/* the white and black keys by their place (the Sequencer page's steps and tracks) */
static int key_white(int k)
{
    int i;
    for (i = 0; i < 16; i++)
        if (WHITE_K[i] == k)
            return i;
    return -1;
}
static int key_black(int k)
{
    int i;
    for (i = 0; i < 11; i++)
        if (BLACK_K[i] == k)
            return i;
    return -1;
}

/* ---- PETAL: the keys on CoralFlower's chord model (flower/petal_flower.c, GPL-3.0-only), MIDI only */
#include "flower/petal_flower.c"

/* the key's root note (the lights for notes heard from MIDI in): a root key's; nothing for the chord block */
static int key_notes(int k, uint8_t *out)
{
    pc_role_t r = pc_role(k);
    if (r.role != PC_ROOT)
        return 0;
    out[0] = (uint8_t)(r.arg + 12 * proj.octave);
    return 1;
}

static int session_keys(void) { return ui.view == V_PLAY && ui.live_bank == LV_SESSION && proj.live_link; }
static int all_keys_off_needed(void)             /* (a key held into or out of SESSION: its note ends now) */
{
    int k;
    for (k = 0; k < NKEYS; k++)
        if (ui.kmode[k] != KM_NONE)
            return 1;
    return 0;
}
static void key_down(int k, uint32_t vel)
{
    ui.kn[k] = 0;
    if (session_keys()) {                        /* SESSION: the keys launch Live's clips; nothing played */
        int w = key_white(k), b = key_black(k);
        ui.kmode[k] = KM_SESSION;
        if (w >= 0)
            pc_live_cc_out(LIVE_CC_SLOT, (uint32_t)w);     /* (column = w / 4, row = w % 4) */
        else if (b >= 0)
            pc_live_cc_out(LIVE_CC_SKEY, (uint32_t)b);
        (void)vel;
        return;
    }
    ui.kmode[k] = KM_PETAL;
    pc_key(k, vel, 1);
}

static void key_up(int k)
{
    if (ui.kmode[k] == KM_PETAL)
        pc_key(k, 0, 0);
    ui.kmode[k] = KM_NONE;
    ui.kn[k] = 0;
}


static void all_keys_up(void)
{
    int k;
    for (k = 0; k < NKEYS; k++)
        key_up(k);
    pc_all_off();                        /* every chord, bass and performed note ended */
}

static void panic(void)
{
    all_keys_up();
    engine_panic();
    play(0xB0u, 64, 0);
    play(0xB0u, 123, 0);                 /* all notes off */
    play(0xB0u, 120, 0);                 /* all sound off */
    if (proj.seq_ch != proj.chan)
        send(pkt3(0xB0u | proj.seq_ch, 123, 0), TO_USB | TO_BLE);
    if (proj.bass_ch != proj.chan) {
        send(pkt3(0xB0u | proj.bass_ch, 64, 0), TO_USB | TO_BLE);
        send(pkt3(0xB0u | proj.bass_ch, 123, 0), TO_USB | TO_BLE);
        send(pkt3(0xB0u | proj.bass_ch, 120, 0), TO_USB | TO_BLE);
    }
    ui.sustain = ui.sus_lock = 0;
    put_s(ui.last, "All notes off");
}

/* MIDI in: forwarded (USB -> BLE, BLE -> USB, TRS -> both), noted for the lights; clock and
 * start / stop drive the engine when the clock is external */
/* a controller heard on the channel: the knobs set to it show its value (a device that sends back, as the
 * OXI E16, stays in step). It counts as activity: the autosave waits for the device to rest too (each save stops
 * everything for a moment, and the lights flickered while a device's knob turned) */
static void follow_cc(uint32_t num, uint32_t v)
{
    uint32_t b, k;
    for (b = 0; b < NBANKS; b++)
        for (k = 0; k < NKNOBS; k++)
            if (proj.cc[b][k] == num && proj.val[b][k] != v) {
                proj.val[b][k] = (uint8_t)v;
                mark_dirty();
                ui.act_t = plat_ms();
            }
}

static const uint32_t THRU[NPORTS] = {TO_BLE, TO_USB, TO_USB | TO_BLE};
static void midi_in(void)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, n = (pkt >> 16) & 0x7Fu, v = pkt >> 24;
        if (port < 0 || port >= NPORTS)
            continue;
        send(pkt & ~0xF0u, THRU[port]);   /* cable 0 */
        if (st >= 0xF8u) {
            engine_midi_clock(st);
            if (proj.clock == CLK_EXT && (st == 0xFAu || st == 0xFBu || st == 0xFCu))
                ui.playing = st != 0xFCu;
        } else if ((st & 0xF0u) == 0x90u && v) {
            ui.heard[n >> 5] |= 1u << (n & 31u);
        } else if ((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u) {
            ui.heard[n >> 5] &= ~(1u << (n & 31u));
        } else if ((st & 0xF0u) == 0xB0u && (n == 123u || n == 120u)) {
            memset(ui.heard, 0, sizeof ui.heard);
        }
        if ((st & 0xF0u) == 0xB0u && (st & 0x0Fu) == proj.chan)
            follow_cc(n, v);
        if ((st & 0xF0u) == 0xB0u && (st & 0x0Fu) == LIVE_CH)
            pc_live_cc(n, v);                    /* the Live bank's values, from the PETAL Remote Script */
    }
}

/* ------------------------------------------------------------ touch --- */
/* velocity and aftertouch from the keys (fm1-base's lib/touch.h: MONK-1's sensing and pressure, with the
 * settings tuned on CTL-1). The scan samples the analog rows only while one of them is on. */
#define touch_live touch_is_on()       /* the scan is sampling (plat_sense) */
static int touch_wanted(void) { return proj.touch || proj.at_mode != AT_OFF; }

/* the sampling on or off as Touch asks; the keys change hands (touch.c or the digital edge): all up */
static void touch_apply(void)
{
    int want = touch_wanted();
    touch_curve(proj.vel_curve);
    touch_sens(proj.at_sens);
    if (want == touch_live)
        return;
    all_keys_up();
    touch_on(want);
}

/* aftertouch, as touch.c measures each key's pressure (every 5 ms): poly to the key's notes, or the
 * hardest-pressed key's as channel pressure */
static uint8_t at_sent[NKEYS], at_chan;
static uint32_t at_t;

static void at_off(void)               /* aftertouch back to 0 where it was sent */
{
    int k, i;
    for (k = 0; k < NKEYS; k++) {
        if (at_sent[k] && proj.at_mode == AT_POLY && ui.kmode[k] == KM_NOTES)
            for (i = 0; i < ui.kn[k]; i++)
                play(0xA0u, ui.knotes[k][i], 0);
        if (at_sent[k] && proj.at_mode == AT_POLY && ui.kmode[k] == KM_PETAL)
            pc_pressure(0);                      /* PETAL: the chord's notes */
        at_sent[k] = 0;
    }
    if (at_chan)
        play(0xD0u, 0, 0);
    at_chan = 0;
}

static void pressure(void)
{
    uint32_t i, now = plat_ms();
    uint8_t top = 0;
    touch_update();
    if (proj.at_mode == AT_OFF || now - at_t < 5u)
        return;
    at_t = now;
    for (i = 0; i < NKEYS; i++) {
        uint8_t p;
        int j;
        if (!touch_sensed(i))
            continue;
        if (!touch_down(i) || ui.kmode[i] == KM_NONE) {
            at_sent[i] = 0;
            continue;
        }
        p = touch_pressure(i);
        if (p > top)
            top = p;
        if (p != at_sent[i]) {
            at_sent[i] = p;
            if (proj.at_mode == AT_POLY && ui.kmode[i] == KM_NOTES)   /* the arpeggiator's notes: no poly AT */
                for (j = 0; j < ui.kn[i]; j++)
                    play(0xA0u, ui.knotes[i][j], p);
            if (proj.at_mode == AT_POLY && ui.kmode[i] == KM_PETAL && pc_role((int)i).role == PC_ROOT)
                pc_pressure(p);                  /* PETAL: a held root presses on every chord note sounding */
        }
    }
    if ((proj.at_mode == AT_CHAN || proj.arp_on) && top != at_chan) {   /* the hardest-pressed key's */
        at_chan = top;
        play(0xD0u, top, 0);
    }
}

/* the analog keys' notes, as touch.c finds them (off the Sequencer page: there the keys edit, at the contact) */
static void touch_events(void)
{
    touch_ev_t e;
    if (!touch_live)
        return;
    while (touch_take(&e)) {
        if (ui.view == V_SEQ)
            continue;
        if (e.type == TOUCH_PRESS) {
            uint32_t v = proj.touch ? e.vel : proj.vel;
            ui.last_vel = e.vel;
            key_up(e.key);                       /* a retrigger (the key bounced back open) */
            key_down(e.key, v);
        } else {
            key_up(e.key);
        }
    }
    pressure();
}

/* a key without a converter (or every key, Touch off): the velocity at its contact */
static uint32_t edge_vel(uint32_t k)
{
    uint32_t v;
    if (touch_live && proj.touch && (v = touch_vel_contact(k)) != 0) {
        ui.last_vel = (uint8_t)v;
        return v;
    }
    return proj.vel;
}

/* ------------------------------------------------------------ values --- */
/* what a knob edits: one of these */
enum { K_VAL0, K_VAL1, K_VAL2, K_VAL3, K_CC0, K_CC1, K_CC2, K_CC3, K_ROOT, K_SCALE, K_VEL, K_HUMAN,
       K_AMODE, K_ARATE, K_AOCT, K_ARP, K_STEPS, K_HITS, K_ROT, K_NOTE, K_CLOCK, K_SEQCH, K_MASTER, K_GLOW,
       K_TEMPO, K_TOUCH, K_CURVE, K_ATM, K_ATS, K_DEV, K_BT,
       K_LAYOUT, K_OCT, K_GATE, K_CHCH, K_BASS, K_BASSCH, K_LOCK,
       K_KEYMODE, K_CKEYS, K_VSTYLE, K_VROT, K_PSTYLE, K_BOCT, K_SECRET, K_NAMES, K_PRATE, K_PK3,
       K_RAWCH, K_TIGHT, K_LINK, K_SWING, K_DVEL0, K_DVEL1, K_DVEL2, K_DVEL3, K_LV0, K_LV1, K_LV2, K_LV3, K_THEME, K_RECLEN, K_LPAGES, K_NONE };
static const uint8_t VIEW_KNOB[NVIEWS][4] = {
    {K_VAL0, K_VAL1, K_VAL2, K_VAL3},
    {K_ROOT, K_SCALE, K_LAYOUT, K_KEYMODE},     /* Keys: key, scale, algorithm, Quantize; SELECT: the next page */
    {K_AMODE, K_PRATE, K_PK3, K_GATE},           /* Perform: mode, rate, octaves, gate (strum: ms); SELECT: latch */
    {K_STEPS, K_HITS, K_ROT, K_NOTE},
    {K_CHCH, K_BASSCH, K_SEQCH, K_RECLEN},       /* MIDI: the chord, bass and drum channels; Live's Session Record length */
    {K_TEMPO, K_CLOCK, K_MASTER, K_GLOW},
};
static const uint8_t TOUCH_KNOB[4] = {K_TOUCH, K_CURVE, K_ATM, K_ATS};   /* Setup's second page */
/* Setup's third page (FM1B_BLE): a Bluetooth MIDI device (FM1B_BLE_CENTRAL), and Bluetooth on or off */
static const uint8_t BT_KNOB[4] = {FM1B_BLE_CENTRAL ? K_DEV : K_NONE, K_THEME, K_LPAGES, FM1B_BLE ? K_BT : K_NONE};
#define SETUP_PAGES 3                    /* (the third: Bluetooth where the build has it, and the Theme) */
/* Bluetooth in a word, for the ports, Setup and a screen reader: "off" (by the player), "stopped" (after a crash:
 * SAVE starts it), "starting", "failed", "connected" (a computer, or a device), "ready" */
static int bt_stopped(void) { return FM1B_BLE && !proj.ble_off && plat_ble_state() == BLE_OFF; }
static const char *bt_status(void)
{
    int s = plat_ble_state();
    if (proj.ble_off)
        return "off";
    if (s == BLE_OFF)
        return "stopped";
    if (s == BLE_STARTING)
        return "starting";
    if (s == BLE_FAILED)
        return "failed";
    return plat_ble_linked() || plat_ble_device() == BLE_DEV_READY ? "connected" : "ready";   /* (linked: it holds
                                                                                                * the FM-1, listening or not) */
}
/* FX held on Play: the knobs set the bank's controller numbers, shown once it has been held a moment
 * (a tap to change banks does not flash them) or a knob turns */
#define FX_HOLD_MS 400u
static int fx_cc(void)
{
    return ui.view == V_PLAY && !ui.live_bank && (ui.btn >> B_FX & 1u) && (ui.fx_used || plat_ms() - ui.fx_t >= FX_HOLD_MS);
}
/* the Keys page's other two: the button last pressed (its form and voicing); the bass and the button's octave */
static const uint8_t KEYS_PAGE[2][NKNOBS] = {{K_CKEYS, K_PSTYLE, K_VROT, K_SECRET}, {K_BASS, K_BOCT, K_VSTYLE, K_NAMES}};
/* the MIDI page's other two: Ableton Live (the keys' channel, Record tight, the link, swing); the drums' velocities */
static const uint8_t MIDI_PAGE[2][NKNOBS] = {{K_RAWCH, K_TIGHT, K_LINK, K_SWING}, {K_DVEL0, K_DVEL1, K_DVEL2, K_DVEL3}};
#define MIDI_PAGES 3
#define KEYS_PAGES 3
static const char *const ALGO_NAME[CF_NALGS] = {"Top", "Top Lock", "Side", "Side Lock"};
static const char *const QUANT_NAME[3] = {"Off", "Basic", "Full"};
static const char *const CBASS_NAME[3] = {"Off", "Chords", "Always"};
static const char *const BNOTE_NAME[4] = {"Root", "2nd tone", "3rd tone", "4th tone"};
#define PMODE_NAME PA_NAME
static int pf_strum(void) { return PA_STRUM(proj.pf_mode); }
static int pc_sel(void) { return pc.sel < pc_nslots() ? pc.sel : 0; }   /* the button the Keys page edits */
static int pc_sel_off(void) { return cf_is_off(&proj.cf, pc_sel()); }  /* .. Top's HOLD key: not edited */
static int view_knob(int i)
{
    if (fx_cc())
        return K_CC0 + i;
    if (ui.view == V_SCALE && ui.kpage)
        return KEYS_PAGE[ui.kpage - 1][i];
    if (ui.view == V_SOUND && ui.mpage)
        return MIDI_PAGE[ui.mpage - 1][i];
    if (ui.view == V_PLAY && ui.live_bank)
        return K_LV0 + i;
    if (ui.view == V_SETUP && ui.setup_pg == 2)   /* (a device only while Bluetooth runs) */
        return i == 0 && (proj.ble_off || plat_ble_state() != BLE_READY) ? K_NONE : BT_KNOB[i];
    if (ui.view == V_SETUP && ui.setup_pg)
        return TOUCH_KNOB[i];
    return VIEW_KNOB[ui.view][i];
}

static track_t *trk(void) { return &proj.trk[ui.track]; }
static void track_name(int n, char *b);

static int knob_get(int k)
{
    if (k <= K_VAL3)
        return proj.val[proj.bank][k - K_VAL0];
    if (k <= K_CC3)
        return proj.cc[proj.bank][k - K_CC0];
    switch (k) {
    case K_ROOT: return proj.root;
    case K_SCALE: return proj.scale;
    case K_VEL: return proj.vel;
    case K_HUMAN: return proj.human;
    case K_AMODE: return proj.pf_mode;
    case K_LAYOUT: return proj.cf.algo;
    case K_OCT: return proj.octave;
    case K_GATE: return pf_strum() ? proj.strum_ms / 5 : proj.pf_gate / 5;
    case K_CHCH: return proj.chan;
    case K_BASS: return proj.bass_mode;
    case K_KEYMODE: return proj.cf.quantize;
    case K_RAWCH: return proj.raw_ch;
    case K_TIGHT: return proj.rec_tight;
    case K_LINK: return proj.live_link;
    case K_SWING: return proj.swing;
    case K_DVEL0: case K_DVEL1: case K_DVEL2: case K_DVEL3: return proj.drum_vel[k - K_DVEL0];
    case K_LV0: case K_LV1: case K_LV2: case K_LV3: return pc.live_val[k - K_LV0];
    case K_CKEYS: return pc_form(pc_sel())->type;                          /* the button's type */
    case K_PSTYLE: { int a = cf_adds_index(pc_form(pc_sel())->add); return a < 0 ? 0 : a; }   /* its adds */
    case K_VROT: return pc_form(pc_sel())->inv == CF_INV_AUTO ? 4 : pc_form(pc_sel())->inv;   /* 4: Auto */
    case K_VSTYLE: return *pc_vstyle(pc_sel());
    case K_BOCT: return proj.bass_oct;
    case K_SECRET: return pc_form(pc_sel())->bass;                         /* the bass degree */
    case K_NAMES: return *pc_voct(pc_sel());
    case K_PRATE: return proj.pf_rate;
    case K_PK3: return proj.pf_oct;
    case K_BASSCH: return proj.bass_ch;
    case K_LOCK: return proj.lock;
    case K_ARATE: return proj.arp_rate;
    case K_AOCT: return proj.arp_oct;
    case K_ARP: return proj.arp_on ? 1 + proj.arp_latch : 0;
    case K_STEPS: return trk()->steps;
    case K_HITS: return trk()->hits;
    case K_ROT: return trk()->rot;
    case K_NOTE: return trk()->note;
    case K_CLOCK: return proj.clock;
    case K_SEQCH: return proj.seq_ch;
    case K_MASTER: return proj.master_cc;
    case K_GLOW: return proj.glow;
    case K_TEMPO: return proj.tempo;
    case K_TOUCH: return proj.touch;
    case K_CURVE: return proj.vel_curve;
    case K_ATM: return proj.at_mode;
    case K_ATS: return proj.at_sens;
    case K_DEV: return btdev_pick();
    case K_BT: return !proj.ble_off;
    case K_THEME: return proj.theme < NTHEMES ? proj.theme : 0;
    case K_RECLEN: return proj.rec_len <= 4u ? proj.rec_len : 0;
    case K_LPAGES: return proj.live_pages <= 2u ? proj.live_pages : 0;
    default: return 0;
    }
}
static void knob_range(int k, int *lo, int *hi)
{
    *lo = 0;
    switch (k) {
    case K_ROOT: *hi = 11; break;
    case K_SCALE: *hi = NSCALES - 1; break;
    case K_VEL: *lo = 1; *hi = 127; break;
    case K_HUMAN: *hi = 40; break;
    case K_AMODE: *hi = PA_COUNT - 1; break;
    case K_LAYOUT: *hi = CF_NALGS - 1; break;
    case K_BASS: *hi = 2; break;
    case K_LOCK: case K_TIGHT: *hi = 1; break;
    case K_LINK: *hi = 2; break;                /* Off, On, On + PLAY (PLAY/STOP is Live's transport) */
    case K_RAWCH: *hi = 16; break;
    case K_SWING: *hi = 3; break;
    case K_DVEL0: case K_DVEL1: case K_DVEL2: case K_DVEL3: *lo = 1; *hi = 127; break;
    case K_LV0: case K_LV1: case K_LV2: case K_LV3: *hi = 127; break;
    case K_THEME: *hi = NTHEMES - 1; break;
    case K_RECLEN: *hi = 4; break;
    case K_LPAGES: *hi = 2; break;
    case K_KEYMODE: *hi = 2; break;
    case K_CKEYS: *hi = CF_NTYPES - 1; break;
    case K_PSTYLE: *hi = CF_NADDS - 1; break;
    case K_VROT: *hi = 4; break;
    case K_VSTYLE: *hi = PV_COUNT - 1; break;
    case K_SECRET: *hi = 3; break;
    case K_NAMES: case K_OCT: *lo = -2; *hi = 2; break;
    case K_BOCT: *lo = -2; *hi = 2; break;
    case K_PRATE: *hi = PA_NRATES - 1; break;
    case K_PK3: *lo = 1; *hi = 4; break;
    case K_GATE: *lo = pf_strum() ? 1 : 2; *hi = pf_strum() ? 40 : 20; break;   /* (x 5: strum 5..200 ms, gate 10..100 %) */
    case K_CHCH: *hi = 15; break;
    case K_BASSCH: *hi = 15; break;
    case K_ARATE: *hi = NRATE - 1; break;
    case K_AOCT: *lo = 1; *hi = 3; break;
    case K_TOUCH: case K_BT: *hi = 1; break;
    case K_DEV: *hi = btdev_count() > 1 ? btdev_count() - 1 : 0; break;
    case K_CURVE: case K_ATS: *lo = -5; *hi = 5; break;
    case K_ATM: *hi = NAT - 1; break;
    case K_TEMPO: *lo = 40; *hi = 240; break;
    case K_ARP: *hi = 2; break;
    case K_STEPS: *lo = 1; *hi = 16; break;
    case K_HITS: *hi = trk()->steps; break;
    case K_ROT: *hi = trk()->steps - 1; break;
    case K_CLOCK: *hi = NCLK - 1; break;
    case K_SEQCH: *hi = 15; break;
    case K_GLOW: *hi = 2; break;
    case K_NOTE: case K_VAL0: case K_VAL1: case K_VAL2: case K_VAL3: *hi = 127; break;
    case K_MASTER: *lo = 1; *hi = 119; break;   /* MASTER: always a controller (no synth volume) */
    default: *hi = 119; break;           /* controller numbers */
    }
}
static void knob_name(int k, char *b)
{
    static const char *const N[] = {"Root", "Scale", "Velocity", "Humanize", "Mode", "Rate", "Octaves", "Arp",
                                    "Steps", "Hits", "Rotate", "Note", "Clock", "Seq ch", "MASTER", "Glow",
                                    "Tempo", "Velocity", "Curve", "Aftertouch", "AT sens", "Device",
                                    "Bluetooth", "Algorithm", "Octave", "Gate", "Chords ch", "Bass", "Bass ch", "Lock",
                                    "Quantize", "Type", "Voicing", "Inversion", "Adds", "Bass oct",
                                    "Bass note", "Btn octave", "Rate", "Octaves", "Keys ch", "Rec tight", "Live link",
                                    "Swing", "Kick vel", "Snare vel", "Hat vel", "Tom vel", "Live 1", "Live 2", "Live 3",
                                    "Live 4", "Theme", "Rec length", "Live pages"};
    if (k <= K_VAL3)
        put_u(put_s(b, "CC "), proj.cc[proj.bank][k - K_VAL0]);
    else if (k <= K_CC3)
        put_u(put_s(b, "Knob "), (uint32_t)(k - K_CC0 + 1));
    else if (k == K_GATE && pf_strum())
        put_s(b, "Strum ms");
    else if (k == K_AMODE)
        put_s(b, "Mode");
    else if (k >= K_LV0 && k <= K_LV3 && pc.live_name[k - K_LV0][0]) {   /* Live's parameter name */
        put_s(b, pc.live_name[k - K_LV0]);
        b[10] = 0;
    }
    else if (k == K_SEQCH)
        put_s(b, "Drum ch");
    else if (k < K_NONE)
        put_s(b, N[k - K_ROOT]);
    else
        b[0] = 0;
}
static void knob_text(int k, char *b)
{
    int v = knob_get(k);
    switch (k) {
    case K_ROOT: put_s(b, NOTE_NAME[v]); break;
    case K_SCALE: put_s(b, SCALE_NAME_OF(v)); break;
    case K_AMODE: put_s(b, PA_NAME[v]); break;
    case K_LAYOUT: put_s(b, ALGO_NAME[v]); break;
    case K_BASS: put_s(b, CBASS_NAME[v]); break;
    case K_KEYMODE: put_s(b, QUANT_NAME[v]); break;
    case K_RAWCH: if (v) put_u(b, (uint32_t)v); else put_s(b, "Off"); break;
    case K_TIGHT: put_s(b, v ? "On" : "Off"); break;
    case K_LINK: put_s(b, v == 2 ? "On+PLAY" : v ? "On" : "Off"); break;
    case K_SWING: { static const char *const SW[4] = {"Off", "58 %", "67 %", "75 %"}; put_s(b, SW[v]); } break;
    case K_CKEYS: put_s(b, pc_sel_off() ? "HOLD" : cf_type_name(v)); b[10] = 0; break;
    case K_PSTYLE: put_s(b, pc_sel_off() ? "-" : cf_adds_name(v)); break;
    case K_VROT: if (v == 4) put_s(b, "Auto"); else put_u(b, (uint32_t)v); break;
    case K_VSTYLE: put_s(b, PV_NAME[v]); break;
    case K_SECRET: put_s(b, BNOTE_NAME[v]); break;
    case K_PRATE: put_s(b, PA_RATE_NAME[v]); break;
    case K_PK3: put_u(b, (uint32_t)v); break;
    case K_GATE: put_s(put_u(b, (uint32_t)v * 5u), pf_strum() ? " ms" : " %"); break;
    case K_CHCH: put_u(b, (uint32_t)v + 1u); break;
    case K_BASSCH: put_u(b, (uint32_t)v + 1u); break;
    case K_LOCK: put_s(b, v ? "On" : "Off"); break;
    case K_ARATE: put_s(b, RATE_NAME[v]); break;
    case K_ARP: put_s(b, v == 2 ? "Latch" : v ? "On" : "Off"); break;
    case K_NOTE: track_name(v, b); break;
    case K_CLOCK: put_s(b, CLOCK_NAME[v]); break;
    case K_SEQCH: put_u(b, (uint32_t)v + 1u); break;
    case K_MASTER:
        if (v)
            put_u(put_s(b, "CC "), (uint32_t)v);
        else
            put_s(b, "Volume");
        break;
    case K_GLOW: put_s(b, GLOW_NAME[v]); break;
    case K_TOUCH: put_s(b, v ? "Keys" : "Fixed"); break;
    case K_BT: put_s(b, v ? "On" : "Off"); break;
    case K_THEME: put_s(b, THEME_NAME[v]); break;
    case K_RECLEN: { static const char *const RL[5] = {"Free", "1 bar", "2 bars", "4 bars", "8 bars"}; put_s(b, RL[v]); } break;
    case K_LPAGES: { static const char *const LP[3] = {"All", "LIVE, MIX", "LIVE"}; put_s(b, LP[v]); } break;
    case K_DEV:
        if (btdev_busy())
            put_s(b, btdev_name());      /* the one connected, or being connected */
        else if (!btdev_found(v, b, 0))
            put_s(b, plat_ble_device() == BLE_DEV_SCANNING ? "Looking" : "None");
        b[10] = 0;                       /* (the knob row's width) */
        break;
    case K_ATM: put_s(b, AT_NAME[v]); break;
    case K_LV0: case K_LV1: case K_LV2: case K_LV3:   /* Live's own text for the value ("1.2 kHz"), else 0..127 */
        if (pc.live_name[7 + k - K_LV0][0])
            put_s(b, pc.live_name[7 + k - K_LV0]);
        else
            put_u(b, (uint32_t)v);
        break;
    case K_CURVE: case K_ATS: case K_OCT: case K_NAMES: case K_BOCT:
        if (v > 0)
            put_u(put_s(b, "+"), (uint32_t)v);
        else if (v < 0)
            put_u(put_s(b, "-"), (uint32_t)-v);
        else
            put_s(b, "0");
        break;
    case K_TEMPO:
        if (proj.clock == CLK_EXT)
            put_s(b, "Ext");
        else
            put_u(b, (uint32_t)v);
        break;
    case K_CC0: case K_CC1: case K_CC2: case K_CC3: put_u(put_s(b, "#"), (uint32_t)v); break;
    default: put_u(b, (uint32_t)v); break;
    }
}

static void track_regen(void)
{
    track_t *t = trk();
    if (t->hits > t->steps)
        t->hits = t->steps;
    if (t->rot >= t->steps)
        t->rot = (uint8_t)(t->steps - 1u);
    t->pat = euclid(t->steps, t->hits, t->rot);
}

static void octave(int d);
static int live_pages(void);
static void live_view_to(int v);
static void knob_set(int k, int v)
{
    int lo, hi;
    knob_range(k, &lo, &hi);
    v = v < lo ? lo : v > hi ? hi : v;
    if (v == knob_get(k))
        return;
    if (k <= K_VAL3) {
        proj.val[proj.bank][k - K_VAL0] = (uint8_t)v;
        cc(proj.cc[proj.bank][k - K_VAL0], (uint32_t)v);
    } else if (k <= K_CC3) {
        proj.cc[proj.bank][k - K_CC0] = (uint8_t)v;
    } else {
        switch (k) {
        case K_ROOT: all_keys_up(); proj.root = (uint8_t)v; pc_apply(); break;   /* (the chord engine hears the key) */
        case K_SCALE: all_keys_up(); proj.scale = (uint8_t)v; pc_apply(); break;
        case K_VEL: proj.vel = (uint8_t)v; break;
        case K_HUMAN: proj.human = (uint8_t)v; break;
        case K_AMODE: proj.pf_mode = (uint8_t)v; pc_apply(); break;   /* the arpeggiator / strum */
        case K_PRATE: proj.pf_rate = (uint8_t)v; break;
        case K_PK3: proj.pf_oct = (uint8_t)v; pc_apply(); break;
        case K_GATE:
            if (pf_strum()) proj.strum_ms = (uint8_t)(v * 5);
            else proj.pf_gate = (uint8_t)(v * 5);
            break;
        case K_LAYOUT:                           /* the algorithm: Top, Top Lock, Side, Side Lock */
            all_keys_up();
            proj.cf.algo = (uint8_t)v;
            proj.lock = (uint8_t)pc_locking();
            pc.sel = 0;
            pc_apply();
            break;
        case K_KEYMODE: proj.cf.quantize = (uint8_t)v; pc_apply(); break;
        case K_RAWCH: all_keys_up(); proj.raw_ch = (uint8_t)v; pc_apply(); break;
        case K_TIGHT: proj.rec_tight = (uint8_t)v; pc_apply(); say("RECORD TIGHT", v ? "ON" : "OFF"); break;
        case K_LINK:                             /* the PETAL Remote Script: hello, then the key goes both ways */
            proj.live_link = (uint8_t)v;
            pc.live_seen = 0;
            if (ui.live_bank) {
                all_keys_up();
                ui.live_bank = 0;
            }
            if (v) { pc_live_hello(); pc_live_send_key(); }
            say("LIVE LINK", v == 2 ? "ON, PLAY: LIVE" : v ? "ON" : "OFF");
            break;
        case K_SWING: proj.swing = (uint8_t)v; break;
        case K_DVEL0: case K_DVEL1: case K_DVEL2: case K_DVEL3: proj.drum_vel[k - K_DVEL0] = (uint8_t)v; break;
        case K_LV0: case K_LV1: case K_LV2: case K_LV3:   /* Live: the parameter follows (not saved here) */
            pc_live_turn(k - K_LV0, v - pc.live_val[k - K_LV0]);
            return;
        case K_CKEYS: case K_PSTYLE: case K_VROT: case K_VSTYLE: case K_SECRET: case K_NAMES: {
            /* the button last pressed: its form (CoralFlower's) and voicing (PETAL's); a chord held changes live */
            cf_form_t *fm = pc_form(pc_sel());
            if (pc_sel_off())
                return;                          /* (Top's HOLD key has no form) */
            if (k == K_CKEYS) fm->type = (uint8_t)v;
            else if (k == K_PSTYLE) fm->add = CF_ADDS[v];
            else if (k == K_VROT) fm->inv = (int8_t)(v == 4 ? CF_INV_AUTO : v);
            else if (k == K_VSTYLE) *pc_vstyle(pc_sel()) = (uint8_t)v;
            else if (k == K_SECRET) fm->bass = (uint8_t)v;
            else *pc_voct(pc_sel()) = (int8_t)v;
            pc_apply();
            break;
        }
        case K_BOCT: proj.bass_oct = (int8_t)v; pc_apply(); break;
        case K_LOCK:
            pc_lock_toggle();
            say("LOCK", proj.lock ? "ON" : "OFF");
            break;
        case K_OCT: octave(v - proj.octave); return;
        case K_CHCH:                             /* the chord channel (ALGORITHM too) */
            all_keys_up();
            engine_panic();
            proj.chan = (uint8_t)v;
            break;
        case K_BASS: proj.bass_mode = (uint8_t)v; pc_apply(); break;
        case K_BASSCH:
            all_keys_up();
            proj.bass_ch = (uint8_t)v;
            break;
        case K_ARATE: proj.arp_rate = (uint8_t)v; break;
        case K_AOCT: proj.arp_oct = (uint8_t)v; break;
        case K_ARP:
            if (!v != !proj.arp_on) {
                all_keys_up();
                arp_set(v != 0);
            }
            if (v) {
                proj.arp_latch = (uint8_t)(v == 2);
                arp_latch_changed();
            }
            break;
        case K_STEPS: trk()->steps = (uint8_t)v; track_regen(); break;
        case K_HITS: trk()->hits = (uint8_t)v; track_regen(); break;
        case K_ROT: trk()->rot = (uint8_t)v; track_regen(); break;
        case K_NOTE: trk()->note = (uint8_t)v; break;
        case K_CLOCK: proj.clock = (uint8_t)v; break;
        case K_SEQCH: engine_panic(); proj.seq_ch = (uint8_t)v; break;
        case K_MASTER: proj.master_cc = (uint8_t)v; ui.master_sent = -1; break;
        case K_GLOW: proj.glow = (uint8_t)v; break;
        case K_TEMPO:
            if (proj.clock == CLK_EXT)
                return;                  /* following a clock from outside */
            proj.tempo = (uint8_t)v;
            break;
        case K_TOUCH: all_keys_up(); proj.touch = (uint8_t)v; touch_apply(); break;
        case K_ATM: at_off(); proj.at_mode = (uint8_t)v; touch_apply(); break;
        case K_CURVE: proj.vel_curve = (int8_t)v; touch_apply(); break;
        case K_ATS: proj.at_sens = (int8_t)v; break;
        case K_DEV: btdev_choose(v); return;      /* (a choice, not a setting) */
        case K_RECLEN: proj.rec_len = (uint8_t)v; break;   /* (hold SEQ: Live's Session Record, this long) */
        case K_LPAGES:                   /* the Live pages after D: All, LIVE and MIX, LIVE only */
            proj.live_pages = (uint8_t)v;
            if (ui.live_bank > live_pages())
                live_view_to(live_pages());
            break;
        case K_THEME:                    /* the screen's colours: every band drawn again */
            proj.theme = (uint8_t)v;
            memset(ui.sig, 0xA5, sizeof ui.sig);
            lcd_fill(0, 0, 240, 240, K_BG);
            break;
        case K_BT:
            proj.ble_off = (uint8_t)!v;
            plat_ble_enable(v);
            say("BLUETOOTH", v ? "ON" : "OFF");
            break;
        default: return;
        }
    }
    mark_dirty();
}

/* knob acceleration by speed: a slow turn is one step a detent, a quick one up to 6 */
#ifdef PLAT_HOST
#define accel_off plat_host_exact      /* the host simulator's "spin": exact steps */
#else
#define accel_off 0
#endif
static int32_t accel(int role, int32_t s, int range)
{
    uint32_t now = plat_ms(), dt = now - ui.enc_t[role], a = (uint32_t)(s < 0 ? -s : s), m;
    ui.enc_t[role] = now;
    if (range <= 24 || !a || accel_off)
        return s;
    if (a > 1)
        dt /= a;
    m = dt < 15u ? 6u : dt < 30u ? 4u : dt < 60u ? 2u : 1u;
    return s * (int32_t)m;
}

/* ------------------------------------------------------------ buttons --- */
static void set_view(int v)
{
    if (v == V_SEQ || ui.view == V_SEQ)
        all_keys_up();                   /* the keys change meaning */
    ui.view = (uint8_t)v;
    ui.touched = -1;
}

static void octave(int d)                /* ChoralRoot's Transpose in octaves (-24 .. 24): new chords */
{
    char t[8];
    int o = proj.octave + d;
    if (o < -2 || o > 2)
        return;
    proj.octave = (int8_t)o;
    t[0] = (char)(o > 0 ? '+' : o < 0 ? '-' : '0');
    t[1] = (char)(o ? '0' + (o < 0 ? -o : o) : 0);
    t[2] = 0;
    say("OCTAVE", t);
    pc_apply();
    mark_dirty();
}

#define ENV_TAP_MS 300u                  /* ENV: two presses this close lock sustain */
#define LFO_HOLD_MS 250u                 /* LFO: a tap is LOCK, held this long the mod wheel */
#define REC_HOLD_MS 800u                 /* REC (link On+PLAY): a tap is Live's Record, held this long all notes off */
#define SAVE_HOLD_MS 1000u               /* SAVE held this long on Setup: Bluetooth by hand */
static void bank_to(int b)                     /* the knob bank, with a word on the top bar */
{
    char t[2] = {(char)('A' + b), 0};
    proj.bank = (uint8_t)b;
    say_as("KNOB BANK", t, 0);                  /* a screen reader hears the page: the bank, its knobs */
    ui.touched = -1;
    mark_dirty();
}

/* the Live tab (FX from the banks): LIVE (the device), MIX, SESSION, as many as the Live pages setting shows; Live is told */
static int live_pages(void) { return proj.live_pages == 2u ? 1 : proj.live_pages == 1u ? 2 : 3; }
static void live_view_to(int v)
{
    static const char *const VN[LIVE_VIEWS] = {"", "LIVE", "MIX", "SESSION"};
    if (v && !(ui.live_bank && v == ui.live_bank))
        say_as("KNOB BANK", VN[v], 0);
    ui.live_bank = (uint8_t)v;
    ui.touched = -1;
    pc.live_name[11][0] = 0;                     /* (the new page's title comes from Live) */
    memset(pc.live_hold, 0, sizeof pc.live_hold);
    if (all_keys_off_needed())
        all_keys_up();
    pc_live_cc_out(LIVE_CC_VIEW, (uint32_t)v);
}
#define ACTION_HOLD_MS 600u             /* HOME, SEL, ARP, SEQ held this long with the Live link on: Live's action */
#define HOLD_SHOW_MS 150u               /* .. and the top bar's progress line shows after this (not for taps) */
static int live_hold_button(int b)
{
    return b == B_HOME || b == B_SEL || b == B_ARP || b == B_SEQ || b == B_EDIT || b == B_GLO;
}
static void button_down(int b)
{
    if (proj.live_link && live_hold_button(b)) {
        ui.hold_b = (int8_t)b;
        ui.hold_done = 0;
        ui.hold_t = plat_ms();
    }
    switch (b) {
    case B_ENV: {                        /* a second press within ENV_TAP_MS locks; a press when locked unlocks */
        uint32_t now = plat_ms();
        if (ui.sus_lock) {
            ui.sus_lock = 0;             /* held now as usual: off at the release */
        } else if (now - ui.env_t < ENV_TAP_MS) {
            ui.sus_lock = 1;
            say("SUSTAIN", "LOCKED");
        }
        ui.env_t = ui.sus_lock ? 0u : now;   /* not a third tap */
        if (!ui.sustain)
            cc(64, 127);
        ui.sustain = 1;
        break;
    }
    case B_LFO: ui.lfo_down = 1; ui.lfo_mod = 0; ui.lfo_t = plat_ms(); break;   /* (a tap or a hold: lfo_poll) */
    case B_PLAY:
        if ((ui.view == V_PLAY && ui.live_bank) || proj.live_link == 2) {   /* Live's transport: the LIVE bank, or the
                                                                       * link's "On + PLAY" (Live's Start comes back as
                                                                       * clock: the drums follow, Clock External) */
            pc_live_cc_out(LIVE_CC_PLAY, 127);
            put_s(ui.last, "Live: play / stop");
            break;
        }
        ui.playing = (uint8_t)!ui.playing;
        engine_play(ui.playing);
        put_s(ui.last, ui.playing ? "Start" : "Stop");
        break;
    case B_REC:                          /* all notes off; LIVE bank: a tap arms Live's track selected; Live link
                                          * On+PLAY: a tap is Live's Record; held is all off */
        if (proj.live_link == 2 || (ui.view == V_PLAY && ui.live_bank)) {
            ui.rec_arm = (uint8_t)(ui.view == V_PLAY && ui.live_bank);
            ui.rec_down = 1;
            ui.rec_held = 0;
            ui.rec_t = plat_ms();
        } else {
            panic();
            sp_event(SE_PANIC, 0, 0);
        }
        break;
    case B_OCTDN: octave(-1); break;
    case B_OCTUP: octave(1); break;
    case B_SAVE:
        ui.save_t = plat_ms();
        ui.save_long = 0;
        break;
    case B_FX:
        ui.fx_elsewhere = (uint8_t)(ui.view != V_PLAY);
        set_view(V_PLAY);                /* held (banks tab): the knobs set the controller numbers; a tap: the other tab */
        ui.fx_used = 0;
        ui.fx_t = plat_ms();
        break;
    default: break;
    }
}

static void button_up(int b)
{
    if (b == ui.hold_b) {                        /* held long enough: the action happened; no page change */
        int done = ui.hold_done;
        ui.hold_b = -1;
        ui.hold_done = 0;
        if (done)
            return;
    }
    switch (b) {
    case B_ENV:
        if (ui.sus_lock)
            break;
        ui.sustain = 0;
        cc(64, 0);
        break;
    case B_REC:                          /* (link On+PLAY) let go before REC_HOLD_MS: Live's Record */
        if (ui.rec_down && !ui.rec_held && ui.rec_arm) {
            pc_live_cc_out(LIVE_CC_ARM, 127);
            put_s(ui.last, "Live: arm track");
            say("LIVE", "ARM TRACK");
        } else if (ui.rec_down && !ui.rec_held) {
            pc_live_cc_out(LIVE_CC_REC, 127);
            say("LIVE", "RECORD");
        }
        ui.rec_down = ui.rec_held = 0;
        break;
    case B_LFO:
        if (ui.lfo_mod)
            engine_mod(0);
        else if (ui.lfo_down) {              /* a tap: the Lock algorithm on or off (the buttons latch) */
            pc_lock_toggle();
            say("LOCK", proj.lock ? "ON" : "OFF");
            mark_dirty();
        }
        ui.lfo_down = ui.lfo_mod = 0;
        break;
    case B_FX:
        if (!ui.fx_used) {
            if (ui.fx_elsewhere) {
                ;                                /* (from another page: Play, as it was) */
            } else if (ui.live_bank) {           /* the Live tab: back to the banks, as they were */
                ui.live_last = ui.live_bank;
                live_view_to(LV_NONE);
                {
                    char bw[2] = {(char)('A' + proj.bank), 0};
                    say_as("KNOB BANK", bw, 0);
                }
            } else if (proj.live_link) {         /* the banks: to the Live tab, the page it was on */
                int v = ui.live_last ? ui.live_last : LV_DEVICE;
                live_view_to(v > live_pages() ? live_pages() : v);
            } else {
                warn("LIVE PAGES", "LINK OFF: EDIT, PAGE 2, KNOB 3");
            }
        }
        ui.touched = -1;
        break;
    case B_HOME: set_view(V_PLAY); break;
    case B_SEL:                          /* SEL: the Keys page; again: its next page (key, chord editor, voice) */
        if (ui.view == V_SCALE) {
            static const char *const KP2[KEYS_PAGES] = {"KEY", "CHORD EDITOR", "VOICE AND BASS"};
            ui.kpage = (uint8_t)((ui.kpage + 1u) % KEYS_PAGES);
            ui.touched = -1;
            say("KEYS", KP2[ui.kpage]);
        } else {
            set_view(V_SCALE);
        }
        break;
    case B_SEQ: set_view(V_SEQ); break;
    case B_ARP: set_view(V_ARP); break;
    case B_EDIT: set_view(V_SOUND); break;
    case B_GLO: set_view(V_SETUP); break;
    case B_SAVE:
        if (ui.save_long)
            break;                       /* held: started Bluetooth, or (LIVE bank) quantized; no save, no launch */
        if (ui.view == V_PLAY && ui.live_bank) {   /* Live bank: launch the scene selected */
            pc_live_cc_out(LIVE_CC_LAUNCH, 127);
            say("LIVE", "LAUNCH SCENE");
            break;
        }
        if (ui.view == V_SETUP && ui.setup_pg == 2 && bt_stopped()) {   /* stopped after a crash: start it */
            plat_ble_start();
            say("BLUETOOTH", "STARTING");
            break;
        }
        if (FM1B_BLE_CENTRAL && ui.view == V_SETUP && ui.setup_pg == 2 && plat_ble_state() == BLE_READY &&
            !proj.ble_off) {                                                /* a device: connect, or let it go */
            int ev = btdev_save();
            say(btdev_word(ev), ev == BTDEV_NO_DEVICE ? 0 : btdev_name());
            break;
        }
        if (project_save() == 0) {
            ui.dirty = 0;
            say("SAVED", 0);
        } else {
            warn("NOT SAVED", "FLASH ERROR");
        }
        break;
    default: break;
    }
}

/* PETAL 0.8.6: a new pattern for a track (GENERATE): a groove by the track's place (1 kick, 2 snare, 3 hats,
 * 4 percussion, as the default drums), varied each press; a track of other than 16 steps: Euclidean */
#define UNDO_MS 4000u
static uint32_t gen_rand(void)
{
    if (!ui.gen_rnd)
        ui.gen_rnd = plat_ms() * 2654435761u ^ ui.frame ^ 0x9E3779B9u;
    ui.gen_rnd ^= ui.gen_rnd << 13;
    ui.gen_rnd ^= ui.gen_rnd >> 17;
    ui.gen_rnd ^= ui.gen_rnd << 5;
    return ui.gen_rnd;
}
static uint16_t gen_pattern(int t, int steps)
{
    static const uint8_t KICK_X[] = {6, 10, 14, 3, 11, 7, 13};
    static const uint8_t GHOST[] = {7, 9, 15, 14, 2};
    uint16_t p = 0;
    int i, n;
    if (steps != 16) {
        n = 2 + (int)(gen_rand() % (uint32_t)(steps / 3 > 1 ? steps / 3 : 1));
        return euclid(steps, n > steps ? steps : n, (int)(gen_rand() % (uint32_t)steps));
    }
    switch (t) {
    case 0:                                      /* kick: 1 and 3, and one to three more */
        p = 1u << 0 | 1u << 8;
        for (n = 1 + (int)(gen_rand() % 3u), i = 0; i < n; i++)
            p |= (uint16_t)(1u << KICK_X[gen_rand() % sizeof KICK_X]);
        break;
    case 1:                                      /* snare: the backbeat, sometimes a ghost */
        p = 1u << 4 | 1u << 12;
        if (gen_rand() % 10u < 4u)
            p |= (uint16_t)(1u << GHOST[gen_rand() % sizeof GHOST]);
        break;
    case 2:                                      /* hats: eighths, some sixteenths, now and then one left out */
        for (i = 0; i < 16; i += 2)
            p |= (uint16_t)(1u << i);
        for (n = (int)(gen_rand() % 4u), i = 0; i < n; i++)
            p |= (uint16_t)(1u << (1 + 2 * (gen_rand() % 8u)));
        if (gen_rand() % 10u < 3u)
            p &= (uint16_t)~(1u << (2 + 4 * (gen_rand() % 4u)));
        break;
    default:                                     /* percussion: Euclidean, 3 to 5 hits, turned anywhere */
        p = euclid(16, 3 + (int)(gen_rand() % 3u), (int)(gen_rand() % 16u));
        break;
    }
    return p;
}
static int popcount16(uint16_t v)
{
    int n = 0;
    for (; v; v &= (uint16_t)(v - 1u))
        n++;
    return n;
}
static void seq_all(int b)                       /* black keys 9-11: every track at once */
{
    int t, any = 0;
    if (b == 8) {                                /* MUTE ALL: all muted, or (all already) all back */
        for (t = 0; t < NTRACKS; t++)
            any |= !proj.trk[t].mute;
        for (t = 0; t < NTRACKS; t++)
            proj.trk[t].mute = (uint8_t)any;
        say(any ? "ALL MUTED" : "ALL UNMUTED", "");
    } else if (b == 9) {
        if (ui.undo_ok && plat_ms() - ui.undo_t < UNDO_MS) {   /* again, straight after: the patterns back */
            for (t = 0; t < NTRACKS; t++) {
                proj.trk[t].pat = ui.undo_pat[t];
                proj.trk[t].hits = ui.undo_hits[t];
            }
            ui.undo_ok = 0;
            say("UNDO CLEAR", "PATTERNS BACK");
        } else {
            for (t = 0; t < NTRACKS; t++) {
                ui.undo_pat[t] = proj.trk[t].pat;
                ui.undo_hits[t] = proj.trk[t].hits;
                proj.trk[t].pat = 0;
                proj.trk[t].hits = 0;
            }
            ui.undo_ok = 1;
            ui.undo_t = plat_ms();
            say("CLEARED", "PRESS AGAIN: UNDO");
            mark_dirty();
            return;
        }
    } else {                                     /* GENERATE: every track a new pattern */
        for (t = 0; t < NTRACKS; t++) {
            proj.trk[t].pat = gen_pattern(t, proj.trk[t].steps);
            proj.trk[t].hits = (uint8_t)popcount16(proj.trk[t].pat);
        }
        say("NEW PATTERN", "PRESS AGAIN: ANOTHER");
    }
    ui.undo_ok = 0;
    mark_dirty();
}

/* the Sequencer page: the keys edit */
static void seq_key(int k)
{
    int w = key_white(k), b = key_black(k);
    if (b != 9)
        ui.undo_ok = 0;                          /* (anything else between: CLEAR clears again) */
    if (w >= 0) {
        if (w < trk()->steps) {
            trk()->pat ^= (uint16_t)(1u << w);
            mark_dirty();
            sp_event(SE_STEP, w, trk()->pat >> w & 1u);
        } else {
            sp_event(SE_STEP_OUT, w, 0);         /* past the track's end: nothing (a screen reader says so) */
        }
    } else if (b >= 0 && b < 4) {
        ui.track = (uint8_t)b;
        ui.touched = -1;
    } else if (b >= 4 && b < 8) {
        proj.trk[b - 4].mute = (uint8_t)!proj.trk[b - 4].mute;
        mark_dirty();
        sp_event(SE_MUTE, b - 4, proj.trk[b - 4].mute);
    } else if (b >= 8) {
        seq_all(b);
    }
}

/* the MASTER pot as a controller: smoothed, sent when it moves by more than its noise */
static void master_pot(void)
{
    int32_t raw = (int32_t)plat_master(), v;
    ui.master_raw += (raw - ui.master_raw) / 4;
    v = ui.master_raw * 127 / 4000;
    if (v > 127)
        v = 127;
    if (ui.master_sent < 0 || (v != ui.master_sent && (v - ui.master_sent > 1 || ui.master_sent - v > 1 ||
                                                       v == 0 || v == 127))) {
        ui.master_sent = (int16_t)v;
        cc(proj.master_cc, (uint32_t)v);
    }
}

static void input(void)
{
    uint32_t btn = plat_buttons(), keys = plat_keys(), ch, i;
    int32_t e;
    ch = keys ^ ui.keys;                 /* keys first: a note is the most urgent thing here */
    ui.keys = keys;
    for (i = 0; i < NKEYS; i++)
        if (ch >> i & 1u) {
            if (ui.view != V_SEQ && touch_live && touch_sensed(i))
                continue;                        /* touch.c plays it (touch_events) */
            if (keys >> i & 1u) {
                if (ui.view == V_SEQ)
                    seq_key((int)i);
                else
                    key_down((int)i, edge_vel(i));
            } else {
                key_up((int)i);
            }
        }
    touch_events();
    pc_poll();                                   /* the SUS window's end, the tempo */
    pc_live_poll();                              /* the key changed here: to Live (the link on) */
    if (ui.rec_down && !ui.rec_held && plat_ms() - ui.rec_t >= REC_HOLD_MS) {
        ui.rec_held = 1;                         /* REC held: all notes off, now (not on release) */
        panic();
        sp_event(SE_PANIC, 0, 0);
    }
    if (ui.lfo_down && !ui.lfo_mod && plat_ms() - ui.lfo_t >= LFO_HOLD_MS) {
        ui.lfo_mod = 1;                          /* held: the mod wheel, as CTL-1's LFO */
        engine_mod(1);
    }
    ch = btn ^ ui.btn;
    ui.btn = btn;
    for (i = 0; i < NB; i++)
        if (ch >> i & 1u) {
            if (btn >> i & 1u)
                button_down((int)i);
            else
                button_up((int)i);
        }
    if (btn || keys || ch)
        ui.act_t = plat_ms();
    midi_in();
    master_pot();
    if ((e = plat_enc(EN_SELECT)) != 0) {        /* the page's pages, as X0X (the dots on the knob row) */
        int d = e > 0 ? 1 : -1;
        if (ui.view == V_PLAY && ui.live_bank) { /* the Live tab: LIVE, MIX, SESSION (FX: the banks) */
            if (d < 0 && ui.live_bank > LV_DEVICE)
                live_view_to(ui.live_bank - 1);
            else if (d > 0 && ui.live_bank < live_pages())
                live_view_to(ui.live_bank + 1);
        } else if (ui.view == V_PLAY && proj.bank + d >= 0 && proj.bank + d < NBANKS) {
            bank_to(proj.bank + d);
        } else if (ui.view == V_SOUND) {         /* MIDI: its three pages, round */
            static const char *const MP[MIDI_PAGES] = {"CHANNELS", "ABLETON LIVE", "DRUMS"};
            ui.mpage = (uint8_t)((ui.mpage + (d > 0 ? 1 : MIDI_PAGES - 1)) % MIDI_PAGES);
            ui.touched = -1;
            say("MIDI", MP[ui.mpage]);
        } else if (ui.view == V_SCALE && ui.kpage == 1) {   /* the chord editor: SELECT picks the button (CoralFlower) */
            int nb = pc_nslots(), b = pc_sel(), i;
            for (i = 0; i < nb; i++) {
                b = (b + (d > 0 ? 1 : nb - 1)) % nb;
                if (!cf_is_off(&proj.cf, b))
                    break;
            }
            pc.sel = (uint8_t)b;
            ui.touched = -1;
            {
                char t[24];
                pc_form_text(t, b);
                say("EDIT", t);
            }
        } else if (ui.view == V_SCALE) {         /* Keys: its three pages, round */
            static const char *const KP[KEYS_PAGES] = {"KEY", "CHORD EDITOR", "VOICE AND BASS"};
            ui.kpage = (uint8_t)((ui.kpage + (d > 0 ? 1 : KEYS_PAGES - 1)) % KEYS_PAGES);
            ui.touched = -1;
            say("KEYS", KP[ui.kpage]);
        } else if (ui.view == V_ARP) {           /* Perform: Hold (ChoralRoot's CR_P_HOLD: the performance latches) */
            proj.pf_latch = (uint8_t)!proj.pf_latch;
            pc_apply();
            say("LATCH", proj.pf_latch ? "ON" : "OFF");
            mark_dirty();
        } else if (ui.view == V_SEQ && ui.track + d >= 0 && ui.track + d < NTRACKS) {
            ui.track = (uint8_t)(ui.track + d);
            ui.touched = -1;
        } else if (ui.view == V_SETUP && ui.setup_pg + d >= 0 && ui.setup_pg + d < SETUP_PAGES) {
            ui.setup_pg = (uint8_t)(ui.setup_pg + d);
            ui.touched = -1;
        }
    }
    if (FM1B_BLE && ui.view == V_SETUP && (btn >> B_SAVE & 1u) && !ui.save_long &&
        plat_ms() - ui.save_t >= SAVE_HOLD_MS) {  /* SAVE held on Setup: Bluetooth, off after a crash, by hand */
        ui.save_long = 1;
        if (plat_ble_state() == BLE_OFF) {
            plat_ble_start();
            say("BLUETOOTH", "STARTING");
        }
    }
    if (ui.hold_b >= 0 && !ui.hold_done && (btn >> ui.hold_b & 1u) && plat_ms() - ui.hold_t >= ACTION_HOLD_MS) {
        static const char *const WHAT[6] = {"UNDO", "REDO", "CAPTURE MIDI", "SESSION RECORD", "AUTOMATION ARM",
                                            "METRONOME"};
        int i = ui.hold_b == B_HOME ? 0 : ui.hold_b == B_SEL ? 1 : ui.hold_b == B_ARP ? 2 : ui.hold_b == B_SEQ ? 3 :
                ui.hold_b == B_EDIT ? 4 : 5;
        ui.hold_done = 1;
        if (pc.live_ver < (i >= 4 ? 8u : 7u)) {  /* no Remote Script that knows it: said, nothing sent */
            warn(pc.live_seen ? "UPDATE THE" : "LIVE", pc.live_seen ? "REMOTE SCRIPT" : "NOT LINKED");
        } else {
            static const uint8_t CC[6] = {LIVE_CC_UNDO, LIVE_CC_REDO, LIVE_CC_CAPTURE, LIVE_CC_SREC, LIVE_CC_AUTO,
                                          LIVE_CC_METRO};
            pc_live_cc_out(CC[i], i == 3 ? proj.rec_len + 1u : 127u);
            put_s(put_s(ui.last, "Live: "), WHAT[i]);
            say("LIVE", WHAT[i]);                /* (Live's answer, SysEx 07, follows: what it did) */
        }
    }
    if (ui.view == V_PLAY && ui.live_bank && (btn >> B_SAVE & 1u) && !ui.save_long &&
        plat_ms() - ui.save_t >= SAVE_HOLD_MS) {  /* SAVE held on the LIVE bank: quantize the clip selected */
        ui.save_long = 1;
        pc_live_cc_out(LIVE_CC_QUANT, 127);
        put_s(ui.last, "Live: quantize clip");
        say("LIVE", "QUANTIZE CLIP");
    }
    if ((e = plat_enc(EN_ALGO)) != 0 && ui.view == V_PLAY && ui.live_bank) {   /* Live bank: the track */
        pc_live_cc_out(LIVE_CC_TRACK, e > 0 ? 65u : 63u);
        put_s(ui.last, e > 0 ? "Live: next track" : "Live: track before");
    } else if (e != 0) {
        int c = clamp(proj.chan + e, 0, 15);
        if (c != proj.chan) {
            all_keys_up();               /* held notes end on the channel they started on */
            engine_panic();
            proj.chan = (uint8_t)c;
            mark_dirty();
        }
    }
    if ((e = plat_enc(EN_PRESET)) != 0 && ui.view == V_PLAY && ui.live_bank == LV_SESSION) {   /* SESSION: scenes */
        pc_live_cc_out(LIVE_CC_SCENE, e > 0 ? 65u : 63u);
        put_s(ui.last, e > 0 ? "Live: next scene" : "Live: scene before");
    } else if (e != 0 && ui.view == V_PLAY && ui.live_bank && (pc.live_ver >= 8u || ui.live_bank == LV_MIX)) {
        pc_live_cc_out(LIVE_CC_PAGE, e > 0 ? 65u : 63u);   /* LIVE: the next page, past the last the next device;
                                                            * MIX: volume, pan, send A, send B (Live answers) */
        memset(pc.live_hold, 0, sizeof pc.live_hold);
        put_s(ui.last, e > 0 ? "Live: next page" : "Live: page before");
    } else if (e != 0 && ui.view == V_PLAY && ui.live_bank) {   /* (an older Remote Script: the pages 1..4 round) */
        static const char *const PG[LIVE_PAGES] = {"PAGE 1", "PAGE 2", "PAGE 3", "PAGE 4"};
        pc.live_page = (uint8_t)((pc.live_page + (e > 0 ? 1u : LIVE_PAGES - 1u)) % LIVE_PAGES);
        memset(pc.live_hold, 0, sizeof pc.live_hold);
        pc_live_cc_out(LIVE_CC_PAGE, pc.live_page);
        put_u(put_s(ui.last, "Live: page "), pc.live_page + 1u);
        say("LIVE", PG[pc.live_page]);
    } else if (e != 0) {                         /* PRESETS: Ableton Live's tracks, on every other page */
        pc_live_cc_out(LIVE_CC_TRACK, e > 0 ? 65u : 63u);
        put_s(ui.last, e > 0 ? "Live: next track" : "Live: track before");
    }
    for (i = 0; i < 4; i++)
        if ((e = plat_enc(EN_K1 + (int)i)) != 0) {
            int k, lo, hi;
            if (ui.btn >> B_FX & 1u)
                ui.fx_used = 1;
            k = view_knob((int)i);
            if (k >= K_LV0 && k <= K_LV3) {      /* Live's parameters: the turn itself (relative) */
                pc_live_turn(k - K_LV0, accel(EN_K1 + (int)i, e, 127));
            } else if (k != K_NONE) {
                knob_range(k, &lo, &hi);
                knob_set(k, knob_get(k) + accel(EN_K1 + (int)i, e, hi - lo));
            }
            ui.touched = (int8_t)i;
            ui.touch_until = plat_ms() + 1200u;
            ui.act_t = plat_ms();
        }
}

/* ------------------------------------------------------------- screen --- */
/* four bands (X0X's top bar and knob row): the top bar (20 px), the page (120), the status line (18),
 * the knob row (82: its tag on a rule, four knobs, the footer) */
#define HDR_H 20
#define MAIN_Y 20
#define MAIN_H 120
#define STAT_Y 140
#define STAT_H 18
#define KNB_Y 158
#define KNB_H 82

static uint32_t hash(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
static uint32_t hash_s(uint32_t h, const char *s)
{
    while (*s)
        h = hash(h, (uint8_t)*s++);
    return h;
}

/* a rectangle with rounded corners (radius r, up to 6) */
static void cv_round(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    static const uint8_t IN[7][6] = {{0}, {1}, {1, 0}, {2, 1, 0}, {2, 1, 0, 0}, {3, 2, 1, 0, 0}, {4, 2, 1, 1, 0, 0}};
    int32_t j;
    if (r > 6)
        r = 6;
    if (r > h / 2)
        r = h / 2;
    cv_rect(x, y + r, w, h - 2 * r, c);
    for (j = 0; j < r; j++) {
        int32_t d = IN[r][j];
        cv_rect(x + d, y + j, w - 2 * d, 1, c);
        cv_rect(x + d, y + h - 1 - j, w - 2 * d, 1, c);
    }
}

static void text_c(int32_t cx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(cx - text_w(f, s) / 2, y, f, s, c);
}
static void text_r(int32_t rx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(rx - text_w(f, s), y, f, s, c);
}

/* ---- from X0X: text centred on its capitals, and anti-aliased shapes (coverage 0..16, blended over
 * what is there) */
typedef struct { const felucca_font_t *f; int8_t top, bot; } capm_t;
static capm_t capm[6];
static const capm_t *caps(const felucca_font_t *f)   /* the first and last rows of 'H', measured once */
{
    int i;
    for (i = 0; i < 6 && capm[i].f; i++)
        if (capm[i].f == f)
            return &capm[i];
    if (i == 6)
        i = 5;
    {
        uint32_t gi = ((uint32_t)'H' <= f->last ? 'H' : '0') - f->first, w = f->bw[gi], bpr = (w + 1u) / 2u, x, y;
        const uint8_t *gd = f->data + f->off[gi];
        int top = -1, bot = 0;
        for (y = 0; y < f->h; y++)
            for (x = 0; x < w; x++) {
                uint32_t a = gd[y * bpr + x / 2u];
                a = (x & 1u) ? (a & 15u) : (a >> 4);
                if (a >= 8u) {
                    if (top < 0)
                        top = (int)y;
                    bot = (int)y;
                }
            }
        capm[i].f = f;
        capm[i].top = (int8_t)(top < 0 ? 0 : top);
        capm[i].bot = (int8_t)bot;
    }
    return &capm[i];
}
static int32_t vc(const felucca_font_t *f, int32_t y0, int32_t h)   /* the y that centres f's capitals in [y0, y0+h) */
{
    const capm_t *m = caps(f);
    return y0 + (h - (m->bot - m->top + 1) + 1) / 2 - m->top;
}
static void px_blend(int32_t x, int32_t y, uint16_t c, uint32_t a)
{
    uint16_t *q;
    uint32_t bg;
    y += cv_oy;
    if ((uint32_t)x >= cv_w || y < cv_y0 || y >= cv_y1 || !a)
        return;
    q = &cv_px[(uint32_t)y * cv_w + (uint32_t)x];
    if (a >= 16u) {
        *q = swap16(c);
        return;
    }
    bg = swap16(*q);
    *q = swap16((uint32_t)(((((c >> 11) * a + (bg >> 11) * (16u - a)) >> 4) << 11) |
                           (((((c >> 5) & 63u) * a + ((bg >> 5) & 63u) * (16u - a)) >> 4) << 5) |
                           (((c & 31u) * a + (bg & 31u) * (16u - a)) >> 4)));
}
static void disc(float cx, float cy, float r, uint16_t c)
{
    int32_t x0 = (int32_t)fm_floorf(cx - r - 1.0f), x1 = (int32_t)(cx + r + 1.0f);
    int32_t y0 = (int32_t)fm_floorf(cy - r - 1.0f), y1 = (int32_t)(cy + r + 1.0f), x, y;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy, d = fm_sqrtf(dx * dx + dy * dy);
            px_blend(x, y, c, (uint32_t)(fm_clampf(r - d + 0.5f, 0.0f, 1.0f) * 16.0f + 0.5f));
        }
}
static void dot(int32_t x, int32_t y, int32_t r, uint16_t c) { disc((float)x + 0.5f, (float)y + 0.5f, (float)r + 0.3f, c); }
static float turns(float y, float x)              /* atan2 in turns, 0..1 from +x clockwise (y down) */
{
    float ax = fm_fabsf(x), ay = fm_fabsf(y), a = ax < ay ? ax / (ay + 1e-9f) : ay / (ax + 1e-9f), q = a * a, r;
    r = ((-0.0464964749f * q + 0.15931422f) * q - 0.327622764f) * q * a + a;
    if (ay > ax)
        r = 1.57079637f - r;
    if (x < 0.0f)
        r = FM_PI - r;
    if (y < 0.0f)
        r = FM_TWO_PI - r;
    return r * (1.0f / FM_TWO_PI);
}
/* a knob: a 270-degree track from 7:30 to 4:30, the value filled from the start, round ends and a handle */
static void arc(int32_t cx, int32_t cy, int32_t r, float v, uint16_t track, uint16_t fill)
{
    const float th = 3.4f, a0 = 0.375f, sweep = 0.75f;
    float ro = (float)r, ri = ro - th, rm = ro - th * 0.5f, fx = (float)cx + 0.5f, fy = (float)cy + 0.5f;
    int32_t x, y;
    v = fm_clampf(v, 0.0f, 1.0f);
    for (y = -r - 1; y <= r + 1; y++)
        for (x = -r - 1; x <= r + 1; x++) {
            float dx = (float)x, dy = (float)y, d = fm_sqrtf(dx * dx + dy * dy), t, a;
            a = fm_clampf(ro + 0.5f - d, 0.0f, 1.0f) * fm_clampf(d - ri + 0.5f, 0.0f, 1.0f);
            if (a <= 0.0f)
                continue;
            t = turns(dy, dx) - a0;
            if (t < 0.0f)
                t += 1.0f;
            t /= sweep;
            if (t > 1.0f)
                continue;
            px_blend(cx + x, cy + y, t <= v ? fill : track, (uint32_t)(a * 16.0f + 0.5f));
        }
    {
        float e0 = a0 * FM_TWO_PI, e1 = (a0 + sweep) * FM_TWO_PI, ev = (a0 + sweep * v) * FM_TWO_PI;
        disc(fx + fm_cosf(e0) * rm - 0.5f, fy + fm_sinf(e0) * rm - 0.5f, th * 0.5f, v > 0.0f ? fill : track);
        disc(fx + fm_cosf(e1) * rm - 0.5f, fy + fm_sinf(e1) * rm - 0.5f, th * 0.5f, v >= 1.0f ? fill : track);
        disc(fx + fm_cosf(ev) * rm - 0.5f, fy + fm_sinf(ev) * rm - 0.5f, th * 0.5f + 1.3f, K_TEXT);
        disc(fx + fm_cosf(ev) * rm - 0.5f, fy + fm_sinf(ev) * rm - 0.5f, th * 0.5f + 0.6f, K_WHITE);
    }
}
static void play_icon(int32_t x, int32_t y, uint16_t c)   /* a triangle 9 x 11, edges anti-aliased */
{
    int32_t i, j;
    for (j = 0; j < 11; j++)
        for (i = 0; i < 9; i++) {
            float fy = (float)j + 0.5f - 5.5f, fx = (float)i + 0.5f, edge = 8.0f - fx - fm_fabsf(fy) * 1.3f;
            float a = fm_clampf(edge * 0.7f + 0.5f, 0.0f, 1.0f) * fm_clampf(fx + 0.5f, 0.0f, 1.0f);
            px_blend(x + i, y + j, c, (uint32_t)(a * 16.0f + 0.5f));
        }
}

static int32_t tag(int32_t x, int32_t y, const char *s, uint16_t bg, uint16_t fg)   /* a little label */
{
    int32_t w = text_w(&FONT_XS, s) + 10;
    cv_round(x, y, w, 16, 4, bg);
    cv_text(x + 5, vc(&FONT_XS, y, 16), &FONT_XS, s, fg);
    return w;
}

static int lit(int p, int out) { return plat_midi_ago(p, out) < FLASH_MS; }

/* the top bar (X0X's): the page's name, on Play the knob bank in a chip; the channel in the middle;
 * Bluetooth, the tempo and the play triangle on the right, a dot while unsaved. A message takes the bar. */
static int live_pos(void) { return proj.live_link && pc.live_seen && pc.live_pos; }   /* Live's position to show */
#define K_REC RGB(235, 64, 52)                   /* Live recording: the same red on every theme */
#define K_REC_INK (proj.theme == 2u ? RGB(176, 30, 20) : K_REC)   /* .. as text (Paper: a darker red, 4.5:1) */
static int hold_progress(void)                   /* a Live hold under way: 1..24 (the top bar's line), else 0 */
{
    uint32_t t;
    if (ui.hold_b < 0 || ui.hold_done)
        return 0;
    t = plat_ms() - ui.hold_t;
    if (t < HOLD_SHOW_MS)
        return 0;
    t = (t - HOLD_SHOW_MS) * 24u / (ACTION_HOLD_MS - HOLD_SHOW_MS);
    return (int)(t > 24u ? 24u : t + 1u);
}
static void draw_header(void)
{
    char t[24];
    int msg = plat_ms() < ui.msg_until, bs = plat_ble_state(), bc = plat_ble_linked(), beat = eng_beat_on();
    int32_t x;
    uint32_t h = hash(hash(hash(2166136261u, ui.view), (uint32_t)msg | ui.dirty << 1 | (uint32_t)bs << 2 |
                                                           (uint32_t)bc << 4 | ui.playing << 5 | proj.arp_on << 6 |
                                                           (uint32_t)beat << 7 | proj.bank << 8),
                      proj.chan | (uint32_t)proj.tempo << 8 | (uint32_t)proj.clock << 16);
    if (msg)
        h = hash(hash_s(hash_s(h, ui.msg[0]), ui.msg[1]), ui.msg_until);
    if (bs == BLE_STARTING)
        h = hash(h, ui.frame / 8u);
    if (live_pos())
        h = hash(hash(h, (uint32_t)pc.live_bar << 8 | pc.live_beat), pc.live_tempo10 | (uint32_t)pc.live_state << 16);
    h = hash(h, (uint32_t)hold_progress());
    if (h == ui.sig[0])
        return;
    ui.sig[0] = h;
    cv_begin(240, HDR_H, K_BG);
    cv_rect(0, HDR_H - 1, 240, 1, K_LINE);
    if (msg) {                                   /* what a button just did: the whole bar */
        int32_t w = text_w(&FONT_B, ui.msg[0]) + 8 + text_w(&FONT_B, ui.msg[1]);
        cv_round(0, 0, 240, HDR_H - 1, 4, K_HOT);
        x = cv_text(120 - w / 2, vc(&FONT_B, 0, HDR_H - 1), &FONT_B, ui.msg[0], K_ON_HOT);
        cv_text(x + 8, vc(&FONT_B, 0, HDR_H - 1), &FONT_B, ui.msg[1], K_ON_HOT);
        if (hold_progress())                     /* (a hold filling over a message: in the message's ink) */
            cv_rect(0, HDR_H - 3, hold_progress() * 10, 3, K_ON_HOT);
        cv_blit(0, 0);
        return;
    }
    x = cv_text(4, vc(&FONT_B, 1, 17), &FONT_B, VIEW_NAME[ui.view], K_TEXT) + 6;
    if (ui.view == V_PLAY) {                     /* the knob bank, in a chip */
        char b[2] = {(char)('A' + proj.bank), 0};
        int32_t w = text_w(&FONT_B, b) + 10;
        cv_round(x, 1, w, 17, 4, K_COOL);
        cv_text(x + 5, vc(&FONT_B, 1, 17), &FONT_B, b, K_BG);   /* (the ground's colour: 4.5:1 on every theme's chip) */
    }
    if (!live_pos()) {                           /* (linked to Live: its position and tempo take the room) */
        put_u(put_s(t, "CH "), proj.chan + 1u);
        text_c(132, vc(&FONT_B, 1, 17), &FONT_B, t, K_TEXT);
    }
    if (live_pos()) {                            /* Live linked: its bar.beat and tempo */
        char *e = put_u(put_s(put_u(t, pc.live_bar), "."), pc.live_beat);
        e = put_u(put_s(e, "   "), pc.live_tempo10 / 10u);
        if (pc.live_tempo10 % 10u)               /* (a whole tempo without its ".0") */
            put_u(put_s(e, "."), pc.live_tempo10 % 10u);
    } else if (proj.clock == CLK_EXT)
        put_s(t, "EXT");
    else
        put_u(t, proj.tempo);
    x = 212 - text_w(&FONT_S, t);
    cv_text(x, vc(&FONT_S, 1, 17), &FONT_S, t, live_pos() ? K_TEXT : proj.clock == CLK_EXT ? K_COOL_D : ui.playing ? K_TEXT : K_DIM);
    if (live_pos()) {                            /* Live's own: playing, and recording (a red dot) */
        int lp = (pc.live_state & LIVE_S_PLAY) != 0;
        play_icon(217, 4, lp ? (pc.live_beat & 1u ? K_HOT : K_TEXT) : K_LINE);
        if (pc.live_state & (LIVE_S_REC | LIVE_S_SREC)) {
            cv_round(x - 12, 6, 8, 8, 4, K_REC);
            x -= 12;                             /* (Bluetooth's chip moves over) */
        }
    } else {
        play_icon(217, 4, ui.playing ? (beat ? K_HOT : K_TEXT) : K_LINE);
    }
    if (hold_progress())                         /* a Live hold filling: let go before it ends for the page */
        cv_rect(0, HDR_H - 3, hold_progress() * 10, 3, K_HOT);
    if (ui.dirty)
        dot(233, 9, 1, K_DIM);
    if (bs != BLE_OFF) {                         /* Bluetooth: connected, waiting, starting (blinks), failed */
        uint16_t c = bc ? K_COOL : bs == BLE_FAILED ? K_HOT_T : bs == BLE_READY ? K_COOL_T :
                     (ui.frame / 8u) & 1u ? K_COOL : K_COOL_T;
        int32_t w = text_w(&FONT_XS, "BLE") + 8;
        x -= w + 6;
        cv_round(x, 3, w, 14, 4, c);
        cv_text(x + 4, vc(&FONT_XS, 3, 14), &FONT_XS, "BLE", bs == BLE_FAILED ? K_HOT : c == K_COOL ? K_BG : K_TEXT);
    }
    cv_blit(0, 0);
}

/* the keyboard: held keys coral, notes heard teal; with a scale the white keys' roots marked */
static int key_heard(int k)
{
    uint8_t q[3];
    int n = key_notes(k, q);
    return n && (ui.heard[q[0] >> 5] >> (q[0] & 31) & 1u);
}
/* the keys' lights from the chord engine (chord/petal_chord.c pc_lights): the chord block lit when on, else at the
 * mid level; the tonic's root keys dim */
static uint32_t pl_lit, pl_mid, pl_dim;
static void pl_update(void)
{
    pc.show_sel = (uint8_t)(ui.view == V_SCALE && ui.kpage == 1);
    pl_lit = pc_lights(&pl_mid, &pl_dim);
}
static int key_root(int k) { return (int)(pl_dim >> k & 1u); }
static int key_type_lit(int k)                   /* a chord-block key (or LOCK) lit */
{
    uint8_t r = pc_role(k).role;
    return (r == PC_MOD || r == PC_LOCK) && (pl_lit >> k & 1u);
}
static uint32_t type_keys(void)                  /* the chord block's keys (and LOCK) in the layout */
{
    uint32_t m = 0;
    int k;
    for (k = 0; k < NKEYS; k++) {
        uint8_t r = pc_role(k).role;
        if (r == PC_MOD || r == PC_LOCK)
            m |= 1u << k;
    }
    return m;
}
static void draw_keys(int32_t y0, int32_t h)
{
    int i, k;
    pl_update();
    cv_round(3, y0 - 1, 16 * 14 + 1, h + 2, 3, K_LINE);
    for (i = 0; i < 16; i++) {
        int32_t x = 4 + i * 14;
        k = WHITE_K[i];
        cv_round(x, y0, 13, h, 2, ui.keys >> k & 1u ? K_HOLD : key_heard(k) ? K_COOL_T : K_KEYW);
        if (key_root(k))
            cv_round(x + 4, y0 + h - 9, 5, 5, 2, K_HOLD);
    }
    for (i = 0; i < 15; i++) {           /* a black key after each white one that has one */
        int32_t x = 4 + i * 14 + 9;
        k = WHITE_K[i] + 1;
        if (WHITE_K[i + 1] != k + 1)
            continue;
        cv_round(x, y0, 9, h * 3 / 5, 2, ui.keys >> k & 1u ? K_HOT : key_heard(k) ? K_COOL : K_KEYB);
    }
}

static void draw_ports(int32_t y0)
{
    int p, slot = 0;
    for (p = 0; p < NPORTS; p++) {
        int32_t x = 8 + slot * 78;
        if (!FM1B_BLE && p == PORT_BLE)
            continue;                    /* the USB-only build: USB and TRS */
        slot++;
        int i = lit(p, 0), o = p < 2 && lit(p, 1);
        const char *st = "";
        uint16_t sc = K_DIM;
        cv_round(x, y0, 70, 34, 6, K_PANEL);
        cv_text(x + 8, y0 + 2, &FONT_S, PORT_NAME[p], K_TEXT);
        cv_round(x + 52, y0 + 5, 8, 8, 4, i ? K_COOL : K_LINE);   /* in */
        if (p < 2)
            cv_round(x + 52, y0 + 18, 8, 8, 4, o ? K_HOT : K_LINE);   /* out */
        if (p == PORT_BLE) {
            st = bt_status();                /* a computer, or a device */
            sc = st[0] == 'c' ? K_COOL_D : K_DIM;
        } else {
            st = p == PORT_TRS ? "in only" : "";
        }
        cv_text(x + 8, y0 + 18, &FONT_XS, st, sc);
    }
}

/* ChoralRoot's Chord view at the FM-1 screen's sizes: the Roman numeral (Key Mode), the name (root, the quality
 * smaller on its baseline, the extensions raised in pink), the voiced notes low to high (extensions underlined), and
 * the voicing */
static int32_t chord_name_w(const pc_disp_t *d, const felucca_font_t *fr, const felucca_font_t *fq)
{
    return text_w(fr, d->root) + (d->qual[0] ? 2 + text_w(fq, d->qual) : 0) + (d->sup[0] ? 3 + text_w(&FONT_S, d->sup) : 0);
}
static void draw_chord_at(const pc_disp_t *d, int32_t cx, int32_t y, int32_t maxw)   /* the name, centred on cx */
{
    const felucca_font_t *fr = &FONT_L, *fq = &FONT_M;
    int32_t w = chord_name_w(d, fr, fq), x, top = y;
    if (w > maxw) {                                        /* a long one: a size smaller */
        fr = &FONT_M;
        fq = &FONT_B;
        w = chord_name_w(d, fr, fq);
        top = y + 6;
    }
    x = cx - w / 2;
    x = cv_text(x, top, fr, d->root, K_TEXT);
    if (d->qual[0])
        x = cv_text(x + 2, top + (fr == &FONT_L ? 8 : 6), fq, d->qual, K_TEXT);
    if (d->sup[0])
        cv_text(x + 3, top - 1, &FONT_S, d->sup, K_HOT);
}
static void draw_chord(const pc_disp_t *d, int32_t y) { draw_chord_at(d, 120, y, 228); }

/* the petal ring: the twelve pitch classes as petals round the centre (C at the top, clockwise in semitones); the
 * chord's notes pink, its root deep pink, the scale's outlined, the rest faint; the note performed brightest; the bass
 * note's name in the centre, in mint */
static void draw_ring(const pc_disp_t *d, int32_t cx, int32_t cy, int32_t r, int hot_pc)
{
    int pc;
    for (pc = 0; pc < 12; pc++) {
        float a = (float)pc * (6.2831853f / 12.0f) - 1.5707963f, c = fm_cosf(a), sn = fm_sinf(a);
        int on = d->pcs >> pc & 1u, sc = d->scale >> pc & 1u;
        uint16_t col = pc == hot_pc ? K_TEXT : on ? (pc == d->root_pc ? K_HOLD : K_HOT) : sc ? K_LINE : K_PANEL;
        float rr = (float)r;
        disc((float)cx + c * rr * 0.50f, (float)cy + sn * rr * 0.50f, rr * 0.13f, col);   /* the petal's base */
        disc((float)cx + c * rr * 0.76f, (float)cy + sn * rr * 0.76f, rr * 0.21f, col);   /* .. its tip */
        if (sc && !on && pc != hot_pc)                                                     /* in the scale: hollow */
            disc((float)cx + c * rr * 0.76f, (float)cy + sn * rr * 0.76f, rr * 0.11f, K_BG);
    }
    disc((float)cx, (float)cy, (float)r * 0.30f, d->bass >= 0 ? K_COOL_T : K_PANEL);
    if (d->bass >= 0)
        text_c(cx, cy - 8, &FONT_S, NOTE_NAME[d->bass % 12], K_COOL_D);
}

static void draw_notes(const pc_disp_t *d, int32_t y, int hot)   /* the notes line (hot: the one performed) */
{
    int32_t w[CF_MAX_NOTES], total = 0, x;
    const felucca_font_t *f = d->n > 5 ? &FONT_S : &FONT_B;
    int i, gap = d->n > 5 ? 6 : 9;
    for (i = 0; i < d->n; i++)
        total += (w[i] = text_w(f, d->note[i])) + (i ? gap : 0);
    x = 120 - total / 2;
    for (i = 0; i < d->n; i++) {
        uint16_t c = i == hot ? K_HOT : d->ext[i] ? K_COOL_D : K_TEXT;
        cv_text(x, y, f, d->note[i], c);
        if (d->ext[i])                                     /* an extension: marked under, as ChoralRoot's */
            cv_rect(x, y + 17, w[i], 2, K_COOL_D);
        x += w[i] + gap;
    }
}

static void draw_play(void)                      /* the chord: the petal ring, its name, its notes, the button */
{
    pc_disp_t d;
    pc_display(&d);
    draw_ring(&d, 50, 48, 46, -1);
    if (!d.valid) {
        cv_text(106, 12, &FONT_B, "Play a chord", K_DIM);
        cv_text(106, 36, &FONT_XS, proj.cf.algo <= CF_ALG_TOP_LOCK ? "White: the scale" : "C4-G5: roots", K_DIM);
        cv_text(106, 52, &FONT_XS, proj.cf.algo <= CF_ALG_TOP_LOCK ? "Black: chords" : "F3-B3: chords", K_DIM);
        cv_text(106, 68, &FONT_XS, "SEL: edit them", K_DIM);
        return;
    }
    if (d.numeral[0])
        text_c(171, 0, &FONT_S, d.numeral, K_COOL_D);
    draw_chord_at(&d, 171, 18, 130);
    text_c(171, 62, &FONT_XS, d.voicing, d.sounding ? K_DIM : K_LINE);
    draw_notes(&d, 98, -1);
}

static void draw_buttons(int32_t y)              /* the chord buttons as tiles: each one's form; the one edited lit */
{
    int i, n = pc_nslots(), cols = n > 8 ? 6 : 4;
    int32_t w = 232 / cols;
    for (i = 0; i < n; i++) {
        char lb[8];
        int j, on = i == pc_sel(), held = pc.held_mod >> i & 1u;
        int32_t x = 4 + (i % cols) * w, yy = y + (i / cols) * 22;
        cv_round(x, yy, w - 3, 20, 4, on ? K_HOT : held ? K_HOT_T : K_PANEL);
        if (cf_is_off(&proj.cf, i))
            put_s(lb, "HOLD");
        else {
            cf_form_label(pc_form(i), lb);
            for (j = 0; lb[j]; j++)          /* (the raised digits as plain ones in this font) */
                if ((uint8_t)lb[j] >= 0x10u && (uint8_t)lb[j] <= 0x19u) lb[j] = (char)('0' + lb[j] - 0x10);
            if (!lb[0]) put_s(lb, "-");
        }
        text_c(x + (w - 3) / 2, yy + 3, &FONT_XS, lb, on ? K_ON_HOT : K_TEXT);
    }
}

static void draw_scale(void)                     /* Keys: the key; the button; the bass (SELECT) */
{
    char t[64], *b;
    pc_disp_t d;
    int i;
    if (ui.kpage == 0) {
        cf_spell_t sp;
        cf_key_spell(proj.root % 12, proj.scale, &sp);
        b = put_s(t, NOTE_NAME[proj.root]);
        put_s(put_s(b, " "), CF_SCALES[proj.scale].name);
        cv_text(12, 2, &FONT_B, t, K_TEXT);
        b = t;
        for (i = 0; i < 12; i++) {               /* the scale's notes, spelled for the key */
            char pn[4];
            if (!(CF_SCALES[proj.scale].mask >> i & 1u)) continue;
            cf_pc_name((proj.root + i) % 12, &sp, pn);
            if (b != t) b = put_s(b, " ");
            b = put_s(b, pn);
        }
        cv_text(12, 22, &FONT_S, t, K_COOL_D);
        b = put_s(put_s(t, ALGO_NAME[proj.cf.algo]), "   Quantize ");
        put_s(b, QUANT_NAME[proj.cf.quantize]);
        cv_text(12, 42, &FONT_XS, t, K_DIM);
        cv_text(12, 58, &FONT_XS, proj.cf.algo <= CF_ALG_TOP_LOCK ? "White keys: the scale. Black keys: 11 chords."
                                                                 : "F3-B3: 7 chords. C4 up: roots.", K_DIM);
        draw_keys(80, 38);
    } else if (ui.kpage == 1) {                  /* the button edited, and all of them */
        b = put_u(put_s(t, "Chord editor: button "), (uint32_t)pc_sel() + 1u);
        (void)b;
        cv_text(12, 2, &FONT_B, t, K_TEXT);
        pc_form_text(t, pc_sel());
        cv_text(12, 20, &FONT_XS, t, K_COOL_D);
        draw_buttons(36);
        pc_display(&d);
        if (d.valid) draw_notes(&d, 100, -1);
    } else {                                     /* the button's voicing and octave; the bass */
        pc_form_text(t, pc_sel());
        cv_text(12, 2, &FONT_B, t, K_TEXT);
        b = put_s(put_u(put_s(t, "Button "), (uint32_t)pc_sel() + 1u), ": octave ");
        if (*pc_voct(pc_sel()) > 0) b = put_s(b, "+");
        if (*pc_voct(pc_sel()) < 0) b = put_s(b, "-");
        put_u(b, (uint32_t)(*pc_voct(pc_sel()) < 0 ? -*pc_voct(pc_sel()) : *pc_voct(pc_sel())));
        cv_text(12, 22, &FONT_XS, t, K_COOL_D);
        cv_text(12, 38, &FONT_XS, "KNOB 3 its voicing, KNOB 4 its octave", K_DIM);
        cv_text(12, 52, &FONT_XS, "(the button: the chord editor's)", K_DIM);
        b = put_u(put_s(t, "Bass: channel "), proj.bass_ch + 1u);
        put_s(put_s(b, ", "), CBASS_NAME[proj.bass_mode]);
        cv_text(12, 72, &FONT_XS, t, proj.bass_mode ? K_TEXT : K_DIM);
        cv_text(12, 88, &FONT_XS, proj.bass_mode == 2 ? "Under chords and single notes." : proj.bass_mode ? "Under every chord."
                                                                                                        : "KNOB 1: bass on.", K_DIM);
    }
}

static void draw_arp(void)                       /* Perform: the arpeggiator or the strum, the note playing lit */
{
    char t[48], *b, v[16];
    pc_disp_t d;
    int pos = pc_perform_pos(), i;
    pc_display(&d);
    cv_text(12, 2, &FONT_B, PA_NAME[proj.pf_mode], proj.pf_mode ? K_HOT : K_TEXT);
    b = t;
    if (proj.pf_mode) {
        knob_text(pf_strum() ? K_GATE : K_PRATE, v);
        b = put_s(b, v);
        if (!pf_strum()) { knob_text(K_PK3, v); b = put_s(put_s(put_s(b, "   "), v), " oct"); }
        if (proj.pf_latch) b = put_s(b, "   latch");
        if (proj.rec_tight && pf_strum()) put_s(b, "   (tight: chords)");
    } else {
        put_s(b, "KNOB 1: Up, Down, ... Strum.");
    }
    cv_text(12, 22, &FONT_XS, t, K_DIM);
    if (!d.valid) {
        cv_text(12, 50, &FONT_XS, "Play a chord.", K_DIM);
        return;
    }
    draw_ring(&d, 34, 70, 32, pos >= 0 && pos < d.n ? d.note_pc[pos] : -1);
    draw_chord_at(&d, 150, 40, 168);
    for (i = 0; i < d.n; i++) {
        int32_t w = 168 / (d.n ? d.n : 1), x = 70 + i * w;
        int hot = i == pos;
        cv_round(x + 1, 82, w - 2, 24, 5, hot ? K_HOT : K_HOT_T);
        text_c(x + w / 2, 86, &FONT_XS, d.note[i], hot ? K_ON_HOT : K_TEXT);
    }
}

/* on channel 10, the General MIDI drum names for the common notes */
static const uint8_t DRUM_N[21] = {35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 54, 56, 70, 75};
static int drum_index(int n)                     /* on channel 10, the drum's place in DRUM_N; else -1 */
{
    uint32_t i;
    if (proj.seq_ch == 9)
        for (i = 0; i < sizeof DRUM_N; i++)
            if (DRUM_N[i] == n)
                return (int)i;
    return -1;
}
static void track_name(int n, char *b)
{
    static const char *const S[21] = {"Kick", "Kick", "Rim", "Snare", "Clap", "Snare", "Tom", "Hat", "Tom", "Pedal",
                                      "Tom", "Open", "Tom", "Tom", "Crash", "Tom", "Ride", "Tamb", "Bell", "Shake",
                                      "Clave"};
    int i = drum_index(n);
    if (i >= 0)
        put_s(b, S[i]);
    else
        put_note(b, n);
}

static void draw_seq(void)
{
    int t, s;
    for (t = 0; t < NTRACKS; t++) {
        const track_t *k = &proj.trk[t];
        int32_t y = 5 + t * 30, pos = eng_track_pos(t);
        int sel = t == ui.track;
        char nm[12];
        track_name(k->note, nm);
        if (sel)
            cv_round(2, y - 3, 236, 28, 6, K_PANEL);
        cv_text(6, y + 2, &FONT_XS, nm, k->mute ? K_LINE : sel ? K_TEXT : K_DIM);
        for (s = 0; s < 16; s++) {
            int32_t x = 40 + s * 12;
            int on = k->pat >> s & 1u, cur = s == pos;
            uint16_t c;
            if (s >= k->steps)
                continue;
            c = on ? (k->mute ? K_MUTE : cur ? K_TEXT : K_HOT) : cur ? K_DIM : (s % 4 ? K_STEP : K_BEAT);
            cv_round(x, y, 11, 22, 3, c);
        }
    }
}

/* Setup's Touch page: what the keys sense, the last velocity and the pressure now */
static void draw_touch(void)
{
    char t[40];
    int32_t w;
    uint32_t k, top = 0;
    cv_text(10, 2, &FONT_S, "Touch", K_TEXT);
    if (!touch_live) {
        cv_text(10, 24, &FONT_XS, "Every note plays at the Velocity", K_DIM);
        cv_text(10, 38, &FONT_XS, "set on Keys. KNOB 1: from the keys.", K_DIM);
        cv_text(10, 58, &FONT_XS, "KNOB 3: aftertouch from the keys.", K_DIM);
        return;
    }
    cv_text(10, 22, &FONT_XS, proj.touch ? "Velocity from the keys" : "Velocity fixed (Keys page)", K_DIM);
    put_s(put_s(t, "Aftertouch "), proj.at_mode == AT_POLY ? "per note" : proj.at_mode == AT_CHAN ? "for the channel" : "off");
    cv_text(10, 36, &FONT_XS, t, K_DIM);
    cv_text(10, 60, &FONT_XS, "Velocity", K_DIM);
    w = 150 * (int32_t)ui.last_vel / 127;
    cv_round(76, 61, 150, 9, 3, K_LINE);
    if (w)
        cv_round(76, 61, w < 6 ? 6 : w, 9, 3, K_HOT);
    for (k = 0; k < NKEYS; k++)
        if (at_sent[k] > top)
            top = at_sent[k];
    cv_text(10, 78, &FONT_XS, "Pressure", K_DIM);
    w = 150 * (int32_t)top / 127;
    cv_round(76, 79, 150, 9, 3, K_LINE);
    if (w)
        cv_round(76, 79, w < 6 ? 6 : w, 9, 3, K_COOL);
    cv_text(10, 100, &FONT_XS, "F3 to C5 sense both; the top seven, velocity.", K_DIM);
}

static int bt_bars(int rssi) { return rssi > -60 ? 3 : rssi > -75 ? 2 : 1; }   /* a device's signal */
static void bt_signal(int32_t x, int32_t y, int bars, uint16_t c)
{
    int i;
    for (i = 0; i < 3; i++)
        cv_rect(x + i * 4, y + 8 - i * 3, 3, 3 + i * 3, i < bars ? c : K_LINE);
}

/* Setup's Bluetooth page: a computer or tablet connecting to the FM-1, and (FM1B_BLE_CENTRAL) the MIDI devices
 * around, the one connected. Off, starting or stopped: a word on what to do instead. (Its log: fm1_remote.py.) */
static void draw_bt(void)
{
    char t[40];
    int d = plat_ble_device(), n = btdev_count(), s = plat_ble_state(), i;
    if (proj.ble_off || s != BLE_READY) {
        const char *a, *b;
        if (proj.ble_off) {
            a = "Bluetooth off";
            b = "KNOB 4 turns it on.";
        } else if (s == BLE_OFF) {
            a = "Bluetooth stopped";
            b = "It stopped after a crash. SAVE starts it.";
        } else if (s == BLE_STARTING) {
            a = "Bluetooth starting";
            b = "A moment.";
        } else {
            a = "Bluetooth failed";
            b = "Turn the FM-1 off and on again.";
        }
        cv_text(10, 2, &FONT_S, a, K_TEXT);
        cv_text(10, 24, &FONT_XS, b, K_DIM);
        return;
    }
    cv_text(10, 2, &FONT_S, "Computer or tablet", K_TEXT);
    if (plat_ble_connected()) {
        text_r(230, 4, &FONT_XS, "connected", K_COOL_D);
    } else if (plat_ble_linked()) {                  /* linked, its MIDI never started: it hides the FM-1 */
        text_r(230, 4, &FONT_XS, "connected", K_COOL_D);
        cv_text(10, 20, &FONT_XS, "No MIDI yet. Mac: reopen Audio MIDI Setup.", K_HOT);
    } else {
        text_r(230, 4, &FONT_XS, "not connected", K_DIM);
        cv_text(10, 20, &FONT_XS, "Connect to \"FM-1\" in its Bluetooth MIDI.", K_DIM);
    }
    if (!FM1B_BLE_CENTRAL)
        return;
    cv_rect(10, 38, 220, 1, K_LINE);
    btdev_title(t);
    cv_text(10, 43, &FONT_S, t, d == BLE_DEV_READY ? K_COOL_D : K_TEXT);
    if (btdev_busy())
        return;
    for (i = 0; i < n && i < 4; i++) {           /* the devices found; KNOB 1's choice marked */
        char name[21];
        int rssi = 0, on = i == btdev_pick();
        plat_ble_found(i, name, &rssi);
        if (on)
            cv_round(6, 61 + i * 14, 228, 13, 4, K_PANEL);
        cv_text(12, 61 + i * 14, &FONT_XS, name, on ? K_TEXT : K_DIM);
        bt_signal(216, 63 + i * 14, bt_bars(rssi), on ? K_TEXT : K_DIM);
    }
    if (!n)
        cv_text(10, 61, &FONT_XS, "Put the device in pairing mode.", K_DIM);
}

static void draw_setup(void)                     /* the settings below; what the ports have carried here */
{
    char t[40], *b;
    int32_t y = 24;
    if (ui.setup_pg == 2 && FM1B_BLE) {
        draw_bt();
        return;
    }
    if (ui.setup_pg == 2) {                      /* (a build without Bluetooth: the page is the screen's) */
        static const char *const SW[5] = {"Text", "Played", "Live", "Keys", "Ground"};
        uint16_t c[5];
        int i;
        c[0] = K_TEXT; c[1] = K_HOT; c[2] = K_COOL; c[3] = K_KEYW; c[4] = K_PANEL;
        cv_text(10, 2, &FONT_S, "Screen", K_TEXT);
        cv_text(10, 26, &FONT_XS, "KNOB 2: the theme.", K_DIM);
        for (i = 0; i < 5; i++) {
            cv_round(10 + i * 45, 46, 38, 18, 4, c[i]);
            text_c(29 + i * 45, 70, &FONT_XS, SW[i], K_DIM);
        }
        return;
    }
    if (ui.setup_pg) {
        draw_touch();
        return;
    }
    cv_text(10, 2, &FONT_S, "MIDI", K_TEXT);
    cv_text(236 - text_w(&FONT_XS, "PETAL " APP_VERSION), 4, &FONT_XS, "PETAL " APP_VERSION, K_DIM);
    b = put_u(put_s(t, "USB   in "), plat_midi_count(PORT_USB, 0));
    put_u(put_s(b, "   out "), plat_midi_count(PORT_USB, 1));
    cv_text(10, y, &FONT_XS, t, K_DIM);
    if (FM1B_BLE) {
        y += 16;
        if (plat_ble_state() == BLE_OFF || plat_ble_state() == BLE_STARTING) {
            put_s(put_s(t, "Bluetooth   "), bt_stopped() ? "stopped after a crash" : bt_status());
        } else {
            b = put_u(put_s(t, "Bluetooth   in "), plat_midi_count(PORT_BLE, 0));
            put_u(put_s(b, "   out "), plat_midi_count(PORT_BLE, 1));
        }
        cv_text(10, y, &FONT_XS, t, K_DIM);
    }
    put_u(put_s(t, "TRS   in "), plat_midi_count(PORT_TRS, 0));
    cv_text(10, y + 16, &FONT_XS, t, K_DIM);
    cv_text(10, 72, &FONT_XS, "Settings save by themselves; SAVE: now.", K_DIM);
    cv_text(10, 88, &FONT_XS, "REC held at power-on: update mode.", K_DIM);
}

static void draw_sound(void)                     /* MIDI: channels, Ableton Live, the drums (SELECT) */
{
    char t[48], *b;
    int i;
    if (ui.mpage == 1) {                         /* Ableton Live */
        cv_text(12, 2, &FONT_B, "Ableton Live", K_TEXT);
        if (!proj.live_link)
            cv_text(12, 22, &FONT_XS, "Live link off: KNOB 3 turns it on", K_DIM);
        else
            cv_text(12, 22, &FONT_XS, pc.live_seen ? "Linked: key, scale and the Live bank" : pc_live_missing() ?
                    "No answer from Live" : "Waiting for the PETAL script", pc.live_seen ? K_COOL_D : K_HOT);
        if (pc_live_missing()) {                 /* no script: where to get it, and the step in Live */
            cv_text(12, 40, &FONT_XS, "Live needs the PETAL Remote Script:", K_TEXT);
            cv_text(12, 56, &FONT_XS, "PETAL-RemoteScript.zip from the", K_DIM);
            cv_text(12, 70, &FONT_XS, "release on github.com/killerboof/petal-fm1", K_DIM);
            cv_text(12, 88, &FONT_XS, "Live: Settings, MIDI, Control Surface PETAL", K_DIM);
            return;
        }
        b = put_s(t, "Track ");
        put_s(b, pc.live_name[4][0] ? pc.live_name[4] : "-");
        cv_text(12, 40, &FONT_XS, t, K_DIM);
        b = put_s(t, "Device ");
        put_s(b, pc.live_name[5][0] ? pc.live_name[5] : "-");
        cv_text(12, 56, &FONT_XS, t, K_DIM);
        cv_text(12, 76, &FONT_XS, proj.rec_tight ? "Record tight: chords land on the grid" : "Record tight off", K_DIM);
        b = put_s(t, "Keys pressed ");
        if (proj.raw_ch) put_u(put_s(b, "on ch "), proj.raw_ch); else put_s(b, "not sent");
        cv_text(12, 92, &FONT_XS, t, K_DIM);
        return;
    }
    if (ui.mpage == 2) {                         /* the drums: notes and velocities */
        static const char *const TR[NTRACKS] = {"Kick", "Snare", "Hat", "Tom"};
        cv_text(12, 2, &FONT_B, "Drums", K_TEXT);
        b = put_u(put_s(t, "Channel "), proj.seq_ch + 1u);
        b = put_s(b, "   Swing ");
        put_s(b, proj.swing ? (proj.swing == 1 ? "58 %" : proj.swing == 2 ? "67 %" : "75 %") : "off");
        cv_text(12, 22, &FONT_XS, t, K_COOL_D);
        for (i = 0; i < NTRACKS; i++) {
            int32_t y = 42 + i * 18, w = proj.drum_vel[i] * 120 / 127;
            cv_text(12, y, &FONT_XS, TR[i], K_DIM);
            cv_round(70, y + 3, 124, 9, 4, K_PANEL);
            cv_round(72, y + 5, w, 5, 2, K_HOT);
            put_u(t, proj.drum_vel[i]);
            cv_text(202, y, &FONT_XS, t, K_TEXT);
        }
        return;
    }
    cv_text(12, 2, &FONT_B, "MIDI out", K_TEXT);
    b = put_u(put_s(t, "Chords ch "), proj.chan + 1u);
    b = put_u(put_s(b, "   Bass ch "), proj.bass_ch + 1u);
    put_u(put_s(b, "   Drums ch "), proj.seq_ch + 1u);
    cv_text(12, 24, &FONT_XS, t, K_COOL_D);
    cv_text(12, 44, &FONT_XS, "MIDI only: no sounds of its own.", K_DIM);
    cv_text(12, 60, &FONT_XS, "Play a synth in Live on each channel.", K_DIM);
    cv_text(12, 82, &FONT_XS, "SELECT: Ableton Live, then the drums.", K_DIM);
    cv_text(12, 96, &FONT_XS, "PRESETS: Live's tracks, on any page.", K_DIM);
}

/* MIX and SESSION (Live pages, 0.8): the four tracks around the one selected, each with its colour */
static uint16_t live_rgb(const uint8_t *c)       /* a 7-bit r g b from Live, as the screen's colour */
{
    return (uint16_t)((c[0] >> 2) << 11 | (c[1] >> 1) << 5 | (c[2] >> 2));
}
static void live_col_head(int i, int32_t x, int32_t w, int32_t y)   /* a track's name on its colour bar */
{
    const uint8_t *c = pc.live_cols[i];
    char t[17];
    int sel = (c[3] & LIVE_T_SEL) != 0;
    put_s(t, pc.live_name[12 + i][0] ? pc.live_name[12 + i] : "-");
    t[8] = 0;
    cv_round(x, y, w, 4, 2, c[3] & LIVE_T_COLOR ? live_rgb(c) : K_LINE);
    text_c(x + w / 2, y + 7, &FONT_XS, t, sel ? K_TEXT : K_DIM);
    if (sel)
        cv_rect(x + 4, y + 21, w - 8, 2, K_HOT);
}
static void draw_mix(void)                       /* MIX: the four tracks' levels as bars, the selected underlined */
{
    int i;
    for (i = 0; i < 4; i++) {
        int32_t x = i * 60 + 4, w = 52, top = 30, h = 76;
        const uint8_t *c = pc.live_cols[i];
        int32_t f = (int32_t)pc.live_val[i] * h / 127;
        live_col_head(i, x, w, 2);
        cv_round(x + 16, top, 20, h, 4, K_PANEL);
        if (f > 0)
            cv_round(x + 16, top + h - f, 20, f, 4, c[3] & LIVE_T_MUTE ? K_LINE : c[3] & LIVE_T_COLOR ? live_rgb(c) : K_COOL);
        if (c[3] & (LIVE_T_ARM | LIVE_T_SOLO | LIVE_T_MUTE)) {   /* R S M under the bar */
            char t[4];
            char *b = t;
            if (c[3] & LIVE_T_ARM) *b++ = 'R';
            if (c[3] & LIVE_T_SOLO) *b++ = 'S';
            if (c[3] & LIVE_T_MUTE) *b++ = 'M';
            *b = 0;
            text_c(x + w / 2, top + h + 3, &FONT_XS, t, c[3] & LIVE_T_ARM ? K_REC_INK : K_DIM);
        }
    }
}
static void draw_session(void)                   /* SESSION: 4 tracks (columns) x 4 scenes (rows) of clips */
{
    int col, row;
    for (col = 0; col < 4; col++)
        live_col_head(col, col * 60 + 4, 52, 0);
    for (col = 0; col < 4; col++)
        for (row = 0; row < 4; row++) {
            const uint8_t *g = pc.live_grid[col * 4 + row];
            int32_t x = col * 60 + 4, y = 26 + row * 23, w = 52, hh = 20;
            int st = g[3], sel = pc.live_sel == col * 4 + row, on = (ui.frame / 6u) & 1u;
            uint16_t fill = st == LIVE_C_EMPTY || st == LIVE_C_ARMED ? K_PANEL : live_rgb(g);
            if (st == LIVE_C_TRIGGERED && on)
                fill = K_PANEL;                  /* (about to start: it blinks) */
            cv_round(x, y, w, hh, 3, fill);
            if (st == LIVE_C_PLAYING)
                play_icon(x + 5, y + 4, K_WHITE);
            else if (st == LIVE_C_RECORDING)
                cv_round(x + 5, y + 6, 8, 8, 4, K_REC);
            else if (st == LIVE_C_ARMED)
                cv_round(x + w / 2 - 4, y + 6, 8, 8, 4, K_LINE);
            if (sel) {                           /* the selected slot: outlined */
                cv_rect(x - 1, y - 1, w + 2, 1, K_TEXT);
                cv_rect(x - 1, y + hh, w + 2, 1, K_TEXT);
                cv_rect(x - 1, y - 1, 1, hh + 2, K_TEXT);
                cv_rect(x + w, y - 1, 1, hh + 2, K_TEXT);
            }
        }
}

static void draw_main(void)
{
    uint32_t h = hash(2166136261u, ui.view), p;
    int i;
    uint8_t pool[16];
    h = hash(h, ui.keys);
    h = hash(hash(h, ui.heard[0] ^ ui.heard[1] * 3u ^ ui.heard[2] * 5u ^ ui.heard[3] * 7u),
             proj.vel | (uint32_t)(proj.octave + 3) << 16 | ui.sustain << 20 | proj.bank << 21);
    h = hash(hash(h, proj.root | proj.scale << 4 | proj.arp_on << 8 | proj.arp_mode << 9 | proj.arp_rate << 12 |
                         proj.arp_oct << 15 | proj.arp_latch << 17 | ui.track << 18),
             (uint32_t)eng_arp_note());
    h = hash(hash_s(h, ui.last), (uint32_t)proj.chan << 4 | (uint32_t)proj.cf.algo << 8 | (uint32_t)proj.cf.quantize << 10 |
                                     (uint32_t)ui.kpage << 14 | (uint32_t)pc.sel << 16 | (uint32_t)proj.pf_mode << 20 |
                                     (uint32_t)proj.pf_latch << 24 | (uint32_t)proj.pf_rate << 25);
    {   /* the chord shown, the button edited, the note performed; every button's form and voicing */
        pc_disp_t d;
        int j;
        pc_display(&d);
        h = hash(hash_s(hash_s(hash_s(hash_s(h, d.root), d.qual), d.numeral), d.voicing), d.valid | d.sounding << 1 | d.n << 2);
        for (j = 0; j < d.n; j++)
            h = hash_s(h, d.note[j]);
        h = hash(hash(h, (uint32_t)pc_perform_pos()), pl_lit ^ pl_mid * 3u);
        for (j = 0; j < pc_nslots(); j++) {
            const cf_form_t *fm = pc_form(j);
            h = hash(h, (uint32_t)fm->type | (uint32_t)fm->add << 4 | (uint32_t)(uint8_t)fm->inv << 16 | (uint32_t)fm->bass << 24 |
                            (uint32_t)*pc_vstyle(j) << 27);
            h = hash(h, (uint32_t)(uint8_t)*pc_voct(j));
        }
        h = hash(h, (uint32_t)ui.mpage | (uint32_t)ui.live_bank << 2 | (uint32_t)proj.live_link << 3 | (uint32_t)pc.live_seen << 4 |
                        (uint32_t)pc.live_none << 5 |
                        (uint32_t)proj.raw_ch << 14 | (uint32_t)proj.rec_tight << 19 | (uint32_t)proj.swing << 20 |
                        (uint32_t)pc.held_mod << 22 | (uint32_t)pc.live_page << 24);
        for (j = 0; j < 11; j++)
            h = hash_s(h, pc.live_name[j]);
        for (j = 0; j < 4; j++)
            h = hash(h, (uint32_t)pc.live_val[j] | (uint32_t)proj.drum_vel[j] << 8);
        h = hash(h, (uint32_t)proj.bass_mode | (uint32_t)(proj.bass_oct + 2) << 4 | (uint32_t)proj.pf_oct << 8 |
                        (uint32_t)proj.pf_gate << 11 | (uint32_t)proj.strum_ms << 18);
    }
    for (p = 0; p < NPORTS; p++)
        h = hash(h, (uint32_t)lit((int)p, 0) | (uint32_t)lit((int)p, 1) << 1);
    h = hash(h, (uint32_t)plat_ble_state() | (uint32_t)plat_ble_connected() << 4 | (uint32_t)plat_ble_device() << 5 |
                    (uint32_t)plat_ble_linked() << 8);
    for (i = 0, p = (uint32_t)eng_pool(pool); i < (int)p; i++)
        h = hash(h, pool[i]);
    if (ui.view == V_PLAY && ui.live_bank >= LV_MIX) {   /* MIX, SESSION: Live's tracks, cells; a cell blinking */
        h = hash(hash(h, ui.live_bank), pc.live_sel | ((ui.frame / 6u) & 1u) << 8);
        for (i = 0; i < 16; i++)
            h = hash(h, (uint32_t)pc.live_cols[i >> 2][i & 3] << 24 | (uint32_t)pc.live_grid[i][0] << 16 |
                            (uint32_t)pc.live_grid[i][1] << 8 | ((uint32_t)pc.live_grid[i][2] ^ (uint32_t)pc.live_grid[i][3] << 4));
        for (i = 12; i < 20; i++)
            h = hash_s(h, pc.live_name[i]);
    }
    if (ui.view == V_SEQ)
        for (i = 0; i < NTRACKS; i++)
            h = hash(hash(h, proj.trk[i].pat | (uint32_t)proj.trk[i].steps << 16 | proj.trk[i].mute << 21 |
                                 (uint32_t)proj.trk[i].note << 22),
                     (uint32_t)eng_track_pos(i));
    if (ui.view == V_SETUP && ui.setup_pg == 2) {
        char name[21];
        int k, rssi = 0;
        h = hash(h, (uint32_t)plat_ble_device() | (uint32_t)proj.ble_off << 4 | (uint32_t)btdev_pick() << 8);
        for (k = 0; k < 4 && plat_ble_found(k, name, &rssi); k++)
            h = hash(hash_s(h, name), (uint32_t)bt_bars(rssi));
    } else if (ui.view == V_SETUP && ui.setup_pg) {
        uint32_t k, top = 0;
        for (k = 0; k < NKEYS; k++)
            top = at_sent[k] > top ? at_sent[k] : top;
        h = hash(hash(h, 1u | ui.last_vel << 8 | top << 16), (uint32_t)touch_live | proj.touch << 1 | proj.at_mode << 2);
    } else if (ui.view == V_SETUP) {
        h = hash(hash(h, (uint32_t)proj.ble_off), plat_midi_count(PORT_BLE, 0) ^ plat_midi_count(PORT_BLE, 1) << 16);
        h = hash(hash(h, plat_midi_count(PORT_USB, 0) ^ plat_midi_count(PORT_USB, 1) << 16), plat_midi_count(PORT_TRS, 0));
    }
    if (h == ui.sig[1])
        return;
    ui.sig[1] = h;
    cv_begin(240, MAIN_H, K_BG);
    switch (ui.view) {
    case V_PLAY:
        if (ui.live_bank == LV_MIX && proj.live_link)
            draw_mix();
        else if (ui.live_bank == LV_SESSION && proj.live_link)
            draw_session();
        else
            draw_play();
        break;
    case V_SCALE: draw_scale(); break;
    case V_ARP: draw_arp(); break;
    case V_SEQ: draw_seq(); break;
    case V_SOUND: draw_sound(); break;
    default: draw_setup(); break;
    }
    cv_blit(0, MAIN_Y);
}

/* the chord's short name for the status line: "Cm7", "Fsus" (root, quality, extensions without spaces) */
static void b_name(char *t, const pc_disp_t *d)
{
    char *b = t;
    const char *p;
    t[0] = 0;
    if (!d->valid)
        return;
    b = put_s(put_s(b, d->root), d->qual);
    for (p = d->sup; *p && b - t < 22; p++)
        if (*p != ' ')
            *b++ = *p;
    *b = 0;
}

/* the status line, on every page: the chord, the layout and LOCK, Perform, sustain, the program sent */
static void draw_status(void)
{
    char t[24];
    int32_t x;
    pc_disp_t d;
    uint32_t h;
    pc_display(&d);
    b_name(t, &d);
    h = hash(hash(hash(hash_s(2166136261u, t), (uint32_t)(proj.octave + 3) | proj.scale << 4 | proj.root << 9 |
                                                 (uint32_t)proj.cf.algo << 17 | (uint32_t)proj.lock << 19 |
                                                 (uint32_t)proj.pf_mode << 20 | (uint32_t)proj.pf_latch << 24 |
                                                 (uint32_t)proj.live_link << 29 | (uint32_t)pc.live_seen << 30 |
                                                 ui.sustain << 12 | ui.sus_lock << 16 | proj.arp_on << 13 | proj.arp_latch << 14 |
                                                 (uint32_t)(eng_mod_val() != 0) << 15),
                           (uint32_t)proj.chan << 12), ui.view);
    h = hash(hash_s(h, pc.live_name[4]), (uint32_t)pc.live_tcol | (uint32_t)pc.live_tflags << 16);   /* (Live's track) */
    if (h == ui.sig[3])
        return;
    ui.sig[3] = h;
    cv_begin(240, STAT_H, K_BG);
    if (!t[0])
        put_s(t, "PETAL");
    x = cv_text(4, vc(&FONT_XS, 0, 15), &FONT_XS, t, d.sounding ? K_TEXT : K_DIM) + 8;   /* the chord shown */
    x += tag(x, 0, proj.cf.algo <= CF_ALG_TOP_LOCK ? "TOP" : "SIDE", K_COOL_T, K_COOL_D) + 4;
    if (pc_locking())
        x += tag(x, 0, "LOCK", K_COOL_T, K_COOL_D) + 4;
    if (proj.live_link)
        x += tag(x, 0, "LIVE", pc.live_seen ? K_COOL_T : K_HOT_T, pc.live_seen ? K_COOL_D : K_HOT) + 4;
    if (proj.pf_mode)
        x += tag(x, 0, proj.pf_latch ? "LATCH" : pf_strum() ? "STRUM" : "ARP", K_HOT_T, K_HOT) + 4;
    if (ui.sustain)
        x += tag(x, 0, ui.sus_lock ? "SUS LOCK" : "SUSTAIN", K_HOT_T, K_HOT) + 4;
    if (eng_mod_val())
        x += tag(x, 0, "MOD", K_HOT_T, K_HOT) + 4;
    if (pc.live_name[4][0]) {                    /* Live's selected track: its color, name, and R S M (arm, solo, mute),
                                                  * in the room the tags leave: the badges go first, then the name
                                                  * shortens, then the track goes (the tags say what is held now) */
        static const char *const BADGE[3] = {"R", "S", "M"};
        static const uint8_t BIT[3] = {LIVE_T_ARM, LIVE_T_SOLO, LIVE_T_MUTE};
        int i, nb = 0, show[3] = {0, 0, 0};
        int32_t room = 236 - (x + 2), need, xr;
        int stripe = (pc.live_tflags & LIVE_T_COLOR) != 0;
        put_s(t, pc.live_name[4][0] == '*' ? pc.live_name[4] + 1 : pc.live_name[4]);   /* (an older script's armed '*') */
        t[12] = 0;
        for (i = 0; i < 3; i++)
            if (pc.live_tflags & BIT[i])
                show[i] = 1, nb++;
        for (;;) {
            need = text_w(&FONT_XS, t) + (stripe ? 7 : 0);
            for (i = 0; i < 3; i++)
                if (show[i])
                    need += text_w(&FONT_XS, BADGE[i]) + 13;
            if (need <= room)
                break;
            if (nb) {                            /* the badges first, M then S then R */
                for (i = 2; i >= 0 && !show[i]; i--)
                    ;
                show[i] = 0, nb--;
            } else if (t[0] && t[1] && t[2] && t[3] && t[4] && t[5]) {   /* then the name, to five letters (no
                                                                 * strlen: the device's toolchain has no libc) */
                int n = 5;
                while (t[n + 1])
                    n++;
                t[n] = 0;
            } else {
                t[0] = 0;                        /* then nothing: no room */
                break;
            }
        }
        if (t[0]) {
            xr = 236 - text_w(&FONT_XS, t);
            text_r(236, vc(&FONT_XS, 0, 15), &FONT_XS, t, pc.live_tflags & LIVE_T_MUTE ? K_DIM : K_TEXT);
            if (stripe) {
                xr -= 7;
                cv_round(xr, 2, 4, 12, 2, pc.live_tcol);
            }
            for (i = 0; i < 3; i++)
                if (show[i]) {
                    int32_t w = text_w(&FONT_XS, BADGE[i]) + 10;
                    xr -= w + 3;
                    tag(xr, 0, BADGE[i], i == 0 ? K_HOT : i == 1 ? K_COOL_T : K_LINE, i == 0 ? K_ON_HOT : i == 1 ? K_COOL_D : K_TEXT);
                }
        }
    }
    cv_blit(0, STAT_Y);
}

/* the knob row (X0X's): on a rule, a tag naming what the knobs edit, and dots for the page's sets (Play:
 * the four banks; Sequencer: the four tracks); four knobs, each an arc (a switch: a pip per position) with
 * its value; under them, the footer: what the page's buttons and keys do */
static void knob_tag(char *t, int *dots, int *cur)
{
    static const char *const T[NVIEWS] = {"BANK", "KEYS", "PERFORM", "TRACK", "MIDI", "SETUP"};
    char *b = put_s(t, T[ui.view]);
    *dots = 0;
    if (ui.view == V_PLAY && ui.live_bank) {     /* the Live pages: Live's title, else the page's name */
        if (pc.live_name[11][0])
            put_s(t, pc.live_name[11]);
        else if (ui.live_bank == LV_DEVICE)
            put_u(put_s(t, "LIVE P"), pc.live_page + 1u);
        else
            put_s(t, ui.live_bank == LV_MIX ? "MIX" : "SESSION");
        *dots = live_pages();                    /* (the Live tab's own dots) */
        *cur = ui.live_bank - 1;
    } else if (ui.view == V_PLAY) {
        b[0] = ' ';
        b[1] = (char)('A' + proj.bank);
        b[2] = 0;
        if (fx_cc())
            put_s(b + 2, ": CC NUMBERS");
        *dots = NBANKS;
        *cur = proj.bank;
    } else if (ui.view == V_SEQ) {
        put_u(put_s(b, " "), ui.track + 1u);
        *dots = NTRACKS;
        *cur = ui.track;
    } else if (ui.view == V_SETUP) {
        if (ui.setup_pg == 2)
            put_s(t, FM1B_BLE ? "BLUETOOTH, SCREEN" : "SCREEN");
        else if (ui.setup_pg)
            put_s(t, "TOUCH");
        *dots = SETUP_PAGES;
        *cur = ui.setup_pg;
    }
}
static void footer_text(const char **a, const char **b, const char **c)
{
    *a = *b = *c = 0;
    switch (ui.view) {
    case V_PLAY:
        if (ui.live_bank) {                      /* the Live pages: what the other controls do here */
            *a = ui.live_bank == LV_SESSION ? "PRESETS: SCENE" : ui.live_bank == LV_MIX ? "PRESETS: MIX" : "PRESETS: PAGE";
            *b = "ALGO: TRACK";
            *c = "FX: BANKS";
        } else {
            *a = "SELECT: BANK";
            *b = proj.live_link ? "FX: LIVE PAGES" : "HOLD FX: SET CC";
            *c = proj.live_link ? "HOLD FX: CC" : "ENV X2: SUS LOCK";
        }
        break;
    case V_SCALE:
        *a = "SELECT: PAGE";
        if (ui.kpage == 1) {
            *a = "SELECT: BUTTON";
            *b = "SEL: NEXT PAGE";
        } else {
            *a = "SEL OR SELECT: PAGE";
            *b = "LFO TAP: LOCK";
        }
        break;
    case V_ARP: *a = "HOLD A CHORD"; *b = "SELECT: LATCH"; break;
    case V_SEQ: *a = "BLACK 1-4 TRK"; *b = "5-8 MUTE"; *c = "9 ALL 10 CLR 11 NEW"; break;
    case V_SOUND: *a = "SELECT: PAGE"; *b = "PRESETS: LIVE TRACK"; break;
    default:
        if (ui.setup_pg == 2) {
            *a = "SELECT: SETUP";
            if (bt_stopped())
                *b = "SAVE: START BLUETOOTH";
            else if (FM1B_BLE_CENTRAL && !proj.ble_off && plat_ble_state() == BLE_READY) {
                *b = "KNOB 1: A DEVICE";
                *c = btdev_busy() ? "SAVE: DISCONNECT" : "SAVE: CONNECT";
            }
            break;
        }
        if (ui.setup_pg) {
            *a = "SELECT: SETUP";
            *b = "CURVE +: FIRMER";
            *c = "AT SENS +: LIGHTER";
            break;
        }
        *a = "SELECT: TOUCH";
        *b = bt_stopped() ? "HOLD SAVE: BLUETOOTH" : "SAVE: NOW";
        break;
    }
}
static int knob_switch(int k)                    /* a few named positions: pips, not an arc */
{
    return k == K_ARP || k == K_LAYOUT || k == K_BASS || k == K_LOCK || k == K_TIGHT || k == K_CLOCK || k == K_GLOW || k == K_AOCT ||
           k == K_TOUCH || k == K_ATM || k == K_BT || k == K_THEME || k == K_RECLEN || k == K_LPAGES;
}

static void draw_knobs(void)
{
    uint32_t h = hash(2166136261u, ui.view | (uint32_t)ui.touched << 8 | proj.bank << 16 | ui.track << 20 |
                                       (uint32_t)fx_cc() << 24 | (uint32_t)ui.setup_pg << 25), i;
    int now_touch = plat_ms() < ui.touch_until, dots, cur = 0;
    char t[32];
    for (i = 0; i < 4; i++)
        h = hash(hash(h, (uint32_t)knob_get(view_knob((int)i))), proj.cc[proj.bank][i]);
    if (ui.view == V_PLAY && ui.live_bank) {     /* Live's names, value texts, title change without the values */
        for (i = 0; i < 4; i++)
            h = hash_s(hash_s(h, pc.live_name[i]), pc.live_name[7 + i]);
        h = hash(hash_s(h, pc.live_name[11]), ui.live_bank | (uint32_t)live_pages() << 4);
    }
    h = hash(hash(h, (uint32_t)now_touch), (uint32_t)plat_ble_state() | proj.scale << 4 | (uint32_t)pc.live_page << 8);
    if (ui.view == V_SETUP && ui.setup_pg == 2)   /* the Device knob names what the scan finds */
        h = hash(h, (uint32_t)plat_ble_device() | (uint32_t)btdev_count() << 4 | (uint32_t)view_knob(0) << 8);
    if (h == ui.sig[2])
        return;
    ui.sig[2] = h;
    cv_begin(240, KNB_H, K_BG);
    {   /* the rule; at its right end the tag, then the dots */
        int32_t xd, xt;
        knob_tag(t, &dots, &cur);
        xd = 237 - dots * 5;
        xt = xd - (dots ? 5 : 0) - text_w(&FONT_XS, t);
        cv_rect(0, 5, xt - 5, 1, K_LINE);
        cv_text(xt, vc(&FONT_XS, 0, 11), &FONT_XS, t, K_HOT);
        for (i = 0; i < (uint32_t)dots; i++)
            cv_rect(xd + (int32_t)i * 5, 4, 3, 3, (int)i == cur ? K_HOT : K_LINE);
    }
    {   /* the footer */
        const char *a, *b, *c, *p[3];
        int32_t x = 4;
        footer_text(&a, &b, &c);
        p[0] = a;
        p[1] = b;
        p[2] = c;
        for (i = 0; i < 3 && p[i]; i++)
            x = cv_text(x, vc(&FONT_T, 71, 9), &FONT_T, p[i], K_DIM) + 7;
    }
    for (i = 0; i < 4; i++) {
        int k = view_knob((int)i), lo, hi, v;
        int32_t cx = (int32_t)i * 60 + 30;
        int hot = now_touch && ui.touched == (int)i;
        if (i)
            cv_rect((int32_t)i * 60, 14, 1, 50, K_LINE);
        if (k == K_NONE)
            continue;
        if (hot)
            cv_round((int32_t)i * 60 + 2, 11, 56, 56, 6, K_PANEL);
        knob_range(k, &lo, &hi);
        v = knob_get(k);
        knob_name(k, t);
        text_c(cx, vc(&FONT_XS, 13, 10), &FONT_XS, t, hot ? K_TEXT : K_DIM);
        if (knob_switch(k)) {                    /* its positions as pips */
            int n = hi - lo + 1, q, pw = 6, gap = 2, w0 = n * (pw + gap) - gap;
            for (q = 0; q < n; q++)
                cv_round(cx - w0 / 2 + q * (pw + gap), 33, pw, 9, 2, q == v - lo ? (hot ? K_HOT : K_COOL) : K_LINE);
        } else {
            arc(cx, 38, 12, hi > lo ? (float)(v - lo) / (float)(hi - lo) : 0.0f, K_LINE, hot ? K_HOT : K_COOL);
        }
        knob_text(k, t);
        text_c(cx, vc(text_w(&FONT_B, t) > 56 ? &FONT_XS : &FONT_B, 53, 13), text_w(&FONT_B, t) > 56 ? &FONT_XS : &FONT_B, t,
               hot ? K_HOT : K_TEXT);
    }
    cv_blit(0, KNB_Y);
}

/* the lights: bright for what is on, dim (Glow) for the other function buttons so they can be read
 * in the dark; on the Sequencer page the keys show the pattern */
static void leds(void)
{
    uint32_t b = 1u << VIEW_BTN[ui.view], k = 0, db, dk = 0, i;
    if (ui.playing && eng_beat_on())             /* playing: PLAY green, bright on the beat */
        b |= LED_PLAY_GREEN;
    if (ui.sustain)
        b |= 1u << B_ENV;
    if (eng_mod_val())
        b |= 1u << B_LFO;
    if (proj.octave < 0)
        b |= 1u << B_OCTDN;
    if (proj.octave > 0)
        b |= 1u << B_OCTUP;
    /* PLAY is green, never its red (that would mean recording, which Ctl does not do): dim green when
     * stopped and between beats */
    db = (((1u << NB) - 1u) & ~b & ~(1u << B_PLAY)) | LED_PLAY_GREEN;
    if (ui.view == V_SEQ) {
        const track_t *t = trk();
        int pos = eng_track_pos(ui.track);
        for (i = 0; i < 16; i++) {
            uint32_t m = 1u << WHITE_K[i];
            int on = t->pat >> i & 1u;
            if (i >= t->steps)
                continue;
            if ((int)i == pos)
                on = !on;                /* the playhead: the step turned over */
            if (on)
                k |= m;
            else
                dk |= m;
        }
        for (i = 0; i < 4; i++) {
            if (i == ui.track)
                k |= 1u << BLACK_K[i];
            else
                dk |= 1u << BLACK_K[i];
            if (!proj.trk[i].mute)
                k |= 1u << BLACK_K[4 + i];
        }
        {                                        /* 9 lit: all muted; 10 blinking: undo waiting; 11 dim */
            int all = 1, blink = (ui.frame / 6u) & 1u;
            for (i = 0; i < 4; i++)
                all &= proj.trk[i].mute;
            if (all) k |= 1u << BLACK_K[8]; else dk |= 1u << BLACK_K[8];
            if (ui.undo_ok && plat_ms() - ui.undo_t < UNDO_MS && blink) k |= 1u << BLACK_K[9];
            else dk |= 1u << BLACK_K[9];
            dk |= 1u << BLACK_K[10];
        }
    } else if (session_keys()) {                 /* SESSION: the keys are Live's clips, not the chords */
        int col, any = 0;
        int blink = (ui.frame / 6u) & 1u, fast = (ui.frame / 3u) & 1u;
        uint32_t mid = 0;
        for (i = 0; i < 16; i++) {
            uint32_t m = 1u << WHITE_K[i];
            int st = pc.live_grid[i][3];
            if (st == LIVE_C_PLAYING)            /* playing: lit; starting: blinking; recording: blinking fast */
                k |= m;
            else if (st == LIVE_C_TRIGGERED)
                k |= blink ? m : 0u;
            else if (st == LIVE_C_RECORDING)
                k |= fast ? m : 0u;
            else if (st == LIVE_C_STOPPED)       /* a clip, stopped: the mid level; an armed empty slot: dim */
                mid |= m;
            else if (st == LIVE_C_ARMED)
                dk |= m;
        }
        for (col = 0; col < 4; col++) {          /* black keys: rows (dim), a column's stop (lit while it plays) */
            int playing = 0, row;
            for (row = 0; row < 4; row++)
                playing |= pc.live_grid[col * 4 + row][3] == LIVE_C_PLAYING || pc.live_grid[col * 4 + row][3] == LIVE_C_RECORDING;
            any |= playing;
            dk |= 1u << BLACK_K[col];
            if (playing)
                k |= 1u << BLACK_K[4 + col];
            else
                dk |= 1u << BLACK_K[4 + col];
        }
        if (any)                                 /* stop all: lit while anything plays */
            k |= 1u << BLACK_K[8];
        else
            dk |= 1u << BLACK_K[8];
        if (live_pos() && (pc.live_state & LIVE_S_PLAY) && (pc.live_beat & 1u))
            k |= 1u << BLACK_K[9];               /* tap tempo: on Live's beats */
        else
            dk |= 1u << BLACK_K[9];
        if (pc.live_sel < 16u && pc.live_grid[pc.live_sel][3] != LIVE_C_EMPTY && pc.live_grid[pc.live_sel][3] != LIVE_C_ARMED)
            mid |= 1u << BLACK_K[10];            /* duplicate: there is a clip selected */
        k |= ui.keys;                            /* (a key held: lit) */
        plat_lights(b, k, db, dk & ~k, proj.glow);
        plat_lights_mid(0, mid & ~k);
        return;
    } else {
        pl_update();
        for (i = 0; i < NKEYS; i++) {
            if ((ui.keys >> i & 1u) || key_heard((int)i) || key_type_lit((int)i))
                k |= 1u << i;
            else if (key_root((int)i))
                dk |= 1u << i;
        }
    }
    plat_lights(b, k, db, dk, proj.glow);
    /* PETAL: the chord-type keys backlit at the steady mid level (whatever Glow says), lit when on or held */
    plat_lights_mid(0, ui.view == V_SEQ ? 0u : type_keys() & ~k);
}

/* AUTOSAVE: a few seconds after a change, when nothing is held or touched (a flash erase stops
 * everything for a moment) */
#define AUTOSAVE_QUIET 4000u
static void autosave(void)
{
    uint32_t now = plat_ms();
    if (!ui.dirty || ui.btn || ui.keys || ui.playing || now - ui.act_t < AUTOSAVE_QUIET)
        return;
    if (project_save() == 0)
        ui.dirty = 0;
}

/* ------------------------------------------------------ screen reader --- */
/* The screen as text for a screen reader on the computer (announce.c; fm1-reader): a page once it settles,
 * with its knobs; a knob's value as it turns (a controller with its name: "CC 74 cutoff 64"); the channel and
 * the program; the Sequencer's steps and mutes; play and stop; what a button did (say). WHERE (the reader asks, or has
 * just started listening) is everything on the screen. The pressure bar is never said (it changes all the
 * time), nor the MIDI counters but on WHERE. Nothing is built while no reader listens. The screen's short
 * words are said in full by the words file (firmware/words.tsv); the rest is said here in words. */
static char sp_buf[ANN_MAX + 1] SP_POOL;
static uint32_t sp_n;

static const char *const CLOCK_SAID[NCLK] = {"internal and sent out", "internal only", "external"};
static const char *const AT_SAID[NAT] = {"off", "per note", "for the channel"};
static const char *const DRUM_SAID[21] = {"acoustic kick", "kick", "rimshot", "snare", "clap", "electric snare",
                                          "low floor tom", "closed hat", "high floor tom", "pedal hat", "low tom",
                                          "open hat", "low mid tom", "high mid tom", "crash", "high tom", "ride",
                                          "tambourine", "cowbell", "maracas", "claves"};
/* the controllers with a name of their own (MIDI 1.0) */
static const uint8_t CCN_N[25] = {0, 1, 2, 4, 5, 6, 7, 8, 10, 11, 64, 65, 66, 67, 68, 71, 72, 73, 74, 75, 76, 77,
                                  78, 91, 93};
static const char *const CCN_S[25] = {"bank select", "mod wheel", "breath", "foot pedal", "portamento time",
                                      "data entry", "volume", "balance", "pan", "expression", "sustain",
                                      "portamento", "sostenuto", "soft pedal", "legato", "resonance", "release",
                                      "attack", "cutoff", "decay", "vibrato rate", "vibrato depth", "vibrato delay",
                                      "reverb", "chorus"};

static void sp_cat(const char *s)
{
    while (*s && sp_n < ANN_MAX)
        sp_buf[sp_n++] = *s++;
    sp_buf[sp_n] = 0;
}
static void sp_num(uint32_t v)
{
    char t[12];
    put_u(t, v);
    sp_cat(t);
}
static void sp_note(int n)                       /* "C4", "C sharp minus 1" (the screen's "C#-1") */
{
    char t[8];
    if (n < 12) {
        sp_cat(NOTE_NAME[n % 12]);
        sp_cat(" minus 1");
        return;
    }
    put_note(t, n);
    sp_cat(t);
}
static int sp_cc(uint32_t n)                     /* "CC 74 cutoff"; 1 if it has a name */
{
    uint32_t i;
    sp_cat("CC ");
    sp_num(n);
    for (i = 0; i < sizeof CCN_N; i++)
        if (CCN_N[i] == n) {
            sp_cat(" ");
            sp_cat(CCN_S[i]);
            return 1;
        }
    return 0;
}
static void sp_knob(int k)                       /* a knob's readout: its name, then its value */
{
    char t[24];
    int v = knob_get(k), d;
    if (k <= K_VAL3) {
        sp_cat(sp_cc(proj.cc[proj.bank][k - K_VAL0]) ? " " : " value ");
        sp_num((uint32_t)v);
        return;
    }
    if (k == K_MASTER) {
        sp_cat("Master ");
        if (v)
            sp_cc((uint32_t)v);
        else
            sp_cat("volume");
        return;
    }
    knob_name(k, t);
    sp_cat(t);
    sp_cat(k <= K_CC3 ? ", " : " ");
    switch (k) {
    case K_CC0: case K_CC1: case K_CC2: case K_CC3: sp_cc((uint32_t)v); return;
    case K_SCALE: sp_cat(SCALE_NAME_OF(v)); return;
    case K_CLOCK: sp_cat(CLOCK_SAID[v]); return;
    case K_TOUCH: sp_cat(v ? "from the keys" : "fixed"); return;
    case K_ATM: sp_cat(AT_SAID[v]); return;
    case K_TEMPO:
        if (proj.clock == CLK_EXT) {
            sp_cat("external clock");
            return;
        }
        break;
    case K_NOTE:
        if ((d = drum_index(v)) >= 0) {
            sp_cat(DRUM_SAID[d]);
            return;
        }
        break;
    default: break;
    }
    knob_text(k, t);
    sp_cat(t);
}

static void sp_track(void)                       /* "Track Chords": Live's track, as PRESETS selects it */
{
    const char *n = pc.live_name[4];
    sp_n = 0;
    sp_cat("Track ");
    sp_cat(n[0] == '*' ? n + 1 : n);                /* ("*Bass": armed, an older Remote Script's mark) */
    if (n[0] == '*' || (pc.live_tflags & LIVE_T_ARM))
        sp_cat(", armed");
}
static void sp_channel(void)
{
    sp_n = 0;
    sp_cat("Channel ");
    sp_num(proj.chan + 1u);
}

/* the page's name: "Play page, bank A", "Sequencer page, track 2", "Touch page" */
static void sp_page(void)
{
    char t[2] = {(char)('A' + proj.bank), 0};
    if (fx_cc()) {
        sp_cat("Controller numbers, bank ");
        sp_cat(t);
        return;
    }
    if (ui.view == V_SETUP && ui.setup_pg == 2) {
        int d = plat_ble_device();
        sp_cat("Bluetooth page");
        if (proj.ble_off || plat_ble_state() != BLE_READY) {
            sp_cat(", Bluetooth ");
            sp_cat(bt_stopped() ? "stopped after a crash. SAVE starts it" : bt_status());
            return;
        }
        sp_cat(plat_ble_connected() ? ", a computer connected" : plat_ble_linked() ?
               ", a computer connected, its MIDI not started. On a Mac, reopen Audio MIDI Setup" : ", no computer connected");
        if (d == BLE_DEV_READY) {
            sp_cat(", connected to ");
            sp_cat(btdev_name());
        } else if (d == BLE_DEV_CONNECTING || d == BLE_DEV_SEARCHING) {
            sp_cat(", connecting to ");
            sp_cat(btdev_name());
        } else if (FM1B_BLE_CENTRAL) {
            sp_cat(", ");
            sp_num((uint32_t)btdev_count());
            sp_cat(btdev_count() == 1 ? " device found" : " devices found");
        }
        return;
    }
    if (ui.view == V_SETUP && ui.setup_pg) {
        sp_cat("Touch page");
        return;
    }
    sp_cat(VIEW_NAME[ui.view]);
    sp_cat(" page");
    if (ui.view == V_PLAY) {
        sp_cat(", bank ");
        sp_cat(t);
    } else if (ui.view == V_SEQ) {
        sp_cat(", track ");
        sp_num(ui.track + 1u);
    }
}

/* the page and its knobs; all: what the page shows, the top bar and the status line too */
static void sp_screen(int all)
{
    int i, n = 0;
    sp_n = 0;
    sp_buf[0] = 0;
    sp_page();
    for (i = 0; i < 4; i++) {
        int k = view_knob(i);
        if (k == K_NONE)
            continue;
        sp_cat(n++ ? ", " : ": ");
        sp_knob(k);
    }
    if (!all)
        return;
    switch (ui.view) {
    case V_SCALE:
        sp_cat(". Notes ");                      /* the scale's, from the tonic */
        {
            int prev = -1;
            for (i = 0; i < 12; i++) {
                int pc = (proj.root + i) % 12;
                if (!(CF_SCALES[proj.scale].mask >> i & 1u))
                    continue;
                if (prev >= 0)                   /* "D and D sharp": a note and its sharp, together */
                    sp_cat(NOTE_NAME[pc][0] == NOTE_NAME[prev][0] ? " and " : ", ");
                sp_cat(NOTE_NAME[pc]);
                prev = pc;
            }
        }
        break;
    case V_SEQ: {
        const track_t *t = trk();
        sp_cat(". Steps on: ");
        for (i = 0, n = 0; i < t->steps; i++)
            if (t->pat >> i & 1u) {
                if (n++)
                    sp_cat(", ");
                sp_num((uint32_t)i + 1u);
            }
        if (!n)
            sp_cat("none");
        for (i = 0; i < NTRACKS; i++)
            if (proj.trk[i].mute) {
                sp_cat(". Track ");
                sp_num((uint32_t)i + 1u);
                sp_cat(" muted");
            }
        break;
    }
    case V_SOUND:                                     /* MIDI: where the parts go */
        sp_cat(". Chords on channel ");
        sp_num(proj.chan + 1u);
        sp_cat(", bass on channel ");
        sp_num(proj.bass_ch + 1u);
        sp_cat(", drums on channel ");
        sp_num(proj.seq_ch + 1u);
        break;
    case V_SETUP:
        if (ui.setup_pg == 2)
            break;
        if (ui.setup_pg) {
            if (!touch_live)
                sp_cat(". Every note plays at the velocity set on the Keys page");
            else if (ui.last_vel) {
                sp_cat(". Last velocity ");
                sp_num(ui.last_vel);
            }
            break;
        }
        if (FM1B_BLE) {
            int s = plat_ble_state();
            sp_cat(". Bluetooth ");
            sp_cat(bt_stopped() ? "stopped after a crash" : bt_status());
            if (s != BLE_OFF && s != BLE_STARTING) {
                sp_cat(", in ");
                sp_num(plat_midi_count(PORT_BLE, 0));
                sp_cat(", out ");
                sp_num(plat_midi_count(PORT_BLE, 1));
            }
        }
        sp_cat(". USB in ");
        sp_num(plat_midi_count(PORT_USB, 0));
        sp_cat(", out ");
        sp_num(plat_midi_count(PORT_USB, 1));
        sp_cat(". TRS in ");
        sp_num(plat_midi_count(PORT_TRS, 0));
        sp_cat(". PETAL " APP_VERSION);
        break;
    default: break;
    }
    sp_cat(". Channel ");                        /* the top bar */
    sp_num(proj.chan + 1u);
    if (proj.clock == CLK_EXT) {
        sp_cat(", external clock");
    } else {
        sp_cat(", tempo ");
        sp_num(proj.tempo);
    }
    sp_cat(ui.playing ? ", playing" : ", stopped");
    if (ui.view == V_SEQ || ui.view == V_SETUP)       /* the status line where it matters (and fits) */
        return;
    if (ui.view != V_SOUND) {
        sp_cat(". Key ");
        sp_cat(NOTE_NAME[proj.root]);
        sp_cat(" ");
        sp_cat(SCALE_NAME_OF(proj.scale));
    }
    if (proj.arp_on && ui.view != V_ARP)
        sp_cat(proj.arp_latch ? ". Arp latched" : ". Arp on");
    if (ui.sustain)
        sp_cat(ui.sus_lock ? ". Sustain locked" : ". Sustain on");
}

static uint32_t sp_ctx_sig(void)
{
    uint32_t h = hash(2166136261u, ui.view | (uint32_t)fx_cc() << 8);
    if (ui.view == V_PLAY)
        h = hash(h, proj.bank);
    else if (ui.view == V_SEQ)
        h = hash(h, ui.track);
    else if (ui.view == V_SETUP)
        h = hash(h, ui.setup_pg);
    return h;
}
static void sp_snap(void)
{
    int i;
    for (i = 0; i < 4; i++)
        sp.val[i] = (int16_t)(view_knob(i) == K_NONE ? 0 : knob_get(view_knob(i)));
    sp.chan = proj.chan;
    sp.track = hash(hash_s(2166136261u, pc.live_name[4]), pc.live_tflags & LIVE_T_ARM);
    sp.playing = ui.playing;
    sp.sus_lock = ui.sus_lock;
    sp.ble = (uint8_t)plat_ble_connected();
    sp.touch_until = ui.touch_until;
}

static void speak(void)
{
    uint32_t now = plat_ms(), c;
    int where = ann_where(), i, changed = -1, ev = sp.ev;
    if (!ann_on()) {
        sp.started = 0;
        sp_said = 0;
        sp.ev = SE_NONE;
        return;
    }
    sp.ev = SE_NONE;
    if (!sp.started || where) {                       /* everything on the screen */
        sp.started = 1;
        sp.ctx = sp_ctx_sig();
        sp_snap();
        sp_screen(1);
        ann_say(sp_buf, 0, ANN_NOW);
        sp_said = 0;
        return;
    }
    if (sp_said) {                                    /* a button said what it did (and what it changed) */
        sp_said = 0;
        sp_snap();
        return;
    }
    if (ev == SE_PANIC)
        sp.sus_lock = ui.sus_lock;                    /* (all notes off says it: sustain off too) */
    if (ui.playing != sp.playing) {
        sp.playing = ui.playing;
        ann_say(ui.playing ? "Play" : "Stop", 0, proj.clock == CLK_EXT ? 0u : ANN_NOW);   /* from outside: queued */
    }
    if (FM1B_BLE && plat_ble_connected() != sp.ble) {   /* not the user's doing: queued */
        sp.ble = (uint8_t)plat_ble_connected();
        ann_say(sp.ble ? "Computer connected" : "Computer disconnected", 0, 0);
    }
    if (ui.sus_lock != sp.sus_lock) {                 /* locking says SUSTAIN LOCKED itself */
        sp.sus_lock = ui.sus_lock;
        if (!ui.sus_lock)
            ann_say("Sustain unlocked", 0, ANN_NOW);
    }
    c = sp_ctx_sig();
    if (c != sp.ctx) {                                /* a new page: said when it settles */
        sp.ctx = c;
        sp_snap();
        sp_screen(0);
        ann_later(sp_buf, ANN_NOW, 200u, now);
        return;
    }
    if (proj.chan != sp.chan) {                       /* ALGORITHM */
        sp_snap();
        sp_channel();
        ann_later(sp_buf, ANN_NOW, 120u, now);
        return;
    }
    if (hash(hash_s(2166136261u, pc.live_name[4]), pc.live_tflags & LIVE_T_ARM) != sp.track && pc.live_name[4][0]) {   /* PRESETS: Live's track */
        sp_snap();
        sp_track();
        ann_later(sp_buf, ANN_NOW, 120u, now);
        return;
    }
    for (i = 0; i < 4; i++) {                         /* a knob turning */
        int k = view_knob(i), v = k == K_NONE ? 0 : knob_get(k);
        if (v != sp.val[i] && changed < 0)
            changed = i;
    }
    if (changed < 0 && ui.touch_until != sp.touch_until && ui.touched >= 0 && view_knob(ui.touched) != K_NONE)
        changed = ui.touched;                         /* turned, but at its end (or Tempo on an outside clock) */
    if (changed >= 0) {
        sp_snap();
        sp_n = 0;
        sp_knob(view_knob(changed));
        ann_later(sp_buf, ANN_NOW, 120u, now);
        return;
    }
    switch (ev) {                                     /* the keys */
    case SE_STEP:
        sp_n = 0;
        sp_cat("Step ");
        sp_num(sp.ev_arg + 1u);
        sp_cat(sp.ev_on ? " on" : " off");
        ann_say(sp_buf, 0, ANN_NOW);
        break;
    case SE_STEP_OUT:
        sp_n = 0;
        sp_cat("Step ");
        sp_num(sp.ev_arg + 1u);
        sp_cat(" not set: track ");
        sp_num(ui.track + 1u);
        sp_cat(" has ");
        sp_num(trk()->steps);
        sp_cat(" steps");
        ann_say(sp_buf, 0, ANN_NOW | ANN_KEEP);
        break;
    case SE_MUTE:
        sp_n = 0;
        sp_cat("Track ");
        sp_num(sp.ev_arg + 1u);
        sp_cat(sp.ev_on ? " muted" : " unmuted");
        ann_say(sp_buf, 0, ANN_NOW);
        break;
    case SE_PANIC: ann_say("All notes off", 0, ANN_NOW); break;
    default: break;
    }
}

#ifdef PLAT_HOST
/* every page, knob value, chord and message as a screen reader gets them (the "speakdump" command):
 * KIND <tab> the text sent (fm1-reader/tools/audit.mjs puts it in words with web/words/ and checks it) */
static void sp_print(const char *kind, const char *t) { printf("%s\t%s\n", kind, t); }
static void sp_dump_page(void)
{
    project_t keep = proj;
    int i, x, lo, hi;
    sp_screen(0);
    sp_print("SCREEN", sp_buf);
    sp_screen(1);
    sp_print("WHERE", sp_buf);
    for (i = 0; i < 4; i++) {
        int k = view_knob(i);
        if (k == K_NONE)
            continue;
        knob_range(k, &lo, &hi);
        for (x = lo; x <= hi; x++) {
            knob_set(k, x);
            sp_n = 0;
            sp_knob(k);
            sp_print("KNOB", sp_buf);
        }
        proj = keep;
        touch_apply();
    }
}
static void speak_dump(void)
{
    static const char *const MSG[][2] = {{"LOWEST KEY", "F#3"}, {"LOWEST KEY", "C0"}, {"SUSTAIN", "LOCKED"},
                                         {"SAVED", 0}, {"BLUETOOTH", "STARTING"}, {"BLUETOOTH OFF", "AFTER A CRASH"},
                                         {"BLUETOOTH", "ON"}, {"BLUETOOTH", "OFF"}};
    static uint8_t keep_ui[sizeof ui];
    project_t keep = proj;
    int v, q, x, i;
    memcpy(keep_ui, &ui, sizeof ui);
    for (v = 0; v < NVIEWS; v++) {                    /* every page (Play: each bank, and FX held; Sequencer:
                                                       * each track, on channel 10 and on another) */
        ui.view = (uint8_t)v;
        for (q = 0; q < (v == V_PLAY ? 2 * NBANKS : v == V_SEQ ? 2 * NTRACKS : v == V_SETUP ? SETUP_PAGES : 1); q++) {
            ui.btn = 0;
            ui.setup_pg = (uint8_t)(v == V_SETUP ? q : 0);
            if (v == V_PLAY) {
                proj.bank = (uint8_t)(q % NBANKS);
                ui.btn = q >= NBANKS ? 1u << B_FX : 0u;
                ui.fx_used = 1;
            } else if (v == V_SEQ) {
                ui.track = (uint8_t)(q % NTRACKS);
                proj.seq_ch = (uint8_t)(q < NTRACKS ? 9 : 0);
            }
            sp_dump_page();
            proj = keep;
        }
    }
    ui.btn = 0;
    ui.view = V_PLAY;                                 /* WHERE in other states */
    for (x = 0; x < 8; x++) {
        proj.chan = (uint8_t)(x & 2 ? 9 : 0);
        proj.clock = (uint8_t)(x & 4 ? CLK_EXT : CLK_INT_OUT);
        proj.arp_on = (uint8_t)(x & 1);
        proj.arp_latch = (uint8_t)(x >> 1 & 1);
        ui.playing = (uint8_t)(x >> 2 & 1);
        ui.sustain = (uint8_t)(x >> 1 & 1);
        ui.sus_lock = (uint8_t)(x & 1);
        sp_screen(1);
        sp_print("WHERE", sp_buf);
        sp_n = 0;
        sp_knob(K_TEMPO);
        sp_print("KNOB", sp_buf);
    }
    proj = keep;
    ui.playing = ui.sustain = ui.sus_lock = 0;
    ui.view = V_SCALE;
    for (x = 0; x < NSCALES; x++)
        for (i = 0; i < 12; i++) {
            proj.scale = (uint8_t)x;
            proj.root = (uint8_t)i;
            sp_screen(1);
            sp_print("WHERE", sp_buf);
        }
    proj = keep;
    ui.view = V_SEQ;                                  /* the steps: none, all, muted */
    for (x = 0; x < 3; x++) {
        proj.trk[0].pat = x == 1 ? 0xFFFFu : 0u;
        proj.trk[1].mute = proj.trk[3].mute = (uint8_t)(x == 2);
        sp_screen(1);
        sp_print("WHERE", sp_buf);
    }
    proj = keep;
    ui.view = V_SETUP;                                /* the Touch page: off, on with a velocity */
    ui.setup_pg = 1;
    for (x = 0; x < 2; x++) {
        proj.touch = (uint8_t)x;
        touch_apply();
        ui.last_vel = 87;
        sp_screen(1);
        sp_print("WHERE", sp_buf);
    }
    proj = keep;
    touch_apply();
    for (x = 0; x < 16; x++) {                        /* ALGORITHM: the channel */
        proj.chan = (uint8_t)x;
        sp_channel();
        sp_print("VALUE", sp_buf);
    }
    proj = keep;
    ui.view = V_SOUND;
    sp_screen(1);
    sp_print("WHERE", sp_buf);
    for (i = 0; i < (int)(sizeof MSG / sizeof MSG[0]); i++) {
        msg_text(MSG[i][0], MSG[i][1], sp_buf);
        sp_print("MSG", sp_buf);
    }
    msg_text("NOT SAVED", "FLASH ERROR", sp_buf);
    sp_print("WARN", sp_buf);
    sp_print("WARN", "Step 13 not set: track 4 has 12 steps");
    {
        static const char *const SAID[] = {"Play", "Stop", "Computer connected", "Computer disconnected",
                                           "Sustain unlocked", "All notes off", "Step 5 on", "Step 5 off",
                                           "Track 2 muted", "Track 2 unmuted"};
        for (i = 0; i < (int)(sizeof SAID / sizeof SAID[0]); i++)
            sp_print("MSG", SAID[i]);
    }
    proj = keep;
    memcpy(&ui, keep_ui, sizeof ui);
    touch_apply();
}
#endif

void ui_init(void)
{
    memset(&ui, 0, sizeof ui);
    ui.touched = -1;
    ui.hold_b = -1;
    ui.master_sent = -1;
    ui.master_raw = (int32_t)plat_master();
    lcd_fill(0, 0, 240, 240, K_BG);
    touch_on(0);
    touch_apply();                       /* Touch as saved */
    pc_init();                           /* PETAL: the chord engine (a second start ends what sounds first) */
}

static void dev_scan(void);
void ui_frame(void)
{
    input();
    dev_scan();
    autosave();
    draw_header();
    plat_yield();
    draw_main();
    plat_yield();
    draw_status();
    draw_knobs();
    leds();
    speak();                             /* a screen reader: what changed (announce.c) */
    ann_tick(plat_ms());
    ui.frame++;
}

/* the Bluetooth page scans for devices while it is up (fm1-base's lib/btdev); a device connected, given up or lost
 * is said */
static void dev_scan(void)
{
    int ev;
    btdev_page(ui.view == V_SETUP && ui.setup_pg == 2 && !proj.ble_off);
    while ((ev = btdev_event()) != BTDEV_NONE)
        if (ev == BTDEV_CONNECTED || ev == BTDEV_NO_ANSWER || ev == BTDEV_LOST)
            say(btdev_word(ev), btdev_name());
        else if ((ev == BTDEV_COMPUTER || ev == BTDEV_COMPUTER_GONE) && !proj.ble_off)   /* (not switching off) */
            say_as("COMPUTER", ev == BTDEV_COMPUTER ? "CONNECTED" : "DISCONNECTED", 0);
}
void ui_input_only(void)
{
    input();
    dev_scan();
}
