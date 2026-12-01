# PETAL: the drums with swing at its most (MIDI page 2, KNOB 4: 75 %); the hat on every 16th. check_swing.py measures it
wait 300
tap EDIT
spin SELECT 1
spin K4 3
expect swing 3
tap SEQ
key 3 down
key 3 up
key 5 down
key 5 up
spin K2 16
tap PLAY
wait 1300
tap PLAY
