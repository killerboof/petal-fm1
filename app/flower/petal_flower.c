/* SPDX-License-Identifier: GPL-3.0-only
 * PETAL 0.4: the FM-1's keys on CoralFlower's chord model (cf_chord.c, cf_theory.c: FicusFicusov/CoralFlower, GPL-3.0)
 * as MIDI only. One way to make a chord: the chord buttons each hold a form (CoralFlower's: a type, added degrees, an
 * inversion or Auto, a bass degree), and PETAL adds to each button its own voicing style and octave. Held buttons
 * merge (CoralFlower's rule); the Lock algorithms latch them. Roots: the scale's notes (Top) or the keys (Side).
 * Out: the chord on the chord channel, the bass on its own, the keys pressed on a third; an arpeggiator or a strum
 * (CoralFlower's nine modes) on the 1 kHz tick. Every note is counted per channel: never doubled, never left on.
 * Included into ui.c (the unity build): uses its proj, send(), pkt3(), say(), mark_dirty(), put_s() and plat_*. */
#include "cf_chord.h"

#define PC_NSLOT CF_TOP_NBTN             /* buttons: 11 (Top) or 7 (Side) */
enum { PC_NONE, PC_ROOT, PC_MOD, PC_LOCK };
typedef struct { uint8_t role, arg; } pc_role_t;   /* arg: a root's note at octave 0 / a button's index */

/* PETAL's voicing styles, after the form's inversion (the inversion picks the lowest note, the style spreads it) */
enum { PV_CLOSE, PV_DROP2, PV_DROP3, PV_DROP24, PV_SPREAD, PV_OPEN, PV_WIDE, PV_COUNT };
static const char *const PV_NAME[PV_COUNT] = {"Close", "Drop 2", "Drop 3", "Drop 2+4", "Spread", "Open", "Wide"};
/* the arpeggiator / strum (CoralFlower's modes) */
enum { PA_OFF, PA_UP, PA_DOWN, PA_INC, PA_EXC, PA_RAND, PA_ORDER, PA_REPEAT, PA_STRUM_UP, PA_STRUM_DOWN, PA_COUNT };
static const char *const PA_NAME[PA_COUNT] = {"Off", "Up", "Down", "Up-down", "Up-down 2", "Random", "Order", "Repeat",
                                              "Strum up", "Strum down"};
