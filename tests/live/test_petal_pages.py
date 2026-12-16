# SPDX-License-Identifier: GPL-3.0-only
# PETAL 0.8: the Remote Script's Live pages (LIVE's device pages with Live's banks and the next device, MIX, SESSION's
# grid, black keys, Automation Arm, the metronome) against a stand-in for Live's API. Not Live itself.
import sys, types, os, importlib
from contextlib import contextmanager

Live = types.ModuleType("Live")
Live.MidiMap = types.SimpleNamespace(forward_midi_cc=lambda h, m, ch, cc: None)
Live.Song = types.SimpleNamespace(RecordingQuantization=types.SimpleNamespace(rec_q_no_q=0, rec_q_sixtenth=5))
sys.modules["Live"] = Live
fw = types.ModuleType("_Framework"); csm = types.ModuleType("_Framework.ControlSurface")
class ControlSurface:
    def __init__(self, c): self._c_instance = c; self.sent = []; self.msgs = []
    @contextmanager
    def component_guard(self): yield
    def show_message(self, m): self.msgs.append(m)
    def log_message(self, m): self.msgs.append(m)
    def song(self): return self._c_instance.song_
    def _send_midi(self, b): self.sent.append(tuple(b))
    def build_midi_map(self, h): pass
    def receive_midi(self, b):
        if b and b[0] == 0xF0: self.handle_sysex(b)
    def handle_sysex(self, b): pass
    def update_display(self): pass
    def disconnect(self): pass
csm.ControlSurface = ControlSurface
sys.modules["_Framework"] = fw; sys.modules["_Framework.ControlSurface"] = csm

class Param:
    def __init__(s, name, lo=0.0, hi=1.0, v=0.0, q=False):
        s.name, s.min, s.max, s.value, s.is_quantized, s.is_enabled = name, lo, hi, v, q, True
    def str_for_value(s, v): return "%.2f" % v
class Device:
    def __init__(s, name, n): s.name = name; s.parameters = [Param("Device On", 0, 1, 1, True)] + [Param("%s %d" % (name[:2], i)) for i in range(1, n + 1)]
class Rack(Device):                    # an Audio Effect Rack: 16 macros, 8 of them on view
    can_have_chains = True
    def __init__(s, name, shown): Device.__init__(s, name, 16); s.visible_macro_count = shown
class Clip:
    def __init__(s, color=0x40A0FF): s.color, s.is_playing, s.is_triggered, s.is_recording, s.name = color, False, False, False, "c"
class Slot:
    def __init__(s, clip=None): s.clip = clip; s.fired = 0
    @property
    def has_clip(s): return s.clip is not None
    def fire(s): s.fired += 1
class Mixer:
    def __init__(s): s.volume = Param("Track Volume", 0, 1, 0.85); s.panning = Param("Track Panning", -1, 1, 0); s.sends = [Param("Send A"), Param("Send B")]
class Track:
    def __init__(s, name, devs, clips):
        s.name, s.devices = name, devs
        s.view = types.SimpleNamespace(selected_device=devs[0] if devs else None)
        s.arm, s.can_be_armed, s.color, s.mute, s.solo = False, True, 0xFF0000, False, False
        s.mixer_device = Mixer(); s.clip_slots = [Slot(Clip() if c else None) for c in clips]; s.stopped = 0; s.dups = []
    def stop_all_clips(s): s.stopped += 1
    def duplicate_clip_slot(s, i): s.dups.append(i)
class Scene:
    def __init__(s, name): s.name, s.fired = name, 0
    def fire(s): s.fired += 1
class Song:
    def __init__(s):
        s.root_note, s.scale_name, s.scale_intervals = 0, "Major", (0, 2, 4, 5, 7, 9, 11)
        s.is_playing = s.record_mode = s.session_record = s.metronome = s.arrangement_overdub = False
        s.session_automation_record = False
        s.tempo, s.current_song_time, s.signature_numerator = 120.0, 0.0, 4
        tr = [Track("T%d" % i, [Device("Operator", 9), Device("Reverb", 3)] if i == 0 else [], [i % 2, 1, 0, 0, 0, 0]) for i in range(6)]
        s.visible_tracks = s.tracks = tr
        s.scenes = [Scene("S%d" % i) for i in range(6)]
        s.view = types.SimpleNamespace(selected_track=tr[0], selected_scene=s.scenes[0], detail_clip=None, highlighted_clip_slot=None)
        s.view.select_device = lambda d: setattr(s.view.selected_track.view, "selected_device", d)
        s.stops = s.taps = 0
    def stop_all_clips(s): s.stops += 1
    def tap_tempo(s): s.taps += 1

fails = 0
def check(ok, what):
    global fails
    print(("  ok   " if ok else "  FAIL ") + what)
    fails += 0 if ok else 1
