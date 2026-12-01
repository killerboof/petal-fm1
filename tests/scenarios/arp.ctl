# Perform (ARP): CoralFlower's arpeggiator modes on PETAL's MIDI out. KNOB 1 mode, KNOB 2 rate, KNOB 3 octaves,
# KNOB 4 gate (strum: ms); SELECT: latch. C major (M latched, C4's white key): C3 E3 G3
fixed
tapkey b8
tap ARP
expect view 2
expect pf_mode 0
# Up, 1/16 at 96 BPM (156 ms a step): C E G C ...
spin K1 1
expect pf_mode 1
out
key w4 down
wait 1000
expect notes_out >5
expect_out USB 90 3C 64
expect_out USB 90 40 64
expect_out USB 90 43 64
wait 50
shot arp.png
key w4 up
wait 300
expect chord_notes 0
out
# 2 octaves: the pattern reaches C4 E4 G4
spin K3 1
key w4 down
wait 1200
expect_out USB 90 48 64
expect_out USB 90 4F 64
key w4 up
spin K3 -1
wait 300
out
# latch (SELECT): the keys up, it goes on; latch off and the next chord ends it
spin SELECT 1
key w4 down
wait 300
key w4 up
out
wait 600
expect notes_out >2
spin SELECT 1
key w4 down
key w4 up
wait 400
expect chord_notes 0
out
# every mode plays the chord and leaves nothing on: Down, Up-down, Up-down 2, Random, Order, Repeat, Strum up, down
spin K1 1
key w4 down
wait 700
expect notes_out >2
key w4 up
wait 300
expect chord_notes 0
spin K1 1
out
key w4 down
wait 700
expect notes_out >2
key w4 up
wait 300
expect chord_notes 0
spin K1 1
out
key w4 down
wait 700
expect notes_out >2
key w4 up
wait 300
expect chord_notes 0
spin K1 1
out
key w4 down
wait 700
expect notes_out >2
key w4 up
wait 300
expect chord_notes 0
spin K1 1
out
key w4 down
wait 700
expect notes_out >2
key w4 up
wait 300
expect chord_notes 0
spin K1 1
out
key w4 down
wait 700
expect notes_out >2
key w4 up
wait 300
expect chord_notes 0
# strum down: high to low, 30 ms apart; KNOB 4 sets the time (60 ms)
spin K1 2
expect pf_mode 9
spin K4 6
out
key w4 down
wait 2
expect_out USB 90 43 64
expect_no_out USB 90 3C 64
wait 150
expect_out USB 90 3C 64
key w4 up
wait 50
expect chord_notes 0
spin K1 -9
expect pf_mode 0
