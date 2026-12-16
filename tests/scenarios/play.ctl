# PETAL's controller basics: octave, chord channel, knob banks, sustain,
# panic, MASTER (CC 7), the LFO mod wheel. Top Lock: key 7 = C4's white key (C3), b8 = the M button (latches)
fixed
wait 300
shot boot.png
tapkey 7
expect_out USB 90 3C 64
expect_out USB 80 3C 00
tapkey b8
tap OCT+
expect octave 1
wait 60
key 7 down
wait 20
expect_out USB 90 48 64
expect_out USB 90 4C 64
expect_out USB 90 4F 64
# the bass keeps its register (Keys page 3 sets it): C2
expect_out USB 91 24 64
key 7 up
tap OCT-
expect octave 0
out
# ALGORITHM: the chord channel (the bass keeps channel 2)
spin ALGO 2
expect chan 2
wait 60
key 7 down
wait 20
expect_out USB 92 3C 64
expect_out USB 91 24 64
key 7 up
wait 20
out
# PRESETS: Ableton Live's next track (the Remote Script), never a program change
spin PRESET 1
expect_out USB BF 6A 41
expect_no_out USB C2 00 00
out
# bank A knob 1: cutoff (CC 74) from 90
spin K1 -10
expect_out USB B2 4A 50
out
# SELECT: the next bank (B: 73 72 75 76), attack from 12; FX with the Live link off: no Live tab, the bank stays
spin SELECT 1
expect bank 1
spin K1 3
expect_out USB B2 49 0F
tap FX
expect bank 1
expect live_bank 0
spin SELECT -1
expect bank 0
# ENV held: sustain
press ENV
expect_out USB B2 40 7F
expect sustain 1
release ENV
expect_out USB B2 40 00
out
# REC: every note off on the chord and bass channels
wait 60
key 7 down
wait 20
tap REC
expect_out USB B2 7B 00
expect_out USB B1 7B 00
expect chord_notes 0
key 7 up
out
# MASTER: the chord channel's volume (CC 7), sent
master 2000
wait 150
expect_out USB B2 07 3F
tap HOME
wait 100
shot play.png
leds
# LFO held: the mod wheel rises over a sixteenth and falls after release
out
press LFO
wait 500
expect_out USB B2 01 7F
release LFO
wait 300
expect_out USB B2 01 00
# held, LFO is the mod wheel: the Lock algorithm stays
expect algo 1
