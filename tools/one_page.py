#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# PETAL: the browser emulator (./build.sh --web, app/build/emu/) as one self-contained HTML file, for a host that
# serves a single page (a claude.ai artifact). Nothing in the page's or the worklet's own code changes; only how the
# pieces load:
#   app.wasm                 inline, base64, instead of fetch("app.wasm")
#   the worklet's modules    run on the page, in one function, under a small AudioWorklet stand-in (a
#                            ScriptProcessorNode calls the processor's process() 128 frames at a time; its port is a
#                            MessageChannel), instead of audioWorklet.addModule(URL)
#   app.js and its imports   one inline bundle, instead of import("./app.js")
#   the screen reader voice  left out (its files are separate programs); the screen is still read as text
#   tools/one_page.py [app/build/emu] [out.html]
import base64
import re
import sys
from pathlib import Path

emu = Path(sys.argv[1] if len(sys.argv) > 1 else "app/build/emu")
out = Path(sys.argv[2] if len(sys.argv) > 2 else emu / "petal-emulator.html")
page = (emu / "index.html").read_text()


def module(path, name):
    """an ES module with only `export function` / `export const` and no imports, as a function returning its exports"""
    src = (emu / path).read_text()
    if re.search(r"^\s*import\s", src, re.M):
        raise SystemExit(f"one_page: {path} imports something; teach this bundler")
    names = re.findall(r"^export\s+(?:async\s+)?(?:function\*?|const|let|class)\s+([A-Za-z_$][\w$]*)", src, re.M)
    if re.search(r"^export\s+(?!(?:async\s+)?(?:function|const|let|class)\b)", src, re.M):
        raise SystemExit(f"one_page: {path} has an export form this bundler does not know")
    body = re.sub(r"^export\s+", "", src, flags=re.M)
    return f"const {name} = (() => {{\n{body}\nreturn {{ {', '.join(names)} }};\n}})();\n"


# app.js: `import * as X from "./..."` lines, then `export const { attach, message } = compose(...)`
app = (emu / "app.js").read_text()
bundle = []
for alias, path in re.findall(r'^import \* as (\w+) from "\./([^"]+)";', app, re.M):
    bundle.append(module(path, alias))
for name, path in re.findall(r'^import \{ (\w+) \} from "\./([^"]+)";', app, re.M):
    bundle.append(module(path, f"__m_{name}") + f"const {name} = __m_{name}.{name};\n")
tail = re.sub(r"^import .*\n", "", app, flags=re.M)
tail = tail.replace("export const { attach, message } =", "const { attach, message } =")
if "export" in re.sub(r"//.*", "", tail):
    raise SystemExit("one_page: app.js has an export this bundler does not know")
app_bundle = "window.__appPart = (() => {\n" + "".join(bundle) + tail + "\nreturn { attach, message };\n})();\n"

# the worklet: app_worklet.js's side-effect imports in order, then worklet.js
order = [m for m in re.findall(r'^import "\./([^"]+)";', (emu / "app_worklet.js").read_text(), re.M)] + ["worklet.js"]
worklet_src = ""
for f in order:
    src = (emu / f).read_text()
    if re.search(r"^\s*(import|export)\s", src, re.M):
        raise SystemExit(f"one_page: {f} has import/export; teach this bundler")
    worklet_src += f"// ---- {f}\n{src}\n"

shim = r"""
// ---- PETAL one-page: an AudioWorklet stand-in on the page (a ScriptProcessorNode drives the processor)
(() => {
  const procs = {};
  let pendingPort = null, clockNow = 0, rate = 44100;
  window.__fm1Peak = 0;
  Object.defineProperty(window, "currentTime", { get: () => clockNow, configurable: true });
  Object.defineProperty(window, "sampleRate", { get: () => rate, configurable: true });
  window.AudioWorkletProcessor = class { constructor() { this.port = pendingPort; } };
  window.registerProcessor = (name, Proc) => { procs[name] = Proc; };
  let loaded = false;
  window.__fm1LoadWorklet = () => { if (!loaded) { loaded = true; window.__fm1WorkletCode(); } };
  window.__fm1Node = (ac, name, opts) => {
    const Proc = procs[name];
    if (!Proc) throw new Error("no processor " + name);
    rate = ac.sampleRate;
    const ch = new MessageChannel();
    pendingPort = ch.port1;
    const proc = new Proc(opts || {});
    pendingPort = null;
    const sp = ac.createScriptProcessor(1024, 0, 2);
    const q = 128, l = new Float32Array(q), r = new Float32Array(q);
    let frames = 0;
    sp.onaudioprocess = (e) => {
      const L = e.outputBuffer.getChannelData(0), R = e.outputBuffer.getChannelData(1);
      for (let i = 0; i < L.length; i += q) {
        clockNow = frames / rate;
        l.fill(0); r.fill(0);
        proc.process([], [[l, r]], {});
        L.set(l, i); R.set(r, i);
        for (let k = 0; k < q; k++) { const v = Math.abs(l[k]); if (v > window.__fm1Peak) window.__fm1Peak = v; }   // (for a test: the loudest output)
        frames += q;
      }
    };
    sp.port = ch.port2;
    return sp;
  };
})();
"""

wasm_b64 = base64.b64encode((emu / "app.wasm").read_bytes()).decode()

# the page's start-up: the wasm inline, the worklet stand-in, the inline app part
old_start = re.search(r'const \[wasm\] = await Promise\.all\(\[fetch\("app\.wasm"\).*?\]\);\n', page, re.S)
if not old_start:
    raise SystemExit("one_page: the page's start-up changed; teach this bundler")
page = page.replace(old_start.group(0),
                    'const wasm = Uint8Array.from(atob(document.getElementById("fm1-wasm").textContent.trim()), '
                    '(c) => c.charCodeAt(0)).buffer;\n    window.__fm1LoadWorklet();\n')
for a, b in [('node = new AudioWorkletNode(ac, "fm1",', 'node = window.__fm1Node(ac, "fm1",'),
             ('appPart = await import("./app.js").catch(() => null);', 'appPart = window.__appPart || null;'),
             ('import("./reader/words.js")', 'Promise.reject(new Error("no reader voice in the one-page build"))'),
             ('import("./reader/tts.js")', 'Promise.reject(new Error("no reader voice in the one-page build"))')]:
    if a not in page:
        raise SystemExit(f"one_page: not in the page: {a}")
    page = page.replace(a, b)

head = ('<script type="application/octet-stream" id="fm1-wasm">' + wasm_b64 + "</script>\n<script>\n" + shim +
        "window.__fm1WorkletCode = function () {\n" + worklet_src + "\n};\n" + app_bundle + "</script>\n")
if "<script>" not in page:
    raise SystemExit("one_page: no <script> in the page")
page = page.replace("<script>", head + "<script>", 1)
if 'name="viewport"' not in page:
    page = page.replace("<head>", '<head>\n<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">', 1)
out.write_text(page)
print(f"one_page: {out} ({out.stat().st_size} B, wasm {len(wasm_b64)} B base64)")
