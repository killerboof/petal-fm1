# PETAL's README screenshots (tools/petal_screens.sh): Graphite, linked to Live, a chord held, the LIVE bank
wait 1500
tap EDIT
wait 50
spin SELECT 1
spin K3 2
expect live_link 2
sysex F0 7D 50 54 02 05 35 15 F7
sysex F0 7D 50 54 03 00 43 75 74 6F 66 66 F7
sysex F0 7D 50 54 03 01 52 65 73 6F 6E 61 6E 63 65 F7
sysex F0 7D 50 54 03 02 44 72 69 76 65 F7
sysex F0 7D 50 54 03 03 45 6E 76 20 41 6D 74 F7
sysex F0 7D 50 54 03 04 43 68 6F 72 64 73 F7
sysex F0 7D 50 54 03 05 57 61 76 65 74 61 62 6C 65 F7
sysex F0 7D 50 54 03 06 56 65 72 73 65 F7
sysex F0 7D 50 54 03 07 31 2E 32 20 6B 48 7A F7
sysex F0 7D 50 54 03 08 33 38 20 25 F7
sysex F0 7D 50 54 03 09 34 2E 35 20 64 42 F7
sysex F0 7D 50 54 03 0A 36 32 20 25 F7
midi USB BF 66 4E
midi USB BF 67 30
midi USB BF 68 28
midi USB BF 69 4F
sysex F0 7D 50 54 05 09 00 01 30 09 F7
sysex F0 7D 50 54 06 7F 4B 22 0C F7
wait 2500
shot screen-live-link.png
tap HOME
wait 200
key 4 down
key 8 down
key 11 down
wait 2000
shot screen-play.png
shot card.png
key 4 up
key 8 up
key 11 up
spin SELECT 1
spin SELECT 1
spin SELECT 1
spin SELECT 1
wait 2500
shot screen-live-bank.png
tap SEL
tap SEL
spin SELECT -1
wait 1500
shot screen-chord-editor.png
