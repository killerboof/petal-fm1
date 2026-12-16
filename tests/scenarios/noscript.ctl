# 0.7.1: the Live link on and nothing from Live: after 4 s the FM-1 says so once, and the Ableton Live page says where
# the Remote Script is; a word from Live (the script) ends it
wait 1500
tap EDIT
spin SELECT 1
spin K3 1
expect live_link 1
wait 2000
expect live_none 0
wait 2500
expect live_none 1
wait 1500
shot noscript.png
sysex F0 7D 50 54 08 07 F7
wait 300
expect live_seen 1
shot linked.png
