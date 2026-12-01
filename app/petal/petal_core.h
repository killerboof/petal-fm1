/* PETAL core — original chord / scale / arp / euclid logic for an FM-1 port.
 * Not derived from CoralFlower, Orchid, or CTL-1 sources.
 * Drop this next to petal_core.c. See PETAL_FOR_CLAUDE.md.
 */
#ifndef PETAL_CORE_H
#define PETAL_CORE_H

#include <stdint.h>

#define PETAL_SCALE_COUNT 27
#define PETAL_MOD_COUNT 11
#define PETAL_DEGREE_COUNT 16
#define PETAL_CHORD_STEPS 8
#define PETAL_TRACKS 4
#define PETAL_KEY_LO 53 /* F3 */
#define PETAL_KEY_HI 79 /* G5, 27 keys: 16 white, 11 black */
#define PETAL_NOTE_CAP 16

typedef enum {
  PETAL_Q_OFF = 0,
  PETAL_Q_MAJ,
  PETAL_Q_MIN,
  PETAL_Q_SUS2,
  PETAL_Q_SUS4,
  PETAL_Q_DIM,
  PETAL_Q_AUG
} PetalQuality;

typedef enum { PETAL_ADD7_NONE = 0, PETAL_ADD7_MAJ, PETAL_ADD7_DOM } PetalAdd7;

/* Black-key order on TOP, and the left 11 keys on SIDE. */
typedef enum {
  PETAL_MOD_OFF = 0,
  PETAL_MOD_MAJ,
  PETAL_MOD_MIN,
  PETAL_MOD_SUS2,
  PETAL_MOD_SUS4,
  PETAL_MOD_SIX,
  PETAL_MOD_MAJ7,
  PETAL_MOD_DOM7,
  PETAL_MOD_NINE,
  PETAL_MOD_DIM,
  PETAL_MOD_AUG
} PetalMod;

typedef enum { PETAL_LAYOUT_TOP = 0, PETAL_LAYOUT_SIDE, PETAL_LAYOUT_CTL } PetalLayout;

typedef enum { PETAL_HOLD_DEGREE = 0, PETAL_HOLD_TRIAD } PetalHoldKind;

typedef enum {
  PETAL_ARP_OFF = 0,
  PETAL_ARP_UP,
  PETAL_ARP_DOWN,
  PETAL_ARP_UPDOWN,
  PETAL_ARP_RANDOM,
  PETAL_ARP_PLAYED,
  PETAL_ARP_STRUM
} PetalArpMode;

typedef struct {
  PetalQuality quality;
  uint8_t add6;
  PetalAdd7 add7;
  uint8_t add9;
} PetalHarmony;

typedef struct {
  PetalHoldKind kind;
  int8_t degree; /* 0..15 degree, or 0..10 triad (black index) */
} PetalHold;

typedef enum { PETAL_ACT_NONE = 0, PETAL_ACT_MOD, PETAL_ACT_DEGREE, PETAL_ACT_TRIAD } PetalActKind;

typedef struct {
  PetalActKind kind;
  int8_t id; /* mod 0..10, degree 0..15, or triad degree 0..10 */
} PetalKeyAct;

typedef struct {
  uint8_t note;
  uint8_t hits;
  uint8_t steps; /* 1..16 */
  uint8_t rotate;
  uint8_t vel;
  uint8_t mute;
  uint8_t custom_on; /* 0 = euclid, 1 = custom[] */
  uint8_t custom[16];
} PetalTrack;

typedef struct {
  uint8_t used;
  int8_t degree;
  PetalHarmony harmony;
} PetalChordStep;

typedef struct {
  uint8_t notes[PETAL_NOTE_CAP];
  uint8_t n_notes;
  uint8_t bass[4];
  uint8_t n_bass;
  char label[24];
  char detail[48];
  uint8_t active;
} PetalSound;

typedef struct {
  int index;
  int dir; /* +1 or -1, up/down */
  uint32_t rng;
} PetalArpCursor;

extern const char *const PETAL_SCALE_NAMES[PETAL_SCALE_COUNT];
extern const uint8_t PETAL_SCALE_LEN[PETAL_SCALE_COUNT];
extern const uint8_t PETAL_SCALE_STEPS[PETAL_SCALE_COUNT][12];
extern const char *const PETAL_MOD_LABELS[PETAL_MOD_COUNT];

/* Suggested GM programs. Chord voice = program on chord channel.
 * Bass voice = program on bass channel. Drums stay on channel 10. */
extern const uint8_t PETAL_CHORD_GM[10];
extern const uint8_t PETAL_BASS_GM[4];

/* Play-page knob banks. Value is the CC number, not the knob position. */
extern const uint8_t PETAL_BANK_CC[4][4];

int petal_is_black(int midi);
int petal_use_flats(int root_pc, int scale_index);
void petal_note_name(int pc, int flats, char out[4]);

/* Map one physical FM-1 key (MIDI 53..79) to a mod, a scale degree, or a triad. */
PetalKeyAct petal_key_act(PetalLayout layout, int midi);

PetalHarmony petal_harmony_off(void);
PetalHarmony petal_harmony_major(void);
PetalHarmony petal_toggle_harmony(PetalHarmony h, PetalMod mod);
PetalHarmony petal_harmony_from_held(const PetalMod *mods, int n);
PetalHarmony petal_effective(PetalLayout layout, int lock, PetalHarmony locked, const PetalMod *held, int n_held);
int petal_mod_lit(PetalHarmony h, PetalMod id);

int petal_degree_midi(int scale_index, int degree, int root_pc, int octave_shift);
int petal_intervals(PetalHarmony h, int out[8]);
void petal_format_chord(int root_pc, PetalHarmony h, int flats, char out[24]);

/* bass_oct_knob is Play bank C knob 2 (CC 17), 0..127.
 * octaver adds a note one octave under the bass. */
void petal_sound(const PetalHold *holds, int n_holds, int scale_index, int root_pc, int octave,
                 PetalHarmony harmony, PetalLayout layout, int bass_on, int bass_oct_knob, int octaver,
                 PetalSound *out);

void petal_loop_chord(int degree, PetalHarmony harmony, int scale_index, int root_pc, int octave,
                      int bass_on, int bass_oct_knob, int octaver, PetalSound *out);

/* Euclidean pattern, rotated so the first hit sits on step 0, then rotated by `rot`.
 * custom_on uses custom[0..steps). Writes `steps` bytes of 0/1 into out. */
int petal_pattern(const PetalTrack *tr, uint8_t out[16]);

/* Advance the arp by one tick. pool[] is the sounding chord, already expanded
 * across octaves by the caller (see petal_expand). Returns 1 and writes *note
 * when a note should fire. rng_state is the cursor's rng. */
int petal_arp_next(PetalArpMode mode, const uint8_t *pool, int n, PetalArpCursor *cur, uint8_t *note);

/* Duplicate notes up to `octaves` (1..3), capping at MIDI 108. */
int petal_expand(const uint8_t *in, int n, int octaves, uint8_t *out, int cap);

/* Rate index 0..5 → quarter-note fraction × 1000 (1000, 500, 333, 250, 167, 125). */
int petal_arp_beats_millis(int rate_index);

/* Note-set diff. Calls on_fn for notes in `next` missing from `prev`,
 * off_fn for notes in `prev` missing from `next`. Either callback may be 0. */
typedef void (*PetalNoteFn)(uint8_t note, void *user);
void petal_diff(const uint8_t *prev, int n_prev, const uint8_t *next, int n_next, PetalNoteFn on_fn,
                PetalNoteFn off_fn, void *user);

uint32_t petal_rng(uint32_t *state);

#endif
