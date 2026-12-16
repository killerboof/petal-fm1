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
sysex_out
sysex F0 7D 50 54 08 08 F7
wait 300
expect live_seen 1
# (unasked, after no answer: a script just started in Live; the FM-1 says hello again)
expect_sysex F0 7D 50 54 04 08 F7
# the script's answer to that hello (its protocol again): no hello back (0.8.3 looped here)
expect hellos 2
sysex F0 7D 50 54 08 08 F7
wait 100
expect hellos 2
expect live_ver 8
sysex F0 7D 50 54 08 08 F7
wait 100
expect hellos 3
# (a third: Live loaded the script again: hello again)
shot linked.png
