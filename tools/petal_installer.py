#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""PETAL: the web installer for one release package, and nothing else (tools/make_pages.py builds CTL-1's whole site,
which also needs the browser emulator and fm1-reader). The same checks and the same installer page as make_pages:

  OUT/install/index.html      web/ctl_installer.html with fm1-base's fm1ports.js, fm1pkg.js and fm1ota.js inlined
  OUT/firmware/NAME           the package, as the page fetches it
  OUT/index.html              a pointer to install/

  tools/petal_installer.py app/build/ctl-0.1.4.fwsc 0.1.4 OUT [NAME]     (NAME: the file's name there, e.g. petal-0.1.4.fwsc)
"""
import json
import re
import shutil
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parent.parent
BASE = SRC / "base"
sys.path.insert(0, str(BASE / "tools"))
from make_site import product_of, strip_module  # noqa: E402  (the package format, as make_pages)


# what the installer shows: PETAL's page (Night Bloom), around CTL-1's install logic, which is kept as it is: every
# element its script uses (by id and data-t) is in PETAL_BODY once; CTL-1's strings in the script renamed
REBRAND = [
    ("<title>Install \u00b7 CTL-1</title>", "<title>Install \u00b7 PETAL</title>"),
    ('manual: "Back to CTL-1",', 'manual: "PETAL",'),
    ("from CTL-1 (or its safe mode, X0X or Felucca)", "from PETAL or CTL-1 (or their safe mode, X0X or Felucca)"),
    ("The settings saved in CTL-1 may be", "The settings saved in PETAL may be"),
    ("Check that the FM-1 is running CTL-1.", "Check that the FM-1 is running PETAL."),
    ("say(`CTL-1 ${meta.version}`);", "say(`PETAL ${meta.version}`);"),
]
RECOVER = "https://github.com/charlesvestal/fm1-ctl/blob/main/docs/MANUAL.md#recovering-an-fm-1-that-wont-start"

PETAL_STYLE = """<style>
  /* PETAL's Night Bloom, as its screen: plum ground, petal pink, mint (every text 4.5:1 or more on its ground) */
  :root { --bg: #1b1424; --card: #2a1f36; --line: #40314e; --fg: #f6ecf4; --dim: #b3a4c6; --accent: #ff8ab0;
          --ink: #2b1020; --mint: #96e2c8; --warn: #ffcf8a; color-scheme: dark; }
  * { box-sizing: border-box; }
  body { margin: 0; background: var(--bg); color: var(--fg);
         font: 16px/1.6 -apple-system, BlinkMacSystemFont, "Segoe UI", "Helvetica Neue", Arial, sans-serif; }
  body::before { content: ""; position: fixed; inset: -20vh -10vw auto; height: 70vh; z-index: -1; pointer-events: none;
                 background: radial-gradient(closest-side, rgba(255,138,176,.16), transparent 70%); }
  main { max-width: 620px; margin: 0 auto; padding: 32px 18px 64px; }
  a { color: var(--fg); text-decoration-color: var(--accent); text-underline-offset: 3px; }
  p { margin: 0 0 12px; }
  .lang { float: right; font: inherit; font-size: 13px; color: var(--dim); background: none; border: 1px solid var(--line);
          border-radius: 999px; padding: 2px 12px; cursor: pointer; }
  .hero { display: grid; grid-template-columns: 96px 1fr; gap: 18px; align-items: center; margin: 8px 0 26px; }
  .hero svg { width: 96px; height: 96px; }
  .hero h1 { margin: 0; font-size: 40px; line-height: 1.05; letter-spacing: .06em; }
  .chip { display: inline-block; vertical-align: middle; margin-left: 10px; font-size: 14px; letter-spacing: 0; font-weight: 600;
          color: var(--ink); background: var(--accent); border-radius: 999px; padding: 1px 10px; }
  .tag { margin: 4px 0 0; color: var(--dim); }
  .card { background: var(--card); border: 1px solid var(--line); border-radius: 14px; padding: 18px 20px; margin: 0 0 16px; }
  .card h2 { margin: 0 0 10px; font-size: 17px; letter-spacing: .02em; }
  .card h2 small { color: var(--dim); font-weight: 400; font-size: 13px; margin-left: 6px; }
  .install { border-color: rgba(255,138,176,.55); box-shadow: 0 0 0 1px rgba(255,138,176,.15), 0 10px 40px -18px rgba(255,138,176,.45); }
  .small, .card li { font-size: 14px; }
  .small { color: var(--dim); }
  ul.feat, ol.steps, ul.check { margin: 0; padding: 0; list-style: none; }
  ul.feat li, ul.check li { position: relative; padding-left: 26px; margin: 6px 0; }
  ul.feat li::before { content: ""; position: absolute; left: 4px; top: .55em; width: 10px; height: 10px; border-radius: 50% 0;
                       background: var(--accent); transform: rotate(45deg); }
  ul.check li::before { content: "\\2713"; position: absolute; left: 3px; color: var(--mint); font-weight: 700; }
  ol.steps { counter-reset: s; }
  ol.steps li { counter-increment: s; position: relative; padding-left: 34px; margin: 10px 0; }
  ol.steps li::before { content: counter(s); position: absolute; left: 0; top: 0; width: 24px; height: 24px; border-radius: 50%;
                        background: var(--line); color: var(--fg); font-size: 13px; font-weight: 700; display: grid; place-items: center; }
  b, strong { color: var(--fg); }
  .k { font: 600 12px/1 ui-monospace, Menlo, monospace; color: var(--mint); background: rgba(150,226,200,.1);
       border: 1px solid rgba(150,226,200,.3); border-radius: 5px; padding: 2px 6px; white-space: nowrap; }
  button { font: inherit; font-weight: 700; background: var(--accent); color: var(--ink); border: 0; border-radius: 10px;
           padding: 10px 26px; cursor: pointer; }
  button:hover:not(:disabled) { filter: brightness(1.08); }
  button:disabled { opacity: .35; cursor: default; }
  #go { font-size: 18px; padding: 12px 40px; }
  #reportcopy, #stockgo, #reportgo { background: var(--line); color: var(--fg); }
  :focus-visible { outline: 3px solid var(--mint); outline-offset: 2px; }
  .sr { position: absolute; width: 1px; height: 1px; overflow: hidden; clip: rect(0 0 0 0); white-space: nowrap; }
  #status { margin-top: 14px; min-height: 1.6em; font-weight: 600; }
  #status[data-bad] { color: var(--warn); }
  #stockmsg:empty { display: none; }
  progress { width: 100%; height: 6px; margin-top: 14px; accent-color: var(--accent); border-radius: 3px; }
  pre { color: var(--dim); font-size: 12px; white-space: pre-wrap; margin: 12px 0 0; }
  pre:empty { display: none; }
  details { border-top: 1px solid var(--line); padding: 10px 0; }
  details:first-of-type { border-top: 0; }
  summary { cursor: pointer; font-weight: 600; font-size: 15px; list-style: none; }
  summary::-webkit-details-marker { display: none; }
  summary::before { content: "+"; display: inline-block; width: 18px; color: var(--accent); font-weight: 700; }
  details[open] summary::before { content: "\\2212"; }
  details > *:not(summary) { margin: 8px 0 4px 18px; font-size: 14px; color: var(--dim); }
  textarea { width: 100%; font: 12px/1.4 ui-monospace, Menlo, monospace; color: var(--fg); background: var(--bg);
             border: 1px solid var(--line); border-radius: 8px; padding: 8px; }
  input[type=file] { font: inherit; font-size: 13px; color: var(--dim); max-width: 100%; }
  dl.pkg { display: grid; grid-template-columns: auto 1fr; gap: 4px 14px; margin: 0; font-size: 14px; }
  dl.pkg dt { color: var(--dim); }
  dl.pkg dd { margin: 0; overflow-wrap: anywhere; }
  dl.pkg code { font: 12px ui-monospace, Menlo, monospace; color: var(--fg); }
  footer { margin-top: 28px; font-size: 12px; color: var(--dim); }
  footer a { color: var(--dim); }
  @media (max-width: 480px) { .hero { grid-template-columns: 64px 1fr; } .hero svg { width: 64px; height: 64px; } .hero h1 { font-size: 32px; } }
</style>"""

def ring_svg():                           # the petal ring: C major's notes lit (as PETAL's screen)
    import math
    out, lit = [], {0: "#b02268", 4: "#ff8ab0", 7: "#ff8ab0", 11: "#ff8ab0"}
    for pc in range(12):
        a = pc * math.pi / 6 - math.pi / 2
        c = lit.get(pc, "#40314e")
        out.append('<circle cx="%.1f" cy="%.1f" r="%.1f" fill="%s"/>' % (50 + 24 * math.cos(a), 50 + 24 * math.sin(a), 6.2, c))
        out.append('<circle cx="%.1f" cy="%.1f" r="%.1f" fill="%s"/>' % (50 + 36 * math.cos(a), 50 + 36 * math.sin(a), 10, c))
    out.append('<circle cx="50" cy="50" r="13" fill="#1f3a38"/>')
    return '<svg viewBox="0 0 100 100" aria-hidden="true">' + "".join(out) + "</svg>"

def petal_body(version, product, name, size, sha):
    return """<main>
  <button class="lang" id="lang" type="button"></button>
  <header class="hero">
    """ + ring_svg() + """
    <div>
      <h1>PETAL<span class="chip">""" + version + """</span></h1>
      <p class="tag">Chord firmware for the M-VAVE FM-1: CoralFlower's chord buttons, your voicings, a bass line and
        Ableton Live, all as MIDI over USB and Bluetooth.</p>
    </div>
  </header>

  <section class="card">
    <h2>Before you start</h2>
    <ul class="check">
      <li>Open this page in <b>Chrome</b> or <b>Edge</b> (Safari has no Web MIDI).</li>
      <li>Plug the FM-1 into the computer <b>directly</b> by USB, no hub.</li>
      <li><b>Quit Ableton Live</b> and other apps that use MIDI while installing.</li>
      <li>Keep the cable in until it says it is done.</li>
    </ul>
  </section>

  <section class="card install" aria-labelledby="installh">
    <h2 id="installh">Install PETAL """ + version + """</h2>
    <p data-t="intro"></p>
    <p class="small" data-t="perm"></p>
    <p data-t="warn"></p>
    <p class="small" data-t="direct"></p>
    <p class="small" data-t="beta"></p>
    <p><button id="go" type="button" disabled data-t="install"></button></p>
    <progress id="bar" max="100" value="0" aria-labelledby="barlabel"></progress><span id="barlabel" class="sr" data-t="progress"></span>
    <p id="status"></p>
    <div id="live" role="status" class="sr"></div>
    <div id="alert" role="alert" class="sr"></div>
    <pre id="log"></pre>
  </section>

  <section class="card">
    <h2>After installing</h2>
    <ol class="steps">
      <li>The FM-1 starts with <b>PETAL """ + version + """</b> on its screen. Its settings start fresh after an update that
        changes them.</li>
      <li>Tap a <b>black key</b> (a chord button: it lights), then play the <b>white keys</b>: chords in C major.
        Tap the button again for single notes.</li>
      <li>Tap <span class="k">SEL</span> twice for the <b>chord editor</b>: turn <span class="k">SELECT</span> to pick a
        button, then <span class="k">KNOB 1-4</span> for its type, added notes, inversion and bass note.</li>
      <li>For Ableton Live: <span class="k">EDIT</span>, turn <span class="k">SELECT</span> to <b>Ableton Live</b>,
        <span class="k">KNOB 3</span> to <b>On+PLAY</b>. The LIVE tag turns green when Live answers; PLAY and REC then
        run Live's transport.</li>
    </ol>
  </section>

  <section class="card">
    <h2>What PETAL does <small>""" + version + """</small></h2>
    <ul class="feat">
      <li><b>Chord buttons</b> (CoralFlower's model): 11 on the black keys, each a chord form you set: type, added notes up
        to 13ths, inversion or Auto voice leading, slash bass. Hold several to combine them; Lock keeps them on.</li>
      <li><b>Voicings</b> per button: Close, Drop 2, Drop 3, Drop 2+4, Spread, Open, Wide, and its own octave.</li>
      <li><b>Three MIDI channels</b>: chords on 1, a bass line that follows them on 2, the keys you press on a third if
        you like; drums on 10 from four Euclidean tracks, with swing.</li>
      <li><b>Arpeggiator and strum</b>: Up, Down, Up-down, Random, Order, Repeat, Strum up and down, synced to Live.</li>
      <li><b>Ableton Live</b>: key and scale follow both ways, a LIVE knob bank for the selected device, PLAY and REC for
        Live's transport (with the PETAL Remote Script).</li>
    </ul>
  </section>

  <section class="card">
    <h2>If something goes wrong</h2>
    <details><summary>The page cannot find the FM-1</summary>
      <p>Hold <span class="k">REC</span> while you switch the FM-1 on: it starts in update mode. Then press Install again.
        Check the cable goes straight into the computer, and that no other app has the FM-1 open.</p></details>
    <details><summary>Live lists the FM-1 as "CoralFlower FM-1" (or another old name)</summary>
      <p>macOS keeps the name a device had the first time it was seen. It is still PETAL: choose that port. (To rename it,
        Audio MIDI Setup, Window, Show MIDI Studio, double-click the FM-1.)</p></details>
    <details><summary>The LIVE tag stays pink</summary>
      <p>The PETAL Remote Script is not hearing the FM-1. In Live: Settings, Link, Tempo &amp; MIDI, a Control Surface set
        to <b>PETAL</b> with Input and Output the FM-1's port, and <b>Remote</b> on for both. Then unplug the FM-1 and
        plug it in again: PETAL says hello on every new connection.</p></details>
    <details><summary>The install stopped part way</summary>
      <p>Leave the FM-1 plugged in, reload this page and press Install again; the update picks up where it can. If the
        FM-1 shows a blank screen, start it with <span class="k">REC</span> held and install again.</p></details>
    <details><summary>The FM-1 does not start</summary>
      <p><span data-t="brick"></span> <a href=\"""" + RECOVER + """\" target="_blank" rel="noopener" data-t="bricklink"></a></p>
      <p><span data-t="back"></span> <a href="https://www.m-vave.com/download" target="_blank" rel="noopener">www.m-vave.com/download<span class="sr" data-t="newtab"></span></a></p></details>
  </section>

  <section class="card">
    <h2 data-t="stockh"></h2>
    <p class="small" data-t="stockwhy"></p>
    <ol class="small">
      <li><span data-t="stock1"></span> <a id="stocklink" href="https://yms-file-store.oss-cn-hongkong.aliyuncs.com/software/firmware/FM-1.fwsc">FM-1.fwsc</a></li>
      <li><label for="stockfile" data-t="stock2"></label><br><input type="file" id="stockfile" accept=".fwsc" aria-describedby="stockmsg">
        <span id="stockmsg" style="display:block"></span></li>
      <li data-t="stock3"></li>
    </ol>
    <p><button id="stockgo" type="button" disabled data-t="stockinstall"></button></p>
  </section>

  <section class="card">
    <h2 data-t="reporth">Report a problem</h2>
    <p class="small" data-t="reportwhy"></p>
    <p><button type="button" id="reportgo" data-t="reportread">Read the crash report</button>
      <button type="button" id="reportcopy" hidden data-t="reportcopy">Copy</button></p>
    <p id="reportstatus" role="status"></p>
    <label class="sr" for="report" data-t="reportlabel">Crash report</label>
    <textarea id="report" readonly hidden rows="14"></textarea>
  </section>

  <section class="card">
    <h2>This package</h2>
    <dl class="pkg">
      <dt>Version</dt><dd>PETAL """ + version + """</dd>
      <dt>File</dt><dd>""" + name + " (" + format(size, ",") + """ bytes)</dd>
      <dt>Identity</dt><dd>""" + product + """</dd>
      <dt>SHA-256</dt><dd><code>""" + sha + """</code></dd>
      <dt>Built with</dt><dd>the open pi32v2 LLVM toolchain and JieLi's AC79 SDK V1.2.1</dd>
    </dl>
  </section>

  <footer>
    <p><a href="./" data-t="manual"></a></p>
    <p>PETAL is built on CoralFlower by FicusFicusov (its chord model) and CTL-1 by Charles Vestal, which is built on Felucca
      by Leo Kuroshita (@kurogedelic), Hügelton Instruments, by way of fm1-base and felucca-bsp. Bluetooth runs on JieLi's
      libraries (Apache-2.0). PETAL as a whole is GPL-3.0; it comes with no warranty. M-VAVE and FM-1 are trademarks of
      their respective owners.</p>
    <p><span data-t="license"></span> <a href="https://github.com/charlesvestal/fm1-ctl" target="_blank" rel="noopener">CTL-1's source<span class="sr" data-t="newtab"></span></a></p>
  </footer>
</main>"""


def petal(page, version="", product="", name="", size=0, sha=""):
    for a, b in REBRAND:
        if page.count(a) != 1:
            raise SystemExit(f"ctl_installer.html changed: {a!r} is not there once")
        page = page.replace(a, b)
    page, n = re.subn(r"<style>.*?</style>", lambda m: PETAL_STYLE, page, count=1, flags=re.S)
    if n != 1:
        raise SystemExit("ctl_installer.html changed: no <style>")
    old = page[page.index("<main>"):page.index("</main>") + len("</main>")]
    new = petal_body(version, product, name, size, sha)
    need_ids = set(re.findall(r'id="([^"]+)"', old))
    need_t = set(re.findall(r'data-t="([^"]+)"', old))
    have_ids = re.findall(r'id="([^"]+)"', new)
    missing = (need_ids - set(have_ids)) | (need_t - set(re.findall(r'data-t="([^"]+)"', new)))
    dup = {i for i in have_ids if have_ids.count(i) > 1}
    if missing or dup:
        raise SystemExit(f"petal_installer: the page's script needs {sorted(missing)}; doubled ids {sorted(dup)}")
    return page.replace(old, new)


def main(pkg, version, out, name=None):
    pkg, out = Path(pkg), Path(out)
    raw = pkg.read_bytes()
    product = product_of(raw)
    if not re.fullmatch(r"FM-1_472\d{6}", product):
        raise SystemExit(f"{pkg}: identity {product!r}: make a release build (./build.sh --release X.Y.Z)")
    if b"FELUCCA-LOADER-1" not in raw:
        raise SystemExit(f"{pkg}: no update loader in it")
    name = name or pkg.name
    if out.exists():
        shutil.rmtree(out)
    for d in ("install", "firmware"):
        (out / d).mkdir(parents=True)
    shutil.copy(pkg, out / "firmware" / name)
    page = (SRC / "web" / "ctl_installer.html").read_text(encoding="utf-8")
    lib = "\n".join(strip_module((BASE / "web" / f).read_text(encoding="utf-8"))
                    for f in ("fm1ports.js", "fm1pkg.js", "fm1ota.js"))
    meta = json.dumps({"version": version, "product": product, "pkg": "../firmware/" + name})
    for mark in ("/*LIB*/", "/*META*/"):
        if page.count(mark) != 1:
            raise SystemExit(f"ctl_installer.html must contain {mark} once")
    page = page.replace("/*LIB*/", lib).replace("/*META*/", meta)
    import hashlib
    page = petal(page, version, product, name, len(raw), hashlib.sha256(raw).hexdigest())
    (out / "install" / "index.html").write_text(page, encoding="utf-8")
    (out / "index.html").write_text('<!doctype html><meta charset="utf-8"><meta http-equiv="refresh" content="0; url=install/">'
                                    f'<title>PETAL {version}</title><a href="install/">Install PETAL {version}</a>\n',
                                    encoding="utf-8")
    print(f"installer: {out}/install/ ({product}), firmware/{name} ({len(raw)} B)")


if __name__ == "__main__":
    if len(sys.argv) not in (4, 5):
        raise SystemExit(__doc__)
    main(*sys.argv[1:])
