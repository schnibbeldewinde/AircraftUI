// Writes a C++ program from the code that the construction kit generates, for tools/build.py kitcode.
// Every kind stands alone in the display, first as it is, then with many properties changed; after that come whole
// designs: blocks and examples taken apart, own drawings, own signals. The program draws each one and compares its
// checksum with the one of the emulator. The exported projects are written to build/projects for tools/build.py projects.
// usage: node kitcode.js emulator.html > kitcode.cpp
const fs = require("fs"), html = fs.readFileSync(process.argv[2], "utf8");
const code = [...html.matchAll(/<script>([\s\S]*?)<\/script>/g)].map(m => m[1]).join("\n").replace(/boot\(\)\.catch[^\n]*/, "");
const node = () => ({ append() {}, setAttribute() {}, replaceChildren() {}, classList: { toggle() {}, add() {}, remove() {} }, querySelectorAll: () => [], querySelector: () => null, style: {} });
global.document = { querySelector: node, querySelectorAll: () => [], createElement: node }; global.location = { hash: "" };
eval(code + `
(async () => {
  await start();
  slot(0);
  const PANEL = [480, 320, 100, 67, 0, 0, 0, 3, 2e7, 1], OPTIONS = [0, 11, 400, 1, 1, 30, 1, 4, 0, 3.75, 1.25];
  const setup = (panel, options) => { W.panel_set(...panel); options.forEach((v, i) => W.options_set(i, v)); screens = [{ w: panel[0], h: panel[1], k: 1, d: node() }]; };
  setup(PANEL, OPTIONS);
  kitChanged = () => applyKit();
  state.mode = "kit"; state.kit = { items: [] };
  const out = [], sums = [], calls = [], plain = setupCode();
  const other = (q, k) => q.type === T.Signal ? sigIds[(k * 7 + 3) % own.sig] : q.type === T.Flag ? FLAG_CPP[k % 7] : q.type === T.Variable ? INTS[k % own.num] : q.type === T.Text ? "T" + k : q.type === T.Switch ? +!q.v : q.type === T.Color ? 1 + k % 7
    : SHIFTS.includes(q.name) ? { NumberX: 18, NumberY: -12, NumberSize: 35 }[q.name] : q.type === T.Choice ? k % CHOICES[q.name][0].length : q.name === "Decimals" ? k % 3 : q.name === "Items" ? Math.min(q.v + 1, 8) : q.type === T.Whole ? Math.round(q.v * .9) + 1 : q.v * 1.25 + (q.name === "Low" ? 0 : 1);
  const pixels = () => new Uint8Array(W.memory.buffer, W.framebuffer(), W.panel_get(0) * W.panel_get(1) * 4).slice();
  // The values that the emulator shows, for the variables that the generated code declares.
  const num = v => { const s = String(Math.fround(v)); return (/[.e]/.test(s) ? s : s + ".0") + "f"; };
  const fill = p => [...p.signals.map(u => { const j = sigIds.indexOf(u); return "v." + codeName("signals", u) + (W.signal_state(j, 7000) ? ".invalidate();" : ".set(" + num(W.signal_value(j, 7000)) + ");"); }),
    ...p.flags.map(u => "v." + codeName("flags", u) + " = " + !!W.flag_get(FLAG_CPP.indexOf(u)) + ";"), ...p.ints.map(u => "v." + codeName("ints", u) + " = " + W.int_get(INTS.indexOf(u)) + ";"), ...(p.alerts ? alertsNow().filter(a => a.on).map(a => "v.alerts.raise(" + a.id + ");") : [])].join(" ");
  const shot = asIs => {
    applyKit(); applyOwn();
    const n = out.length;
    if (!asIs) {   // every third design with other names, every third with other units
      const all = [...mine("signals"), ...mine("flags"), ...mine("ints")];
      if (n % 3 === 1) all.forEach(q => { q.id = "my_" + q.id; delete q.auto; });
      if (n % 3 === 2) mine("signals").forEach((q, k) => { q.unit = ["KM/H", "", "DEG", "^C", "FT", "1/MIN"][(n + k) % 6]; delete q.auto; });
      applyOwn(); applyKit();
    }
    if (!validOwn(state.kit)) throw new Error("the list of variables is not valid");
    W.demo(7); W.render(7000);
    const p = kitPlan(), inner = setupCode() !== plain, home = "c" + n + "::";
    if (!p.blocks && /clusters::/.test(p.code)) throw new Error("a design without blocks needs no fixed values");
    out.push("namespace c" + n + " {\\n" + (inner ? setupCode() + "\\n" : "") + p.code + "\\nstatic void fill(" + p.type + "& v) { (void)v; " + (p.blocks ? "demo_flight(v, 7); " : /v\\.flap_text/.test(p.code) ? "static clusters::Data x; demo_flight(x, 7); v.flap_text = x.flap_text; " : "") + fill(p) + " }\\n}");
    sums.push(W.checksum()); calls.push("    ok += same<" + (p.type === "Design" ? home : "") + p.type + ">(" + n + ", " + home + "cluster, " + home + "fill, " + W.checksum() + ", " + (inner ? home + "panel_desc(), " + home + "options()" : "::panel_desc(), ::options()") + ", " + (p.alerts ? (p.alerts === "design_alerts" ? home : "") + p.alerts : "nullptr") + ");");
    return pixels();
  };
  const one = e => { state.kit = { items: [e] }; shot(); if (!W.page_size(0)) throw new Error("nothing drawn: " + KINDS[e.kind][0]); };
  for (let kind = 0; kind < GROUPS_AT; kind++) for (let side = KINDS[kind][6] ? 1 : 0; side <= (KINDS[kind][6] || 0); side++) {
    const e = { ...newItem(kind), x: 10, y: 10 }; if (KINDS[kind][6]) e.side = side;
    e.w = 300; e.h = 200;
    state.kit = { items: [e] }; applyKit();
    const n = natural(0), z = Math.min(1.5, 440 / n[0], 290 / n[1]);
    e.w = Math.round(n[0] * z); e.h = Math.round(n[1] * z);
    one({ ...e });
    if (kind === 18 || kind === 35) continue;   // curves depend on what was drawn before
    const list = readProps(0).filter(q => q.g !== "Point");
    for (const part of [0, 1, 2]) {
      const big = { ...e, roll: part + 1, ...(kind >= SINGLES ? { opts: 4096, w: 300, h: 220, text: .8 } : {}) };
      delete big.props;
      list.filter((q, k) => k % 3 === part).forEach((q, k) => putProp(big, q.name, q.n, other(q, k)));
      one(big);
    }
  }
  // Taken apart: the instruments of a block draw what the block drew; the single elements come close to it.
  const differ = (a, b) => { let n = 0; for (let i = 0; i < a.length; i += 4) if (Math.abs(a[i] - b[i]) + Math.abs(a[i + 1] - b[i + 1]) + Math.abs(a[i + 2] - b[i + 2]) > 60) n++; return n; };
  const lit = a => { let n = 0; for (let i = 0; i < a.length; i += 4) if (a[i] + a[i + 1] + a[i + 2] > 90) n++; return n; };
  const taken = [];
  const save = (id, p, a, b) => { if (!process.env.SHOW) return; const w = p[0], h = p[1], o = Buffer.alloc(w * 2 * h * 3); for (let y = 0; y < h; y++) for (let x = 0; x < w * 2; x++) for (let c = 0; c < 3; c++) o[(y * w * 2 + x) * 3 + c] = (x < w ? a : b)[(y * w + x % w) * 4 + c]; fs.writeFileSync("build/apart_" + id + ".ppm", Buffer.concat([Buffer.from("P6 " + w * 2 + " " + h + " 255\\n"), o])); };
  for (let i = 0; i < W.example_count(); i++) {
    const id = str(W.example_id(i)); if (id === "collage" || id === "charts" || id === "charts2" || id === "negative") continue;
    W.example_load(i, 0); const panel = panelNow(), options = Array.from({ length: 11 }, (_, k) => W.options_get(k));
    setup(panel, options);
    state.kit = { ...(COLORED.includes(id) ? { opaque: true } : {}), items: [{ ...newItem(KINDS.findIndex(k => k[5] === id && k[1] === "B")), block: id, x: 0, y: 0, w: panel[0], h: panel[1], text: 1, opts: 0 }] };
    applyKit(); W.demo(7); W.render(7000);
    const before = pixels(), parts = W.kit_parts(0);
    if (parts > 1) { explode([0]); const a = shot(true); taken.push([id, "instruments", differ(before, a), lit(before), state.kit.items.length]); }
    const can = state.kit.items.map((_, k) => k).filter(splittable);
    if (can.length) { explode(can); const a = shot(true); save(id, panel, before, a); taken.push([id, "elements", differ(before, a), lit(before), state.kit.items.length]); }
  }
  let rough = 0;
  for (const [id, what, d, n, count] of taken) { const limit = what === "instruments" ? .02 : .12; if (d > n * limit) { rough++; console.error("taken apart, " + id + " as " + what + " (" + count + "): " + d + " of " + n + " pixels differ"); } }
  console.error("taken apart: " + (taken.length - rough) + " of " + taken.length + " displays look like the original");
  // A design with own values, own alerts and drawings.
  setup(PANEL, OPTIONS);
  state.kit = { panel: PANEL, options: OPTIONS, signals: [{ u: "u1", id: "pressure", unit: "PSI", lo: 0, hi: 12 }, { u: "u2", id: "depth", lo: 0, hi: 300 }], flags: [{ u: "f2", id: "hatch" }], ints: [{ u: "n1", id: "dial" }], alerts: [{ id: 0, level: 0, text: "FLOOD" }, { id: 100, level: 1, text: "BATTERY LOW" }, { id: 101, level: 2, text: "PUMP ON" }], items: [
    { ...newItem(0), x: 5, y: 5, w: 150, h: 150, s: "u1", lo: 0, hi: 12, caution: 8, warning: 10, label: "BAR" }, { ...newItem(47), x: 170, y: 10, w: 140, h: 24, opts: 32, s: "u2", label: "DEPTH", caution: 3, name: "Tiefe" },
    { ...newItem(56), x: 170, y: 45, w: 60, h: 100, props: [["Corner", 0, 200], ["Signal", 0, "u2"], ["Motion", 0, 1], ["High", 0, 300], ["Filled", 0, 1], ["FillColor", 0, 7], ["ZoneFrom", 0, 200], ["ZoneTo", 0, 300], ["ZoneColor", 0, 6]] },
    { ...newItem(59), x: 250, y: 45, w: 100, h: 100, props: [["Closed", 0, 1], ["Smooth", 0, 1], ["Filled", 0, 1], ["Size", 0, 3], ["Signal", 0, "u1"], ["Motion", 0, 3], ["High", 0, 12], ["AngleTo", 0, 90]] },
    { ...newItem(20), x: 5, y: 170, w: 300, h: 40, opts: 0, hi: 3 }, { ...newItem(60), x: 320, y: 170, w: 120, h: 30, opts: 0, hi: 100 }, { ...newItem(53), x: 320, y: 210, w: 120, h: 40, opts: 0, label: "HATCH", props: [["Flag", 0, "f2"]] },
    { ...newItem(55), x: 5, y: 230, w: 70, h: 50, opts: 0, label: "DIVE", step: 1, props: [["Target", 0, "n1"]] }, { ...newItem(48), x: 90, y: 230, w: 100, h: 10, props: [["Flag", 0, "f2"]], hide: true }] };
  if (!validKit(state.kit)) throw new Error("the test design is not valid");
  applyOwn(); W.signal_set(sigIds.indexOf("u1"), 7.5); W.signal_set(sigIds.indexOf("u2"), 137); W.flag_set(FLAG_CPP.indexOf("f2"), 1); W.int_set(INTS.indexOf("n1"), 1); W.alert_set(1, 1);
  shot();
  // Elements over each other, larger than the display and partly outside, with and without transparent black.
  for (const opaque of [false, true]) for (const panel of [PANEL, [128, 64, 27, 14, 5, 0, 1, 0, 8e6, 0], [320, 240, 49, 37, 1, 0, 0, 0, 4e7, 1]]) {
    setup(panel, OPTIONS); state.mode = "kit";
    state.kit = { items: [{ ...newItem(0), x: -120, y: -90, w: 700, h: 700 }, { ...newItem(8), s: "ias", x: 40, y: -20, w: 90, h: 400 }, { ...newItem(63), side: 1, x: 60, y: 20, w: 300, h: 200 }, { ...newItem(56), x: -30, y: 30, w: 900, h: 30, props: [["Filled", 0, 1], ["FillColor", 0, 8]] }] };
    if (opaque) state.kit.opaque = true;
    shot();
    if (!opaque !== W.stat(10) > 0) throw new Error("the strip behind the elements is not as expected");
  }
  process.stdout.write(['#include <cstdio>', '#include "../emulator/wasm/virtual_panel.hpp"', '#include <rmui/clusters_link.hpp>', 'using namespace rmui;', 'using clusters::Data;', plain, out.join("\\n"),
    'static VirtualPanel panel; static Display<1024 * 3 * 16, 262144> d(panel);',
    'template <class D> static auto alerts_of(D& d, int) -> decltype(&d.alerts) { return &d.alerts; }', 'template <class D> static Alerts* alerts_of(D&, long) { return nullptr; }',
    'template <class D> static bool same(int i, void (*f)(Frame&, D&), void (*fill)(D&), unsigned want, const PanelDesc& desc, const Options& opt, void (*alerts)(Alerts&)) {',
    '    static D data; static bool first = true;', '    if (first && alerts) alerts(*alerts_of(data, 0));', '    first = false;',
    '    panel.configure(desc); panel.tint(is_color(desc.format) ? 0xFFFFFF : opt.theme->rgb[int(Role::Primary)]); d.clear_pages(); d.options(opt); f(d.whole(), data); d.begin(); fill(data); d.render(7000);',
    '    unsigned h = 2166136261u; for (int k = 0; k < panel.desc().w * panel.desc().h * 4; ++k) h = (h ^ panel.rgba()[k]) * 16777619u;',
    '    if ((h & 0xFFFFFF) != want) printf("generated code draws another picture: c%d\\\\n", i);',
    '    return (h & 0xFFFFFF) == want;', '}',
    'int main() {', '    int ok = 0;', calls.join("\\n"),
    '    static Data sent; static Link<clusters::kLinkSize> link; clusters::connect(link, sent);',
    '    for (const char* c = ' + JSON.stringify((state.mode = "examples", linkText())) + '; *c; ++c) link.feed(*c);',
    '    bool line = link.lines() > 3 && !link.errors() && !link.unknown() && absf(sent.egt.read(0).value - ' + W.signal_value(sigIds.indexOf("egt"), 7000) + 'f) < 1;',
    '    printf("serial values of the emulator: %s\\\\n", line ? "understood" : "NOT understood"); if (!line) return 1;', '    printf("generated code: %d of ' + sums.length + ' pictures are the same as in the emulator\\\\n", ok);', '    return ok != ' + sums.length + ';', '}', ''].join("\\n"));
  // One project per board and bus, with the library as the page packs it.
  const path = require("path"), root = "build/projects", lib = JSON.parse(require("zlib").inflateSync(Buffer.from(LIB_B64, "base64")));
  fs.rmSync(root, { recursive: true, force: true });
  state.mode = "kit";
  // A car: only variables of its own. Every fourth project shows it.
  const car = ["boost", "battery_volts", "oil_temp", "engine_rpm"].map(id => { const u = take("signals", "+" + id); delete entry("signals", u).auto; return u; }), [boost, volts, oil, rpm] = car;
  const lamp = take("flags", "+check_engine"); delete entry("flags", lamp).auto;
  const dash = [{ ...newItem(0), x: 0, y: 0, w: 120, h: 120, s: boost, lo: -1, hi: 2 }, { ...newItem(26), x: 120, y: 0, w: 120, h: 120, s: rpm, lo: 0, hi: 8000 }, { ...newItem(40), x: 0, y: 125, w: 240, h: 60, s: volts, aux: oil },
    { ...newItem(41), x: 0, y: 190, w: 100, h: 30, label: "ENGINE", hi: FLAG_CPP.indexOf(lamp) }, { ...newItem(15), x: 130, y: 125, w: 100, h: 100, props: [["Slip", 0, boost]] }];
  const mixed = state.kit.items, sets = [mixed, dash, [...mixed, { ...newItem(KINDS.findIndex(k => k[5] === "baro_keys")), x: 5, y: 285, w: 100, h: 30 }], mixed.slice(1, 3)]; let nr = 0;
  for (let k = 0; k <= PANELS.length; k++) for (const [b, [, buses]] of Object.entries(BOARDS)) {
    const v = k < PANELS.length ? PANELS[k].slice(1) : [400, 300, 80, 60, 0, 0, 0, 0, 4e7, 0];
    if (!buses.includes(v[7])) continue;
    setup(v, OPTIONS); state.kit.panel = v; state.kit.items = sets[nr++ % 4]; applyKit(); W.render(7000);
    const { files, lib: to } = projectFiles(b);
    if (k === 0) for (const [f, t] of Object.entries(lib)) if (to(f)) files[to(f)] = t;
    for (const [f, t] of Object.entries(files)) { const full = path.join(root, b + "_" + k, f); fs.mkdirSync(path.dirname(full), { recursive: true }); fs.writeFileSync(full, t); }
    if (k === 0) fs.writeFileSync(path.join(root, b + ".zip"), Buffer.from(await zip(files).arrayBuffer()));
  }
})().catch(e => { console.error(e); process.exit(1); });`);
