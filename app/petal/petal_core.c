#include "petal_core.h"

#include <string.h>

/* FM-1 port: the firmware has no C library beyond memset, memcpy and memcmp (base/bsp/chip/libc.c), so the
 * two string helpers PETAL needs are here, and sizes are plain unsigned. Nothing else in this file changed. */
static int p_strlen(const char *s) {
  int n = 0;
  while (s[n]) n++;
  return n;
}
static int p_has(const char *s, const char *sub) {
  for (; *s; s++) {
    int i = 0;
    while (sub[i] && s[i] == sub[i]) i++;
    if (!sub[i]) return 1;
  }
  return 0;
}

const char *const PETAL_SCALE_NAMES[PETAL_SCALE_COUNT] = {
    "Major",        "Natural minor", "Dorian",          "Phrygian",       "Lydian",
    "Mixolydian",   "Locrian",       "Harmonic minor",  "Melodic minor",  "Major pentatonic",
    "Minor pentatonic", "Blues",     "Major blues",     "Harmonic major", "Phrygian dominant",
    "Double harmonic", "Hungarian minor", "Whole tone", "Half-whole dim", "Whole-half dim",
    "Bebop major",  "Bebop dominant", "Hirajoshi",      "In Sen",         "Iwato",
    "Prometheus",   "Chromatic",
};

/* Each row is the interval set. Lengths live in PETAL_SCALE_LEN. */
const uint8_t PETAL_SCALE_LEN[PETAL_SCALE_COUNT] = {
    7, 7, 7, 7, 7, 7, 7, 7, 7, 5, 5, 6, 6, 7, 7, 7, 7, 6, 8, 8, 8, 8, 5, 5, 5, 6, 12,
};

const uint8_t PETAL_SCALE_STEPS[PETAL_SCALE_COUNT][12] = {
    {0, 2, 4, 5, 7, 9, 11},
    {0, 2, 3, 5, 7, 8, 10},
    {0, 2, 3, 5, 7, 9, 10},
    {0, 1, 3, 5, 7, 8, 10},
    {0, 2, 4, 6, 7, 9, 11},
    {0, 2, 4, 5, 7, 9, 10},
    {0, 1, 3, 5, 6, 8, 10},
    {0, 2, 3, 5, 7, 8, 11},
    {0, 2, 3, 5, 7, 9, 11},
    {0, 2, 4, 7, 9},
    {0, 3, 5, 7, 10},
    {0, 3, 5, 6, 7, 10},
    {0, 2, 3, 4, 7, 9},
    {0, 2, 4, 5, 7, 8, 11},
    {0, 1, 4, 5, 7, 8, 10},
    {0, 1, 4, 5, 7, 8, 11},
    {0, 2, 3, 6, 7, 8, 11},
    {0, 2, 4, 6, 8, 10},
    {0, 1, 3, 4, 6, 7, 9, 10},
    {0, 2, 3, 5, 6, 8, 9, 11},
    {0, 2, 4, 5, 7, 8, 9, 11},
    {0, 2, 4, 5, 7, 9, 10, 11},
    {0, 2, 3, 7, 8},
    {0, 1, 5, 7, 10},
    {0, 1, 5, 6, 10},
    {0, 2, 4, 6, 9, 10},
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11},
};

const char *const PETAL_MOD_LABELS[PETAL_MOD_COUNT] = {
    "OFF", "MAJ", "MIN", "SUS2", "SUS4", "6", "MA7", "7", "9", "DIM", "AUG",
};

/* GM program numbers, 0-based. */
const uint8_t PETAL_CHORD_GM[10] = {4, 4, 5, 88, 48, 16, 25, 14, 61, 91};
const uint8_t PETAL_BASS_GM[4] = {38, 39, 33, 38};

const uint8_t PETAL_BANK_CC[4][4] = {
    {74, 71, 1, 7},
    {73, 72, 75, 76},
    {16, 17, 18, 19},
    {20, 21, 22, 23},
};

