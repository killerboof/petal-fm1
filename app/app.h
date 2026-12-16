/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* Ctl app: the settings (everything that is saved), the engine (clock, arpeggiator, sequencer) and its half of the
 * contract with fm1-base (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"
#include <string.h>                      /* memset, memcpy (inc/string.h on the device: no C library) */
#include "petal/petal_core.h"           /* PETAL's tables (the knob banks' controllers, note names) */
#include "flower/cf_chord.h"             /* CoralFlower's chord model (GPL-3.0-only): the chords, scales, forms */

#define APP_NAME "PETAL"
#define APP_TAGLINE "FM-1 Live Controller"
#define APP_BLOCK 256u                   /* the audio block (silent: PETAL is MIDI only) */

/* the store: the settings at 0xFC000 (Felucca's FL_GLOB), the panel calibration at 0xDC000, the Bluetooth stack's
 * syscfg (its address) at 0xDE000 */
enum { OBJ_PROJ, OBJ_PANEL, OBJ_BLE, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u}

/* MIDI routing beside plat.h's ports: Ctl sends through ctl_send (app.c), which also plays the onboard synth */
void ctl_send(uint32_t pkt, uint32_t to);   /* to: TO_USB | TO_BLE (and TO_SYNTH, TO_NOSYNTH); main loop or the tick.
                                          * Ctl's own notes (to USB or BLE) also play the synth */
#define PROJ_MAGIC 0x4C544331u           /* "CTL1" */
#define PROJ_FORMAT 7u                   /* 7: PETAL 0.4.8 (no programs, no synth); older give the defaults */
#define NKNOBS 4
#define NBANKS 4
#define NTRACKS 4
#define NSCALES CF_NSCALES                 /* CoralFlower's 27 (0 Major ... 26 Chromatic) */
#define LIVE_CH 15u                      /* the Live link's controllers: channel 16 */
#define LIVE_CC0 102u                    /* CC 102..105: the Live bank's four knobs: to Live relative (64 + the
                                          * turn), from Live the value 0..127 */
#define LIVE_CC_TRACK 106u               /* relative: 65 next track, 63 the one before */
#define LIVE_CC_SCENE 107u               /* relative: the scene selected */
#define LIVE_CC_LAUNCH 108u              /* 127: launch the scene selected */
#define LIVE_CC_PLAY 109u                /* 127: Live's transport, play / stop */
#define LIVE_CC_REC 110u                 /* 127: Live's Record (arrangement record) on / off */
#define LIVE_CC_ARM 111u                 /* 127: arm the track selected, or disarm it */
#define LIVE_CC_PAGE 112u                /* the Live bank's page 0..3 (the device's parameters 1-4, 5-8, 9-12, 13-16):
                                          * both ways, the FM-1 turning it, Live answering on hello and a new device */
#define LIVE_PAGES 4u
#define LIVE_PROTO 8u                    /* the link's protocol: hello carries it both ways (SysEx 04 ver / 08 ver);
                                          * 8: the MIX and SESSION pages, PRESETS relative on LIVE (65 / 63) */
#define LIVE_CC_VIEW 118u                /* which Live page the FM-1 shows: 0 none, 1 LIVE (device), 2 MIX, 3 SESSION */
#define LIVE_CC_SLOT 119u                /* SESSION: a white key, the grid's cell (column x 4 + row) to launch */
#define LIVE_CC_SKEY 85u                 /* SESSION: a black key: 0..3 launch row, 4..7 stop column, 8 stop all,
                                          * 9 tap tempo, 10 duplicate the selected clip */
