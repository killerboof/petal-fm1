/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* Ctl in fm1-base's host simulator (host/plat_host.c, which includes app.c and so this): Ctl's checks for "expect",
 * its commands, a reboot and the screen reader's dump. The keys' readings: fm1-base's lib/touch.c.
 *
 * Ctl's checks (PETAL's: layout lock bass_ch keys_voicing vsel key_mode perf_mode kpage vrot vstyle chord_NAME sounding
 * chord_notes bass_notes cr_voices cr_pending type_lit type_backlit root_lit poly_at): voices sound view setup_pg touch last_vel at chan vel octave program synth_program dirty sustain
 * sus_lock playing bank tempo arp scale track patN muteN ccN valN, and clocks_out notes_out notes_on (since the
 * script's last "out"). Its command: fixed (Touch off: the keys at the fixed velocity, no aftertouch; Touch is on
 * by default, and scenarios about the notes tap too quickly to be sensed). */

/* ------------------------------------------------------------ checks --- */
static int out_count(int what)           /* since the script's last "out": 0 clocks, 1 note-ons, 2 notes still on, 3 poly AT */
{
    uint32_t i;
    int n = 0;
    for (i = 0; i < n_out; i++) {
        uint32_t st = (out_pkt[i] >> 8) & 0xFFu, on = (st & 0xF0u) == 0x90u && (out_pkt[i] >> 24);
        if (what == 0)
            n += st == 0xF8u;
        else if (what == 1)
            n += (int)on;
        else if (what == 3)
            n += (st & 0xF0u) == 0xA0u;
        else
            n += on ? 1 : (st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u ? -1 : 0;
    }
    return n;
}

int app_expect(const char *what, int *got)
{
    int g, k;
    if (!strcmp(what, "view"))
        g = ui.view;
    else if (!strcmp(what, "setup_pg"))  /* Setup's pages: 1 = Touch */
        g = ui.setup_pg;
    else if (!strcmp(what, "touch"))     /* the keys are sensed (velocity or aftertouch on) */
        g = touch_live;
    else if (!strcmp(what, "last_vel"))  /* the last velocity sensed */
        g = ui.last_vel;
    else if (!strcmp(what, "at")) {      /* the most aftertouch sent for a held key */
        g = 0;
        for (k = 0; k < NKEYS; k++)
            g = at_sent[k] > g ? at_sent[k] : g;
    } else if (!strcmp(what, "ble_dev"))   /* the Bluetooth MIDI device: BLE_DEV_* (4 connected) */
        g = plat_ble_device();
    else if (!strcmp(what, "ble_off"))
        g = proj.ble_off;
    else if (!strcmp(what, "chan"))
        g = proj.chan;
    else if (!strcmp(what, "vel"))
        g = proj.vel;
    else if (!strcmp(what, "octave"))
        g = proj.octave;
    else if (!strcmp(what, "dirty"))
        g = ui.dirty;
    else if (!strcmp(what, "sustain"))
        g = ui.sustain;
    else if (!strcmp(what, "sus_lock"))
        g = ui.sus_lock;
    else if (!strcmp(what, "playing"))
        g = ui.playing;
    else if (!strcmp(what, "bank"))
        g = proj.bank;
    else if (!strcmp(what, "tempo"))
        g = proj.tempo;
    else if (!strcmp(what, "arp"))
        g = proj.arp_on;
    else if (!strcmp(what, "scale"))
        g = proj.scale;
    else if (!strcmp(what, "track"))
        g = ui.track;
    else if (!strncmp(what, "pat", 3))   /* patN: track N's step bits */
        g = proj.trk[atoi(what + 3) & 3].pat;
    else if (!strncmp(what, "mute", 4))
        g = proj.trk[atoi(what + 4) & 3].mute;
    else if (!strcmp(what, "clocks_out"))
        g = out_count(0);
    else if (!strcmp(what, "notes_out"))
        g = out_count(1);
    else if (!strcmp(what, "notes_on"))
        g = out_count(2);
    else if (!strcmp(what, "poly_at"))  /* poly aftertouch messages sent since the script's last "out" */
        g = out_count(3);
    else if (!strcmp(what, "type_backlit") || !strcmp(what, "type_lit")) {   /* the chord-block keys as the LEDs show
                                                                            * them (after a frame): at mid / lit */
        uint32_t t = type_keys() & (what[5] == 'l' ? lit_keys : mid_keys);
        for (g = 0; t; t &= t - 1u)
            g++;
    }
    else if (!strncmp(what, "wlit", 4))   /* wlitN: white key N lit (bright) */
        g = (int)(lit_keys >> WHITE_K[atoi(what + 4) & 15] & 1u);
    else if (!strcmp(what, "white_mid")) {  /* the white keys at the mid level, as bits by place */
        int i;
        for (g = 0, i = 0; i < 16; i++)
            g |= (int)((mid_keys >> WHITE_K[i] & 1u) << i);
    }
    else if (!strcmp(what, "root_lit")) {   /* root keys lit (held) */
        uint32_t t = lit_keys & ~type_keys();
        for (g = 0; t; t &= t - 1u)
            g++;
    }
    else if (!strncmp(what, "chord_", 6) && strcmp(what, "chord_notes")) {   /* chord_Cm7: 1 if the chord shown is
                                                                            * that (its short name) */
        pc_disp_t d;
        char t[24];
        pc_display(&d);
        b_name(t, &d);
        g = !strcmp(t, what + 6);
    }
    else if (!strcmp(what, "sounding")) {   /* the chord shown is still sounding */
        pc_disp_t d;
        pc_display(&d);
        g = d.sounding;
    }
    else if (!strcmp(what, "chord_notes") || !strcmp(what, "bass_notes")) {   /* notes the engine holds on, per stream
                                                                            * (ChoralRoot's registry) */
        int n, st = what[0] == 'c' ? PS_CHORD : PS_BASS;
        for (g = 0, n = 0; n < 128; n++)
            g += pc.cnt[st][n] > 0;
    }
    else if (!strcmp(what, "cr_voices"))      /* the chord notes the output holds (direct or for the arpeggiator) */
        g = pc.ncur + pc.npool;
    else if (!strcmp(what, "cr_pending"))     /* strummed notes still waiting */
        g = pc.nsq;
    else if (!strcmp(what, "swing"))
        g = proj.swing;
    else if (!strcmp(what, "ext_bpm"))
        g = engine_ext_bpm();
    else if (!strcmp(what, "cr_bpm"))         /* the tempo the arpeggiator runs at */
        g = pc.bpm;
    else if (!strcmp(what, "live_link"))   /* 0 off, 1 on, 2 on + PLAY (Live's transport) */
        g = proj.live_link;
    else if (!strcmp(what, "live_bank"))
        g = ui.live_bank;
    else if (!strcmp(what, "hellos"))      /* hellos the FM-1 has sent */
        g = pc.hellos;
    else if (!strcmp(what, "live_ver"))    /* the Remote Script's protocol (0: none said) */
        g = pc.live_ver;
    else if (!strcmp(what, "live_pages"))  /* the Live pages setting */
        g = proj.live_pages;
    else if (!strcmp(what, "live_none"))   /* no Remote Script answered (the Live page says where to get it) */
        g = pc.live_none;
    else if (!strcmp(what, "theme"))       /* the screen's theme (ui.c THEMES) */
        g = proj.theme;
    else if (!strcmp(what, "live_vlen0"))   /* Live's text for knob 1's value: its length */
        g = (int)strlen(pc.live_name[7]);
    else if (!strcmp(what, "live_page"))   /* the LIVE bank's page 0..3 */
        g = pc.live_page;
    else if (!strcmp(what, "live_seen"))
        g = pc.live_seen;
    else if (!strncmp(what, "live_val", 8))
        g = pc.live_val[(what[8] - '0') & 3];
    else if (!strcmp(what, "live_name0"))
        g = !strcmp(pc.live_name[0], "Cutoff");
    else if (!strcmp(what, "root"))
        g = proj.root;
    else if (!strcmp(what, "algo"))           /* PETAL 0.4: 0 Top, 1 Top Lock, 2 Side, 3 Side Lock */
        g = proj.cf.algo;
    else if (!strcmp(what, "quantize"))
        g = proj.cf.quantize;
    else if (!strcmp(what, "lock"))
        g = pc_locking();
    else if (!strcmp(what, "sel"))            /* the button the Keys page edits */
        g = pc.sel;
    else if (!strcmp(what, "sel_type"))
        g = pc_form(pc_sel())->type;
    else if (!strcmp(what, "sel_add"))
        g = pc_form(pc_sel())->add;
    else if (!strcmp(what, "sel_inv"))
        g = pc_form(pc_sel())->inv;
    else if (!strcmp(what, "sel_style"))
        g = *pc_vstyle(pc_sel());
    else if (!strcmp(what, "bass_ch"))
        g = proj.bass_ch;
    else if (!strcmp(what, "pf_mode"))
        g = proj.pf_mode;
    else if (!strcmp(what, "kpage"))
        g = ui.kpage;
    else if (!strncmp(what, "cc", 2))    /* ccN: knob N's controller number */
        g = proj.cc[proj.bank][atoi(what + 2) & 3];
    else if (!strncmp(what, "val", 3))   /* valN: knob N's value */
        g = proj.val[proj.bank][atoi(what + 3) & 3];
    else
        return 0;
    *got = g;
    return 1;
}

int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d)
{
    (void)a, (void)b, (void)c, (void)d;
    if (!strcmp(cmd, "splash")) {        /* the start screen, as the device shows it before the app (then a "shot") */
        ui_splash();
        return 1;
    }
    if (!strcmp(cmd, "fixed")) {         /* the keys at the fixed velocity, no aftertouch */
        proj.touch = 0;
        proj.at_mode = AT_OFF;
        touch_apply();
        return 1;
    }
    return 0;
}

/* a restart: the settings from the simulated flash again */
void app_host_reboot(void)
{
    memset(&proj, 0, sizeof proj);
}

void app_speak_dump(void) { speak_dump(); }

#ifdef PLAT_WEB
#undef __attribute__
#define __attribute__(x)
#endif
