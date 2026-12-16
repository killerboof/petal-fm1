# PETAL 0.3 for Ableton Live: the clock heard drives the chord engine; Record tight; the keys channel; drum
# velocity; the Live link (SysEx key sync both ways, the Live bank). Chords ch 1, bass ch 2.
fixed
wait 300
# ---- the clock: Setup KNOB 2 to External; 50 ticks 21 ms apart (about 119 BPM): the chord engine follows
tap GLO
spin K2 2
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
midi USB F8 00 00
wait 21
# (each simulated tick is the 21 ms wait and the command itself: about 23 ms, 109 BPM)
expect ext_bpm >100
expect ext_bpm <125
wait 30
expect cr_bpm >100
expect cr_bpm <125
# the clock stops: back to the Setup tempo after a second
wait 1100
expect ext_bpm 0
wait 30
expect cr_bpm 96
spin K2 -2
out
# ---- Record tight (MIDI page 2, KNOB 2): a strum plays the chord at once (M latched, C4's key: C3 E3 G3)
tapkey b8
tap ARP
spin K1 8
expect pf_mode 8
tap EDIT
spin SELECT 1
spin K2 1
out
key w4 down
wait 2
expect_out USB 90 3C 64
expect_out USB 90 40 64
expect_out USB 90 43 64
key w4 up
wait 50
spin K2 -1
tap ARP
spin K1 -8
out
# ---- the keys channel (MIDI page 2, KNOB 1 to 3): the key pressed, as played (C4), on channel 3
tap EDIT
spin K1 3
key w4 down
wait 20
expect_out USB 92 3C 64
expect_out USB 90 40 64
key w4 up
wait 20
expect_out USB 82 3C 00
spin K1 -3
tapkey b8
out
# ---- the drums (MIDI page 3): the kick at velocity 80
spin SELECT 1
spin K1 -20
tap SEQ
spin K2 4
tap PLAY
wait 60
expect_out USB 99 24 50
tap PLAY
out
tap HOME
out
# ---- the Live link (MIDI page 2, KNOB 3): hello, then the key (C major: intervals 0 2 4 5 7 9 11 = 0x35 0x15)
tap EDIT
spin SELECT 1
spin SELECT 1
sysex_out
spin K3 1
expect_sysex F0 7D 50 54 04 07 F7
expect_sysex F0 7D 50 54 01 00 35 15 F7
sysex_out
# Live sends D dorian (intervals 0 2 3 5 7 9 10 = 0x2D 0x0D): PETAL takes it, and sends nothing back
sysex F0 7D 50 54 02 02 2D 0D F7
wait 30
expect root 2
expect scale 4
expect live_seen 1
sysex_out
wait 50
# a name and a value from Live
sysex F0 7D 50 54 03 00 43 75 74 6F 66 66 F7
expect live_name0 1
midi USB BF 66 40
expect live_val0 64
# the Live bank (Play page, after D): KNOB 1 sends CC 102 on channel 16; PRESETS the page, ALGORITHM the track,
# SAVE launches, PLAY is Live's transport (not the drums)
tap HOME
spin SELECT 1
spin SELECT 1
spin SELECT 1
spin SELECT 1
expect live_bank 1
out
# the knobs go to Live relative: 64 + the turn (Live's switches and lists step without fighting the knob)
spin K1 2
expect_out USB BF 66 42
expect live_val0 66
out
spin K1 -1
expect_out USB BF 66 3F
expect live_val0 65
# Live's echo while the knob turns does not pull it back; Live's value after that does
midi USB BF 66 40
expect live_val0 65
wait 500
midi USB BF 66 50
expect live_val0 80
# REC tapped in the LIVE bank: arm Live's track selected (CC 111), not Record, no notes cut
out
tap REC
expect_out USB BF 6F 7F
expect_no_out USB BF 6E 7F
expect_no_out USB B0 7B 00
# PRESETS in the LIVE bank: the page of the device's parameters (CC 112), 1..4 and round; not the track
out
spin PRESET 1
expect_out USB BF 70 01
expect_no_out USB BF 6A 41
expect live_page 1
spin PRESET 1
spin PRESET 1
spin PRESET 1
expect live_page 0
expect_out USB BF 70 00
spin PRESET -1
expect live_page 3
expect_out USB BF 70 03
# Live's page (hello, a new device) is taken; a bad one is not
midi USB BF 70 00
expect live_page 0
midi USB BF 70 09
expect live_page 0
# SAVE held a second on the LIVE bank: quantize the clip selected (CC 113), no scene launched; a tap still launches
out
press SAVE
wait 1100
expect_out USB BF 71 7F
release SAVE
wait 50
expect_no_out USB BF 6C 7F
out
tap SAVE
expect_out USB BF 6C 7F
expect_no_out USB BF 71 7F
spin ALGO -1
expect_out USB BF 6A 3F
expect_no_out USB BF 6B 3F
spin ALGO 1
expect_out USB BF 6A 41
tap SAVE
expect_out USB BF 6C 7F
tap PLAY
expect_out USB BF 6D 7F
expect_no_out USB FA 00 00
expect playing 0
wait 30
shot live-bank.png
# Live's display: the knob's value as Live shows it, the song position and tempo, the track's color, R S M
sysex F0 7D 50 54 03 07 31 2E 32 20 6B 48 7A F7
sysex F0 7D 50 54 05 0C 00 03 35 09 F7
sysex F0 7D 50 54 06 7F 20 10 0D F7
sysex F0 7D 50 54 03 04 42 61 73 73 F7
wait 2000
expect live_vlen0 7
shot live-display.png
# 0.7: Live's actions on holds (HOME Undo, SEL Redo, ARP Capture, SEQ Session Record): an older Remote Script (no
# protocol said) gets nothing sent, the hold still takes no page; then with protocol 7 each sends its CC; a tap is the page
out
press SEQ
wait 700
release SEQ
wait 30
expect view 0
expect_no_out USB BF 75 01
sysex F0 7D 50 54 08 07 F7
wait 1400
press SEQ
wait 350
shot live-hold.png
wait 350
release SEQ
wait 30
expect_out USB BF 75 01
expect view 0
out
press HOME
wait 700
release HOME
expect_out USB BF 72 7F
out
press SEL
wait 700
release SEL
expect_out USB BF 73 7F
expect view 0
out
press ARP
wait 700
release ARP
expect_out USB BF 74 7F
expect view 0
out
tap SEQ
wait 30
expect view 3
expect_no_out USB BF 75 01
tap HOME
wait 30
expect view 0
# Live's answer across the top bar; Live playing and recording: the red dot
sysex F0 7D 50 54 07 4D 49 44 49 20 63 61 70 74 75 72 65 64 F7
wait 60
shot live-answer.png
wait 1500
sysex F0 7D 50 54 05 09 00 01 30 09 05 F7
wait 60
shot live-rec.png
sysex F0 7D 50 54 05 09 00 01 30 09 00 F7
# the key changed here goes to Live: E (root 4), dorian
tap SEL
spin K1 1
spin K1 1
wait 30
expect root 4
expect_sysex F0 7D 50 54 01 04 2D 0D F7
sysex_out
# a new USB session (the computer again): hello and the key again
usb unplug
wait 50
usb plug
wait 50
expect_sysex F0 7D 50 54 04 07 F7
expect_sysex F0 7D 50 54 01 04 2D 0D F7
# On + PLAY (KNOB 3 once more): PLAY/STOP is Live's transport on any page; the drums do not start here
tap EDIT
spin K3 1
expect live_link 2
tap HOME
spin SELECT -1
expect live_bank 0
out
tap PLAY
expect_out USB BF 6D 7F
expect_no_out USB FA 00 00
expect playing 0
tap SEQ
out
tap PLAY
expect_out USB BF 6D 7F
expect playing 0
# REC tapped: Live's Record (CC 110), no notes cut; REC held (800 ms): all notes off, not Record
tap HOME
tapkey b8
key w4 down
wait 20
out
tap REC
expect_out USB BF 6E 7F
expect_no_out USB B0 7B 00
expect chord_notes 3
out
press REC
wait 900
expect_out USB B0 7B 00
expect chord_notes 0
release REC
expect_no_out USB BF 6E 7F
key w4 up
tapkey b8
tap EDIT
spin K3 -1
expect live_link 1
# the link On (not PLAY): REC is all notes off at once
out
tap REC
expect_out USB B0 7B 00
expect_no_out USB BF 6E 7F
# the link on (not PLAY): PLAY starts PETAL's own drums again
tap SEQ
out
tap PLAY
expect_no_out USB BF 6D 7F
expect playing 1
tap PLAY
# the link off: Live's frames are ignored
tap EDIT
spin K3 -1
sysex F0 7D 50 54 02 00 35 15 F7
wait 30
expect root 4