def names(p, lo=0, hi=20):
    return {x[5]: bytes(x[6:-1]).decode() for x in p.sent if x[:5] == (0xF0, 0x7D, 0x50, 0x54, 0x03) and lo <= x[5] < hi}

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "live"))
for banks in (False, True):
    gen = types.ModuleType("_Generic"); devmod = types.ModuleType("_Generic.Devices")
    if banks:                          # Live's own banks: Operator's in two banks of 8, the 9th alone
        devmod.parameter_banks = lambda d: ([d.parameters[1:9], d.parameters[9:10] + [None] * 7] if d.name == "Operator" else [])
        sys.modules["_Generic"] = gen; sys.modules["_Generic.Devices"] = devmod
    else:
        sys.modules.pop("_Generic", None); sys.modules.pop("_Generic.Devices", None)
    sys.modules.pop("PETAL.petal", None); sys.modules.pop("PETAL", None)
    petal = importlib.import_module("PETAL.petal")
    print("Live's banks" if banks else "no _Generic: the parameters in order")
    song = Song(); c = types.SimpleNamespace(song_=song, handle=lambda: 0)
    p = petal.Petal(c)
    p.receive_midi((0xF0, 0x7D, 0x50, 0x54, 0x04, 8, 0xF7))
    p.receive_midi((0xBF, 118, 1)); p.sent.clear(); p.update_display()
    n = names(p)
    check(n.get(0) == "Op 1" and n.get(11) == "Operator 1/3", "LIVE: Operator's first page, the title %r" % n.get(11))
    p.receive_midi((0xBF, 112, 65)); p.receive_midi((0xBF, 112, 65)); p.sent.clear(); p.update_display()
    n = names(p)
    check(n.get(0) == "Op 9" and n.get(1) == "" and (0xBF, 112, 2) in p.sent, "PRESETS twice: page 3, Op 9 alone, the page sent back")
    p.receive_midi((0xBF, 112, 65)); p.sent.clear(); p.update_display()
    n = names(p)
    check(song.view.selected_track.view.selected_device.name == "Reverb" and n.get(0) == "Re 1" and n.get(11) == "Reverb 1/1",
          "past the last page: the next device (Reverb), its first page")
    p.receive_midi((0xBF, 112, 63)); p.sent.clear(); p.update_display()
    check(song.view.selected_track.view.selected_device.name == "Operator" and names(p).get(11) == "Operator 3/3",
          "back before the first: the device before, its last page")
    # a Rack with 8 macros showing: two pages, Macro 1-4 and 5-8, never the 8 hidden
    tr = song.visible_tracks[0]; rack = Rack("Audio Effect Rack", 8); tr.devices.append(rack); song.view.select_device(rack)
    p.sent.clear(); p.update_display()
    check(names(p).get(11).endswith(" 1/2") and names(p).get(0) == "Au 1", "a Rack, 8 macros on view: 2 pages, %r" % names(p).get(11))
    p.receive_midi((0xBF, 112, 65)); p.sent.clear(); p.update_display()
    check(names(p).get(0) == "Au 5" and names(p).get(3) == "Au 8", "its page 2: macros 5-8")
    p.receive_midi((0xBF, 112, 65)); p.update_display()
    check(tr.view.selected_device.name == "Operator", "past page 2: round to the first device, no empty pages")
    rack.visible_macro_count = 16; song.view.select_device(rack); p.sent.clear(); p.update_display()
    check(names(p).get(11).endswith(" 1/4"), "16 macros on view: 4 pages")
    # an FM-1 before protocol 8 (absolute 0..3): each change a step, so the pages are the device's own
    rack.visible_macro_count = 8; p.receive_midi((0xBF, 112, 1)); p.sent.clear(); p.update_display()
    check(names(p).get(0) == "Au 5" and (0xBF, 112, 1) in p.sent, "older FM-1, 0 to 1: page 2")
    p.receive_midi((0xBF, 112, 2)); p.update_display()
    check(tr.view.selected_device.name == "Operator", "older FM-1, 1 to 2: past the Rack's 2 pages, the next device")
    tr.devices.remove(rack); song.view.select_device(tr.devices[0]); p._abs_last = 0
    # MIX
    p.receive_midi((0xBF, 118, 2)); p.sent.clear(); p.update_display()
    n = names(p)
    check(n.get(11) == "MIX VOLUME" and n.get(0) == "T0" and n.get(3) == "T3" and n.get(12) == "T0", "MIX: four tracks' names, volume")
    check(n.get(7) == "0.85", "MIX: Live's value text for the volume")
    p.receive_midi((0xBF, 102, 65)); check(abs(song.tracks[0].mixer_device.volume.value - (0.85 + 1 / 127)) < 1e-9, "MIX: KNOB 1 turns T0's volume")
    p.receive_midi((0xBF, 112, 65)); p.sent.clear(); p.update_display()
    check(names(p).get(11) == "MIX PAN", "MIX: PRESETS, pan")
    p.receive_midi((0xBF, 112, 65)); p.receive_midi((0xBF, 104, 70)); check(abs(song.tracks[2].mixer_device.sends[0].value - 6 / 127) < 1e-9, "MIX send A: KNOB 3 turns T2's send A")
    cols = [x for x in p.sent if x[:5] == (0xF0, 0x7D, 0x50, 0x54, 0x0A)]
    check(cols and cols[-1][5:9] == (0x7F, 0, 0, 8 | 16), "MIX: the tracks' colours, T0 selected")
    # SESSION
    p.receive_midi((0xBF, 118, 3)); p.sent.clear(); p.update_display()
    g = [x for x in p.sent if x[:5] == (0xF0, 0x7D, 0x50, 0x54, 0x09)]
    check(len(g) == 1 and len(g[0]) == 4 + 1 + 1 + 64 + 1, "SESSION: the grid sent (selected cell, 16 cells)")
    cells = g[0][6:-1]
    check(g[0][5] == 0 and cells[3] == 0 and cells[7] == 1 and cells[4 * 4 + 3] == 1, "the cells: T0 S0 empty, T0 S1 a clip, T1 S0 a clip")
    p.receive_midi((0xBF, 119, 1 * 4 + 1)); check(song.tracks[1].clip_slots[1].fired == 1 and song.view.selected_track is song.tracks[1], "white key: T1 S1 launched, T1 selected")
    song.tracks[1].clip_slots[1].clip.is_playing = True; p.sent.clear(); p.update_display()
    g = [x for x in p.sent if x[:5] == (0xF0, 0x7D, 0x50, 0x54, 0x09)]
    check(g and g[-1][5] == 1 * 4 + 1 and g[-1][6 + (1 * 4 + 1) * 4 + 3] == 2, "the grid: that cell playing and selected")
    p.receive_midi((0xBF, 85, 2)); check(song.scenes[2].fired == 1, "black key 3: scene 3 launched")
    p.receive_midi((0xBF, 85, 5)); check(song.tracks[1].stopped == 1, "black key 6: T1 stopped")
    p.receive_midi((0xBF, 85, 8)); check(song.stops == 1, "black key 9: all stopped")
    p.receive_midi((0xBF, 85, 9)); check(song.taps == 1, "black key 10: tap tempo")
    song.view.selected_track = song.tracks[1]; song.view.selected_scene = song.scenes[1]
    p.receive_midi((0xBF, 85, 10)); check(song.tracks[1].dups == [1], "black key 11: the selected clip duplicated")
    song.view.selected_track = song.tracks[5]; song.view.selected_scene = song.scenes[4]; p.sent.clear(); p.update_display()
    n = names(p)
    check(n.get(12) == "T4" and n.get(13) == "T5" and n.get(14) == "" and n.get(16) == "S4", "the grid follows the selection: T4.., S4..")
    p.receive_midi((0xBF, 86, 127)); check(song.session_automation_record, "hold EDIT: Automation Arm on")
    p.receive_midi((0xBF, 87, 127)); check(song.metronome, "hold GLO: the metronome on")
    said = [bytes(x[5:-1]) for x in p.sent if x[:5] == (0xF0, 0x7D, 0x50, 0x54, 0x07)]
    check(b"Metronome on" in said and b"Automation arm on" in said, "both answered on the FM-1")