static const char *const SHARP[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char *const FLAT[12] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};

static int clamp_int(int n, int lo, int hi) {
  if (n < lo) return lo;
  if (n > hi) return hi;
  return n;
}

static int mod12(int n) {
  int m = n % 12;
  return m < 0 ? m + 12 : m;
}

int petal_is_black(int midi) {
  int pc = mod12(midi);
  return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
}

int petal_use_flats(int root_pc, int scale_index) {
  int pc = mod12(root_pc);
  if (pc == 1 || pc == 3 || pc == 5 || pc == 8 || pc == 10) return 1;
  if (scale_index < 0 || scale_index >= PETAL_SCALE_COUNT) return 0;
  const char *name = PETAL_SCALE_NAMES[scale_index];
  /* minor, phrygian, locrian, dorian, blues, iwato, in sen, hirajoshi */
  if (p_has(name, "minor") || p_has(name, "inor")) return 1;
  if (p_has(name, "hrygian") || p_has(name, "ocrian") || p_has(name, "orian")) return 1;
  if (p_has(name, "lues") || p_has(name, "wato") || p_has(name, "n Sen") || p_has(name, "irajoshi"))
    return 1;
  return 0;
}

void petal_note_name(int pc, int flats, char out[4]) {
  const char *s = (flats ? FLAT : SHARP)[mod12(pc)];
  out[0] = s[0];
  out[1] = s[1] ? s[1] : 0;
  out[2] = 0;
  out[3] = 0;
}

static void key_indexes(int midi, int *white_index, int *black_index) {
  int w = 0;
  int b = 0;
  for (int m = PETAL_KEY_LO; m <= midi && m <= PETAL_KEY_HI; m++) {
    if (m == midi) break;
    if (petal_is_black(m)) b++;
    else w++;
  }
  if (petal_is_black(midi)) {
    *white_index = -1;
    *black_index = b;
  } else {
    *white_index = w;
    *black_index = -1;
  }
}

PetalKeyAct petal_key_act(PetalLayout layout, int midi) {
  PetalKeyAct act = {PETAL_ACT_NONE, -1};
  if (midi < PETAL_KEY_LO || midi > PETAL_KEY_HI) return act;
  int white = -1;
  int black = -1;
  key_indexes(midi, &white, &black);
  if (layout == PETAL_LAYOUT_CTL || layout == PETAL_LAYOUT_TOP) {
    if (petal_is_black(midi)) {
      act.kind = layout == PETAL_LAYOUT_CTL ? PETAL_ACT_TRIAD : PETAL_ACT_MOD;
      act.id = (int8_t)black;
      return act;
    }
    act.kind = PETAL_ACT_DEGREE;
    act.id = (int8_t)white;
    return act;
  }
  /* SIDE: lowest 11 keys are the chord types, the other 16 are scale degrees. */
  int idx = midi - PETAL_KEY_LO;
  if (idx < PETAL_MOD_COUNT) {
    act.kind = PETAL_ACT_MOD;
    act.id = (int8_t)idx;
  } else {
    act.kind = PETAL_ACT_DEGREE;
    act.id = (int8_t)(idx - PETAL_MOD_COUNT);
  }
  return act;
}

PetalHarmony petal_harmony_off(void) {
  PetalHarmony h = {PETAL_Q_OFF, 0, PETAL_ADD7_NONE, 0};
  return h;
}

PetalHarmony petal_harmony_major(void) {
  PetalHarmony h = {PETAL_Q_MAJ, 0, PETAL_ADD7_NONE, 0};
  return h;
}

static int mod_is_quality(PetalMod mod) {
  return mod == PETAL_MOD_MAJ || mod == PETAL_MOD_MIN || mod == PETAL_MOD_SUS2 || mod == PETAL_MOD_SUS4 ||
         mod == PETAL_MOD_DIM || mod == PETAL_MOD_AUG;
}

