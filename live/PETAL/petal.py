# SPDX-License-Identifier: GPL-3.0-only
"""PETAL Remote Script: the key and scale both ways, the Live bank (the selected device's first 16 parameters, 4 pages of 4),
track and scene selection, scene launch and play / stop, with names and values sent back to the FM-1's screen.

The protocol (PETAL firmware, app/chord/petal_chord.c):
  F0 7D 50 54 01 root lo hi F7   FM-1 -> Live: PETAL's key (root 0..11; the scale as 12 interval bits, lo bits 0..6)
  F0 7D 50 54 02 root lo hi F7   Live -> FM-1: Live's key
  F0 7D 50 54 03 i text F7       Live -> FM-1: a name (0..3 the parameters, 4 track, 5 device, 6 scene)
  F0 7D 50 54 04 F7              FM-1 -> Live: hello; Live answers with its key, the names and the values
  channel 16: CC 102..105 the Live bank's knobs (to Live relative, 64 + the turn; to the FM-1 the value 0..127),
              112 the Live bank's page 0..3 (parameters 1-4, 5-8, 9-12, 13-16; both ways: the FM-1 turns it, Live
              sends it on hello and resets it to 0 for a new device), 111 = 127 arm the selected track or disarm it,
              SysEx 03 i text, i 7..10: the knobs' values as Live shows them ("1.2 kHz"),
              SysEx 05 bar(14 bit) beat tempo*10(14 bit): Live's song position and tempo,
              SysEx 06 r g b flags: the selected track's color (7 bit each) and 1 mute, 2 solo, 4 armed, 8 has a color,
              SysEx 04 [ver] hello from the FM-1, 08 ver this script's protocol back, 07 text what Live did
              (shown across the FM-1's top bar); SysEx 05 has a last byte, Live's state: 1 playing, 2 Arrangement
              Record, 4 Session Record, 8 Overdub, 16 metronome,
              114 / 115 / 116 = 127 Undo / Redo / Capture MIDI, 117 = n Session Record (1 free, 2.. 1, 2, 4, 8 bars),
              113 = 127 quantize the selected clip (to Live's Record Quantization, 1/16 when that is off),
              106 track and 107 scene (65 next, 63 back),
              108 = 127 launch the scene selected, 109 = 127 play / stop, 110 = 127 record (arms the selected track if
              none is, Record on, plays) or, recording, Record off
"""
from __future__ import absolute_import

import time

import Live
from _Framework.ControlSurface import ControlSurface

SX = (0xF0, 0x7D, 0x50, 0x54)
CH = 15
CC0, CC_TRACK, CC_SCENE, CC_LAUNCH, CC_PLAY, CC_REC, CC_ARM, CC_PAGE, CC_QUANT = 102, 106, 107, 108, 109, 110, 111, 112, 113
CC_UNDO, CC_REDO, CC_CAPTURE, CC_SREC = 114, 115, 116, 117
PROTO = 7                              # the link's protocol (the FM-1's LIVE_PROTO): told each other at hello
PAGES = 4
HOLD_S = 0.4                           # a knob turned on the FM-1: its value is not sent back until then

