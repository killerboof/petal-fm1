<p align="center">
  <img src="docs/images/hero.png" alt="PETAL: your FM-1, wired into Ableton Live" width="100%">
</p>

<p align="center">
  <b>The Ableton Live controller for your FM-1.</b><br>
  Free firmware for the M-VAVE FM-1 &nbsp;·&nbsp; Ableton Live 12 &nbsp;·&nbsp; USB and Bluetooth MIDI
</p>

<p align="center">
  <a href="../../releases/latest"><b>Download</b></a> &nbsp;·&nbsp;
  <a href="#quick-start">Quick start</a> &nbsp;·&nbsp;
  <a href="#control-map">Control map</a> &nbsp;·&nbsp;
  <a href="#set-up-ableton-live">Live setup</a> &nbsp;·&nbsp;
  <a href="#playing">Playing</a> &nbsp;·&nbsp;
  <a href="#troubleshooting">Troubleshooting</a>
</p>

---

PETAL turns a pocket keyboard into a Live controller. Start, stop and record from its buttons. Tweak the selected device from its knobs. Step through tracks, launch scenes, quantize clips, and keep your key and tempo in sync, with chords, bass and drums on their own MIDI channels.

- **Transport.** PLAY and REC run Live from any page; REC arms a track for you, or on the LIVE bank arms the track you picked.
- **Devices.** The LIVE page: four knobs on the selected device, a page of four at a time (Live's own banks for its devices), with names above values as Live shows them ("Cutoff", "1.2 kHz"). Turn PRESETS past the last page for the next device.
- **Mixer.** The MIX page: four tracks' volume, pan, send A or send B, with each track's color and arm, solo and mute. The keys still play.
- **Session.** The SESSION page: the white keys launch a 4 x 4 grid of clips shown in their colors on screen and lit on the keys (playing lit, starting or recording blinking, stopped dim); the black keys launch scenes, stop tracks, stop all, tap tempo and duplicate the selected clip.
- **Navigation.** Step through tracks and scenes, launch the selected scene, and quantize the selected clip without touching the mouse.
- **On screen.** Live's song position and tempo, a red dot while Live records, and the selected track's color with its arm, solo and mute state.
- **In sync.** Key and scale follow Live 12 both ways; tempo and start follow Live's sync.
- **Three parts.** Chords, a bass line and drums, each on its own channel and track.
- **Quick actions.** Hold HOME, SEL, ARP, SEQ, EDIT or GLO for Undo, Redo, Capture MIDI, Session Record, Automation Arm and the metronome. A line fills across the top bar while you hold, and Live's answer ("MIDI captured", "Nothing to undo") shows when it's done. Taps work as before.
- **Themes.** Graphite, Slate, Paper, Midnight and Petal.

## Quick start

<img src="docs/images/setup.png" alt="Three steps: install, Remote Script, link on" width="100%">

**1. Install the firmware.** Install PETAL from The Firmware Hub, or download **petal-0.8.4.fwsc** from [Releases](../../releases/latest) and flash it. Plug the FM-1 in by USB and allow MIDI when the browser asks.

**2. Add the Remote Script.** Download **[PETAL-RemoteScript.zip](../../releases/latest/download/PETAL-RemoteScript.zip)** (it comes with every release, next to the firmware) and unzip it. Quit Live, then move the **PETAL** folder into the **Remote Scripts** folder of your User Library (usually `~/Music/Ableton/User Library/Remote Scripts`; create it if it is not there). In Terminal, from your Downloads:

```sh
mkdir -p ~/Music/Ableton/"User Library"/"Remote Scripts" && cp -R ~/Downloads/PETAL ~/Music/Ableton/"User Library"/"Remote Scripts"/
```

Use the firmware and the Remote Script from the same release. If your User Library is on an external drive, plug it in before you open Live: Live forgets the PETAL Control Surface when it opens without it.

**3. Turn on the link.** Open Live and set it up as below. On the FM-1 press **EDIT**, turn **SELECT** to the *Ableton Live* page, and set **KNOB 3** to **On+PLAY**. The **LIVE** tag on the FM-1 turns green when Live answers.

## Control map

<img src="docs/images/control-map.png" alt="Control map: which FM-1 control does what in Ableton Live" width="100%">

<details>
<summary>Control map as text</summary>

| FM-1 | In Ableton Live | When |
|---|---|---|
| PLAY | Play / stop | Live link On+PLAY, any page |
| REC | Arm the selected track (if none is armed) and record; again: stop recording | Live link On+PLAY. Hold: all notes off |
| REC (tap) | Arm or disarm the selected track. An **R** badge beside the track name on the FM-1 means armed | On the LIVE knob bank. Hold: all notes off |
| PRESETS | Select track | Any page but the LIVE bank |
| ALGORITHM | Select track | On the LIVE knob bank |
| SAVE | Tap: launch the selected scene. Hold 1 second: quantize the selected clip (to Live's Record Quantization, or 1/16 if that is off) | On the LIVE knob bank |
| KNOB 1-4 | Four of the selected device's parameters | On the LIVE knob bank |
| PRESETS | The next page of four parameters; past the last, the next device. A new device starts on page 1 | On the LIVE knob bank |
| KNOB 1-4 | 16 controllers for MIDI Map | Banks A to D |
| HOME (hold) | Undo | Live link on, any page. A tap still goes to Play |
| SEL (hold) | Redo | Live link on, any page. A tap still opens Keys |
| ARP (hold) | Capture MIDI (what you just played becomes a clip) | Live link on, any page. A tap still opens ARP |
| SEQ (hold) | Session Record on or off, for the length set on the MIDI page (Rec length: Free, 1, 2, 4 or 8 bars) | Live link on, any page. A tap still opens SEQ |
| EDIT (hold) | Automation Arm on or off | Live link on, any page. A tap still opens MIDI |
| GLO (hold) | Metronome on or off | Live link on, any page. A tap still opens Setup |
| FX (tap) | Switch between the banks tab (A to D) and the Live tab (**LIVE**, **MIX**, **SESSION**); each tab stays where you left it | Play page, Live link on. Hold on the banks tab: set the knobs' CC numbers |
| SELECT | Move within the tab: banks A to D, or LIVE, MIX and SESSION (GLO page 3, KNOB 3: All, LIVE and MIX, or LIVE only) | Play page |
| PRESETS | MIX: volume, pan, send A, send B. SESSION: select scene | On MIX and SESSION |
| KNOB 1-4 | MIX: four tracks' level (or pan, sends). SESSION: the four columns' volume | On MIX and SESSION |
| White keys | SESSION: launch the clip in the grid (4 keys per track, left to right) | On SESSION |
| Black keys | SESSION: 1-4 launch scene rows, 5-8 stop a track, 9 stop all, 10 tap tempo, 11 duplicate the selected clip | On SESSION |
| Black keys | Chord buttons | Tap to latch, hold several to combine |
| White keys | Notes in your key and scale | |
| LFO | Lock on / off | Hold: mod wheel |

**Getting to the Live pages:** on the Play page (HOME), tap **FX**. The screen says LIVE; turn SELECT for MIX and SESSION. Tap FX again for the banks A to D.

</details>

## Set up Ableton Live

Open **Settings, Link, Tempo & MIDI**:

| Setting | Value |
|---|---|
| Control Surface | **PETAL** |
| Input / Output | the FM-1 (*PETAL FM-1*, or an older name macOS remembers) |
| MIDI Ports, In: FM-1 | **Track** on, **Remote** on |
| MIDI Ports, Out: FM-1 | **Remote** on; **Sync** on if PETAL should follow Live's tempo |

Then make three MIDI tracks, each with **MIDI From** the FM-1 and **Monitor In**:

| Track | Channel | Put on it |
|---|---|---|
| Chords | 1 | any synth |
| Bass | 2 | a bass synth |
| Drums | 10 | a Drum Rack |

Save it as your default set (**Settings, File & Folder, Save Current Set as Default**) and every new set is ready to play. On the FM-1, set **GLO, KNOB 2 (Clock)** to **External** if you turned Sync on.

## Playing

<img src="docs/images/routing.png" alt="MIDI routing: chords on channel 1, bass on 2, drums on 10, keys optional" width="100%">

**Chords.** The black keys are eleven chord buttons. Tap one (it lights) and play the white keys: they are the notes of your key and scale, in any of 27 scales. Tap again for single notes. Hold several buttons to combine them.

**Shape every button.** Tap **SEL** twice for the chord editor, turn **SELECT** to pick a button, then:

| Knob | Sets |
|---|---|
| KNOB 1 | Type: major, minor, dim, aug, sus2, sus4, power, none |
| KNOB 2 | Added notes: 19 sets up to 13ths |
| KNOB 3 | Inversion 0 to 3, or **Auto** voice leading |
| KNOB 4 | Bass note, for slash chords like C/G |

Tap **SEL** once more for each button's **voicing** (Close, Drop 2, Drop 3, Drop 2+4, Spread, Open, Wide) and octave, and the bass settings.

**Bass and drums.** A bass line follows every chord on channel 2. **SEQ** has four Euclidean drum tracks on channel 10, laid out for a Drum Rack (kick C1, snare D1, hat F#1, tom A1), with swing and per-drum velocity on the MIDI page. The last three black keys mute all, clear all (press again to undo) and make a new pattern.

**Arpeggiator and strum.** **ARP**: Up, Down, Up-down, Random, Order, Repeat, Strum up and Strum down, locked to Live's tempo when Sync is on. **Record tight** (MIDI page) plays strums as plain chords for clean takes.

<table>
  <tr>
    <td align="center"><img src="docs/images/screen-play.png" alt="Play page" width="200"><br><sub><b>Play</b>: the chord and its notes</sub></td>
    <td align="center"><img src="docs/images/screen-live-bank.png" alt="LIVE knob bank" width="200"><br><sub><b>LIVE bank</b>: the selected device</sub></td>
    <td align="center"><img src="docs/images/screen-chord-editor.png" alt="Chord editor" width="200"><br><sub><b>Chord editor</b></sub></td>
    <td align="center"><img src="docs/images/screen-live-link.png" alt="Ableton Live page" width="200"><br><sub><b>Live link</b></sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/screen-mix.png" alt="MIX page" width="200"><br><sub><b>MIX</b>: four tracks</sub></td>
    <td align="center"><img src="docs/images/screen-session.png" alt="SESSION page" width="200"><br><sub><b>SESSION</b>: clips on the keys</sub></td>
  </tr>
</table>

**Themes.** **GLO**, turn **SELECT** to the third page, then **KNOB 2**: Graphite (the default), Slate, Paper (light), Midnight or Petal. Every theme keeps text at a contrast of 4.5:1 or more.

<p align="center"><img src="docs/images/themes.png" alt="The five themes: Graphite, Slate, Paper, Midnight, Petal" width="100%"></p>

## Troubleshooting

<details><summary><b>The installer cannot find the FM-1</b></summary>

Hold **REC** while you switch the FM-1 on (update mode), then press Install again. Plug the cable straight into the computer and quit other apps that use MIDI, Ableton Live included.
</details>

<details><summary><b>PETAL is not in Live's Control Surface list</b></summary>

The PETAL folder must be at `~/Music/Ableton/User Library/Remote Scripts/PETAL` (with `__init__.py` and `petal.py` inside). Restart Live after copying it.
</details>

<details><summary><b>The LIVE tag stays pink</b></summary>

Live is not hearing the FM-1. Check the Control Surface's Input and Output are the FM-1 and **Remote** is on for both ports, then unplug the FM-1 and plug it in again: PETAL says hello on every new connection.
</details>

<details><summary><b>The FM-1 says "Update the Remote Script", or Live says "Update the FM-1's firmware"</b></summary>

From 0.7 on, the FM-1 and the Remote Script check each other's version when they link. Install the Remote Script and the firmware from the same release (step 2 above) and restart Live. Until then the FM-1 keeps working, but the newer Live features stay off. A Live log line `PETAL: CC 102 = 65` means Live hears the knobs.
</details>

<details><summary><b>PLAY or REC does nothing in Live</b></summary>

Set **Live link** to **On+PLAY** (EDIT, Ableton Live page, KNOB 3). Remove any MIDI mapping you made by hand for those buttons: it fights the Remote Script.
</details>

<details><summary><b>Live lists the FM-1 as "CoralFlower FM-1" or another old name</b></summary>

macOS keeps the name a device first had. It is still PETAL: choose it.
</details>

<details><summary><b>Going back to the stock firmware</b></summary>

The installer page has a button that writes M-VAVE's own firmware back. M-VAVE's M-UPGRADE tool works too.
</details>

## Build from source

PETAL is CTL-1 with PETAL's changes on top, and builds the same way: see [BUILDING.md](BUILDING.md). `./build.sh` makes the firmware package; `sh tests/run_tests.sh` runs the full test suite, including the stuck-note stress test and the Remote Script's tests. The Remote Script lives in [`live/PETAL`](live/PETAL).

## Credits and license

PETAL is built on [CoralFlower](https://github.com/FicusFicusov/CoralFlower) by FicusFicusov (its chord model) and [CTL-1](https://github.com/charlesvestal/fm1-ctl) by Charles Vestal, which is built on Felucca by Leo Kuroshita (@kurogedelic), Hügelton Instruments, by way of fm1-base and felucca-bsp. Bluetooth runs on JieLi's libraries (Apache-2.0).

PETAL as a whole is **GPL-3.0**; CTL-1's and fm1-base's files keep their MPL-2.0 license ([LICENSING.md](LICENSING.md)). Custom firmware is used at your own risk.

<sub>PETAL is an independent project, not made, sponsored or endorsed by Ableton or M-VAVE. Ableton and Live are trademarks of Ableton AG. M-VAVE and FM-1 are trademarks of their respective owner.</sub>