static PetalQuality quality_of_mod(PetalMod mod) {
  if (mod == PETAL_MOD_MIN) return PETAL_Q_MIN;
  if (mod == PETAL_MOD_SUS2) return PETAL_Q_SUS2;
  if (mod == PETAL_MOD_SUS4) return PETAL_Q_SUS4;
  if (mod == PETAL_MOD_DIM) return PETAL_Q_DIM;
  if (mod == PETAL_MOD_AUG) return PETAL_Q_AUG;
  return PETAL_Q_MAJ;
}

PetalHarmony petal_toggle_harmony(PetalHarmony h, PetalMod mod) {
  if (mod == PETAL_MOD_OFF) return petal_harmony_off();
  if (mod_is_quality(mod)) {
    h.quality = quality_of_mod(mod);
    return h;
  }
  if (h.quality == PETAL_Q_OFF) h.quality = PETAL_Q_MAJ;
  if (mod == PETAL_MOD_SIX) h.add6 = !h.add6;
  if (mod == PETAL_MOD_NINE) h.add9 = !h.add9;
  if (mod == PETAL_MOD_MAJ7) h.add7 = h.add7 == PETAL_ADD7_MAJ ? PETAL_ADD7_NONE : PETAL_ADD7_MAJ;
  if (mod == PETAL_MOD_DOM7) h.add7 = h.add7 == PETAL_ADD7_DOM ? PETAL_ADD7_NONE : PETAL_ADD7_DOM;
  return h;
}

PetalHarmony petal_harmony_from_held(const PetalMod *mods, int n) {
  if (n <= 0) return petal_harmony_off();
  for (int i = 0; i < n; i++) {
    if (mods[i] == PETAL_MOD_OFF) return petal_harmony_off();
  }
  PetalHarmony h = petal_harmony_major();
  for (int i = 0; i < n; i++) {
    if (mod_is_quality(mods[i])) h.quality = quality_of_mod(mods[i]);
  }
  for (int i = 0; i < n; i++) {
    if (mods[i] == PETAL_MOD_MAJ7) h.add7 = PETAL_ADD7_MAJ;
    if (mods[i] == PETAL_MOD_DOM7) h.add7 = PETAL_ADD7_DOM;
  }
  for (int i = 0; i < n; i++) {
    if (mods[i] == PETAL_MOD_SIX) h.add6 = 1;
    if (mods[i] == PETAL_MOD_NINE) h.add9 = 1;
  }
  return h;
}

PetalHarmony petal_effective(PetalLayout layout, int lock, PetalHarmony locked, const PetalMod *held, int n_held) {
  if (layout == PETAL_LAYOUT_CTL) return petal_harmony_off();
  if (lock) return locked;
  if (n_held <= 0) return petal_harmony_off();
  return petal_harmony_from_held(held, n_held);
}

static int harmony_bare(PetalHarmony h) {
  return h.quality == PETAL_Q_OFF && !h.add6 && h.add7 == PETAL_ADD7_NONE && !h.add9;
}

int petal_mod_lit(PetalHarmony h, PetalMod id) {
  if (id == PETAL_MOD_OFF) return harmony_bare(h);
  if (id == PETAL_MOD_MAJ) return h.quality == PETAL_Q_MAJ;
  if (id == PETAL_MOD_MIN) return h.quality == PETAL_Q_MIN;
  if (id == PETAL_MOD_SUS2) return h.quality == PETAL_Q_SUS2;
  if (id == PETAL_MOD_SUS4) return h.quality == PETAL_Q_SUS4;
  if (id == PETAL_MOD_DIM) return h.quality == PETAL_Q_DIM;
  if (id == PETAL_MOD_AUG) return h.quality == PETAL_Q_AUG;
  if (id == PETAL_MOD_SIX) return h.add6;
  if (id == PETAL_MOD_MAJ7) return h.add7 == PETAL_ADD7_MAJ;
  if (id == PETAL_MOD_DOM7) return h.add7 == PETAL_ADD7_DOM;
  if (id == PETAL_MOD_NINE) return h.add9;
  return 0;
}

