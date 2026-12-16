# SPDX-License-Identifier: GPL-3.0-only
# PETAL: the Remote Script (live/PETAL) against a stand-in for Live's API (the Live Object Model's names: Song.root_note,
# scale_name, scale_intervals (Live 12), view.selected_track / selected_scene, Device.parameters ...). Not Live itself.
import sys, types, os
from contextlib import contextmanager

# ---- the stand-in Live
fwd = []
Live = types.ModuleType("Live"); Live.MidiMap = types.SimpleNamespace(
    forward_midi_cc=lambda h, m, ch, cc: fwd.append((ch, cc)))
Live.Song = types.SimpleNamespace(RecordingQuantization=types.SimpleNamespace(rec_q_no_q=0, rec_q_quarter=1, rec_q_eight=2,
                                                                            rec_q_sixtenth=5))
sys.modules["Live"] = Live
class Clip:
    def __init__(s, name): s.name = name; s.quantized = []
    def quantize(s, grid, amount): s.quantized.append((grid, amount))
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
    def __init__(s, name, lo, hi, v, q=False): s.name, s.min, s.max, s.value, s.is_quantized, s.is_enabled = name, lo, hi, v, q, True
    def str_for_value(s, v): return ("%d Hz" % v) if s.name == "Filter Freq" else ("%.2f" % v)
class Device:
    def __init__(s, name, ps): s.name, s.parameters = name, [Param("Device On", 0, 1, 1, True)] + ps
class Track:
    def __init__(s, name, dev, armable=True, color=0xFF8040):
        s.name = name; s.view = types.SimpleNamespace(selected_device=dev); s.arm = False; s.can_be_armed = armable
        s.color, s.mute, s.solo = color, False, False
class Scene:
    def __init__(s, name): s.name, s.fired = name, 0
    def fire(s): s.fired += 1
LIVE12_NAMES = {n: ivs for n, ivs in [("Major", (0,2,4,5,7,9,11)), ("Minor", (0,2,3,5,7,8,10)), ("Dorian", (0,2,3,5,7,9,10)),
                                       ("Harmonic Minor", (0,2,3,5,7,8,11))]}
class Song:
    def __init__(s, live12=True):
        s.root_note, s._scale, s.live12, s.is_playing, s.record_mode = 0, "Major", live12, False, False
        s.exclusive_arm = True
        d1 = Device("Wavetable", [Param("Filter Freq", 20.0, 20000.0, 10010.0), Param("Res", 0.0, 1.0, 0.5),
                                  Param("Osc Pos", 0.0, 1.0, 0.0), Param("Mode", 0, 3, 1, True)] +
                    [Param("P%d" % n, 0.0, 1.0, 0.0) for n in range(5, 11)])   # (11 parameters: page 3 is part full)
        s.visible_tracks = [Track("Chords", d1), Track("Bass", Device("Drift", [Param("Shape", 0.0, 1.0, 0.25)])),
                            Track("Drums", None)]
        s.scenes = [Scene("Intro"), Scene("Verse"), Scene("Chorus")]
        s.tracks = s.visible_tracks
        s.view = types.SimpleNamespace(selected_track=s.visible_tracks[0], selected_scene=s.scenes[0], detail_clip=None,
                                       highlighted_clip_slot=None)
        s.midi_recording_quantization = 0
        s.tempo, s.current_song_time, s.signature_numerator = 120.0, 0.0, 4
        s.session_record = s.metronome = s.arrangement_overdub = False
        s.can_undo = s.can_redo = s.can_capture_midi = False
        s.undos = s.redos = s.captures = 0; s.srec = []
    def undo(s): s.undos += 1
    def redo(s): s.redos += 1
    def capture_midi(s): s.captures += 1
    def trigger_session_record(s, length=None): s.srec.append(length); s.session_record = True
    @property
    def scale_name(s): return s._scale
    @scale_name.setter
    def scale_name(s, n):
        if n not in LIVE12_NAMES: raise ValueError(n)   # a name this Live lacks
        s._scale = n
    @property
    def scale_intervals(s):
        if not s.live12: raise AttributeError
        return list(LIVE12_NAMES[s._scale])
    def start_playing(s): s.is_playing = True
    def stop_playing(s): s.is_playing = False

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "live"))
from PETAL.petal import Petal, mask_of

fails = 0
def check(ok, what):
    global fails
    print(("  ok   " if ok else "  FAIL ") + what); fails += 0 if ok else 1

