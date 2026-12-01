# PETAL starts at 96 BPM; this checks timing written for 120
tap GLO
spin K1 24
# the sequencer: four Euclidean tracks on channel 10, clock out, keys edit steps, mute, external clock
tap SEQ
expect view 3
# PETAL: empty at power-on; KNOB 2 (hits) brings the Euclidean patterns in: kick 4, snare 2, hat 8
expect pat0 0
expect pat1 0
expect pat2 0
expect pat3 0
spin K2 4
expect pat0 4369
key 3 down
key 3 up
spin K2 2
key 5 down
key 5 up
spin K2 8
key 1 down
key 1 up
expect track 0
out
wait 500
# Int: the clock goes out all the time, 24 a beat (120 BPM: about 24 in half a second)
expect clocks_out >20
expect clocks_out <26
tap PLAY
expect_out USB FA
wait 1000
expect_out USB 99 24 64
expect_out USB 99 26 64
expect_out USB 99 2A 64
out
# track 1 (snare, black key 2 = key 3): two hits; step 0 by hand
key 3 down
key 3 up
expect track 1
expect pat1 4112
key 0 down
key 0 up
expect pat1 4113
# SELECT: the next track and back
spin SELECT 1
wait 50
expect track 2
spin SELECT -1
wait 50
expect track 1
# KNOB 2 regenerates it: 4 hits
spin K2 2
expect pat1 4369
# mute track 2 (the hat), black key 7 = key 15
key 15 down
key 15 up
expect mute2 1
out
wait 1000
expect notes_on 0
tap PLAY
expect_out USB FC
wait 50
shot seq.png
leds
# external clock: follows MIDI clock and start from the TRS jack
tap GLO
spin K2 2
out
wait 300
expect clocks_out 0
midi TRS FA
midi TRS F8
expect_out USB 99 24 64