int petal_degree_midi(int scale_index, int degree, int root_pc, int octave_shift) {
  if (scale_index < 0 || scale_index >= PETAL_SCALE_COUNT) scale_index = 0;
  int len = PETAL_SCALE_LEN[scale_index];
  if (len < 1) len = 1;
  int wrapped = degree % len;
  if (wrapped < 0) wrapped += len;
  int oct = degree / len;
  if (degree < 0 && degree % len != 0) oct -= 1;
  return 48 + mod12(root_pc) + PETAL_SCALE_STEPS[scale_index][wrapped] + (oct + octave_shift) * 12;
}

static PetalQuality sounding_quality(PetalHarmony h) {
  return h.quality == PETAL_Q_OFF ? PETAL_Q_MAJ : h.quality;
}

int petal_intervals(PetalHarmony h, int out[8]) {
  if (harmony_bare(h)) {
    out[0] = 0;
    return 1;
  }
  PetalQuality q = sounding_quality(h);
  int n = 0;
  if (q == PETAL_Q_MIN) {
    out[n++] = 0;
    out[n++] = 3;
    out[n++] = 7;
  } else if (q == PETAL_Q_SUS2) {
    out[n++] = 0;
    out[n++] = 2;
    out[n++] = 7;
  } else if (q == PETAL_Q_SUS4) {
    out[n++] = 0;
    out[n++] = 5;
    out[n++] = 7;
  } else if (q == PETAL_Q_DIM) {
    out[n++] = 0;
    out[n++] = 3;
    out[n++] = 6;
  } else if (q == PETAL_Q_AUG) {
    out[n++] = 0;
    out[n++] = 4;
    out[n++] = 8;
  } else {
    out[n++] = 0;
    out[n++] = 4;
    out[n++] = 7;
  }
  if (h.add6) out[n++] = 9;
  if (h.add7 == PETAL_ADD7_MAJ) out[n++] = 11;
  if (h.add7 == PETAL_ADD7_DOM) out[n++] = (q == PETAL_Q_DIM ? 9 : 10);
  if (h.add9) out[n++] = 14;
  /* unique + sort, n <= 7 */
  for (int i = 0; i < n; i++) {
    for (int j = i + 1; j < n; j++) {
      if (out[j] < out[i]) {
        int t = out[i];
        out[i] = out[j];
        out[j] = t;
      }
    }
  }
  int w = 0;
  for (int i = 0; i < n; i++) {
    if (w == 0 || out[i] != out[w - 1]) out[w++] = out[i];
  }
  return w;
}

static void append(char *out, int cap, const char *s) {
  int n = p_strlen(out);
  int i = 0;
  while (s[i] && n + i + 1 < cap) {
    out[n + i] = s[i];
    i++;
  }
  out[n + i] = 0;
}