# Live 11's scale names (song.scale_name) with their intervals: for Live 11, which has no scale_intervals, and for
# setting Live's scale by name. Live 12 reads and checks the intervals themselves.
SCALES = [
    ("Major", (0, 2, 4, 5, 7, 9, 11)), ("Minor", (0, 2, 3, 5, 7, 8, 10)), ("Dorian", (0, 2, 3, 5, 7, 9, 10)),
    ("Mixolydian", (0, 2, 4, 5, 7, 9, 10)), ("Lydian", (0, 2, 4, 6, 7, 9, 11)), ("Phrygian", (0, 1, 3, 5, 7, 8, 10)),
    ("Locrian", (0, 1, 3, 5, 6, 8, 10)), ("Whole Tone", (0, 2, 4, 6, 8, 10)),
    ("Half-whole Dim.", (0, 1, 3, 4, 6, 7, 9, 10)), ("Whole-half Dim.", (0, 2, 3, 5, 6, 8, 9, 11)),
    ("Minor Blues", (0, 3, 5, 6, 7, 10)), ("Minor Pentatonic", (0, 3, 5, 7, 10)),
    ("Major Pentatonic", (0, 2, 4, 7, 9)), ("Harmonic Minor", (0, 2, 3, 5, 7, 8, 11)),
    ("Melodic Minor", (0, 2, 3, 5, 7, 9, 11)), ("Super Locrian", (0, 1, 3, 4, 6, 8, 10)),
    ("Bhairav", (0, 1, 4, 5, 7, 8, 11)), ("Hungarian Minor", (0, 2, 3, 6, 7, 8, 11)),
    ("Minor Gypsy", (0, 1, 4, 5, 7, 8, 10)), ("Hirojoshi", (0, 2, 3, 7, 8)), ("In-Sen", (0, 1, 5, 7, 10)),
    ("Iwato", (0, 1, 5, 6, 10)), ("Kumoi", (0, 2, 3, 7, 9)), ("Pelog", (0, 1, 3, 4, 7, 8)),
    ("Spanish", (0, 1, 3, 4, 5, 6, 8, 10)),
]


def mask_of(intervals):
    m = 0
    for i in intervals:
        m |= 1 << (int(i) % 12)
    return m


def ascii7(s, n=16):
    return [c if 0x20 <= c < 0x7F else 0x3F for c in (ord(ch) for ch in (s or "")[:n])]