#define LIVE_CC_AUTO 86u                 /* 127: Automation Arm on / off (hold EDIT) */
#define LIVE_CC_METRO 87u                /* 127: the metronome on / off (hold GLO) */
#define LIVE_VIEWS 4u
enum { LV_NONE, LV_DEVICE, LV_MIX, LV_SESSION };
enum { LIVE_C_EMPTY, LIVE_C_STOPPED, LIVE_C_PLAYING, LIVE_C_TRIGGERED, LIVE_C_RECORDING, LIVE_C_ARMED };   /* a cell */
#define LIVE_T_SEL 16u                   /* (SysEx 0A's flags: the selected track) */
#define LIVE_CC_UNDO 114u                /* 127: Live's Undo; Live answers with SysEx 07 text (what it did) */
#define LIVE_CC_REDO 115u                /* 127: Redo */
#define LIVE_CC_CAPTURE 116u             /* 127: Capture MIDI */
#define LIVE_CC_SREC 117u                /* Session Record: 1 free length, 2.. 1, 2, 4, 8 bars (proj.rec_len + 1) */
#define LIVE_S_PLAY 1u                   /* Live's state (SysEx 05's last byte): playing, Arrangement Record, */
#define LIVE_S_REC 2u                    /* Session Record, Overdub, the metronome */
#define LIVE_S_SREC 4u
#define LIVE_S_OVERDUB 8u
#define LIVE_S_METRO 16u
#define LIVE_T_MUTE 1u                   /* Live's selected track (SysEx 06's flags): muted, soloed, armed, has a color */
#define LIVE_T_SOLO 2u
#define LIVE_T_ARM 4u
#define LIVE_T_COLOR 8u
#define LIVE_CC_QUANT 113u               /* 127: quantize the clip selected in Live (to Live's Record Quantization, 1/16 if off) */
uint16_t engine_ext_bpm(void);           /* the tempo of the MIDI clock heard (0: none for 1 s) */
void pc_transport(int start);            /* MIDI Start / Stop, or PLAY: the chord engine's grid */

enum { CLK_INT_OUT, CLK_INT, CLK_EXT, NCLK };   /* internal clock sent out / kept in / followed from MIDI in */
enum { AT_OFF, AT_POLY, AT_CHAN, NAT };   /* aftertouch from the keys: none / per note / the channel's */
enum { ARP_UP, ARP_DOWN, ARP_UPDOWN, ARP_RANDOM, ARP_PLAYED, ARP_STRUM, NARP };   /* STRUM: not clocked (ui.c), arp_on 0 */
enum { RATE_4, RATE_8, RATE_8T, RATE_16, RATE_16T, RATE_32, NRATE };

typedef struct {
    uint8_t steps, hits, rot, note;      /* the pattern is regenerated from these when one changes */
    uint16_t pat;                        /* step bits, edited by hand on the Sequencer page */
    uint8_t mute, rsv;
} track_t;

typedef struct {
    uint32_t magic, format;
    uint8_t chan;                        /* MIDI channel 0..15 (shown 1..16) */
    uint8_t vel;                         /* note-on velocity 1..127 */
    int8_t octave;                       /* -3..+3 */
    uint8_t bank;                        /* the knob bank playing, 0..3 (A..D) */
    uint8_t root, scale;                 /* scale 0 = chromatic (the keys as a keyboard) */
    uint8_t human;                       /* velocity spread 0..40 for the arpeggiator and sequencer */
    uint8_t cc[NBANKS][NKNOBS];          /* KNOB 1-4 per bank: controller numbers 0..119 */
    uint8_t val[NBANKS][NKNOBS];         /* and their values 0..127 */
    uint8_t tempo;                       /* 40..240 BPM */
    uint8_t clock;                       /* CLK_* */
    uint8_t arp_on, arp_mode, arp_rate, arp_oct, arp_latch;
    uint8_t seq_ch;                      /* the sequencer's channel 0..15 (drums: 10) */
    uint8_t master_cc;                   /* the MASTER pot: its controller number, 1..119 (7: volume) */
    uint8_t glow;                        /* unlit buttons: 0 off, 1 low, 2 high */
    track_t trk[NTRACKS];
    uint8_t touch;                       /* velocity from the keys: 0 off (every note proj.vel), 1 on */
    uint8_t at_mode;                     /* AT_*: the keys' aftertouch */
    int8_t vel_curve;                    /* -5..+5: the velocity curve, 0 as measured (+ harder to reach 127) */
    int8_t at_sens;                      /* -5..+5: how far a lean goes for full aftertouch, 0 as measured */
    uint8_t ble_off;                     /* Bluetooth switched off (Setup, Bluetooth page); 0, the default: on */
    /* PETAL 0.4 (flower/petal_flower.c, on CoralFlower's chord model) */
    cf_chord_cfg_t cf;                   /* CoralFlower's: the algorithm, Quantize, the buttons' forms (key, scale and
                                          * octave are proj.root, proj.scale, proj.octave, copied in) */
    uint8_t vs_top[CF_TOP_NBTN], vs_side[CF_SIDE_NBTN];   /* each button's voicing style (PETAL's) */
    int8_t vo_top[CF_TOP_NBTN], vo_side[CF_SIDE_NBTN];    /* .. and octave, -2..2 */
    uint8_t lock;                        /* (the Lock algorithm is on: a mirror for the screens) */
    uint8_t bass_mode;                   /* 0 off, 1 under chords, 2 under single notes too */
    int8_t bass_oct;                     /* -2..2 (0: C2..B2) */
    uint8_t bass_ch;                     /* 0..15 */
    uint8_t pf_mode;                     /* the arpeggiator / strum: PA_* (0 off) */
    uint8_t pf_rate;                     /* its step: index into PA_UNITS (1/1 .. 1/32) */
    uint8_t pf_oct;                      /* 1..4 octaves */
    uint8_t pf_gate;                     /* 10..100 % of the step */
    uint8_t strum_ms;                    /* 5..200 ms between a strum's notes */
    uint8_t pf_latch;                    /* the pattern goes on with the keys up */
    /* PETAL 0.3: Ableton Live */
    uint8_t raw_ch;                      /* the keys pressed, as played (ChoralRoot's RAW stream): 0 off, 1..16 */
    uint8_t rec_tight;                   /* Record tight: Strum and Slop play the chord at once (clean takes) */
    uint8_t live_link;                   /* the PETAL Remote Script: key and scale sync, the Live knob bank */
    uint8_t swing;                       /* the drums' off-beat 16ths: 0 straight, 1..3 (58, 67, 75 %) */
    uint8_t drum_vel[NTRACKS];           /* each drum track's velocity 1..127 */
    uint8_t theme;                       /* PETAL 0.6: the screen's colours (ui.c THEMES; 0 Graphite) */
    uint8_t rec_len;                     /* PETAL 0.7: Session Record's length: 0 free, 1..4: 1, 2, 4, 8 bars */
    uint8_t live_pages;                  /* PETAL 0.8: the Live pages after D: 0 LIVE, MIX, SESSION; 1 LIVE, MIX; 2 LIVE */
    uint8_t rsv[6];                      /* room to grow */
} project_t;