void petal_format_chord(int root_pc, PetalHarmony h, int flats, char out[24]) {
  char name[4];
  petal_note_name(root_pc, flats, name);
  out[0] = 0;
  append(out, 24, name);
  if (harmony_bare(h)) return;
  PetalQuality q = sounding_quality(h);
  if (q == PETAL_Q_DIM) {
    append(out, 24, "dim");
    if (h.add7 == PETAL_ADD7_MAJ) append(out, 24, "maj7");
    if (h.add7 == PETAL_ADD7_DOM) append(out, 24, "7");
    if (h.add9) append(out, 24, "add9");
    return;
  }
  if (q == PETAL_Q_AUG) {
    append(out, 24, "aug");
    if (h.add7 == PETAL_ADD7_MAJ) append(out, 24, "maj7");
    if (h.add7 == PETAL_ADD7_DOM) append(out, 24, "7");
    if (h.add9 && h.add7 == PETAL_ADD7_NONE) append(out, 24, "add9");
    return;
  }
  if (q == PETAL_Q_SUS2 || q == PETAL_Q_SUS4) {
    if (h.add7 == PETAL_ADD7_MAJ) append(out, 24, "maj7");
    if (h.add7 == PETAL_ADD7_DOM) append(out, 24, "7");
    append(out, 24, q == PETAL_Q_SUS2 ? "sus2" : "sus4");
    if (h.add6) append(out, 24, "add6");
    if (h.add9) append(out, 24, "add9");
    return;
  }
  int min = q == PETAL_Q_MIN;
  if (h.add7 == PETAL_ADD7_DOM && h.add9) {
    if (min) append(out, 24, "m");
    append(out, 24, "9");
    return;
  }
  if (h.add7 == PETAL_ADD7_MAJ && h.add9) {
    if (min) append(out, 24, "m");
    append(out, 24, "maj9");
    return;
  }
  if (h.add7 == PETAL_ADD7_DOM) {
    append(out, 24, min ? "m7" : "7");
    if (h.add6) append(out, 24, "add6");
    return;
  }
  if (h.add7 == PETAL_ADD7_MAJ) {
    if (min) append(out, 24, "m");
    append(out, 24, "maj7");
    if (h.add6) append(out, 24, "add6");
    return;
  }
  if (h.add6 && h.add9) {
    if (min) append(out, 24, "m");
    append(out, 24, "6/9");
    return;
  }
  if (h.add9) {
    if (min) append(out, 24, "m");
    append(out, 24, "add9");
    return;
  }
  if (h.add6) {
    append(out, 24, min ? "m6" : "6");
    return;
  }
  if (min) append(out, 24, "m");
}

static void push_unique(uint8_t *dst, int *n, int cap, int midi) {
  int v = clamp_int(midi, 0, 127);
  for (int i = 0; i < *n; i++)
    if (dst[i] == v) return;
  if (*n < cap) dst[(*n)++] = (uint8_t)v;
}

static int bass_offset(int knob) {
  if (knob < 32) return -2;
  if (knob < 64) return -1;
  if (knob < 96) return 0;
  return 1;
}

static void fill_bass(int low_root, int bass_on, int bass_oct_knob, int octaver, PetalSound *out) {
  out->n_bass = 0;
  if (!bass_on) return;
  int bass = clamp_int(low_root + bass_offset(bass_oct_knob) * 12, 28, 72);
  out->bass[out->n_bass++] = (uint8_t)bass;
  if (octaver) out->bass[out->n_bass++] = (uint8_t)clamp_int(bass - 12, 24, 72);
}

static void triad_symbol(int scale_index, int degree, int root_pc, int flats, char out[8]) {
  int a = petal_degree_midi(scale_index, degree, root_pc, 0);
  int b = petal_degree_midi(scale_index, degree + 2, root_pc, 0);
  int c = petal_degree_midi(scale_index, degree + 4, root_pc, 0);
  int third = b - a;
  int fifth = c - a;
  char name[4];
  petal_note_name(a, flats, name);
  out[0] = 0;
  append(out, 8, name);
  if (third == 3 && fifth == 6) append(out, 8, "dim");
  else if (third == 3 && fifth == 7) append(out, 8, "m");
  else if (third == 4 && fifth == 8) append(out, 8, "aug");
}

