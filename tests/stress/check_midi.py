# SPDX-License-Identifier: MPL-2.0
# PETAL: replays a scenario's complete MIDI out (midi_out.txt): no double note-on, no stray note-off, nothing left on,
# per channel and note. Exit 1 on any. (The simulator's own notes_on counts only the first 4096 messages per check.)
import sys, re
# replay the MIDI out: per (channel, note) a note must be off before it is on again, and an off must follow an on
state, problems, n_on = {}, [], 0
for line in open(sys.argv[1]):
    m = re.search(r"\b([89][0-9A-Fa-f]) ([0-9A-Fa-f]{2}) ([0-9A-Fa-f]{2})\b", line)
    if not m or "USB" not in line: continue
    st, note, vel = int(m.group(1), 16), int(m.group(2), 16), int(m.group(3), 16)
    ch, on = st & 15, (st & 0xF0) == 0x90 and vel > 0
    key = (ch, note)
    if on:
        n_on += 1
        if state.get(key): problems.append("double note-on ch%d note %d" % (ch + 1, note))
        state[key] = 1
    else:
        if not state.get(key): problems.append("stray note-off ch%d note %d" % (ch + 1, note))
        state[key] = 0
left = [k for k, v in state.items() if v]
print("note-ons:", n_on, "| double ons / stray offs:", len(problems), "| still on at the end:", left)
for p in problems[:10]: print("  ", p)
sys.exit(1 if problems or left else 0)
