# Program changes (MIDI only: for the synths PETAL plays). None by default; the MIDI page's KNOB 1 / 2 and PRESETS
# choose them; they go out on the chord and bass channels when chosen and again at power-on; the onboard synth is
# silent whatever happens
wait 300
expect synth_program 0
expect sound 2
tap EDIT
expect view 4
spin K1 5
expect_out USB C0 04 00
out
spin K2 34
expect_out USB C1 21 00
expect_no_out USB C0 04 00
out
# PRESETS steps the chord program, round
spin PRESET 1
expect_out USB C0 05 00
spin PRESET -1
expect_out USB C0 04 00
spin PRESET -1
expect_out USB C0 03 00
expect_no_out USB C1 21 00
out
tap SAVE
reboot
wait 300
# at power-on: the bass's first, then the chord's (on a shared channel the chord's wins)
expect_out USB C1 21 00
expect_out USB C0 03 00
# the chord channel moved onto the bass channel: the chord program wins there
spin ALGO 1
expect chan 1
tap EDIT
out
spin K1 1
expect_out USB C1 04 00
# none: no program change sent
spin K1 -5
spin K2 -40
out
spin PRESET 0
expect voices 0