extern project_t proj;

void project_defaults(void);
void project_clear_seq(void);             /* PETAL: no steps on any track (every boot) */
int project_load(void);                  /* 0 = loaded; else defaults are in place */
int project_save(void);                  /* 0 = saved and verified */
uint16_t euclid(int steps, int hits, int rot);

/* the engine (engine.c): engine_tick from the platform's 1 kHz timer (an interrupt on the device), the
 * rest from the main loop */
void engine_tick(void);
void engine_midi_clock(uint32_t status); /* F8 FA FB FC from MIDI in (followed when the clock is external) */
void engine_play(int on);                /* PLAY */
void engine_reset_tempo(void);
void arp_press(int note);
void arp_release(int note);
void arp_set(int on);                    /* on / off; off ends the note */
void arp_latch_changed(void);
void engine_mod(int up);                 /* LFO: the mod wheel up (held) or down, over a sixteenth */
void engine_panic(void);                 /* every note the engine has on, off */

void ui_init(void);
void ui_splash(void);                    /* the start screen (app_splash) */
void ui_frame(void);
void ui_input_only(void);
int ui_dirty(void);
void ui_say(const char *a, const char *b);

/* the contract with fm1-base: the platform calls these (app.c) */
void app_init(void);                     /* boot: the settings, then the GM synth */
void app_render(int32_t *lr, uint32_t n, uint32_t gain_q12);   /* audio interrupt: the GM synth */
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);
#define APP_BLE_AT_BOOT (!proj.ble_off)  /* Bluetooth at power-on: as the player left it */
#define APP_TICK                         /* the clock, arpeggiator and sequencer (engine_tick) */
void app_tick(void);
#define APP_SPLASH                       /* the name on paper, underlined */
#define APP_SYSEX                        /* the PETAL Remote Script for Ableton Live (chord/petal_chord.c) */
void app_splash(void);
#define APP_TOUCH                        /* velocity and aftertouch from the keys (fm1-base's lib/touch.h) */
#define APP_BTDEV                        /* the Bluetooth page's devices (fm1-base's lib/btdev.h) */

/* the host simulator (host.c): its checks, commands, a reboot, the screen reader's dump */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
#define APP_HOST_CMD
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d);
#define APP_HOST_REBOOT
void app_host_reboot(void);
#define APP_HOST_SPEAKDUMP
void app_speak_dump(void);