void petal_sound(const PetalHold *holds, int n_holds, int scale_index, int root_pc, int octave,
                 PetalHarmony harmony, PetalLayout layout, int bass_on, int bass_oct_knob, int octaver,
                 PetalSound *out) {
  memset(out, 0, sizeof(*out));
  int flats = petal_use_flats(root_pc, scale_index);
  if (n_holds <= 0) return;
  const PetalHold *last = &holds[n_holds - 1];
  int bass_roots[16];
  int n_bass_roots = 0;
  int iv[8];
  int n_iv = petal_intervals(harmony, iv);
  for (int i = 0; i < n_holds && i < 16; i++) {
    if (layout == PETAL_LAYOUT_CTL) {
      if (holds[i].kind == PETAL_HOLD_TRIAD) {
        for (int k = 0; k < 3; k++) {
          int n = clamp_int(petal_degree_midi(scale_index, holds[i].degree + k * 2, root_pc, octave), 36, 96);
          push_unique(out->notes, (int *)&out->n_notes, PETAL_NOTE_CAP, n);
          if (k == 0 && n_bass_roots < 16) bass_roots[n_bass_roots++] = n;
        }
      } else {
        int n = clamp_int(petal_degree_midi(scale_index, holds[i].degree, root_pc, octave), 36, 96);
        push_unique(out->notes, (int *)&out->n_notes, PETAL_NOTE_CAP, n);
        if (n_bass_roots < 16) bass_roots[n_bass_roots++] = n;
      }
    } else if (holds[i].kind == PETAL_HOLD_DEGREE) {
      int root_midi = petal_degree_midi(scale_index, holds[i].degree, root_pc, octave);
      for (int k = 0; k < n_iv; k++) {
        push_unique(out->notes, (int *)&out->n_notes, PETAL_NOTE_CAP, clamp_int(root_midi + iv[k], 36, 96));
      }
      if (n_bass_roots < 16) bass_roots[n_bass_roots++] = root_midi;
    }
  }
  int low = 48;
  for (int i = 0; i < n_bass_roots; i++)
    if (i == 0 || bass_roots[i] < low) low = bass_roots[i];
  fill_bass(low, bass_on, bass_oct_knob, octaver, out);
  out->detail[0] = 0;
  for (int i = 0; i < out->n_notes; i++) {
    char name[4];
    petal_note_name(out->notes[i], flats, name);
    if (i) append(out->detail, 48, " ");
    append(out->detail, 48, name);
  }
  if (layout == PETAL_LAYOUT_CTL) {
    if (last->kind == PETAL_HOLD_TRIAD) triad_symbol(scale_index, last->degree, root_pc, flats, out->label);
    else petal_note_name(petal_degree_midi(scale_index, last->degree, root_pc, 0), flats, out->label);
  } else if (harmony_bare(harmony)) {
    out->label[0] = 0;
    for (int i = 0; i < n_holds; i++) {
      if (holds[i].kind != PETAL_HOLD_DEGREE) continue;
      char name[4];
      petal_note_name(petal_degree_midi(scale_index, holds[i].degree, root_pc, 0), flats, name);
      if (out->label[0]) append(out->label, 24, " ");
      append(out->label, 24, name);
    }
  } else {
    petal_format_chord(mod12(low), harmony, flats, out->label);
  }
  out->active = out->n_notes > 0;
}

void petal_loop_chord(int degree, PetalHarmony harmony, int scale_index, int root_pc, int octave, int bass_on,
                      int bass_oct_knob, int octaver, PetalSound *out) {
  PetalHold hold = {PETAL_HOLD_DEGREE, (int8_t)degree};
  petal_sound(&hold, 1, scale_index, root_pc, octave, harmony, PETAL_LAYOUT_TOP, bass_on, bass_oct_knob, octaver,
              out);
}

static void euclid(int steps, int hits, uint8_t *pattern) {
  int s = clamp_int(steps, 1, 16);
  int h = clamp_int(hits, 0, s);
  for (int i = 0; i < 16; i++) pattern[i] = 0;
  if (h == 0) return;
  int bucket = 0;
  for (int i = 0; i < s; i++) {
    bucket += h;
    if (bucket >= s) {
      bucket -= s;
      pattern[i] = 1;
    }
  }
  int first = -1;
  for (int i = 0; i < s; i++)
    if (pattern[i]) {
      first = i;
      break;
    }
  if (first > 0) {
    uint8_t tmp[16];
    for (int i = 0; i < s; i++) tmp[i] = pattern[(i + first) % s];
    memcpy(pattern, tmp, (unsigned)s);
  }
}

