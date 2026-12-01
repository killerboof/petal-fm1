# PETAL 0.4: CoralFlower's chord model as MIDI. Chords on channel 1 (90/80), the bass on channel 2 (91/81). "fixed":
# velocity 100 (64). Top: the white keys play their own pitch in the scale, at its printed pitch; the black
# keys are the buttons: M6 M7 M9 | s2 s4 | m6 m7 m9 | M m | HOLD. Top Lock (the default): a tap latches a button.
fixed
wait 300
expect algo 1
expect quantize 1
wait 50
expect type_backlit 11
expect type_lit 0
out
# ---- a root alone: one note (C4's key: C3), no bass (the bass follows chords)
key w4 down
expect_out USB 90 3C 64
expect_no_out USB 91 24 64
key w4 up
expect_out USB 80 3C 00
out
# ---- Lock: M tapped, it stays; C4's key plays C major with the bass C2; then A3's key (latched still): A major
tapkey b8
wait 50
expect type_lit 1
key w4 down
expect_out USB 90 3C 64
expect_out USB 90 40 64
expect_out USB 90 43 64
expect_out USB 91 24 64
expect chord_C 1
key w4 up
key w2 down
expect chord_A 1
key w2 up
wait 20
expect chord_notes 0
expect bass_notes 0
# tapped again: unlatched, single notes
tapkey b8
key w4 down
expect chord_notes 1
key w4 up
out
# ---- m7 on A3's key: A minor 7 (A C E G)
tapkey b6
key w2 down
expect_out USB 90 39 64
expect_out USB 90 3C 64
expect_out USB 90 40 64
expect_out USB 90 43 64
expect chord_Am7 1
key w2 up
tapkey b6
out
# ---- Top (no Lock, Keys page KNOB 3): held buttons merge, CoralFlower's rule: the type held most wins (a tie: the
# last pressed), and a button of another type is left out, its added degrees with it. M7 then m: C minor, no B
tap SEL
spin K3 -1
expect algo 0
key b1 down
key b9 down
key w4 down
expect_out USB 90 3F 64
expect_no_out USB 90 47 64
expect chord_Cm 1
key w4 up
key b9 up
key b1 up
wait 20
out
# m7 then m6: both minor: the adds join (b7 and 6): C minor with both
key b6 down
key b5 down
key w4 down
expect_out USB 90 3F 64
expect_out USB 90 45 64
expect_out USB 90 46 64
key w4 up
key b5 up
key b6 up
wait 20
expect chord_notes 0
out
# ---- the chord editor (SEL again: Keys page 2, CoralFlower's SEL): SELECT picks the button, pressing one does too.
# M's Adds to Maj7 while F sounds: E joins, nothing else
spin K3 1
tap SEL
expect kpage 1
# SELECT picks the button to edit, HOLD skipped: from the first, back one: m (10), back again: M (9)
spin SELECT -1
expect sel 9
# the button edited lights (CoralFlower's SEL): nothing latched now, so the one lit key is m, the button edited
wait 50
expect type_lit 1
spin SELECT -1
expect sel 8
tapkey b8
expect sel 8
key w0 down
wait 20
out
spin K2 2
expect_out USB 90 40 64
expect_no_out USB 90 35 64
expect_no_out USB 80 35 00
expect chord_Fmaj7 1
# its inversion 1: F2 up an octave (A C E F)
spin K3 1
expect_out USB 80 35 00
expect_out USB 90 41 64
spin K3 -1
spin K2 -2
key w0 up
wait 20
expect chord_notes 0
out
# ---- the bass degree (the chord editor's KNOB 4): the 3rd tone, C/G: the bass G
spin K4 2
key w4 down
expect_out USB 91 2B 64
expect chord_C/G 1
key w4 up
spin K4 -2
# ---- voice and bass (SEL again, page 3): the button's voicing (Drop 2) and octave (+1)
tap SEL
expect kpage 2
spin K3 1
expect sel_style 1
spin K3 -1
spin K4 1
key w4 down
expect_out USB 90 48 64
expect_out USB 90 4C 64
key w4 up
spin K4 -1
tapkey b8
wait 20
expect chord_notes 0
out
# ---- Quantize Full (Keys page 1, KNOB 4): M on D in C major snaps to the scale: D F A (not F#)
spin SELECT 1
expect kpage 0
spin K4 1
expect quantize 2
tapkey b8
key w5 down
expect_out USB 90 41 64
expect_no_out USB 90 42 64
key w5 up
spin K4 -1
key w5 down
expect_out USB 90 42 64
key w5 up
tapkey b8
out
# ---- HOLD (Top's last black key): the chord stays after the keys go up; HOLD again ends it
tapkey b8
tapkey b10
key w4 down
key w4 up
wait 50
expect chord_notes 3
tapkey b10
wait 20
expect chord_notes 0
tapkey b8
out
# ---- Side (KNOB 3): F#3 Maj, G#3 Min, A#3 Dim; F3 s2, G3 s4, A3 +7, B3 +9; roots from C4 at their pitch
spin K3 2
expect algo 3
key 5 down
key 1 down
key 7 down
expect chord_notes 3
expect bass_notes 1
key 7 up
key 1 up
key 5 up
wait 20
expect chord_notes 0
spin K3 -2
expect algo 1
out
# ---- the arpeggiator (ARP: KNOB 1 Up): C E G one at a time; latch keeps it; off: nothing left
tap ARP
spin K1 1
expect pf_mode 1
tapkey b8
key w4 down
wait 700
expect notes_out >3
key w4 up
wait 300
expect chord_notes 0
# strum up (KNOB 1: Strum up): low to high, 30 ms apart
spin K1 7
expect pf_mode 8
out
key w4 down
wait 2
expect_out USB 90 3C 64
expect_no_out USB 90 43 64
wait 100
expect_out USB 90 43 64
key w4 up
wait 50
spin K1 -8
tapkey b8
out
# ---- REC: everything off
tapkey b8
key w4 down
wait 20
tap REC
expect chord_notes 0
expect bass_notes 0
key w4 up
wait 20
expect cr_voices 0
# ---- the buttons' forms survive a restart; the sequencer starts empty
tap SEL
spin SELECT 1
tapkey b3
spin K1 1
tap SAVE
reboot
wait 300
expect algo 1
expect pat0 0
tap SEL
spin SELECT 1
tapkey b3
expect sel 3
expect sel_type 6
