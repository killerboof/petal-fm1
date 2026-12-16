# PETAL 0.8: the Live pages after D: LIVE, MIX, SESSION (Live is told which: CC 118); MIX's PRESETS (relative CC 112),
# SESSION's PRESETS (scenes) and keys (clips: CC 119 for a white key, 85 for a black one, no notes); the Live pages
# setting; holding EDIT and GLO (Automation Arm, metronome)
wait 1500
tap EDIT
spin SELECT 1
spin K3 1
expect live_link 1
sysex F0 7D 50 54 08 08 F7
tap HOME
spin SELECT 1
spin SELECT 1
spin SELECT 1
expect bank 3
# SELECT stops at D (the banks tab); FX: the Live tab
spin SELECT 1
expect live_bank 0
expect bank 3
out
tap FX
expect live_bank 1
expect_out USB BF 76 01
out
spin PRESET 1
expect_out USB BF 70 41
expect_no_out USB BF 70 01
out
spin SELECT 1
expect live_bank 2
expect_out USB BF 76 02
out
spin PRESET -1
expect_out USB BF 70 3F
sysex F0 7D 50 54 03 0B 4D 49 58 20 56 4F 4C 55 4D 45 F7
sysex F0 7D 50 54 03 00 43 68 6F 72 64 73 F7
sysex F0 7D 50 54 03 01 42 61 73 73 F7
sysex F0 7D 50 54 03 02 44 72 75 6D 73 F7
sysex F0 7D 50 54 03 03 50 61 64 F7
sysex F0 7D 50 54 03 07 2D 36 2E 30 20 64 42 F7
sysex F0 7D 50 54 03 08 30 2E 30 20 64 42 F7
sysex F0 7D 50 54 03 09 2D 31 32 20 64 42 F7
sysex F0 7D 50 54 03 0A 2D 69 6E 66 20 64 42 F7
sysex F0 7D 50 54 03 0C 43 68 6F 72 64 73 F7
sysex F0 7D 50 54 03 0D 42 61 73 73 F7
sysex F0 7D 50 54 03 0E 44 72 75 6D 73 F7
sysex F0 7D 50 54 03 0F 50 61 64 F7
midi USB BF 66 60
midi USB BF 67 6C
midi USB BF 68 50
midi USB BF 69 00
sysex F0 7D 50 54 0A 7F 30 10 18 10 60 7F 0C 7F 70 10 0A 50 30 7F 09 F7
wait 1400
shot mix.png
out
spin SELECT 1
expect live_bank 3
expect_out USB BF 76 03
out
spin PRESET 1
expect_out USB BF 6B 41
out
tapkey w5
expect_out USB BF 77 05
expect_no_out USB 90
out
tapkey b2
expect_out USB BF 55 02
sysex F0 7D 50 54 03 0B 53 45 53 53 49 4F 4E F7
sysex F0 7D 50 54 03 10 49 6E 74 72 6F F7
sysex F0 7D 50 54 03 11 56 65 72 73 65 F7
sysex F0 7D 50 54 03 12 43 68 6F 72 75 73 F7
sysex F0 7D 50 54 03 13 4F 75 74 72 6F F7
sysex F0 7D 50 54 09 05 7F 30 10 01 7F 30 10 02 00 00 00 00 7F 30 10 03 10 60 7F 02 00 00 00 00 10 60 7F 03 10 60 7F 01 00 00 00 00 7F 70 10 03 7F 70 10 01 7F 70 10 04 50 30 7F 03 50 30 7F 01 00 00 00 05 00 00 00 00 F7
wait 1400
shot session.png
# SESSION's key lights: Live's clips, not the chords (playing lit, stopped at mid, empty dark; no chord block)
expect wlit1 1
expect wlit4 1
expect wlit2 0
expect white_mid 9345
expect type_backlit 0
# back: SESSION, MIX, LIVE; SELECT stops at LIVE; FX: the banks (D, as left), FX again: LIVE, the page left
spin SELECT -1
expect live_bank 2
spin SELECT -1
expect live_bank 1
spin SELECT -1
expect live_bank 1
spin SELECT 1
tap FX
expect live_bank 0
expect bank 3
tap FX
expect live_bank 2
tap FX
expect live_bank 0
# the Live pages setting: LIVE only (GLO, page 3, KNOB 3): past LIVE nothing
tap GLO
spin SELECT 1
spin SELECT 1
spin K3 2
expect live_pages 2
tap HOME
tap FX
expect live_bank 1
out
spin SELECT 1
expect live_bank 1
expect_no_out USB BF 76 02
tap GLO
spin K3 -2
expect live_pages 0
tap HOME
# holds: EDIT, Automation Arm; GLO, the metronome (no page change)
out
press EDIT
wait 700
release EDIT
expect_out USB BF 56 7F
expect view 0
out
press GLO
wait 700
release GLO
expect_out USB BF 57 7F
expect view 0
