# PETAL 0.4.8: PRESETS steps through Ableton Live's tracks on every page (CC 106 on channel 16: 65 next, 63 back;
# the PETAL Remote Script selects the track). PETAL is MIDI only: it never sends a program change, not at power-on,
# not from any control. The MIDI page's KNOB 1 is the chord channel.
wait 300
out
# the Play page
spin PRESET 1
expect_out USB BF 6A 41
spin PRESET -1
expect_out USB BF 6A 3F
# the Keys page, the chord editor, Perform, the drums, MIDI, Setup: the same
tap SEL
out
spin PRESET 1
expect_out USB BF 6A 41
tap SEL
out
spin PRESET 1
expect_out USB BF 6A 41
tap ARP
out
spin PRESET -1
expect_out USB BF 6A 3F
tap SEQ
out
spin PRESET 1
expect_out USB BF 6A 41
tap EDIT
out
spin PRESET 1
expect_out USB BF 6A 41
tap GLO
out
spin PRESET 1
expect_out USB BF 6A 41
# the MIDI page: KNOB 1 the chord channel, KNOB 2 bass, KNOB 3 drums
tap EDIT
expect view 4
spin K1 2
expect chan 2
spin K1 -2
expect chan 0
key 7 down
wait 20
expect_out USB 90 3C 64
key 7 up
wait 20
# Live's track name, at the right of the status line (Live link on)
spin SELECT 1
spin K3 1
sysex F0 7D 50 54 03 04 43 68 6F 72 64 73 F7
wait 60
shot presets.png
spin K3 -1
spin SELECT -1
tap SAVE
reboot
wait 300
expect chan 0
