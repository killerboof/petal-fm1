# SPDX-License-Identifier: GPL-3.0-only
# PETAL: the Remote Script's real output into the firmware (host simulator), and the firmware's real output into the
# script: the two halves of the Live link speak the same bytes. Usage: roundtrip.py HOST_BINARY OUT_DIR
import sys, os, subprocess, re
sys.argv_saved = list(sys.argv); here = os.path.dirname(os.path.abspath(__file__))
exec(open(os.path.join(here, "test_petal_script.py")).read().split("fails = 0")[0])   # the stand-in Live, Song, Petal
host, out = sys.argv_saved[1], sys.argv_saved[2]
song = Song(True); song.root_note = 2; song.scale_name = "Dorian"
c = types.SimpleNamespace(song_=song, handle=lambda: 7); p = Petal(c)
p.receive_midi((0xF0, 0x7D, 0x50, 0x54, 0x04, 7, 0xF7))       # the FM-1's hello, as the firmware sends it (0.7: its protocol)
hexs = lambda t: " ".join("%02X" % b for b in t)
lines = ["wait 300", "tap EDIT", "spin SELECT 1", "spin K3 1", "sysex_out"]
for f in p.sent:                                               # the script's answer, into the FM-1
    lines.append(("sysex " + hexs(f)) if f[0] == 0xF0 else "midi USB %02X %02X %02X" % f)
lines += ["wait 50", "expect root 2", "expect scale 4", "expect live_seen 1", "expect live_val0 64",
          "tap SEL", "spin K1 1", "spin K1 1", "wait 50", "sysex_out",
          "tap HOME", "spin SELECT 1", "spin SELECT 1", "spin SELECT 1", "spin SELECT 1", "expect live_bank 1",
          "spin K1 1", "spin K1 1", "spin K1 1", "spin K4 1", "tap REC", "wait 50"]
os.makedirs(out, exist_ok=True)
open(os.path.join(out, "rt.ctl"), "w").write("\n".join(lines) + "\n")
log = subprocess.run([host, os.path.join(out, "rt.ctl"), out], capture_output=True, text=True).stdout
print("\n".join(l for l in log.splitlines() if "ok" in l or "FAIL" in l))
frames = [tuple(int(x, 16) for x in m.group(1).split()) for m in re.finditer(r"sysex< ((?:[0-9A-F]{2} ?)+)", log)]
key = [f for f in frames if f[:5] == (0xF0, 0x7D, 0x50, 0x54, 0x01)]
ok = "FAIL" not in log and key
if key:
    p.receive_midi(key[-1])                                    # the firmware's key frame, into the script
    print("  the FM-1's own frame %s into the script: Live now root %d, %s" % (hexs(key[-1]), song.root_note, song.scale_name))
    ok = ok and song.root_note == 4 and song.scale_name == "Dorian"
# the FM-1's Live bank knobs and REC, as the firmware sent them, into the script
outs = [tuple(int(x, 16) for x in m.group(1).split()) for m in
        re.finditer(r"ms: (BF [0-9A-F]{2} [0-9A-F]{2}) -> USB", open(os.path.join(out, "midi_out.txt")).read())]
dev = song.view.selected_track.view.selected_device
ff0, mode0 = dev.parameters[1].value, dev.parameters[4].value
for f in outs:
    if 102 <= f[1] <= 111 and f[1] != 106:
        p.receive_midi(f)
turned = sum(f[2] - 64 for f in outs if f[1] == 102)
print("  the FM-1's knob frames %s into the script: Filter Freq %.1f -> %.1f, Mode %g -> %g, %s armed" % (
    [hexs(f) for f in outs if f[1] in (102, 105, 111)], ff0, dev.parameters[1].value, mode0, dev.parameters[4].value,
    song.view.selected_track.name if song.view.selected_track.arm else "nothing"))
ok = ok and turned > 0 and abs(dev.parameters[1].value - (ff0 + turned * 19980.0 / 127)) < 1e-6 \
    and dev.parameters[4].value == mode0 + 1 and song.view.selected_track.arm
print("round trip passed" if ok else "round trip FAILED"); sys.exit(0 if ok else 1)
