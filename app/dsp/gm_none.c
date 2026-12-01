/* SPDX-License-Identifier: MPL-2.0
 * PETAL is MIDI only: the GM synth's interface (gm.h), silent, in place of dsp/gm.c and Sonivox EAS (left out of the
 * build: about 200 KB of samples and the render's CPU). Programs are still kept per channel, as the MIDI set them,
 * for the screen and the tests. */
#include "gm.h"

volatile uint8_t gm_voices;
volatile uint8_t gm_program[GM_NCH];
volatile float gm_level;

int gm_init(void) { return 0; }
void gm_midi(uint32_t st, uint32_t d1, uint32_t d2)
{
    (void)d2;
    if ((st & 0xF0u) == 0xC0u)
        gm_program[st & 0x0Fu] = (uint8_t)(d1 & 0x7Fu);
}
void gm_panic(void) {}
static void silence(int32_t *out_lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < 2u * n; i++)
        out_lr[i] = 0;
}
void gm_render(int32_t *out_lr, uint32_t n, uint32_t gain_q12) { (void)gain_q12; silence(out_lr, n); }
void gm_skip(int32_t *out_lr, uint32_t n) { silence(out_lr, n); }
void gm_overload(void) {}
