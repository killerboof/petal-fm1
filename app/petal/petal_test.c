#include "petal_core.h"

#include <stdio.h>
#include <string.h>

static int fails = 0;

static void expect(int cond, const char *msg) {
  if (!cond) {
    printf("FAIL %s\n", msg);
    fails++;
  }
}

int main(void) {
  PetalHarmony maj = petal_harmony_major();
  PetalHold hold = {PETAL_HOLD_DEGREE, 0};
  PetalSound s;
  petal_sound(&hold, 1, 0, 0, 0, maj, PETAL_LAYOUT_TOP, 1, 40, 0, &s);
  expect(s.n_notes == 3 && s.notes[0] == 48 && s.notes[1] == 52 && s.notes[2] == 55, "C major tones");
  expect(s.n_bass == 1 && s.bass[0] == 36, "bass one octave down at knob 40");
  expect(strcmp(s.label, "C") == 0, "label C");

  PetalHarmony m7 = petal_toggle_harmony(maj, PETAL_MOD_MIN);
  m7 = petal_toggle_harmony(m7, PETAL_MOD_DOM7);
  petal_sound(&hold, 1, 0, 0, 0, m7, PETAL_LAYOUT_TOP, 0, 64, 0, &s);
  expect(s.n_notes == 4 && s.notes[3] == 58, "Cm7 seventh");
  expect(strcmp(s.label, "Cm7") == 0, "label Cm7");

  PetalHarmony ninth = petal_toggle_harmony(maj, PETAL_MOD_DOM7);
  ninth = petal_toggle_harmony(ninth, PETAL_MOD_NINE);
  char name[24];
  petal_format_chord(0, ninth, 0, name);
  expect(strcmp(name, "C9") == 0, "C9");

  PetalKeyAct top_c = petal_key_act(PETAL_LAYOUT_TOP, 60); /* C4 white */
  expect(top_c.kind == PETAL_ACT_DEGREE && top_c.id == 4, "C4 is white degree 4");
  PetalKeyAct top_fs = petal_key_act(PETAL_LAYOUT_TOP, 54); /* F#3 first black */
  expect(top_fs.kind == PETAL_ACT_MOD && top_fs.id == PETAL_MOD_OFF, "first black is OFF");
  PetalKeyAct ctl = petal_key_act(PETAL_LAYOUT_CTL, 54);
  expect(ctl.kind == PETAL_ACT_TRIAD && ctl.id == 0, "ctl black is triad 0");
  PetalKeyAct side = petal_key_act(PETAL_LAYOUT_SIDE, 53);
  expect(side.kind == PETAL_ACT_MOD && side.id == 0, "side lowest is mod 0");
  PetalKeyAct side_deg = petal_key_act(PETAL_LAYOUT_SIDE, 53 + 11);
  expect(side_deg.kind == PETAL_ACT_DEGREE && side_deg.id == 0, "side degree starts at key 11");

  PetalHold tri = {PETAL_HOLD_TRIAD, 0};
  petal_sound(&tri, 1, 0, 0, 0, maj, PETAL_LAYOUT_CTL, 0, 64, 0, &s);
  expect(s.n_notes == 3 && s.notes[0] == 48 && s.notes[1] == 52 && s.notes[2] == 55, "I triad");
  expect(strcmp(s.label, "C") == 0, "triad label C");

  PetalTrack kick = {36, 4, 16, 0, 112, 0, 0, {0}};
  uint8_t pat[16];
  int n = petal_pattern(&kick, pat);
  int hits = 0;
  for (int i = 0; i < n; i++) hits += pat[i];
  expect(n == 16 && hits == 4 && pat[0] == 1, "euclid 4/16 starts on 1");

  uint8_t pool[8] = {60, 64, 67};
  uint8_t expanded[16];
  int en = petal_expand(pool, 3, 2, expanded, 16);
  expect(en == 6 && expanded[3] == 72 && expanded[5] == 79, "two octave expand");

  PetalArpCursor cur = {0, 1, 1};
  uint8_t note = 0;
  petal_arp_next(PETAL_ARP_UP, pool, 3, &cur, &note);
  expect(note == 60, "arp up first is lowest");
  petal_arp_next(PETAL_ARP_UP, pool, 3, &cur, &note);
  expect(note == 64, "arp up second");

  int ons = 0, offs = 0;
  uint8_t prev[3] = {48, 52, 55};
  uint8_t next[3] = {48, 55, 59};
  petal_diff(prev, 3, next, 3, 
             (PetalNoteFn)0, (PetalNoteFn)0, 0);
  /* recount with lambdas via statics */
  (void)ons;
  (void)offs;
  expect(petal_arp_beats_millis(3) == 250, "1/16 is 250");
  expect(petal_use_flats(0, 1) == 1, "natural minor uses flats");
  expect(petal_use_flats(0, 0) == 0, "C major uses sharps");

  if (fails) {
    printf("%d failed\n", fails);
    return 1;
  }
  printf("ok\n");
  return 0;
}