for live12 in (True, False):
    print("Live 12" if live12 else "Live 11 (scale names only)")
    song = Song(live12); c = types.SimpleNamespace(song_=song, handle=lambda: 7)
    p = Petal(c); p.sent.clear(); fwd.clear()
    p.build_midi_map(1)
    check(fwd == [(15, cc) for cc in list(range(102, 120)) + [85, 86, 87]], "the FM-1's controllers forwarded: channel 16, CC 102..119, 85..87")
    p.update_display(); check(p.sent == [(0xF0,0x7D,0x50,0x54,0x08,8,0xF7)], "before the FM-1 says hello: only the protocol, once")
    p.sent.clear(); p.update_display(); check(p.sent == [], "and nothing more until it does")
    p.receive_midi((0xF0, 0x7D, 0x50, 0x54, 0x04, 0xF7))
    check((0xF0,0x7D,0x50,0x54,0x08,8,0xF7) in p.sent, "hello: the script's protocol (8) back")
    check(any("update the FM-1's firmware" in m for m in p.msgs), "an FM-1 hello without a protocol: update the firmware, said")
    maj = mask_of((0,2,4,5,7,9,11))
    check((0xF0,0x7D,0x50,0x54,0x02,0,maj & 0x7F,maj >> 7,0xF7) in p.sent, "hello: Live's key back (C major)")
    names = [s for s in p.sent if s[:5] == (0xF0,0x7D,0x50,0x54,0x03) and s[5] < 7]
    check(len(names) == 7 and bytes(names[0][6:-1]) == b"Filter Freq" and bytes(names[4][6:-1]) == b"Chords"
          and bytes(names[5][6:-1]) == b"Wavetable" and bytes(names[6][6:-1]) == b"Intro", "hello: the 7 names")
    p.msgs.clear(); p.receive_midi((0xF0, 0x7D, 0x50, 0x54, 0x04, 8, 0xF7))
    check(not any("update" in m for m in p.msgs), "the same protocol: nothing said")
    check((0xBF,102,64) in p.sent and (0xBF,105,42) in p.sent, "hello: the values (Filter Freq half way: 64; Mode 1 of 0..3: 42)")
    p.sent.clear(); p.update_display(); check(p.sent == [], "nothing changed: nothing sent")
    # the knobs
    ff = song.visible_tracks[0].view.selected_device.parameters[1]; mode = song.visible_tracks[0].view.selected_device.parameters[4]
    p.receive_midi((0xBF, 102, 65)); check(abs(ff.value - (10010.0 + 19980.0 / 127)) < 1e-6, "CC 102 = 65 (relative): Filter Freq up one step")
    p.receive_midi((0xBF, 102, 64 + 63)); p.receive_midi((0xBF, 102, 64 + 63)); check(ff.value == 20000.0, "turned fast past the top: it stops at the top")
    p.receive_midi((0xBF, 102, 60)); check(abs(ff.value - (20000.0 - 4 * 19980.0 / 127)) < 1e-6, "CC 102 = 60: down four steps")
    for _ in range(3):
        p.receive_midi((0xBF, 105, 65))
    check(mode.value == 3.0, "a quantized parameter (Mode 1 of 0..3): one step a click, each click moves it (no echo fight)")
    p.receive_midi((0xBF, 105, 64 + 40)); check(mode.value == 3.0, "and stops at its last step")
    p.receive_midi((0xBF, 105, 63)); check(mode.value == 2.0, "CC 105 = 63: a step back")
    p.receive_midi((0xBF, 104, 64)); check(song.visible_tracks[0].view.selected_device.parameters[3].value == 0.0, "64: no turn, nothing changes")
    cc = lambda: [s for s in p.sent if s[0] == 0xBF]
    p.sent.clear(); p.update_display(); check(cc() == [], "the values the FM-1 set are not echoed back")
    mode.value = 1.0; p.update_display(); check(cc() == [], "while the FM-1 turns that knob, Live's value waits")
    p._hold = [0.0] * 4; p.update_display(); check((0xBF,105,42) in p.sent, "then it goes to the FM-1 (Mode 1: 42)")
    p.sent.clear()
    song.visible_tracks[0].view.selected_device.parameters[2].value = 1.0; p.update_display()
    check((0xBF,103,127) in p.sent, "a value changed in Live: sent to the FM-1's knob")
    # the Live bank's pages (CC 112): parameters 1-4, 5-8, 9-12, 13-16
    dev = song.view.selected_track.view.selected_device
    p.sent.clear(); p.receive_midi((0xBF, 112, 1)); p.update_display()
    check(any(s[:6] == (0xF0,0x7D,0x50,0x54,0x03,0) and bytes(s[6:-1]) == b"P5" for s in p.sent), "page 2: parameter 5 (P5) on knob 1")
    check(not any(s[:3] == (0xBF,112,1) for s in p.sent), "the FM-1's page is not echoed back")
    p.receive_midi((0xBF, 102, 65)); check(abs(dev.parameters[5].value - 1.0 / 127) < 1e-9, "knob 1 on page 2 turns parameter 5")
    p.sent.clear(); p.receive_midi((0xBF, 112, 2)); p.update_display()
    names = {s[5]: bytes(s[6:-1]) for s in p.sent if s[:5] == (0xF0,0x7D,0x50,0x54,0x03)}
    check(names.get(0) == b"P9" and names.get(2) == b"" and names.get(3) == b"", "page 3: P9, P10, then empty knobs")
    p.receive_midi((0xBF, 104, 65)); check(True, "a knob with no parameter: nothing happens, no error")
    p.receive_midi((0xBF, 112, 3)); p.sent.clear(); p.update_display()
    check(any(s[:6] == (0xF0,0x7D,0x50,0x54,0x03,0) and bytes(s[6:-1]) == b"P9" for s in p.sent),
          "an older FM-1's page 4 past this device's 3 pages: its last page")
    p.sent.clear(); p.handle_sysex((0xF0,0x7D,0x50,0x54,0x04,0xF7)); check((0xBF,112,2) in p.sent, "hello: Live sends its page to the FM-1")
    p.receive_midi((0xBF, 112, 0)); p.update_display()
    # the values as Live shows them (SysEx 03, 7..10), the position and tempo (05), the track's color and flags (06)
    song.view.selected_track = song.visible_tracks[0]; p.receive_midi((0xBF, 112, 0)); p.sent.clear(); p.update_display()
    vt = {s[5]: bytes(s[6:-1]) for s in p.sent if s[:5] == (0xF0,0x7D,0x50,0x54,0x03) and s[5] >= 7}
    ff = song.visible_tracks[0].view.selected_device.parameters[1]
    p.sent.clear(); p._vtxt_sent = [None] * 4; p.update_display()
    vt = {s[5]: bytes(s[6:-1]) for s in p.sent if s[:5] == (0xF0,0x7D,0x50,0x54,0x03) and s[5] >= 7}
    dps = song.visible_tracks[0].view.selected_device.parameters
    check(vt.get(7) == dps[1].str_for_value(dps[1].value).encode() and vt.get(8) == dps[2].str_for_value(dps[2].value).encode(),
          "knob values as Live shows them: %r" % vt)
    p.sent.clear(); p.update_display(); check(not any(s[:5] == (0xF0,0x7D,0x50,0x54,0x03) for s in p.sent), "no change: nothing resent")
    song.current_song_time = 9.0; song.tempo = 98.5; p.sent.clear(); p.update_display()
    check((0xF0,0x7D,0x50,0x54,0x05,3,0,2,985 & 0x7F,985 >> 7,0,0xF7) in p.sent, "position bar 3 beat 2, tempo 98.5, stopped")
    song.is_playing = True; song.session_record = True; song.metronome = True; p.sent.clear(); p.update_display()
    check((0xF0,0x7D,0x50,0x54,0x05,3,0,2,985 & 0x7F,985 >> 7,1 | 4 | 16,0xF7) in p.sent, "Live's state: playing, Session Record, metronome")
    song.is_playing = False; song.session_record = False; song.metronome = False
    song.current_song_time = 0.0; song.tempo = 120.0
    t0 = song.visible_tracks[0]; t0.mute = True; t0.solo = True; p.sent.clear(); p.update_display()
    check((0xF0,0x7D,0x50,0x54,0x06,0xFF >> 1,0x80 >> 1,0x40 >> 1,1 | 2 | 8,0xF7) in p.sent, "track color and mute, solo")
    t0.mute = t0.solo = False; p.update_display()
    # Undo / Redo (114, 115), Capture MIDI (116), Session Record (117), each answered with SysEx 07
    said = lambda: [bytes(x[5:-1]) for x in p.sent if x[:5] == (0xF0,0x7D,0x50,0x54,0x07)]
    p.sent.clear(); song.can_undo = False; p.receive_midi((0xBF, 114, 127)); check(said() == [b"Nothing to undo"], "Undo, nothing: said")
    song.can_undo = True; p.sent.clear(); p.receive_midi((0xBF, 114, 127)); check(song.undos == 1 and said() == [b"Undo done"], "Undo: Live's undo")
    song.can_redo = True; p.sent.clear(); p.receive_midi((0xBF, 115, 127)); check(song.redos == 1 and said() == [b"Redo done"], "Redo")
    song.can_capture_midi = False; p.sent.clear(); p.receive_midi((0xBF, 116, 127)); check(said() == [b"Nothing to capture"], "Capture, nothing played")
    song.can_capture_midi = True; p.sent.clear(); p.receive_midi((0xBF, 116, 127)); check(song.captures == 1 and said() == [b"MIDI captured"], "Capture MIDI")
    p.sent.clear(); p.receive_midi((0xBF, 117, 4)); check(song.srec == [16.0] and said() == [b"Rec 4 bars"], "Session Record, 4 bars (in 4/4: 16 beats)")
    song.session_record = True; p.sent.clear(); p.receive_midi((0xBF, 117, 1)); check(not song.session_record and said() == [b"Session rec stopped"], "again: stopped")
    p.sent.clear(); p.receive_midi((0xBF, 117, 1)); check(song.srec[-1] is None and said() == [b"Session recording"], "free length")
    song.session_record = False
    # quantize the selected clip (CC 113)
    p.msgs.clear(); p.receive_midi((0xBF, 113, 127))
    check(any("no clip" in m.lower() for m in p.msgs), "CC 113, no clip selected: said so, nothing else")
    check(any(x[:5] == (0xF0,0x7D,0x50,0x54,0x07) and bytes(x[5:-1]) == b"No clip selected" for x in p.sent),
          "and told the FM-1 (SysEx 07)")
    slot_clip = Clip("Slot clip"); song.view.highlighted_clip_slot = types.SimpleNamespace(has_clip=True, clip=slot_clip)
    p.receive_midi((0xBF, 113, 127)); check(slot_clip.quantized == [(5, 1.0)], "the selected slot's clip: to 1/16 (Record Quantization off)")
    dc = Clip("Detail clip"); song.view.detail_clip = dc; song.midi_recording_quantization = 2
    p.receive_midi((0xBF, 113, 127)); check(dc.quantized == [(2, 1.0)] and len(slot_clip.quantized) == 1,
                                            "the clip in Clip View first, to Live's Record Quantization (1/8)")
    p.receive_midi((0xBF, 113, 0)); check(len(dc.quantized) == 1, "CC 113 = 0: nothing")
    song.view.detail_clip = None; song.view.highlighted_clip_slot = None; song.midi_recording_quantization = 0
    # track, scene, launch, play
    p.sent.clear(); p.receive_midi((0xBF, 106, 65)); check(song.view.selected_track.name == "Bass", "CC 106 = 65: the next track")
    p.update_display(); check(any(s[:6] == (0xF0,0x7D,0x50,0x54,0x03,4) and bytes(s[6:-1]) == b"Bass" for s in p.sent)
                              and any(s[:6] == (0xF0,0x7D,0x50,0x54,0x03,0) and bytes(s[6:-1]) == b"Shape" for s in p.sent),
                              "the new track's names go to the FM-1 (Bass, Shape)")
    p.receive_midi((0xBF, 106, 65)); p.receive_midi((0xBF, 106, 65)); check(song.view.selected_track.name == "Drums", "the last track: it stays")
    p.update_display(); check(any(s[:6] == (0xF0,0x7D,0x50,0x54,0x03,0) and len(s) == 7 for s in p.sent), "no device: empty names")
    p.receive_midi((0xBF, 106, 63)); check(song.view.selected_track.name == "Bass", "CC 106 = 63: back")
    p.receive_midi((0xBF, 112, 2)); p.update_display(); p.sent.clear(); p.receive_midi((0xBF, 106, 63)); p.update_display()
    check((0xBF,112,0) in p.sent, "another device: back to page 1, and the FM-1 told")
    check(any(s[:6] == (0xF0,0x7D,0x50,0x54,0x03,0) and bytes(s[6:-1]) == b"Filter Freq" for s in p.sent), "with its first four names")
    p.receive_midi((0xBF, 106, 65))
    p.receive_midi((0xBF, 107, 65)); check(song.view.selected_scene.name == "Verse", "CC 107: the next scene")
    p.receive_midi((0xBF, 108, 127)); check(song.scenes[1].fired == 1, "CC 108: the scene launched")
    p.receive_midi((0xBF, 109, 127)); check(song.is_playing, "CC 109: play"); p.receive_midi((0xBF, 109, 127)); check(not song.is_playing, "CC 109: stop")
    song.is_playing = False; song.view.selected_track = song.visible_tracks[1]
    p.receive_midi((0xBF, 110, 127))
    check(song.record_mode and song.is_playing and song.visible_tracks[1].arm and not song.visible_tracks[0].arm,
          "CC 110 (nothing armed, stopped): the selected track armed, Record on, Live playing")
    p.receive_midi((0xBF, 110, 127)); check(not song.record_mode and song.is_playing, "CC 110 again: Record off, Live still playing")
    song.visible_tracks[1].arm = False; song.visible_tracks[0].arm = True; song.stop_playing()
    p.receive_midi((0xBF, 110, 127))
    check(song.record_mode and song.visible_tracks[0].arm and not song.visible_tracks[1].arm,
          "CC 110 with a track already armed: that one records, nothing else armed")
    song.record_mode = False; song.stop_playing()
    # arm the track selected (CC 111)
    for t in song.tracks: t.arm = False
    song.exclusive_arm = True; song.view.selected_track = song.visible_tracks[1]
    p.receive_midi((0xBF, 111, 127)); check(song.visible_tracks[1].arm, "CC 111: the track selected armed")
    p.sent.clear(); p.update_display()
    check(any(s[:5] == (0xF0,0x7D,0x50,0x54,0x06) and s[8] & 4 for s in p.sent), "the FM-1 told it is armed (SysEx 06, flag 4)")
    p.receive_midi((0xBF, 111, 127)); check(not song.visible_tracks[1].arm, "CC 111 again: disarmed")
    song.visible_tracks[0].arm = True; p.receive_midi((0xBF, 111, 127))
    check(song.visible_tracks[1].arm and not song.visible_tracks[0].arm, "Exclusive Arm on: arming this one disarms the other")
    song.exclusive_arm = False; song.view.selected_track = song.visible_tracks[0]; p.receive_midi((0xBF, 111, 127))
    check(song.visible_tracks[0].arm and song.visible_tracks[1].arm, "Exclusive Arm off: both stay armed")
    song.view.selected_track = song.visible_tracks[2]; song.visible_tracks[2].can_be_armed = False
    p.receive_midi((0xBF, 111, 127)); check(not song.visible_tracks[2].arm and any("can't be armed" in m for m in p.msgs), "a track that can't be armed: said, nothing else")
    song.visible_tracks[2].can_be_armed = True
    for t in song.tracks: t.arm = False
    song.view.selected_track = song.visible_tracks[1]
    # the key from the FM-1
    dor = mask_of((0,2,3,5,7,9,10)); p.sent.clear()
    p.receive_midi((0xF0,0x7D,0x50,0x54,0x01,2,dor & 0x7F,dor >> 7,0xF7))
    check(song.root_note == 2 and song.scale_name == "Dorian", "the FM-1's key (D dorian) set in Live")
    p.update_display(); check(not any(s[:5] == (0xF0,0x7D,0x50,0x54,0x02) for s in p.sent), "and not sent back")
    pent = mask_of((0,2,4,7,9))
    p.receive_midi((0xF0,0x7D,0x50,0x54,0x01,5,pent & 0x7F,pent >> 7,0xF7))
    check(song.root_note == 5 and song.scale_name == "Dorian", "a scale this Live lacks: the root only, its scale kept")
    # Live's key changed
    p.sent.clear(); song.root_note = 9; song.scale_name = "Minor"; p.update_display()
    mn = mask_of((0,2,3,5,7,8,10))
    check((0xF0,0x7D,0x50,0x54,0x02,9,mn & 0x7F,mn >> 7,0xF7) in p.sent, "Live's key changed (A minor): sent to the FM-1")
    check(p.suggest_input_port() == "PETAL FM-1", "the FM-1's port suggested")
print("all passed" if not fails else "%d FAILED" % fails); sys.exit(1 if fails else 0)
