# 0.8.6: the Sequencer page's last three black keys: 9 mute all (again: all back), 10 clear all (again straight
# after: undo), 11 a new pattern on every track
tap SEQ
expect view 3
spin K2 4
expect pat0 4369
# black key 9 (key 20): all muted; again: all back
key 20 down
key 20 up
expect mute0 1
expect mute1 1
expect mute2 1
expect mute3 1
key 15 down
key 15 up
expect mute2 0
key 20 down
key 20 up
expect mute2 1
expect mute0 1
key 20 down
key 20 up
expect mute0 0
expect mute3 0
# black key 11 (key 25): every track a pattern; kick on 1 and 3, snare on 2 and 4, hats on the eighths (mostly)
key 25 down
key 25 up
wait 50
shot seqgen.png
# black key 10 (key 22): cleared; again straight after: back
key 22 down
key 22 up
expect pat0 0
expect pat1 0
expect pat2 0
expect pat3 0
wait 100
shot seqclear.png
key 22 down
key 22 up
# cleared again, then something else: a third press clears (no undo)
key 22 down
key 22 up
expect pat1 0
key 0 down
key 0 up
expect pat0 1
key 22 down
key 22 up
expect pat0 0
key 22 down
key 22 up
expect pat0 1
# undo only straight after: past 4 s, a press clears again
key 22 down
key 22 up
wait 4500
key 22 down
key 22 up
expect pat0 0
