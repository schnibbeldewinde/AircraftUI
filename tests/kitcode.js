// Writes a C++ program from the code that the construction kit generates, for tools/build.py kitcode.
// Every kind stands alone in the display, first as it is, then with many properties changed. The program draws
// each one and compares its checksum with the one of the emulator. usage: node kitcode.js emulator.html > kitcode.cpp
const fs = require("fs"), html = fs.readFileSync(process.argv[2], "utf8");
const code = [...html.matchAll(/<script>([\s\S]*?)<\/script>/g)].map(m => m[1]).join("\n").replace(/boot\(\)\.catch[^\n]*/, "");
global.document = { querySelector: () => ({}), querySelectorAll: () => [], createElement: () => ({ append() {}, setAttribute() {} }) }; global.location = { hash: "" };
eval(code + `
(async () => {
  await start();
  slot(0);
  W.panel_set(480, 320, 100, 67, 0, 0, 0, 3, 2e7, 1); W.options_set(1, 11); W.options_set(2, 400);
  const out = [], sums = [];
  const other = (q, k) => q.type === T.Signal ? sigIds[(k * 7 + 3) % sigIds.length] : q.type === T.Flag ? FLAG_CPP[k % 7] : q.type === T.Text ? "T" + k : q.type === T.Switch ? +!q.v : q.type === T.Color ? 1 + k % 7
    : q.type === T.Choice ? k % CHOICES[q.name][0].length : q.name === "Decimals" ? k % 3 : q.type === T.Whole ? Math.round(q.v * .9) + 1 : q.v * 1.25 + (q.name === "Low" ? 0 : 1);
  const one = e => {
    state.kit = { items: [e] };
    applyKit(); W.demo(7); W.render(7000);
    if (!W.page_size(0)) throw new Error("nothing drawn: " + KINDS[e.kind][0]);
    out.push(kitCode().replace("void cluster(", "static void c" + out.length + "(")); sums.push(W.checksum());
  };
  for (let kind = 0; kind < GROUPS_AT; kind++) for (let side = KINDS[kind][6] ? 1 : 0; side <= (KINDS[kind][6] || 0); side++) {
    const e = { ...newItem(kind), x: 10, y: 10 }; if (KINDS[kind][6]) e.side = side;
    e.w = 300; e.h = 200;
    state.kit = { items: [e] }; applyKit();
    const n = natural(0), z = Math.min(1.5, 440 / n[0], 290 / n[1]);
    e.w = Math.round(n[0] * z); e.h = Math.round(n[1] * z);
    one({ ...e });
    if (kind === 18 || kind === 35) continue;   // curves depend on what was drawn before
    const list = readProps(0);
    for (const part of [0, 1, 2]) one({ ...e, roll: part + 1, ...(kind >= SINGLES ? { opts: 4096, w: 300, h: 220, text: .8 } : {}), props: list.filter((q, k) => k % 3 === part).map((q, k) => [q.name, q.n, other(q, k)]) });
  }
  const calls = sums.map((s, i) => "    ok += same(" + i + ", c" + i + ", " + s + ");").join("\\n");
  process.stdout.write(['#include <cstdio>', '#include "../emulator/wasm/virtual_panel.hpp"', '#include <rmui/clusters_link.hpp>', 'using namespace rmui;', 'using clusters::Data;', setupCode(), out.join("\\n"),
    'static bool same(int i, void (*f)(Frame&, Data&), unsigned want) {',
    '    static VirtualPanel panel; static Data data; static Display<1024 * 3 * 16, 65536> d(panel);',
    '    if (!i) clusters::define_alerts(data.alerts);',
    '    panel.configure(panel_desc()); d.clear_pages(); d.options(options()); f(d.whole(), data); d.begin(); demo_flight(data, 7); d.render(7000);',
    '    unsigned h = 2166136261u; for (int k = 0; k < panel.desc().w * panel.desc().h * 4; ++k) h = (h ^ panel.rgba()[k]) * 16777619u;',
    '    if ((h & 0xFFFFFF) != want) printf("generated code draws another picture: c%d\\\\n", i);',
    '    return (h & 0xFFFFFF) == want;', '}',
    'int main() {', '    int ok = 0;', calls,
    '    static Data sent; static Link<clusters::kLinkSize> link; clusters::connect(link, sent);',
    '    for (const char* c = ' + JSON.stringify(linkText()) + '; *c; ++c) link.feed(*c);',
    '    bool line = link.lines() > 3 && !link.errors() && !link.unknown() && absf(sent.egt.read(0).value - ' + W.signal_value(sigIds.indexOf("egt"), 7000) + 'f) < 1;',
    '    printf("serial values of the emulator: %s\\\\n", line ? "understood" : "NOT understood"); if (!line) return 1;', '    printf("generated code: %d of ' + sums.length + ' pictures are the same as in the emulator\\\\n", ok);', '    return ok != ' + sums.length + ';', '}', ''].join("\\n"));
})().catch(e => { console.error(e); process.exit(1); });`);
