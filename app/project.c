/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* Ctl settings: one flash object (OBJ_PROJ). Settings of another format, or none, give the defaults.
 * Part of the unity build, after app.h. */
project_t proj;

/* the knob banks: A filter cutoff, resonance, modulation, volume; B attack, release, decay, vibrato;
 * C and D the general-purpose controllers 16-23 */
/* the sequencer: General MIDI drums (kick, snare, closed hat, tom) */
static const uint8_t TRK_DEFAULT[NTRACKS][4] = {{16, 4, 0, 36}, {16, 2, 4, 38}, {16, 8, 0, 42}, {12, 3, 2, 45}};
/* PETAL's knob values per bank */
static const uint8_t VAL_DEFAULT[NBANKS][NKNOBS] = {{90, 18, 0, 100}, {12, 40, 48, 0}, {100, 40, 48, 18}, {28, 0, 12, 18}};

/* hits spread as evenly as possible over steps (the Euclidean rhythm), turned right by rot */
uint16_t euclid(int steps, int hits, int rot)
{
    uint16_t p = 0;
    int i;
    if (steps < 1 || steps > 16)
        return 0;
    if (hits > steps)
        hits = steps;
    for (i = 0; i < steps; i++)
        if ((i * hits) % steps < hits)
            p |= (uint16_t)(1u << ((i + rot) % steps));
    return p;
}

void project_defaults(void)
{
    int b, k;
    memset(&proj, 0, sizeof proj);
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.vel = 100;
    for (b = 0; b < NBANKS; b++)
        for (k = 0; k < NKNOBS; k++) {
            proj.cc[b][k] = PETAL_BANK_CC[b][k];
            proj.val[b][k] = VAL_DEFAULT[b][k];
        }
    proj.scale = 0;                              /* Major, root C */
    proj.tempo = 96;
    proj.arp_rate = RATE_16;
    proj.arp_oct = 1;
    proj.seq_ch = 9;                             /* channel 10 */
    proj.glow = 1;
    proj.touch = 1;                              /* velocity from the keys */
    proj.at_mode = AT_POLY;                      /* and aftertouch, per note */
    cf_chord_defaults(&proj.cf);                 /* CoralFlower's: Top Lock, Quantize Basic, its buttons' forms */
    proj.lock = 1;
    proj.pf_mode = 0;
    proj.pf_rate = 6;                            /* 1/16 */
    proj.pf_oct = 1;
    proj.pf_gate = 50;
    proj.strum_ms = 30;
    proj.bass_mode = 1;                          /* the bass under chords */
    proj.bass_ch = 1;                            /* chord 1, bass 2, drums 10 */
    proj.chord_prog = 0;                         /* no program change: the receiving synth keeps its sound */
    proj.sound = SOUND_OFF;                      /* MIDI only: no internal synth */
    proj.raw_ch = 0;                             /* the keys-pressed channel: off */
    proj.live_link = 0;
    proj.swing = 0;
    {
        int t;
        for (t = 0; t < NTRACKS; t++)
            proj.drum_vel[t] = 100;
    }
    proj.master_cc = 7;                          /* MASTER: the channel volume, sent */
    for (k = 0; k < NTRACKS; k++) {
        track_t *t = &proj.trk[k];
        t->steps = TRK_DEFAULT[k][0];
        t->hits = TRK_DEFAULT[k][1];
        t->rot = TRK_DEFAULT[k][2];
        t->note = TRK_DEFAULT[k][3];
        t->pat = euclid(t->steps, t->hits, t->rot);
    }
    project_clear_seq();
}

/* PETAL: the sequencer starts empty, at every power-on (the tracks keep their drum, length and rotation) */
void project_clear_seq(void)
{
    int k;
    for (k = 0; k < NTRACKS; k++) {
        proj.trk[k].hits = 0;
        proj.trk[k].pat = 0;
    }
}

