# the screen reader (fm1-reader, announce.c): a reader listens, and each page, knob, key, button and
# transport change is said once, in the screen's own text (the words file says it in full)
wait 200
listen
wait 100
said Play page, bank A: CC 74 cutoff 90, CC 71 resonance 18, CC 1 mod wheel 0, CC 7 volume 100. Channel 1, tempo 96, stopped. Key C Major
# a knob: its controller's name and its value, once it settles
spin K1 3
wait 300
said CC 74 cutoff 93
# SELECT: the next bank, said as the page (not also as the top bar's KNOB BANK message)
spin SELECT 1
wait 300
said Play page, bank B: CC 73 attack 12, CC 72 release 40, CC 75 decay 48, CC 76 vibrato rate 0
unsaid KNOB BANK
spin SELECT -1
wait 300
# FX held: the controller numbers
press FX
wait 700
said Controller numbers, bank A: Knob 1, CC 74 cutoff, Knob 2, CC 71 resonance
spin K1 1
wait 300
said Knob 1, CC 75 decay
spin K1 -1
release FX
wait 300
said Play page, bank A
# a key: its chord is not said (the notes played are never read out)
tapkey 7
wait 200
unsaid C4
tap SEL
wait 300
said Keys page: Root C, Scale Major, Algorithm Top Lock, Quantize Basic
# SELECT: the Keys page's three pages
spin SELECT 1
wait 300
said KEYS CHORD EDITOR
# the chord editor: SELECT picks the button to edit (its form said)
spin SELECT 1
wait 300
said EDIT B2 M7  inv 0  Close
# SEL: the next page, round
tap SEL
wait 300
said KEYS VOICE AND BASS
tap SEL
wait 300
said KEYS KEY
# LFO tap: LOCK
tap LFO
wait 300
said LOCK OFF
tap LFO
wait 300
said LOCK ON
# D dorian: a chord key or a root is never read out
spin K1 2
wait 300
said Root D
spin K2 2
wait 300
said Scale Major Pentatonic
tapkey 5
wait 200
unsaid major
tapkey 7
wait 200
unsaid C4
tapkey 3
wait 200
unsaid minor
# a knob at its end: said again (an answer to every turn)
spin K2 30
wait 300
said Scale Chromatic
spin K2 1
wait 300
said Scale Chromatic
spin K2 -26
wait 300
said Scale Major
# ALGORITHM, PRESETS
turn ALGO 1
wait 300
said Channel 2
turn ALGO -1
# PRESETS: Live's tracks; with the Live link on, the track Live selects is said by name
tap EDIT
spin SELECT 1
spin K3 1
wait 400
sysex F0 7D 50 54 08 08 F7
sysex F0 7D 50 54 03 04 42 61 73 73 F7
wait 300
said Track Bass
sysex F0 7D 50 54 03 04 2A 42 61 73 73 F7
wait 300
said Track Bass, armed
spin K3 -1
spin SELECT -1
tap SEL
wait 300
# the transport, the buttons' messages
tap PLAY
wait 50
said Play
tap PLAY
wait 50
said Stop
tap OCT+
said OCTAVE +1
tap OCT-
said OCTAVE 0
press ENV
release ENV
press ENV
wait 30
said SUSTAIN LOCKED
release ENV
press ENV
wait 30
said Sustain unlocked
release ENV
tap REC
wait 50
said All notes off
tap SAVE
said SAVED
# the Sequencer: steps, a step past the end, mutes, a track
tap SEQ
wait 300
said Sequencer page, track 1: Steps 16, Hits 0, Rotate 0, Note kick
tapkey 2
wait 50
said Step 2 on
tapkey 2
wait 50
said Step 2 off
key 8 down
key 8 up
wait 300
said Sequencer page, track 4: Steps 12, Hits 0, Rotate 2, Note low tom
tapkey 24
wait 50
said Step 15 not set: track 4 has 12 steps
tapkey 10
wait 50
said Track 1 muted
tapkey 10
wait 50
said Track 1 unmuted
where
said Steps on: none
# Setup, and its Touch page: the velocity and aftertouch settings, a key's velocity (never the pressure)
tap GLO
wait 300
said Setup page: Tempo 96, Clock internal and sent out, Master CC 7 volume, Glow Low
turn SELECT 1
wait 300
said Touch page: Velocity from the keys, Curve 0, Aftertouch per note, AT sens 0
spin K1 -1
wait 300
said Velocity fixed
spin K1 1
wait 300
said Velocity from the keys
spin K2 2
wait 300
said Curve +2
spin K3 1
wait 300
said Aftertouch for the channel
spin K3 -1
wait 300
said Aftertouch per note
spin K4 -1
wait 300
said AT sens -1
key 2 down 90 60
wait 800
unsaid G3
unsaid velocity
unsaid Pressure
key 2 up
wait 100
where
said Touch page: Velocity from the keys, Curve +2, Aftertouch per note, AT sens -1. Last velocity
spin K1 -1
spin K2 -2
spin K3 -1
spin K4 1
wait 300
