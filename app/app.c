/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* CTL-1 on fm1-base: the app's unity build (compiled into fm1-base's, after the platform and its lib/touch.c) and
 * the glue between fm1-base's contract (app.h) and Ctl's parts: the settings (project.c), the engine (engine.c), the
 * UI (ui.c, with PETAL's chord engine). PETAL is MIDI only: no synth. */
#include "project.c"
#include "engine.c"
#include "ui.c"

/* MIDI out: to the ports. PETAL is MIDI only: no onboard synth, no programs */
static volatile uint8_t in_tick;
void ctl_send(uint32_t pkt, uint32_t to)
{
    uint32_t f = 0;
    if (!in_tick)
        f = plat_lock();
    if (to & (TO_USB | TO_BLE))
        plat_midi_send(pkt, to & (TO_USB | TO_BLE));
    if (!in_tick)
        plat_unlock(f);
}

/* ---- the contract */
void app_init(void)
{
    project_load();                      /* defaults when nothing (or another format) is saved */
}
void app_render(int32_t *lr, uint32_t n, uint32_t gain_q12)   /* the audio interrupt: silence (MIDI only) */
{
    uint32_t i;
    (void)gain_q12;
    for (i = 0; i < 2u * n; i++)
        lr[i] = 0;
}
void app_panic(void) {}
void app_tick(void)
{
    in_tick = 1;
    engine_tick();
    pc_tick(plat_ms());                  /* PETAL: the chord engine's scheduler (strum, arp, pattern, harp) */
    in_tick = 0;
}
void app_ui_init(void)
{
    static uint8_t booted;
    ui_init();
    if (!booted && FM1B_BLE && plat_ble_state() == BLE_OFF)
        ui_say("BLUETOOTH OFF", "AFTER A CRASH");   /* not twice in a row: SAVE on Setup's Bluetooth page starts it */
    booted = 1;
}
void app_frame(void) { ui_frame(); }
void app_input_only(void) { ui_input_only(); }
void app_say(const char *a, const char *b) { ui_say(a, b); }
void app_splash(void) { ui_splash(); }    /* ui.c: PETAL's mark, name and tagline, in the theme */

#ifdef PLAT_HOST
#include "host.c"                        /* the host simulator's part: checks and commands */
#endif
