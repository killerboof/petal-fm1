# The key (Keys page 1): root, scale (CoralFlower's 27), algorithm, Quantize. Top: the white keys are the scale's
# degrees, one a key, the tonic on the fifth (C4's key); the screen spells the scale and numbers it
fixed
tap SEL
expect view 1
# D dorian: C4's key is D (D3), the next E, then F ...; m on the tonic: Dm (i)
spin K1 2
spin K2 4
expect scale 4
expect root 2
tapkey b9
key w4 down
expect chord_Dm 1
expect_out USB 90 3E 64
expect_out USB 90 41 64
expect_out USB 90 45 64
key w4 up
key w6 down
expect chord_Fm 1
key w6 up
tapkey b9
out
# M on E (the next key), Quantize Basic: E major (G#, out of the scale, kept)
tapkey b8
key w5 down
expect chord_E 1
expect_out USB 90 44 64
key w5 up
out
# Quantize Full (KNOB 4): the chord moves into the scale, its third a third: E minor (G)
spin K4 1
expect quantize 2
key w5 down
expect chord_Em 1
expect_out USB 90 43 64
expect_no_out USB 90 44 64
key w5 up
spin K4 -1
tapkey b8
out
# Quantize Off: the white keys go chromatic from C (CoralFlower's): the key after C4's is C#
spin K4 -1
expect quantize 0
key w5 down
expect_out USB 90 3D 64
key w5 up
spin K4 1
spin K2 -4
spin K1 -2
expect scale 0
wait 50
press ENV
wait 50
shot scale.png
release ENV
leds