class Petal(ControlSurface):
    def __init__(self, c_instance):
        ControlSurface.__init__(self, c_instance)
        with self.component_guard():
            self._key_sent = None          # the key last sent to the FM-1 (root, mask): no echo either way
            self._names_sent = None
            self._vals_sent = [None] * 4
            self._vtxt_sent = [None] * 4   # the values' text, the position, the track's color and flags last sent
            self._pos_sent = self._tinfo_sent = None
            self._hold = [0.0] * 4
            self._knob_log = 0.0
            self._page = 0                 # the Live bank's page: parameters 1 + 4 * page ..
            self._page_sent = None
            self._dev = None
            self._linked = False
            self.show_message("PETAL: waiting for the FM-1 (MIDI page 2, Live link On)")

    # ---- MIDI from the FM-1
    def build_midi_map(self, midi_map_handle):
        ControlSurface.build_midi_map(self, midi_map_handle)
        for cc in range(CC0, CC_SREC + 1):
            Live.MidiMap.forward_midi_cc(self._c_instance.handle(), midi_map_handle, CH, cc)

    def receive_midi(self, midi_bytes):
        if len(midi_bytes) == 3 and midi_bytes[0] == (0xB0 | CH):
            now = time.time()
            if midi_bytes[1] >= CC_TRACK or now - self._knob_log > 1.0:   # (the knobs: one line a second at most)
                self.log_message("PETAL: CC %d = %d" % (midi_bytes[1], midi_bytes[2]))
                if midi_bytes[1] < CC_TRACK:
                    self._knob_log = now
            try:
                self._cc(midi_bytes[1], midi_bytes[2])
            except Exception as e:             # (logged, so a knob that does nothing says why)
                self.log_message("PETAL: CC %d = %d failed: %r" % (midi_bytes[1], midi_bytes[2], e))
        else:
            ControlSurface.receive_midi(self, midi_bytes)

    def handle_sysex(self, midi_bytes):
        b = tuple(midi_bytes)
        if b[:4] != SX or len(b) < 6:
            return ControlSurface.handle_sysex(self, midi_bytes)
        cmd = b[4]
        self.log_message("PETAL: SysEx %02X from the FM-1" % cmd)
        if cmd == 0x04:                    # hello: the FM-1 is there (and, since 0.7, its protocol)
            self._linked = True
            ver = b[5] if len(b) > 6 else 0
            if ver != PROTO:
                self.log_message("PETAL: the FM-1 speaks protocol %d, this Remote Script %d: update the %s" % (
                    ver, PROTO, "firmware" if ver < PROTO else "Remote Script"))
                self.show_message("PETAL: update the %s" % ("FM-1's firmware" if ver < PROTO else "Remote Script"))
            self._send_midi(SX + (0x08, PROTO, 0xF7))
            self._key_sent = self._names_sent = self._page_sent = self._pos_sent = self._tinfo_sent = None
            self._vtxt_sent = [None] * 4
            self._vals_sent = [None] * 4
            self._hold = [0.0] * 4
            self.show_message("PETAL linked")
            self._sync_out(force=True)
        elif cmd == 0x01 and len(b) >= 9:  # PETAL's key
            self._linked = True
            root, mask = b[5] % 12, b[6] | (b[7] & 0x1F) << 7
            self._set_live_key(root, mask)
            self._key_sent = (root, mask)  # Live now has it: nothing to send back

    def _cc(self, cc, v):
        song = self.song()
        if CC0 <= cc < CC0 + 4:
            p = self._params()[cc - CC0]
            self._turn(cc - CC0, p, v - 64)   # relative: 64 + the turn (65 a step up, 63 a step down)
        elif cc == CC_TRACK:
            self._step(song.visible_tracks, song.view.selected_track, 1 if v >= 64 else -1, "selected_track")
        elif cc == CC_SCENE:
            self._step(song.scenes, song.view.selected_scene, 1 if v >= 64 else -1, "selected_scene")
        elif cc == CC_LAUNCH and v:
            song.view.selected_scene.fire()
        elif cc == CC_PLAY and v:
            if song.is_playing:
                song.stop_playing()
            else:
                song.start_playing()
        elif cc == CC_PAGE:
            self._dev = song.view.selected_track.view.selected_device   # (the page is for the device there now)
            self._page = self._page_sent = v % PAGES
            self._names_sent = None        # (the new page's names and values go to the FM-1 at once)
            self._hold = [0.0] * 4
            self.show_message("PETAL: parameters %d-%d" % (1 + 4 * self._page, 4 + 4 * self._page))
        elif cc in (CC_UNDO, CC_REDO) and v:
            undo = cc == CC_UNDO
            if getattr(song, "can_undo" if undo else "can_redo", False):
                song.undo() if undo else song.redo()
                self._say("Undo done" if undo else "Redo done")
            else:
                self._say("Nothing to undo" if undo else "Nothing to redo")
        elif cc == CC_CAPTURE and v:
            if getattr(song, "can_capture_midi", False):
                song.capture_midi()
                self._say("MIDI captured")
            else:
                self._say("Nothing to capture")
        elif cc == CC_SREC and v:
            self._session_record(song, v)
        elif cc == CC_QUANT and v:
            self._quantize(song)
        elif cc == CC_ARM and v:
            self._arm(song)
        elif cc == CC_REC and v:           # REC: record now (arm a track if none is, Record on, play), or stop recording
            self._record(song)

    def _turn(self, i, p, d):
        if p is None or not p.is_enabled or d == 0 or p.max == p.min:
            return
        lo, hi = p.min, p.max
        if p.is_quantized:                 # a switch or a list: one step a click, however fast the knob turns
            x = round(p.value) + (1 if d > 0 else -1)
        else:
            x = p.value + (hi - lo) * d / 127.0
        p.value = float(max(lo, min(hi, x)))
        self._hold[i] = time.time() + HOLD_S
        self._vals_sent[i] = self._val(p)  # (the FM-1 shows the turn already)

    def _say(self, text):                  # across the FM-1's top bar, and in Live's status bar
        self._send_midi(SX + (0x07,) + tuple(ascii7(text, 20)) + (0xF7,))
        self.show_message("PETAL: " + text)
        self.log_message("PETAL: " + text)

    def _session_record(self, song, v):
        if getattr(song, "session_record", False):
            song.session_record = False
            self._say("Session rec stopped")
            return
        bars = (0, 1, 2, 4, 8)[min(4, max(0, v - 1))]
        try:
            if bars:                       # (Live: the length in beats)
                song.trigger_session_record(float(bars * max(1, int(getattr(song, "signature_numerator", 4)))))
            else:
                song.trigger_session_record()
        except Exception as e:             # (no such length here: Session Record as Live's button)
            self.log_message("PETAL: trigger_session_record: %r" % (e,))
            song.session_record = True
        self._say("Rec %d bar%s" % (bars, "" if bars == 1 else "s") if bars else "Session recording")

    def _quantize(self, song):
        clip = song.view.detail_clip       # the clip open in Live's Clip View, else the selected slot's
        if clip is None:
            slot = song.view.highlighted_clip_slot
            clip = slot.clip if slot is not None and slot.has_clip else None
        if clip is None:
            self._say("No clip selected")
            return
        rq = Live.Song.RecordingQuantization
        grid = song.midi_recording_quantization
        if grid == rq.rec_q_no_q:          # Record Quantization off: 1/16
            grid = rq.rec_q_sixtenth
        clip.quantize(grid, 1.0)
        self._say("Quantized")
        self.log_message("PETAL: QUANTIZE: %s to %s" % (clip.name, grid))

    @staticmethod
    def _vtext(p):
        if p is None:
            return ""
        try:
            txt = p.str_for_value(p.value)
        except Exception:
            txt = str(p)
        return txt.strip()[:10]

    @staticmethod
    def _position(song):
        try:
            bt = song.get_current_beats_song_time()
            bar, beat = int(bt.bars), int(bt.beats)
        except Exception:                  # (no BeatTime: from the song time and the time signature)
            n = max(1, int(getattr(song, "signature_numerator", 4)))
            t = max(0.0, float(song.current_song_time))
            bar, beat = int(t // n) + 1, int(t % n) + 1
        st = (1 if song.is_playing else 0) | (2 if song.record_mode else 0) | \
             (4 if getattr(song, "session_record", False) else 0) | \
             (8 if getattr(song, "arrangement_overdub", False) else 0) | (16 if getattr(song, "metronome", False) else 0)
        return (max(1, min(16383, bar)), max(1, min(127, beat)), max(0, min(16383, int(round(song.tempo * 10)))), st)

    @staticmethod
    def _track_info(t):
        c = getattr(t, "color", None)
        flags = (1 if getattr(t, "mute", False) else 0) | (2 if getattr(t, "solo", False) else 0) | \
                (4 if getattr(t, "can_be_armed", False) and t.arm else 0)
        if c is None:
            return (0, 0, 0, flags)
        c = int(c)
        return ((c >> 17) & 0x7F, (c >> 9) & 0x7F, (c >> 1) & 0x7F, flags | 8)

    def _arm(self, song):
        t = song.view.selected_track
        if not getattr(t, "can_be_armed", False):
            self.show_message("PETAL: %s can't be armed" % t.name)
            self.log_message("PETAL: ARM: %s can't be armed" % t.name)
            return
        on = not t.arm
        if on and getattr(song, "exclusive_arm", False):   # Live's Exclusive Arm preference: one armed track at a time
            for o in song.tracks:
                if o is not t and getattr(o, "can_be_armed", False) and o.arm:
                    o.arm = False
        t.arm = on
        self.show_message("PETAL: %s %s" % (t.name, "armed" if on else "disarmed"))
        self.log_message("PETAL: ARM: %s %s" % (t.name, "on" if on else "off"))

    @staticmethod
    def _val(p):
        if p is None or p.max == p.min:
            return 0
        return max(0, min(127, int(round((p.value - p.min) * 127.0 / (p.max - p.min)))))

    def _record(self, song):
        if song.record_mode:
            song.record_mode = False       # recording: Record off, Live keeps playing
            self.show_message("PETAL: recording off")
            self.log_message("PETAL: REC: record off")
            return
        armable = [t for t in song.tracks if getattr(t, "can_be_armed", False)]
        if armable and not any(t.arm for t in armable):
            t = song.view.selected_track
            if getattr(t, "can_be_armed", False):
                t.arm = True               # nothing armed: the track selected
            else:
                armable[0].arm = True      # (a return or master track selected: the first that can be)
        song.record_mode = True
        if not song.is_playing:
            song.start_playing()
        self.show_message("PETAL: recording")
        self.log_message("PETAL: REC: armed %s, record on, playing" % ([t.name for t in armable if t.arm],))

    def _step(self, items, current, d, attr):
        items = list(items)
        if not items:
            return
        i = items.index(current) if current in items else 0
        setattr(self.song().view, attr, items[max(0, min(len(items) - 1, i + d))])

    # ---- Live's key
    def _live_key(self):
        song = self.song()
        root = int(getattr(song, "root_note", 0)) % 12
        ivs = getattr(song, "scale_intervals", None)   # Live 12
        if ivs is None:
            name = getattr(song, "scale_name", "Major")
            ivs = dict(SCALES).get(name, (0, 2, 4, 5, 7, 9, 11))
        return root, mask_of(ivs)

    def _set_live_key(self, root, mask):
        song = self.song()
        song.root_note = root
        before = getattr(song, "scale_name", None)
        for name, ivs in SCALES:           # a scale Live knows with the same intervals
            if mask_of(ivs) == mask:
                try:
                    song.scale_name = name
                except Exception:          # (a name this Live does not have)
                    continue
                got = getattr(song, "scale_intervals", None)
                if got is None or mask_of(got) == mask:
                    self.show_message("PETAL: key from the FM-1, " + name)
                    return
        if before is not None:             # none matched: the root only, Live's scale kept
            try:
                song.scale_name = before
            except Exception:
                pass
        self.show_message("PETAL: root from the FM-1 (its scale is not one of Live's)")

    # ---- the FM-1's screen and knobs, kept up to date (Live calls this about ten times a second)
    def update_display(self):
        ControlSurface.update_display(self)
        if self._linked:
            self._sync_out(force=False)

    def _params(self):
        dev = self.song().view.selected_track.view.selected_device
        a = 1 + 4 * self._page             # (parameters[0] is Device On)
        ps = list(dev.parameters)[a:a + 4] if dev is not None else []
        return ps + [None] * (4 - len(ps))

    def _sync_out(self, force):
        song = self.song()
        key = self._live_key()
        if force or key != self._key_sent:
            self._key_sent = key
            r, m = key
            self._send_midi(SX + (0x02, r, m & 0x7F, (m >> 7) & 0x1F, 0xF7))
        dev = song.view.selected_track.view.selected_device
        if dev != self._dev:               # a new device: its first page
            self._dev = dev
            self._page = 0
        if force or self._page != self._page_sent:
            self._page_sent = self._page
            self._send_midi((0xB0 | CH, CC_PAGE, self._page))
        ps = self._params()
        t = song.view.selected_track
        armed = getattr(t, "can_be_armed", False) and t.arm
        names = [p.name if p is not None else "" for p in ps] + [
            t.name, dev.name if dev is not None else "", song.view.selected_scene.name]
        if force or names != self._names_sent:
            self._names_sent = names
            self._vals_sent = [None] * 4
            self._hold = [0.0] * 4
            self._vtxt_sent = [None] * 4
            for i, n in enumerate(names):
                self._send_midi(SX + (0x03, i) + tuple(ascii7(n)) + (0xF7,))
        for i in range(4):                 # the values as Live shows them, each when it changes
            txt = self._vtext(ps[i] if i < len(ps) else None)
            if force or txt != self._vtxt_sent[i]:
                self._vtxt_sent[i] = txt
                self._send_midi(SX + (0x03, 7 + i) + tuple(ascii7(txt)) + (0xF7,))
        pos = self._position(song)
        if force or pos != self._pos_sent:
            self._pos_sent = pos
            bar, beat, t10, st = pos
            self._send_midi(SX + (0x05, bar & 0x7F, (bar >> 7) & 0x7F, beat & 0x7F, t10 & 0x7F, (t10 >> 7) & 0x7F,
                                  st, 0xF7))
        tinfo = self._track_info(t)
        if force or tinfo != self._tinfo_sent:
            self._tinfo_sent = tinfo
            self._send_midi(SX + (0x06,) + tinfo + (0xF7,))
        for i, p in enumerate(ps):
            v = self._val(p)
            if not force and time.time() < self._hold[i]:
                continue                   # turning on the FM-1 now: no echo to fight the knob
            if force or v != self._vals_sent[i]:
                self._vals_sent[i] = v
                self._send_midi((0xB0 | CH, CC0 + i, v))

    def disconnect(self):
        self.show_message("PETAL: disconnected")
        ControlSurface.disconnect(self)

    def suggest_input_port(self):
        return "PETAL FM-1"

    def suggest_output_port(self):
        return "PETAL FM-1"
