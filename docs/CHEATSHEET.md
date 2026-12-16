<p align="center"><img src="images/hero.png" alt="PETAL: your FM-1, wired into Ableton Live" width="100%"></p>

# PETAL cheat sheet

**The Ableton Live controller for your FM-1.** MIDI only: chords on channel 1, bass on 2, drums on 10. Everything here is on the FM-1 itself; the Live parts need the PETAL Remote Script ([PETAL-RemoteScript.zip](https://github.com/killerboof/petal-fm1/releases/latest/download/PETAL-RemoteScript.zip), from the same release as the firmware) and **Live link** on.

<img src="images/control-map.png" alt="Control map: which FM-1 control does what in Ableton Live" width="100%">

## The keys (Top Lock, the default)

| Keys | Do |
|---|---|
| **Black keys** | 11 chord buttons: M6 M7 M9 · s2 s4 · m6 m7 m9 · M m · **HOLD** |
| Tap a black key | it latches (lit); tap again: single notes |
| Hold two or more | they combine (the type held most wins, matching added notes join) |
| HOLD (last black key) | the chord keeps sounding after you let go; tap again to end |
| **White keys** | the notes of your key and scale, the tonic on C4's key |
| LFO tap / hold | Lock on or off / mod wheel |
| OCT− · OCT+ | octave down / up |
| ENV hold · ENV ×2 | sustain · sustain locked |
| REC | all notes off (Live link On+PLAY: tap = Live's Record, hold = all notes off; LIVE knob bank: tap = arm or disarm the selected track) |
| PLAY | PETAL's drums (Live link On+PLAY: Live's play / stop) |
| PRESETS | Ableton Live's tracks, next / before, on any page but the LIVE bank (the Remote Script) |

## Pages

| Button | Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 | SELECT |
|---|---|---|---|---|---|---|
| **HOME** | Play | CC | CC | CC | CC | knob bank A to D, then LIVE |
| **SEL** | Keys 1 | Key | Scale (27) | Algorithm | Quantize | next page |
| SEL again | Chord editor | Type | Adds | Inversion / Auto | Bass note | picks the button |
| SEL again | Voice & bass | Bass | Bass octave | Voicing | Button octave | next page |
| **ARP** | Perform | Mode | Rate | Octaves | Gate (strum: ms between notes) | latch |
| **SEQ** | Drums | Steps | Hits | Rotate | Note | track |
| **EDIT** | MIDI 1 | Chord channel | Bass channel | Drum channel | Rec length (Session Record) | next page |
| | MIDI 2 · Ableton Live | Keys channel | Record tight | **Live link** | Swing | next page |
| | MIDI 3 · Drums | Kick velocity | Snare velocity | Hat velocity | Tom velocity | next page |
| **GLO** | Setup | Tempo | Clock | MASTER | Glow | next page |
| | Setup 2 · Touch | Velocity | Curve | Aftertouch | AT sens | next page |
| | Setup 3 · Bluetooth, screen | Bluetooth device | **Theme** | **Live pages** | Bluetooth on/off | next page |

On the Play page: **SELECT** steps the knob banks A to D; **FX** tap switches to the Live tab (LIVE, MIX, SESSION) and back; **FX hold** + a knob sets that knob's CC. Each bank's four knobs send CCs you can MIDI-map in Live; MASTER sends volume (CC 7).

On the SEQ page the white keys set steps. Black keys 1-4 pick a track, 5-8 mute one, **9** mutes all (again: all back), **10** clears every track (press again straight after to undo, within 4 s), **11** makes a new pattern on all four tracks (press again for another).

## The LIVE knob bank

Tap **FX** on the Play page (Live link on) for the Live tab; tap FX again for the banks. SELECT moves within the tab:

| Control | In Ableton Live |
|---|---|
| KNOB 1 to 4 | four of the selected device's parameters (names and values on screen) |
| PRESETS | the next page of four (the device and page on screen); past the last page, the next device |
| REC | tap: arm or disarm the selected track |
| ALGORITHM | select track |
| SAVE | tap: launch the selected scene; hold 1 s: quantize the selected clip |

**MIX** (Live tab, SELECT once): KNOB 1-4 four tracks' level; PRESETS volume, pan, send A, send B; ALGORITHM track; the keys still play.

**SESSION** (Live tab, SELECT twice): the keys light up as Live's clips (playing lit, starting or recording blinking, stopped dim); white keys launch clips (4 keys per track, rows top to bottom), black keys 1-4 launch scene rows, 5-8 stop a track, 9 stop all, 10 tap tempo, 11 duplicate the selected clip; PRESETS scene, ALGORITHM track; KNOB 1-4 the columns' volume.

**Quick actions** (Live link on, any page; taps work as before): hold **HOME** Undo, **SEL** Redo, **ARP** Capture MIDI, **SEQ** Session Record, **EDIT** Automation Arm, **GLO** metronome. A line fills across the top bar while you hold; Live's answer shows when it's done.

While linked, the top bar shows Live's position (bar.beat), tempo and a red dot while Live records, and the status line shows the selected track with its color and **R** (armed), **S** (solo), **M** (muted).

## Chords, in detail

| Setting (chord editor) | Choices |
|---|---|
| Type | major, minor, dim, aug, sus2, sus4, power, none |
| Adds | 19 sets of added notes, up to 13ths |
| Inversion | 0 to 3, or **Auto**: the inversion nearest the last chord |
| Bass note | root, 2nd, 3rd or 4th chord tone (slash chords) |
| Voicing (next page) | Close, Drop 2, Drop 3, Drop 2+4, Spread, Open, Wide |

**Algorithm:** Top (white keys = scale, black = chord buttons), Side (F#3 G#3 A#3 = Maj Min Dim; F3 G3 A3 B3 = s2 s4 +7 +9; roots from C4), each with a Lock version. **Quantize:** Off (chromatic), Basic (roots in the scale), Full (the chords too).

**Perform modes:** Up, Down, Up-down, Up-down 2, Random, Order, Repeat, Strum up, Strum down.

## Ableton Live setup

1. Live: Settings, Link, Tempo & MIDI: Control Surface **PETAL**, Input and Output the FM-1; MIDI Ports: Remote on, Track on (in), Sync on (out) to follow Live's tempo.
2. Three MIDI tracks from the FM-1: Chords ch 1, Bass ch 2, Drums ch 10 (Drum Rack: kick C1, snare D1, hat F#1, tom A1).
3. FM-1: **EDIT**, page *Ableton Live*, **KNOB 3 = On+PLAY**; **GLO**, KNOB 2 Clock = External. The LIVE tag turns green.

**Stuck?** Hold **REC** while switching on for update mode. More in the [README](../README.md#troubleshooting).

<sub>PETAL is not affiliated with Ableton or M-VAVE. Ableton and Live are trademarks of Ableton AG.</sub>