# the Main track selected: Live raises RuntimeError for its mute / solo / arm; the script carries on
class MainTrack(Track):
    def __getattribute__(s, n):
        if n in ("mute", "solo", "arm", "can_be_armed"): raise RuntimeError("Main track has no '%s' property!" % n)
        return object.__getattribute__(s, n)
song = Song(); m = MainTrack("Main", [Device("Limiter", 2)], [0] * 6); song.view.selected_track = m
c = types.SimpleNamespace(song_=song, handle=lambda: 0); p = petal.Petal(c)
p.receive_midi((0xF0, 0x7D, 0x50, 0x54, 0x04, 8, 0xF7))
try:
    p.update_display(); p.receive_midi((0xBF, 118, 2)); p.update_display(); ok = True
except Exception as e:
    ok = False; print(e)
check(ok and any(x[:5] == (0xF0,0x7D,0x50,0x54,0x06) for x in p.sent), "the Main track selected: no error, its info sent")
# an FM-1 that said hello before the script ran: its key links it, and the protocol goes first
song = Song(); c = types.SimpleNamespace(song_=song, handle=lambda: 0); p = petal.Petal(c); p.update_display(); p.sent.clear()
p.receive_midi((0xF0, 0x7D, 0x50, 0x54, 0x01, 0, 0x35, 0x15, 0xF7))
check(p.sent and p.sent[0] == (0xF0,0x7D,0x50,0x54,0x08,8,0xF7), "linked by the FM-1's key: the protocol sent first")
print("all passed" if not fails else "%d FAILED" % fails); sys.exit(1 if fails else 0)