int petal_pattern(const PetalTrack *tr, uint8_t out[16]) {
  int steps = clamp_int(tr->steps ? tr->steps : 16, 1, 16);
  if (tr->custom_on) {
    for (int i = 0; i < steps; i++) out[i] = tr->custom[i] ? 1 : 0;
    return steps;
  }
  uint8_t raw[16];
  euclid(steps, tr->hits, raw);
  int rot = tr->rotate % steps;
  if (rot < 0) rot += steps;
  for (int i = 0; i < steps; i++) out[i] = raw[(i - rot + steps) % steps];
  return steps;
}

int petal_expand(const uint8_t *in, int n, int octaves, uint8_t *out, int cap) {
  int oct = clamp_int(octaves, 1, 3);
  int w = 0;
  for (int o = 0; o < oct; o++) {
    for (int i = 0; i < n; i++) {
      int m = in[i] + o * 12;
      if (m <= 108 && w < cap) out[w++] = (uint8_t)m;
    }
  }
  return w;
}

int petal_arp_beats_millis(int rate_index) {
  static const int beats[6] = {1000, 500, 333, 250, 167, 125};
  if (rate_index < 0 || rate_index > 5) return 250;
  return beats[rate_index];
}

uint32_t petal_rng(uint32_t *state) {
  uint32_t x = *state ? *state : 1u;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  *state = x;
  return x;
}

static void sort_u8(uint8_t *a, int n) {
  for (int i = 0; i < n; i++)
    for (int j = i + 1; j < n; j++)
      if (a[j] < a[i]) {
        uint8_t t = a[i];
        a[i] = a[j];
        a[j] = t;
      }
}

int petal_arp_next(PetalArpMode mode, const uint8_t *pool, int n, PetalArpCursor *cur, uint8_t *note) {
  if (mode == PETAL_ARP_OFF || mode == PETAL_ARP_STRUM || n <= 0) return 0;
  uint8_t sorted[48];
  int ns = n > 48 ? 48 : n;
  memcpy(sorted, pool, (unsigned)ns);
  sort_u8(sorted, ns);
  if (mode == PETAL_ARP_RANDOM) {
    *note = pool[petal_rng(&cur->rng) % (uint32_t)n];
    return 1;
  }
  if (mode == PETAL_ARP_DOWN) {
    cur->index = (cur->index - 1 + ns) % ns;
    *note = sorted[cur->index];
    return 1;
  }
  if (mode == PETAL_ARP_UPDOWN) {
    if (cur->dir == 0) cur->dir = 1;
    if (cur->index >= ns - 1) cur->dir = -1;
    if (cur->index <= 0) cur->dir = 1;
    int i = cur->index;
    if (i < 0) i = 0;
    if (i >= ns) i = ns - 1;
    *note = sorted[i];
    cur->index += cur->dir;
    return 1;
  }
  if (mode == PETAL_ARP_PLAYED) {
    *note = pool[cur->index % n];
    cur->index = (cur->index + 1) % n;
    return 1;
  }
  *note = sorted[cur->index % ns];
  cur->index = (cur->index + 1) % ns;
  return 1;
}

void petal_diff(const uint8_t *prev, int n_prev, const uint8_t *next, int n_next, PetalNoteFn on_fn,
                PetalNoteFn off_fn, void *user) {
  for (int i = 0; i < n_prev; i++) {
    int still = 0;
    for (int j = 0; j < n_next; j++)
      if (next[j] == prev[i]) still = 1;
    if (!still && off_fn) off_fn(prev[i], user);
  }
  for (int i = 0; i < n_next; i++) {
    int was = 0;
    for (int j = 0; j < n_prev; j++)
      if (prev[j] == next[i]) was = 1;
    if (!was && on_fn) on_fn(next[i], user);
  }
}