static int project_valid(void)
{
    int b, k;
    if (proj.magic != PROJ_MAGIC || proj.format != PROJ_FORMAT)
        return 0;
    if (proj.chan > 15u || proj.vel < 1u || proj.vel > 127u || proj.octave < -2 || proj.octave > 2 ||
        proj.program > 127u || proj.bank >= NBANKS || proj.root > 11u || proj.scale >= NSCALES ||
        proj.human > 40u || proj.tempo < 40u || proj.tempo > 240u || proj.clock >= NCLK || proj.arp_on > 1u ||
        proj.arp_mode >= NARP || proj.arp_rate >= NRATE || proj.arp_oct < 1u || proj.arp_oct > 3u ||
        proj.arp_latch > 1u || proj.seq_ch > 15u || proj.master_cc > 119u || proj.glow > 2u ||
        proj.sound >= NSOUND || proj.in_mute > 1u || proj.touch > 1u || proj.at_mode >= NAT ||
        proj.vel_curve < -5 || proj.vel_curve > 5 || proj.at_sens < -5 || proj.at_sens > 5 ||
        proj.cf.algo >= CF_NALGS || proj.cf.quantize > CF_Q_FULL || proj.lock > 1u || proj.bass_mode > 2u ||
        proj.bass_oct < -2 || proj.bass_oct > 2 || proj.bass_ch > 15u || proj.pf_mode >= 10u || proj.pf_rate >= 9u ||
        proj.pf_oct < 1u || proj.pf_oct > 4u || proj.pf_gate < 10u || proj.pf_gate > 100u || proj.strum_ms < 5u ||
        proj.strum_ms > 200u || proj.pf_latch > 1u ||
        proj.raw_ch > 16u || proj.rec_tight > 1u || proj.live_link > 2u || proj.swing > 3u ||
        proj.chord_prog > 128u || proj.bass_prog > 128u)
        return 0;
    for (b = 0; b < NBANKS; b++)
        for (k = 0; k < NKNOBS; k++)
            if (proj.cc[b][k] > 119u || proj.val[b][k] > 127u)
                return 0;
    for (k = 0; k < NTRACKS; k++) {
        const track_t *t = &proj.trk[k];
        if (t->steps < 1u || t->steps > 16u || t->hits > t->steps || t->rot >= t->steps || t->note > 127u ||
            t->mute > 1u)
            return 0;
    }
    for (k = 0; k < NTRACKS; k++)
        if (proj.drum_vel[k] < 1u || proj.drum_vel[k] > 127u)
            return 0;
    for (k = 0; k < CF_TOP_NBTN; k++)            /* the buttons' forms and voicings */
        if (proj.cf.top[k].type >= CF_NTYPES || proj.vs_top[k] >= 7u || proj.vo_top[k] < -2 || proj.vo_top[k] > 2 ||
            (proj.cf.top[k].inv != CF_INV_AUTO && (proj.cf.top[k].inv < 0 || proj.cf.top[k].inv > 3)))
            return 0;
    for (k = 0; k < CF_SIDE_NBTN; k++)
        if (proj.cf.side[k].type >= CF_NTYPES || proj.vs_side[k] >= 7u || proj.vo_side[k] < -2 || proj.vo_side[k] > 2 ||
            (proj.cf.side[k].inv != CF_INV_AUTO && (proj.cf.side[k].inv < 0 || proj.cf.side[k].inv > 3)))
            return 0;
    return 1;
}

int project_load(void)
{
    int n;
    memset(&proj, 0, sizeof proj);
    n = plat_store_load(OBJ_PROJ, &proj, sizeof proj);
    if (n >= 8 && project_valid()) {
        project_clear_seq();
        if (proj.sound == SOUND_KEYS) {          /* an older project's "Keys": on, MIDI in not played */
            proj.sound = SOUND_IN;
            proj.in_mute = 1;
        }
        return 0;
    }
    project_defaults();
    return -1;
}

int project_save(void) { return plat_store_save(OBJ_PROJ, &proj, sizeof proj); }
