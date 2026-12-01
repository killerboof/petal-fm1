# SPDX-License-Identifier: MPL-2.0
# PETAL: the swing measured from a scenario's MIDI out (midi_out.txt): the hat's on-beat gap over the pair.
# Usage: check_swing.py midi_out.txt EXPECTED (0.75 for swing 3). Exit 1 if more than 1 % off, or too few notes.
import re, sys
t = [int(m.group(1)) for l in open(sys.argv[1]) for m in [re.match(r"(\d+) ms: 99 2A", l)] if m]
d = [b - a for a, b in zip(t, t[1:])]
if len(d) < 8:
    print("too few hat notes:", len(t)); sys.exit(1)
r = sum(d[0:8:2]) / sum(d[0:8])
print("swing ratio %.3f (expected %s), gaps %s" % (r, sys.argv[2], d[:6]))
sys.exit(0 if abs(r - float(sys.argv[2])) < 0.01 else 1)
