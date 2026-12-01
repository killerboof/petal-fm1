# SPDX-License-Identifier: MPL-2.0
# PETAL: random gestures on every chord setting (tests/run_tests.sh: seed 1, 150 each); the end of each block checks
# the engine is empty. Usage: gen_stress.py SEED GESTURES > scenario.ctl
import random, sys
# (name, setup lines): each block starts from the Play page with every key up
CONFIGS = [   # PETAL 0.4: CoralFlower's chord model (Keys page 1: K3 algorithm, K4 Quantize; ARP: K1 mode)
 ("top-lock", []),
 ("top", ["tap SEL", "spin K3 -1", "tap HOME"]),
 ("side", ["tap SEL", "spin K3 1", "tap HOME"]),
 ("side-lock", ["tap SEL", "spin K3 2", "tap HOME"]),
 ("quantize-full", ["tap SEL", "spin K4 1", "tap HOME"]),
 ("quantize-off", ["tap SEL", "spin K4 -1", "tap HOME"]),
 ("arp-up", ["tap ARP", "spin K1 1", "tap HOME"]),
 ("arp-updown", ["tap ARP", "spin K1 3", "spin K3 2", "tap HOME"]),
 ("arp-random-latch", ["tap ARP", "spin K1 5", "spin SELECT 1", "tap HOME"]),
 ("arp-repeat", ["tap ARP", "spin K1 7", "tap HOME"]),
 ("strum-up", ["tap ARP", "spin K1 8", "tap HOME"]),
 ("strum-down-slow", ["tap ARP", "spin K1 9", "spin K4 20", "tap HOME"]),
 ("tight-strum-keysch", ["tap ARP", "spin K1 8", "tap EDIT", "spin SELECT 1", "spin K1 3", "spin K2 1", "tap HOME"]),
 ("bass-always", ["tap SEL", "tap SEL", "tap SEL", "spin K1 1", "tap HOME"]),          # (page 3: voice and bass)
 ("inv-auto-drop2", ["tap SEL", "tap SEL", "tapkey b8", "spin K3 4", "tap SEL", "spin K3 1", "tapkey b8", "tap HOME"]),
 ("side-arp-oct", ["tap SEL", "spin K3 1", "tap ARP", "spin K1 2", "spin K3 2", "tap HOME"]),
 ("swing-drums-arp", ["tap EDIT", "spin SELECT 1", "spin K4 3", "tap SEQ", "spin K2 4", "tap PLAY", "tap ARP",
                      "spin K1 1", "tap HOME"]),
]
def block(name, setup, rnd, n):
    L = ["# ---- " + name, "reboot", "fixed", "wait 200"] + setup + ["wait 60", "out"]
    held = set()
    for _ in range(n):
        r = rnd.random()
        if r < 0.04:                                  # mid-play changes: the voicing, the octave
            L += rnd.choice([["tap SEL", "spin SELECT 1", "spin K%d %d" % (rnd.randrange(1, 5), rnd.choice([-1, 1])), "tap HOME"],
                             ["tap SEL", "spin SELECT 1", "spin SELECT 1", "spin K4 %d" % rnd.choice([-1, 1]), "tap HOME"],
                             ["tap OCT+"], ["tap OCT-"], ["tap LFO"]])
            continue
        k = rnd.randrange(0, 27)
        if k == 25:                                   # (Top's HOLD key keeps chords after the keys go up, by design:
            continue                                  # the end-of-block check needs the hands to decide)
        if k in held:
            L.append("key %d up" % k); held.discard(k)
        else:
            L.append("key %d down" % k); held.add(k)
        L.append("wait %d" % rnd.choice([0, 0, 1, 3, 8, 15, 30, 45, 70]))
    for k in sorted(held):
        L.append("key %d up" % k)
    if "latch" in name:                               # the arpeggiator's latch: off, then one chord to end it
        L += ["tap ARP", "spin SELECT 1", "tap HOME", "key 7 down", "wait 20", "key 7 up"]
    if "tap PLAY" in setup:
        L.append("tap PLAY")                          # the drums stopped
    L += ["wait 1500", "expect cr_voices 0", "expect chord_notes 0", "expect bass_notes 0", "expect cr_pending 0",
          "out"]
    return L
seed = int(sys.argv[1]); n = int(sys.argv[2])
rnd = random.Random(seed)
out = []
for name, setup in CONFIGS:
    out += block(name, setup, rnd, n)
print("\n".join(out))