#define PA_STRUM(m) ((m) >= PA_STRUM_UP)
static const uint8_t PA_UNITS[] = {96, 48, 24, 16, 12, 8, 6, 4, 3};   /* a step in 1/24 beat (CoralFlower's RATE) */
static const char *const PA_RATE_NAME[] = {"1/1", "1/2", "1/4", "1/4T", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
#define PA_NRATES 9
#define PA_MAX 48

static cf_chord_t pcf;                   /* CoralFlower's chord model: all of the chord's state */
static struct {
    uint8_t cnt[3][128];                 /* notes on: chord, bass, keys streams (each its channel at the time) */
    uint8_t chn[3][128];                 /* .. the channel each went out on */
    uint8_t cur[CF_MAX_NOTES], ncur;     /* the chord notes sounding (or given to the arpeggiator) */
    int16_t bass;                        /* the bass note sounding, -1 */
    uint8_t vel;                         /* the last root's velocity */
    uint8_t sel;                         /* the button edited: the last pressed */
    uint32_t serial;
    /* the strum: notes waiting, one every strum_ms */
    uint8_t sq[CF_MAX_NOTES], nsq;
    uint32_t sq_t;
    /* the arpeggiator */
    uint8_t pool[PA_MAX], npool, latched, anote;
    uint32_t aidx, at, aoff;
    uint32_t rnd;
    uint16_t last_tempo, bpm;
    /* the Live link (the PETAL Remote Script) */
    char live_name[20][17];            /* 0..3 the knobs' names, 4 track, 5 device, 6 scene, 7..10 the knobs' values,
                                        * 11 the page's title, 12..15 the four tracks shown (MIX, SESSION), 16..19 the
                                        * four scenes shown (SESSION) */
    uint8_t live_cols[4][4];           /* MIX, SESSION: the four tracks' colour (7 bit r g b) and flags (LIVE_T_*, 16:
                                        * selected) */
    uint8_t live_grid[16][4];          /* SESSION: the cells (column x 4 + row): colour and state (LIVE_C_*) */
    uint8_t live_sel;                  /* SESSION: the selected cell (column x 4 + row), 255 none */
    uint16_t live_bar, live_tempo10, live_tcol;   /* Live's song position (bar), tempo x 10, track color (RGB565) */
    uint8_t live_beat, live_pos, live_tflags;     /* live_pos: a position came; live_tflags: LIVE_T_* */
    uint8_t live_ver, live_state, live_warned;    /* the Remote Script's protocol (0: none said), LIVE_S_*, told once */
    uint8_t live_none;                            /* no Remote Script answered LIVE_NONE_MS after hello (told once) */
    uint8_t hello_pending;                        /* hello sent, the script's protocol not back yet */
    uint8_t hellos;                               /* (hellos sent: the tests count them) */
    uint32_t hello_t;
    uint8_t hello_retry;                          /* (hellos again while Live talks but its version never came) */
    uint8_t live_val[4], live_seen, live_root, live_scale, live_page;
    uint32_t live_hold[4];             /* a knob turned here: Live's echo of it is ignored until then (ms) */
    uint32_t session;
    uint8_t held_mod;                    /* (the screens: the buttons physically down, bit = index) */
    uint8_t show_sel;                    /* the chord editor is showing: the button edited lights */
} pc;
static uint8_t pc_started;

/* ---- the keys */
static int pc_nslots(void) { return proj.cf.algo <= CF_ALG_TOP_LOCK ? CF_TOP_NBTN : CF_SIDE_NBTN; }
static cf_form_t *pc_form(int b) { return proj.cf.algo <= CF_ALG_TOP_LOCK ? &proj.cf.top[b] : &proj.cf.side[b]; }
static uint8_t *pc_vstyle(int b) { return proj.cf.algo <= CF_ALG_TOP_LOCK ? &proj.vs_top[b] : &proj.vs_side[b]; }
static int8_t *pc_voct(int b) { return proj.cf.algo <= CF_ALG_TOP_LOCK ? &proj.vo_top[b] : &proj.vo_side[b]; }
static int pc_locking(void) { return proj.cf.algo == CF_ALG_TOP_LOCK || proj.cf.algo == CF_ALG_SIDE_LOCK; }
static pc_role_t pc_role(int k)
{
    pc_role_t r = {PC_NONE, 0};
    int idx = 0, role = cf_key_role(proj.cf.algo, k, &idx);
    if (role == CF_ROLE_BUTTON) {
        r.role = PC_MOD;
        r.arg = (uint8_t)idx;
    } else if (role == CF_ROLE_ROOT) {
        int n = cf_key_root_note(&proj.cf, k);
        r.role = PC_ROOT;
        r.arg = (uint8_t)(n < 0 ? 0 : n > 127 ? 127 : n);
    }
    return r;
}

/* ---- out: every note counted per stream and note (a second on of the same note is a count, not a message) */
enum { PS_CHORD, PS_BASS, PS_KEYS };
static int pc_chan(int s) { return s == PS_CHORD ? proj.chan : s == PS_BASS ? proj.bass_ch : proj.raw_ch - 1; }
static void pc_note(int s, int n, int on, uint8_t vel)
{
    if (n < 0 || n > 127) return;
    if (on) {
        int ch = pc_chan(s);
        if (ch < 0) return;
        if (!pc.cnt[s][n]++) {
            pc.chn[s][n] = (uint8_t)ch;
            send(pkt3(0x90u | (uint32_t)ch, (uint32_t)n, vel ? vel : 1u), TO_USB | TO_BLE);
        }
    } else if (pc.cnt[s][n] && !--pc.cnt[s][n]) {
        send(pkt3(0x80u | pc.chn[s][n], (uint32_t)n, 0), TO_USB | TO_BLE);
    }
}
static void pc_stream_off(int s)
{
    int n;
    for (n = 0; n < 128; n++)
        if (pc.cnt[s][n]) {
            pc.cnt[s][n] = 1;
            pc_note(s, n, 0, 0);
        }
}

/* ---- the voicing styles (sorted low to high; a note that would leave 0..127 stays) */
static void pv_sort(uint8_t *a, int n)
{
    int i, j;
    for (i = 1; i < n; i++)
        for (j = i; j > 0 && a[j - 1] > a[j]; j--) { uint8_t t = a[j]; a[j] = a[j - 1]; a[j - 1] = t; }
}
static void pv_move(uint8_t *x, int d) { int t = (int)*x + d; if (t >= 0 && t <= 127) *x = (uint8_t)t; }
static int pv_apply(uint8_t *nt, int n, int style)
{
    int i;
    if (n < 3 || !style) return n;
    pv_sort(nt, n);
    switch (style) {
    case PV_DROP2: pv_move(&nt[n - 2], -12); break;
    case PV_DROP3: pv_move(&nt[n >= 4 ? n - 3 : n - 2], -12); break;
    case PV_DROP24: pv_move(&nt[n - 2], -12); if (n >= 4) pv_move(&nt[n - 4], -12); break;
    case PV_SPREAD: pv_move(&nt[0], -12); break;
    case PV_OPEN: for (i = 1; i < n; i += 2) pv_move(&nt[i], 12); break;
    case PV_WIDE: pv_move(&nt[0], -12); pv_move(&nt[n - 1], 12); break;
    default: break;
    }
    pv_sort(nt, n);
    for (i = 1; i < n; i++)
        if (nt[i] == nt[i - 1]) pv_move(&nt[i], 12);
    pv_sort(nt, n);
    for (i = 1; i < n; i++)                  /* (still doubled at the edge of the range: dropped) */
        if (nt[i] == nt[i - 1]) {            /* (no memmove on the FM-1) */
            int k;
            for (k = i; k < n - 1; k++) nt[k] = nt[k + 1];
            n--;
            i--;
        }
    return n;
}

/* the button whose voicing applies: the latest-pressed of the buttons the chord is built from */
static int pc_lead_button(void)
{
    int b, best = -1;
    uint16_t m = pcf.out.buttons;
    for (b = 0; b < pc_nslots(); b++)
        if ((m >> b & 1u) && (best < 0 || (int32_t)(pcf.stamp[b] - pcf.stamp[best]) > 0)) best = b;
    return best;
}

/* the notes the chord asks for now: CoralFlower's, then the lead button's octave and style */
static int pc_target(uint8_t *nt)
{
    int n = 0, i, b;
    if (!pcf.out.sounding) return 0;
    for (i = 0; i < pcf.out.n && i < CF_MAX_NOTES; i++) nt[n++] = pcf.out.note[i];
    b = pc_lead_button();
    if (b >= 0 && !pcf.out.single) {
        int d = 12 * *pc_voct(b);
        for (i = 0; i < n; i++) { int t = nt[i] + d; nt[i] = (uint8_t)(t < 0 ? 0 : t > 127 ? 127 : t); }
        n = pv_apply(nt, n, *pc_vstyle(b));
    }
    return n;
}
static int pc_bass_note(void)
{
    int pcl;
    if (!proj.bass_mode || !pcf.out.sounding || (pcf.out.single && proj.bass_mode < 2)) return -1;
    pcl = pcf.out.bass_pc >= 0 ? pcf.out.bass_pc : pcf.out.root_pc;
    return 36 + 12 * proj.bass_oct + pcl;      /* C2 .. B2 at octave 0 */
}

/* ---- the arpeggiator's pattern from the chord: its notes over 1..4 octaves, in the mode's order */
static int pc_arp_mode(void)
{
    int m = proj.pf_mode;
    if (proj.rec_tight && PA_STRUM(m)) return PA_OFF;     /* Record tight: a strum plays as a chord */
    return m;
}
static void pc_arp_pool(const uint8_t *nt, int n)
{
    int o, i, k = 0;
    for (o = 0; o < proj.pf_oct && k < PA_MAX; o++)
        for (i = 0; i < n && k < PA_MAX; i++) {
            int t = nt[i] + 12 * o;
            if (t <= 127) pc.pool[k++] = (uint8_t)t;
        }
    pc.npool = (uint8_t)k;
}
static int pc_arp_pick(uint32_t idx)
{
    int n = pc.npool, p;
    if (!n) return -1;
    switch (pc_arp_mode()) {
    case PA_DOWN: return pc.pool[n - 1 - (int)(idx % (uint32_t)n)];
    case PA_INC: p = n > 1 ? (int)(idx % (uint32_t)(2 * n)) : 0; return pc.pool[p < n ? p : 2 * n - 1 - p];
    case PA_EXC: p = n > 1 ? (int)(idx % (uint32_t)(2 * n - 2)) : 0; return pc.pool[p < n ? p : 2 * n - 2 - p];
    case PA_RAND: pc.rnd = pc.rnd * 1103515245u + 12345u; return pc.pool[(pc.rnd >> 16) % (uint32_t)n];
    case PA_REPEAT: return pc.pool[(idx / 2u) % (uint32_t)n];
    case PA_ORDER: case PA_UP: default: return pc.pool[idx % (uint32_t)n];
    }
}
static uint32_t pc_step_ms(void)        /* a step at the tempo heard (Live's) or the Setup tempo */
{
    uint32_t bpm = pc.bpm ? pc.bpm : 96u;
    return (60000u * PA_UNITS[proj.pf_rate] + bpm * 12u) / (bpm * 24u);
}

/* ---- the chord changed: the notes follow (main loop, under the lock) */
static void pc_render(void)
{
    uint8_t nt[CF_MAX_NOTES];
    int n = pc_target(nt), i, j, mode = pc_arp_mode(), bn = pc_bass_note();
    uint8_t vel = pc.vel ? pc.vel : 100u;
    if (mode != PA_OFF && !PA_STRUM(mode)) {   /* the arpeggiator: the chord becomes its pattern */
        for (i = 0; i < pc.ncur; i++) pc_note(PS_CHORD, pc.cur[i], 0, 0);   /* (direct notes from before) */
        pc.ncur = 0;
        if (n) {
            int start = !pc.npool || pc.latched;
            pc_arp_pool(nt, n);
            pc.latched = 0;
            if (start) { pc.aidx = 0; pc.at = plat_ms(); }
        } else if (proj.pf_latch && pc.npool) {
            pc.latched = 1;                      /* the keys up: the pattern goes on */
        } else {
            pc.npool = 0;
            if (pc.anote) { pc_note(PS_CHORD, pc.anote - 1, 0, 0); pc.anote = 0; }
        }
    } else {
        if (pc.npool || pc.anote) {              /* the arpeggiator went off */
            if (pc.anote) pc_note(PS_CHORD, pc.anote - 1, 0, 0);
            pc.anote = 0;
            pc.npool = 0;
        }
        for (i = 0; i < pc.ncur; i++) {          /* notes leaving: off (a strum's waiting ones: never sent) */
            for (j = 0; j < n && nt[j] != pc.cur[i]; j++)
                ;
            if (j == n) {
                int k, q = 0;
                for (k = 0; k < pc.nsq; k++) if (pc.sq[k] == pc.cur[i]) q = 1;
                if (q) {
                    int w = 0;
                    for (k = 0; k < pc.nsq; k++) if (pc.sq[k] != pc.cur[i]) pc.sq[w++] = pc.sq[k];
                    pc.nsq = (uint8_t)w;
                } else {
                    pc_note(PS_CHORD, pc.cur[i], 0, 0);
                }
            }
        }
        for (i = 0; i < n; i++) {                /* notes coming: on, or into the strum */
            for (j = 0; j < pc.ncur && pc.cur[j] != nt[i]; j++)
                ;
            if (j < pc.ncur) continue;
            if (PA_STRUM(mode)) {
                if (!pc.nsq) pc.sq_t = plat_ms();
                pc.sq[pc.nsq++] = nt[i];
            } else {
                pc_note(PS_CHORD, nt[i], 1, vel);
            }
        }
        if (PA_STRUM(mode) && mode == PA_STRUM_DOWN)   /* high to low */
            for (i = 0; i < pc.nsq / 2; i++) { uint8_t t = pc.sq[i]; pc.sq[i] = pc.sq[pc.nsq - 1 - i]; pc.sq[pc.nsq - 1 - i] = t; }
        memcpy(pc.cur, nt, (unsigned)n);
        pc.ncur = (uint8_t)n;
    }
    if (bn != pc.bass) {                         /* the bass: under every chord, on its channel */
        if (pc.bass >= 0) pc_note(PS_BASS, pc.bass, 0, 0);
        if (bn >= 0) pc_note(PS_BASS, bn, 1, vel);
        pc.bass = (int16_t)bn;
    }
    pc.serial = pcf.out.serial;
}

/* the tick (1 kHz, in the timer interrupt): the strum's next note, the arpeggiator's steps */
static void pc_tick(uint32_t now)
{
    if (!pc_started) return;
    while (pc.nsq && (int32_t)(now - pc.sq_t) >= 0) {
        int k;
        pc_note(PS_CHORD, pc.sq[0], 1, pc.vel ? pc.vel : 100u);
        for (k = 1; k < pc.nsq; k++) pc.sq[k - 1] = pc.sq[k];
        pc.nsq--;
        pc.sq_t += proj.strum_ms;
    }
    if (pc.npool && pc_arp_mode() != PA_OFF && !PA_STRUM(pc_arp_mode())) {
        uint32_t step = pc_step_ms();
        if (pc.anote && (int32_t)(now - pc.aoff) >= 0) { pc_note(PS_CHORD, pc.anote - 1, 0, 0); pc.anote = 0; }
        if ((int32_t)(now - pc.at) >= 0) {
            int nn = pc_arp_pick(pc.aidx++);
            if (pc.anote) pc_note(PS_CHORD, pc.anote - 1, 0, 0);
            pc.anote = 0;
            if (nn >= 0) {
                pc_note(PS_CHORD, nn, 1, pc.vel ? pc.vel : 100u);
                pc.anote = (uint8_t)(nn + 1);
                pc.aoff = now + (step * proj.pf_gate + 50u) / 100u;
            }
            pc.at += step;
            if ((int32_t)(now - pc.at) > (int32_t)step) pc.at = now + step;   /* (fell behind: catch up) */
        }
    }
}

/* ---- settings in */
static void pc_apply(void)
{
    uint32_t f = plat_lock();
    proj.cf.tonic = (uint8_t)(proj.root % 12u);
    proj.cf.scale = proj.scale;
    proj.cf.octave = (int8_t)(proj.octave + 1);   /* PETAL: the keys at their printed pitch (CoralFlower's are an octave down) */
    cf_chord_config(&pcf, &proj.cf);
    pc_render();
    plat_unlock(f);
}
static void pc_init(void)
{
    uint32_t f = plat_lock();
    if (pc_started) { pc_stream_off(PS_CHORD); pc_stream_off(PS_BASS); pc_stream_off(PS_KEYS); }
    pc_started = 0;
    plat_unlock(f);
    memset(&pc, 0, sizeof pc);
    pc.bass = -1;
    pc.rnd = plat_ms() | 1u;
    proj.cf.tonic = (uint8_t)(proj.root % 12u);
    proj.cf.scale = proj.scale;
    proj.cf.octave = (int8_t)(proj.octave + 1);   /* PETAL: the keys at their printed pitch (CoralFlower's are an octave down) */
    cf_chord_init(&pcf, &proj.cf);
    pc_started = 1;
}

/* ---- the keys (main loop) */
static void pc_key(int k, uint32_t vel, int down)
{
    pc_role_t r = pc_role(k);
    uint32_t f;
    if (r.role == PC_NONE) return;
    f = plat_lock();
    if (r.role == PC_ROOT) {
        int kn = 53 + k + 12 * proj.octave;      /* the key as pressed, on the keys channel */
        if (down) pc.vel = (uint8_t)(vel < 1u ? 1u : vel > 127u ? 127u : vel);
        if (proj.raw_ch) pc_note(PS_KEYS, kn, down, pc.vel);
    } else {
        if (down) { pc.sel = r.arg; pc.held_mod |= (uint8_t)(1u << r.arg); }
        else pc.held_mod &= (uint8_t)~(1u << r.arg);
    }
    if (cf_chord_key(&pcf, k, down) || pcf.out.serial != pc.serial)
        pc_render();
    plat_unlock(f);
}
static void pc_lock_toggle(void)        /* LFO tap: the Lock algorithm and back (the buttons let go) */
{
    static const uint8_t SW[CF_NALGS] = {CF_ALG_TOP_LOCK, CF_ALG_TOP, CF_ALG_SIDE_LOCK, CF_ALG_SIDE};
    proj.cf.algo = SW[proj.cf.algo % CF_NALGS];
    proj.lock = (uint8_t)pc_locking();
    pc_apply();
}
static void pc_all_off(void)             /* every key let go, every note ended; the latched buttons stay latched */
{
    uint32_t f = plat_lock();
    uint16_t locked = pcf.locked;
    cf_chord_reset(&pcf);
    pcf.locked = locked;
    cf_chord_config(&pcf, &proj.cf);
    pc.nsq = 0;
    pc.npool = 0;
    pc.latched = 0;
    if (pc.anote) { pc_note(PS_CHORD, pc.anote - 1, 0, 0); pc.anote = 0; }
    pc_stream_off(PS_CHORD);
    pc_stream_off(PS_BASS);
    pc_stream_off(PS_KEYS);
    pc.ncur = 0;
    pc.bass = -1;
    pc.held_mod = 0;
    pc.serial = pcf.out.serial;
    plat_unlock(f);
}
static void pc_pressure(uint32_t p)    /* poly aftertouch on every chord note sounding */
{
    int n;
    for (n = 0; n < 128; n++)
        if (pc.cnt[PS_CHORD][n])
            send(pkt3(0xA0u | pc.chn[PS_CHORD][n], (uint32_t)n, p), TO_USB | TO_BLE);
}
void pc_transport(int start)            /* MIDI Start or PLAY: the arpeggiator from its first step */
{
    uint32_t f;
    if (!start || !pc_started) return;
    f = plat_lock();
    pc.aidx = 0;
    pc.at = plat_ms();
    plat_unlock(f);
}
static void pc_live_poll(void);
static void pc_poll(void)               /* main loop: the tempo */
{
    uint16_t bpm = proj.clock == CLK_EXT && engine_ext_bpm() ? engine_ext_bpm() : proj.tempo;
    if (bpm != pc.bpm) {
        uint32_t f = plat_lock();
        pc.bpm = bpm;
        plat_unlock(f);
    }
}
static int pc_perform_pos(void)         /* the arpeggiator's note, as an index into the chord shown (-1 none) */
{
    int i;
    if (!pc.anote) return -1;
    for (i = 0; i < pc.ncur || i < pc.npool; i++)
        if (i < pc.npool && pc.pool[i] == pc.anote - 1) return i % (pcf.out.n ? pcf.out.n : 1);
    return -1;
}

/* ---- the lights: buttons at mid, lit when part of the chord (held or latched); HOLD lit when on; the tonic dim */
static uint32_t pc_lights(uint32_t *mid, uint32_t *dim)
{
    uint32_t lit = 0, m = 0, d = 0;
    int k;
    for (k = 0; k < 27; k++) {
        int idx = 0, role = cf_key_role(proj.cf.algo, k, &idx);
        if (role == CF_ROLE_BUTTON) {
            if ((pcf.out.buttons >> idx & 1u) || (pc.held_mod >> idx & 1u) || (cf_is_off(&proj.cf, idx) && pcf.out.hold))
                lit |= 1u << k;
            else
                m |= 1u << k;
        } else if (role == CF_ROLE_ROOT) {
            int n = cf_key_root_note(&proj.cf, k);
            if (n >= 0 && (n - proj.root + 1200) % 12 == 0) d |= 1u << k;
        }
    }
    if (pc.show_sel)                     /* the chord editor: the button edited lit (CoralFlower's SEL) */
        for (k = 0; k < 27; k++) {
            int idx = 0;
            if (cf_key_role(proj.cf.algo, k, &idx) == CF_ROLE_BUTTON && idx == pc.sel) { lit |= 1u << k; m &= ~(1u << k); }
        }
    *mid = m;
    *dim = d;
    return lit;
}

/* ---- the screen's chord */
typedef struct {
    uint8_t valid, sounding;
    char root[3], qual[14], sup[2], numeral[8];
    uint8_t n;
    char note[CF_MAX_NOTES][5];
    uint8_t ext[CF_MAX_NOTES], note_pc[CF_MAX_NOTES];
    char voicing[40];
    uint16_t pcs;
    uint8_t root_pc;
    int8_t bass;
    uint16_t scale;
} pc_disp_t;
static void pc_form_text(char *b, int btn)   /* "B4 m7  Auto  Drop 2" */
{
    char lb[8];
    const cf_form_t *fm = pc_form(btn);
    int inv = fm->inv, i;
    cf_form_label(fm, lb);
    for (i = 0; lb[i]; i++) if ((uint8_t)lb[i] >= 0x10u && (uint8_t)lb[i] <= 0x19u) lb[i] = (char)('0' + lb[i] - 0x10);
    b = put_s(put_u(put_s(b, "B"), (uint32_t)btn + 1u), " ");
    if (cf_is_off(&proj.cf, btn)) { put_s(b, "HOLD"); return; }
    b = put_s(put_s(b, lb[0] ? lb : "-"), "  ");
    b = inv == CF_INV_AUTO ? put_s(b, "Auto") : put_u(put_s(b, "inv "), (uint32_t)inv);
    put_s(put_s(b, "  "), PV_NAME[*pc_vstyle(btn) % PV_COUNT]);
}
static void pc_display(pc_disp_t *d)
{
    cf_spell_t sp;
    uint8_t nt[CF_MAX_NOTES];
    char nm[16];
    uint32_t f = plat_lock();
    int n = pc_target(nt), i, k, lead = pc_lead_button();
    cf_chord_out_t o = pcf.out;
    int bn = pc.bass;
    plat_unlock(f);
    memset(d, 0, sizeof *d);
    cf_key_spell(proj.root % 12, proj.scale, &sp);
    d->valid = o.sounding || o.n;
    d->sounding = o.sounding;
    d->root_pc = o.root_pc;
    d->bass = (int8_t)bn;
    d->scale = (uint16_t)(CF_SCALES[proj.scale].mask << (proj.root % 12) | CF_SCALES[proj.scale].mask >> (12 - proj.root % 12));
    d->scale &= 0xFFFu;
    if (d->valid) {
        if (o.single) cf_pc_name(o.root_pc, &sp, nm);
        else cf_chord_name(o.root_pc, o.mask, o.bass_pc >= 0 && o.bass_pc != o.root_pc ? o.bass_pc : -1, &sp, nm);
        k = (nm[1] == '#' || nm[1] == 'b') ? 2 : 1;   /* the root, then the rest smaller */
        memcpy(d->root, nm, (unsigned)k);
        put_s(d->qual, nm + k);
        cf_numeral(proj.scale, proj.root % 12, o.root_pc, d->numeral);
    }
    {
        cf_form_t base = o.form;
        uint32_t tri;
        base.add = 0;
        tri = cf_form_mask(&base);
        for (i = 0; i < n; i++) {
            char pn[4];
            int iv = (nt[i] - o.root_pc + 1200) % 12;
            cf_pc_name(nt[i] % 12, &sp, pn);
            put_u(put_s(d->note[i], pn), (uint32_t)(nt[i] / 12 - 1));
            d->note_pc[i] = (uint8_t)(nt[i] % 12);
            d->pcs |= (uint16_t)(1u << (nt[i] % 12));
            d->ext[i] = !o.single && !((tri >> iv & 1u) || (tri >> (iv + 12) & 1u));
        }
        d->n = (uint8_t)n;
    }
    if (lead >= 0) pc_form_text(d->voicing, lead);
    else put_s(d->voicing, o.single ? "Single notes" : "");
}

/* ---- the Live link (the PETAL Remote Script), as in 0.3: F0 7D 50 54 01/02 root lo hi F7 the key both ways (the
 * scale as 12 interval bits), 03 i text a name, 04 hello; the Live bank's controllers on channel 16 */
static const uint8_t PC_SX[4] = {0xF0, 0x7D, 0x50, 0x54};
static uint16_t pc_mask(int scale) { return CF_SCALES[scale].mask; }
static void pc_live_send_key(void)
{
    uint8_t f[9];
    uint16_t m;
    if (!proj.live_link) return;
    m = pc_mask(proj.scale);
    memcpy(f, PC_SX, 4);
    f[4] = 0x01; f[5] = (uint8_t)(proj.root % 12u); f[6] = (uint8_t)(m & 0x7Fu); f[7] = (uint8_t)(m >> 7 & 0x1Fu);
    f[8] = 0xF7;
    pc.live_root = f[5];
    pc.live_scale = proj.scale;
    plat_sysex_send(f, 9);
}
static void pc_live_cc_out(uint32_t cc, uint32_t v);
static void pc_live_hello(void)
{
    uint8_t f[7] = {0xF0, 0x7D, 0x50, 0x54, 0x04, LIVE_PROTO, 0xF7};   /* hello, with the protocol */
    pc.session = plat_usb_session();
    pc.live_ver = pc.live_warned = pc.live_none = 0;
    pc.hello_pending = 1;
    pc.hellos++;
    pc.hello_t = plat_ms();
    if (proj.live_link) {
        plat_sysex_send(f, 7);
        if (ui.live_bank) pc_live_cc_out(LIVE_CC_VIEW, ui.live_bank);   /* (the page shown, for Live's names) */
    }
}
#define LIVE_NONE_MS 4000u               /* this long after hello without a word from Live: no Remote Script */
static int pc_live_missing(void) { return proj.live_link && !pc.live_seen && pc.live_none; }
static void pc_live_poll(void)
{
    if (!proj.live_link) return;
    if (plat_usb_session() != pc.session) {
        pc.session = plat_usb_session();
        if (pc.session) { pc.live_seen = 0; pc.hello_retry = 0; pc_live_hello(); pc_live_send_key(); }
    }
    if (pc.live_root != proj.root || pc.live_scale != proj.scale) pc_live_send_key();
    if (pc.session && !pc.live_seen && !pc.live_none && plat_ms() - pc.hello_t >= LIVE_NONE_MS) {
        pc.live_none = 1;                /* nothing from Live: no Remote Script (or Live closed); said once */
        warn("NO REMOTE SCRIPT", "SEE THE LIVE PAGE");
    }
    /* Live talks but its version never came (the first hello lost while Live was still opening the port after a
       reboot): ask again, a few times, so the pages are the device's own and not the old fixed four */
    if (pc.session && pc.live_seen && !pc.live_ver && pc.hello_retry < 5 && plat_ms() - pc.hello_t >= 2000u) {
        pc.hello_retry++;
        pc_live_hello();
    }
}
int app_sysex(const uint8_t *p, uint32_t n)
{
    if (n < 4 || p[0] != 0x7D || p[1] != 0x50 || p[2] != 0x54) return 0;
    if (!proj.live_link) return 1;
    pc.live_seen = 1;
    if (p[3] == 0x02 && n >= 7) {
        uint16_t m = (uint16_t)(p[5] | (p[6] & 0x1Fu) << 7);
        int s, found = -1;
        for (s = 0; s < CF_NSCALES; s++) if (pc_mask(s) == m) { found = s; break; }
        if (p[4] < 12u && (p[4] != proj.root || (found >= 0 && found != proj.scale))) {
            proj.root = p[4];
            if (found >= 0) proj.scale = (uint8_t)found;
            pc.live_root = proj.root;
            pc.live_scale = proj.scale;
            pc_apply();
            mark_dirty();
            say("KEY FROM LIVE", found >= 0 ? CF_SCALES[found].name : "SCALE NOT IN PETAL");
        }
    } else if (p[3] == 0x05 && n >= 9) {          /* Live's position: bar (14 bit), beat, tempo x 10 (14 bit) */
        pc.live_bar = (uint16_t)(p[4] | p[5] << 7);
        pc.live_beat = p[6];
        pc.live_tempo10 = (uint16_t)(p[7] | p[8] << 7);
        pc.live_pos = 1;
        if (n >= 10) pc.live_state = p[9];          /* (0.7: Live's state) */
    } else if (p[3] == 0x08 && n >= 5) {          /* the Remote Script's protocol */
        if (!pc.hello_pending || pc.live_none)    /* (unasked, or long after hello: a script just started in Live; hello again, so it */
            pc_live_hello();                      /* gets the key, the page and all; its answer clears pending) */
        else
            pc.hello_pending = 0;                 /* the answer to our hello: nothing more (no hello loop) */
        pc.live_ver = p[4];
    } else if (p[3] == 0x07 && n >= 5) {          /* what Live did (Undo, Capture ...): across the top bar */
        char t[21];
        uint32_t i, k = 0;
        for (i = 4; i < n && k < 20u; i++)
            if (p[i] >= 0x20u && p[i] < 0x7Fu) t[k++] = (char)p[i];
        t[k] = 0;
        say("LIVE", t);
    } else if (p[3] == 0x06 && n >= 8) {          /* Live's selected track: color (7 bit r g b), flags */
        pc.live_tcol = (uint16_t)((p[4] >> 2) << 11 | (p[5] >> 1) << 5 | (p[6] >> 2));
        pc.live_tflags = p[7];
    } else if (p[3] == 0x0A && n >= 20) {         /* MIX, SESSION: the four tracks' colours and flags */
        uint32_t i;
        for (i = 0; i < 16u; i++) pc.live_cols[i >> 2][i & 3u] = p[4 + i];
    } else if (p[3] == 0x09 && n >= 69) {         /* SESSION: the selected cell, then 16 cells (r g b state) */
        uint32_t i;
        pc.live_sel = p[4];
        for (i = 0; i < 64u; i++) pc.live_grid[i >> 2][i & 3u] = p[5 + i];
    } else if (p[3] == 0x03 && n >= 5 && p[4] < 20u) {
        uint32_t i, k = 0, max = p[4] >= 7u && p[4] <= 10u ? 10u : 16u;   /* (a value: the knob row's width) */
        for (i = 5; i < n && k < max; i++)
            if (p[i] >= 0x20u && p[i] < 0x7Fu) pc.live_name[p[4]][k++] = (char)p[i];
        pc.live_name[p[4]][k] = 0;
        if (pc.live_ver < LIVE_PROTO && !pc.live_warned) {   /* an older Remote Script: once a session */
            pc.live_warned = 1;
            warn("UPDATE THE", "REMOTE SCRIPT");
        }
    }
    return 1;
}
static void pc_live_cc(uint32_t cc, uint32_t v)
{
    if (proj.live_link && cc == LIVE_CC_PAGE && v < 16u) {   /* Live's page: hello, a new device, a turn answered */
        pc.live_page = (uint8_t)v;
        memset(pc.live_hold, 0, sizeof pc.live_hold);
    }
    if (proj.live_link && cc >= LIVE_CC0 && cc < LIVE_CC0 + 4u) {
        pc.live_seen = 1;
        if ((int32_t)(plat_ms() - pc.live_hold[cc - LIVE_CC0]) >= 0)   /* (not while that knob turns here) */
            pc.live_val[cc - LIVE_CC0] = (uint8_t)v;
    }
}
static void pc_live_cc_out(uint32_t cc, uint32_t v) { send(pkt3(0xB0u | LIVE_CH, cc, v), TO_USB | TO_BLE); }
#define LIVE_HOLD_MS 400u
/* a Live bank knob turned by d: relative to Live (64 + d), so Live's own steps (a switch, a list) never fight
 * the knob; the value shown follows at once and Live's answer takes over LIVE_HOLD_MS after the last turn */
static void pc_live_turn(int i, int d)
{
    int v = pc.live_val[i] + d;
    d = d < -63 ? -63 : d > 63 ? 63 : d;
    if (!d)
        return;
    pc.live_val[i] = (uint8_t)(v < 0 ? 0 : v > 127 ? 127 : v);
    pc.live_hold[i] = plat_ms() + LIVE_HOLD_MS;
    pc_live_cc_out(LIVE_CC0 + (uint32_t)i, (uint32_t)(64 + d));
}
