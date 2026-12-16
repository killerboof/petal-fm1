# 0.8.5: the FM-1's first hello lost (Live still opening the port after a reboot), then Live talks (values) with no
# version: the FM-1 asks again so its LIVE pages are the device's own (CC 112 relative), not the old fixed four
wait 1500
tap EDIT
spin SELECT 1
spin K3 1
expect live_link 1
expect hellos 1
expect live_ver 0
midi USB BF 66 40
wait 300
expect live_seen 1
expect hellos 1
wait 2000
expect hellos 2
sysex F0 7D 50 54 08 08 F7
wait 100
expect live_ver 8
wait 5000
expect hellos 2
