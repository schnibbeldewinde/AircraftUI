"use strict";
// User interface only. Every pixel and every finding comes from the C++ core (WebAssembly).
const $ = (s, r = document) => r.querySelector(s);
const el = (tag, props = {}, ...kids) => {
  const e = document.createElement(tag);
  for (const [k, v] of Object.entries(props)) {
    if (k === "class") e.className = v;
    else if (k.startsWith("on")) e.addEventListener(k.slice(2), v);
    else if (k in e && k !== "list") e[k] = v;
    else e.setAttribute(k, v);
  }
  e.append(...kids.filter(k => k != null));
  return e;
};
let W, mem;
const str = p => { const b = new Uint8Array(W.memory.buffer); let e = p; while (b[e]) e++; return new TextDecoder().decode(b.subarray(p, e)); };
const fmt = (v, d = 0) => v.toLocaleString("de-DE", { minimumFractionDigits: d, maximumFractionDigits: d });

const EX = {
  collage: ["Collage aus Bausteinen", "Fertige Gruppen und einzelne Anzeigen, nur mit Position und Zoom gesetzt"], single: ["Eine einzelne Anzeige", "Kleinstes Programm, auch für Arduino UNO R4"],
  engine: ["Triebwerke", "Vier Rundinstrumente mit Zonen"], dials: ["Rundinstrumente im Vergleich", "Teilkreis, Null in der Mitte, Mehrfachumdrehung, Azimut, Bogen, Counter-Pointer"],
  horizon: ["Künstlicher Horizont, rund", ""], hud: ["Jet-HUD mit Bändern", ""], hud90: ["Jet-HUD 1990, Counter-Pointer", "Nach USAF IFC-TR-91-01"],
  warnings: ["Warntafel", ""], mono: ["Monochrom 128×64", "1 bit, SSD1306-Speicheraufbau"], gray: ["Graustufen 256×64", ""], pfd: ["PFD in Farbe", ""],
  nav: ["Navigation, HSI", ""], hover: ["Hubschrauber, Schweben", "Nach MIL-STD-1295A"], mfd: ["MFD mit Softkeys", "Drei Seiten"], fuel: ["Systembild Kraftstoff", ""],
  map: ["Taktische Karte", "Rahmen nach 2525 / APP-6"], radar: ["Radar und Bedrohung", "Nicht normiert"], numbers: ["Zahlen und Zählwerke", ""], charts: ["Verläufe und Balken", ""], charts2: ["Weitere Diagramme", "Histogramm, Streudiagramm, gestapelt, Profil"],
  drums: ["Trommelzählwerke", "Ziffern rollen zur nächsten Zahl: einrastend und stufenlos"],
  ecam_fire: ["ECAM, Triebwerksbrand", "Warnung mit Handlungsliste"], ecam_ldg: ["ECAM, Landung", "Memo LDG"], ecam_ewd: ["ECAM, breite Anordnung", "TOGA, N2 außen"], ecam_to: ["ECAM, Start", "Memo T.O"],
  elec: ["Elektrik (ELEC AC)", "Seite 2: Zapfluft"], bleed: ["Zapfluft (BLEED)", ""], ecam_keys: ["ECAM-Tastenfeld", "EL/AC und BLEED sind anklickbar"], pfd_air: ["PFD, Verkehrsflugzeug", "Mit Flugkommando, Gleitpfad, Variometer"],
  eicas_upper: ["EICAS oben", "N1, EGT, FF"], eicas_lower: ["EICAS unten", "N2, Öl"], fuel_air: ["Kraftstofftafel", ""], standby: ["Reserveinstrument", "Baro-Tasten sind anklickbar"], mvp: ["Triebwerksmonitor", "Mit Meldefeldern und Uhren"], b737: ["EICAS, Zeiger mit Zahlenfeld", "Triebwerke, Öl, Vibration, Hydraulik"],
  ecam: ["Verbund ECAM", "Drei Displays, das Tastenfeld schaltet die Systemseite"], eicas: ["Verbund EICAS", "Fünf Displays"],
  negative: ["Negativbeispiel", "Absichtliche Verstöße"], cockpit: ["Cockpit mit drei Displays", "Synchron, Klick wählt ein Display"],
};
const GROUPS = { ecam: ["elec", "ecam_to", "ecam_keys"], eicas: ["pfd_air", "eicas_upper", "fuel_air", "eicas_lower", "standby"], cockpit: ["nav", "pfd", "warnings"] };
const RULES = {   // keyed by the core's English text
  "Character height below the minimum visual angle for this context": "Schrift kleiner als für diesen Einsatz gefordert",
  "More than three character sizes on one display": "Mehr als drei Schriftgrößen auf einem Display",
  "Larger character size is less than 150 % of the smaller one": "Schriftstufen liegen weniger als Faktor 1,5 auseinander",
  "Scale marks smaller than specified": "Skalenstriche kleiner als gefordert",
  "Gap between major marks too small": "Hauptstriche stehen zu eng",
  "Graduation is not 1, 2 or 5 units or a decimal multiple": "Teilung ist nicht 1, 2 oder 5 (mal Zehnerpotenz)",
  "More than nine minor marks between numbered marks": "Mehr als neun Nebenstriche zwischen bezifferten Strichen",
  "Scale does not start at zero and no reason is given": "Skala beginnt nicht bei null, ohne Begründung",
  "Moving circular scale with fixed pointer shall be avoided": "Drehende Skala mit festem Zeiger soll vermieden werden",
  "Ends of the dial outside 225-300 / 60-135 degrees or not symmetrical": "Skalenenden außerhalb 225–300° und 60–135° oder nicht symmetrisch",
  "Break between the scale ends below 10 degrees": "Lücke zwischen den Skalenenden unter 10°",
  "Digits to be read exactly change more than once per second": "Genau abzulesende Ziffern ändern sich öfter als einmal pro Sekunde",
  "Digits showing a trend must change three to four times per second": "Trendziffern müssen sich drei- bis viermal pro Sekunde ändern",
  "Alerts flash; in the cockpit they are steady": "Alarme blinken; im Cockpit leuchten sie dauerhaft",
  "Flash rate outside 3-5 Hz (fast) or 1-2 Hz (slow)": "Blinkfrequenz außerhalb 3–5 Hz (schnell) oder 1–2 Hz (langsam)",
  "Flash rates less than 2 Hz apart": "Blinkfrequenzen liegen weniger als 2 Hz auseinander",
  "Seven-segment characters are for numbers only": "7-Segment nur für Zahlen",
  "Segment characters below 16 minutes of arc": "Segmentzeichen unter 16 Winkelminuten",
  "Blue emitter on a monochrome display": "Blaue Leuchtfarbe auf monochromem Display",
  "Heading scale shows less than 90 degrees": "Kursband zeigt weniger als 90°",
  "Azimuth dial needs a numeral at least every 30 degrees": "Azimut braucht mindestens alle 30° eine Zahl",
  "More than four climb/dive lines visible": "Mehr als vier Pitch-Linien sichtbar",
  "Zone lies outside the scale": "Zone liegt außerhalb der Skala",
  "Normal range exceeds 10 % of the deviation scale": "Normalbereich größer als 10 % der Abweichungsskala",
  "Pie chart is only for shares of a whole": "Kreisdiagramm nur für Anteile",
  "Bound variable: age of the value cannot be monitored": "Gebundene Variable: Alter des Werts nicht prüfbar",
  "Attitude is updated at less than 15 Hz": "Fluglage wird seltener als 15-mal pro Sekunde erneuert",
  "Measured frame rate below target": "Gemessene Bildrate unter dem Ziel",
  "The bus cannot reach the target frame rate": "Der Bus schafft die Ziel-Bildrate nicht",
  "Content does not fit at the required size": "Inhalt passt in der geforderten Größe nicht",
  "Instruments overlap or leave the display": "Instrumente überlappen oder ragen über den Rand",
  "No standard found for this kind of display": "Für diese Darstellung liegt keine Norm vor",
  "Fixed storage exhausted, element dropped": "Fester Speicher voll, Element entfällt",
};
const PANELS = [   // name, w, h, mm, mm, format, round, pages, bus, Hz, TE
  ["ST7789 320×240, 2,4″", 320, 240, 48.96, 36.72, 0, 0, 0, 0, 62.5e6, 1], ["ST7789 240×240, 1,3″", 240, 240, 23.4, 23.4, 0, 0, 0, 0, 62.5e6, 1],
  ["GC9A01 240×240 rund, 1,28″", 240, 240, 32.4, 32.4, 0, 1, 0, 0, 62.5e6, 1], ["ILI9341 320×240, 2,8″", 320, 240, 57.6, 43.2, 0, 0, 0, 0, 40e6, 1],
  ["ILI9488 480×320, 3,5″, SPI 18 bit", 480, 320, 73.4, 49, 1, 0, 0, 0, 40e6, 1], ["ILI9488 480×320, 3,5″, parallel 8 bit", 480, 320, 73.4, 49, 0, 0, 0, 2, 20e6, 1],
  ["CO5300 466×466 rund, 1,43″, QSPI", 466, 466, 35.6, 35.6, 0, 1, 0, 1, 75e6, 1], ["SSD1963 800×480, 7″, parallel 16 bit", 800, 480, 154.1, 85.9, 0, 0, 0, 3, 20e6, 1],
  ["SSD1306 128×64, 0,96″, SPI", 128, 64, 21.7, 10.9, 5, 0, 1, 0, 10e6, 0], ["SSD1306 128×64, 0,96″, I²C", 128, 64, 21.7, 10.9, 5, 0, 1, 4, 4e5, 0],
  ["SSD1309 128×64, 2,42″, SPI", 128, 64, 55, 27.5, 5, 0, 1, 0, 10e6, 0], ["SSD1322 256×64, 3,12″, 16 Graustufen", 256, 64, 79.1, 19.3, 3, 0, 0, 0, 10e6, 0],
  ["SSD1327 128×128, 1,5″, 16 Graustufen", 128, 128, 26.9, 26.9, 3, 0, 0, 0, 10e6, 0],
];
const FORMATS = ["RGB565", "RGB666", "RGB332", "16 Graustufen", "4 Graustufen", "1 bit"], BUSES = ["SPI", "QSPI", "Parallel 8 bit", "Parallel 16 bit", "I²C"];
const FORMAT_CPP = ["RGB565", "RGB666", "RGB332", "Gray4", "Gray2", "Mono1"], BUS_CPP = ["Spi", "Qspi", "Parallel8", "Parallel16", "I2c"];
const CONTEXTS = ["Cockpit (24′)", "HUD (28′)", "Hubschrauber (24′)", "Boden (15′)"], CONTEXT_CPP = ["Cockpit", "Hud", "Helicopter", "Ground"];
const THEMES = ["Farb-MFD", "HUD-Grün", "Klassisch", "NVIS-Look A", "NVIS-Look B", "Mono Grün", "Mono Gelb", "Mono Orange", "Mono Rot", "Mono Weiß", "Mono Blau", "Verkehrsflugzeug"];
const THEME_CPP = ["ColorMfd", "HudGreen", "Classic", "NvisA", "NvisB", "MonoGreen", "MonoYellow", "MonoOrange", "MonoRed", "MonoWhite", "MonoBlue", "Airliner"];
const STATES = ["", "keine Daten", "ungültig", "außer Bereich", "veraltet"];
const FLAGS = ["Ventil links", "Ventil rechts", "Querventil", "Pumpe links", "Pumpe rechts", "Fahrwerk", "Bewaffnung"];

// Construction kit. `f` lists the editable fields; order must match kit_add() in bridge.cpp.
const KINDS = [
  ["Rundinstrument", "slhtcwrajq", 0, 100], ["Rund, Null in der Mitte", "slhtcwrajq", -2000, 2000, "vs"], ["Rund, Mehrfachumdrehung", "surajq", 0, 1000, "alt"], ["Azimut", "sa", 0, 360, "hdg"], ["Drehende Skala", "sa", 0, 360, "hdg"], ["Bogenskala", "slhtcwrajq", 0, 100],
  ["Senkrechte Skala", "slhtcwrb", 0, 100], ["Waagerechte Skala", "slhtcwrb", 0, 100], ["Band senkrecht", "sfmajq", 0, 100, "ias"], ["Band waagerecht", "sfa", 0, 100, "ias"], ["Kursband", "sfa", 0, 90, "hdg"], ["Counter-Pointer", "suajq", 0, 100, "ias"],
  ["Zahl", "spd", 0, 4], ["7-Segment", "spd", 0, 3], ["Trommelzählwerk", "spdq", 0, 5, "alt"], ["Horizont", "o", 0, 0], ["HUD-Pitch-Leiter", "", 0, 0], ["HSI", "", 0, 0], ["Zeitverlauf", "slhtw", 0, 1000, "egt"],
  ["Alarmliste", "", 0, 0], ["Warntafel", "n", 0, 3], ["Master Warning", "", 0, 0], ["Master Caution", "", 0, 0], ["Schwebeanzeige", "", 0, 0], ["Taktische Karte", "", 0, 0], ["Text", "x", 0, 0],
  ["Triebwerksanzeige", "slhcwrajq", 0, 100], ["Kurzskala", "slhcwr", 0, 100, "oil_p1"], ["Variometer", "", 0, 0], ["Gleitpfadanzeige", "", 0, 0], ["Klappenanzeige", "", 0, 0], ["Kompassbogen", "", 0, 0],
];
const state = { mode: "examples", tab: "display", ex: "engine", slots: ["engine"], sel: 0, scenario: "flight", paused: false, t: 0, zoom: "fit", view: "", off: new Set(), manual: {}, page: 0, kit: null, kitSel: -1 };
let sigIds = [], exIds = [], screens = [], last = 0, due = [], clock = 0;

// ---- start ---------------------------------------------------------------------
async function boot() {
  const bin = Uint8Array.from(atob(WASM_B64), c => c.charCodeAt(0));
  const wasi = new Proxy({}, { get: () => () => 0 });
  const m = await WebAssembly.instantiate(bin, { wasi_snapshot_preview1: wasi, env: wasi });
  W = m.instance.exports;
  W._initialize?.();
  W.init();
  for (let i = 0; i < W.signal_count(); i++) sigIds.push(str(W.signal_text(i, 0)));
  for (let i = 0; i < W.example_count(); i++) exIds.push(str(W.example_id(i)));
  exIds.forEach(id => KINDS.push([EX[id]?.[0] || id, "B", 0, 0, null, id]));   // whole clusters are blocks as well
  for (const id of ["negative", "collage", "single"]) exIds.splice(exIds.indexOf(id), 1);
  exIds.unshift("single", "collage");
  exIds.splice(exIds.indexOf("ecam_fire"), 0, "cockpit", "negative", "ecam", "eicas");
  W.alert_set(3, 1); W.alert_set(7, 1);
  loadKit();
  bindHeader();
  const h = location.hash.slice(1);
  loadExample(exIds.includes(h) ? h : "engine");
  requestAnimationFrame(frame);
}
const slot = i => { W.select_slot(i); return W; };

const applyRoll = () => { state.slots.forEach((_, i) => { slot(i); W.options_set(11, +!!state.roll); }); slot(state.sel); };
function loadExample(id) {
  state.ex = id; state.sel = 0; state.page = 0;
  state.slots = GROUPS[id] || [id];
  state.slots.forEach((e, i) => { slot(i).example_load(exIndex(e), 0); if (id === "cockpit") { W.options_set(2, 450); W.options_set(1, 0); } });
  applyRoll();
  history.replaceState(null, "", "#" + id);
  buildScreens(); renderLeft(); renderPanel();
}
const exIndex = id => { for (let i = 0; i < W.example_count(); i++) if (str(W.example_id(i)) === id) return i; return 0; };

function buildScreens() {
  const box = $("#screens");
  box.replaceChildren();
  screens = state.slots.map((_, i) => {
    slot(i);
    const w = W.panel_get(0), h = W.panel_get(1);
    const cv = el("canvas", { width: w, height: h, "aria-label": "Display " + (i + 1) });
    const d = el("div", { class: "screen" + (W.panel_get(5) ? " round" : "") + (state.slots.length > 1 && i === state.sel ? " sel" : ""), onpointerdown: ev => { if (state.mode === "examples") { const r = d.getBoundingClientRect(), k = screens[i].k; slot(i).touch(Math.floor((ev.clientX - r.left) / k), Math.floor((ev.clientY - r.top) / k)); state.page = slot(state.sel).page_now(); } if (state.slots.length > 1 && state.sel !== i) { state.sel = i; buildScreens(); renderPanel(); } } }, cv);
    box.append(d);
    return { cv, ctx: cv.getContext("2d"), d, w, h, mm: W.panel_get(2) };
  });
  due = screens.map(() => 0);
  fitScreens();
  if (state.mode === "kit") kitOverlay();
}
function fitScreens() {
  const box = $("#screens"), n = screens.length, cols = n > 4 ? 3 : Math.min(n, 2), rows = Math.ceil(n / cols);
  const bw = Math.max(200, box.clientWidth - 40 - (cols - 1) * 30) / cols, bh = Math.max(200, box.clientHeight - 40 - (rows - 1) * 30) / rows;
  for (const s of screens) {
    let k = state.zoom === "fit" ? Math.min(bw / s.w, bh / s.h) : state.zoom === "mm" ? s.mm * 96 / 25.4 / s.w : +state.zoom / (window.devicePixelRatio || 1);
    if (state.zoom === "fit" && k > 1) k = Math.floor(k);
    s.k = k;
    s.d.style.width = s.w * k + "px"; s.d.style.height = s.h * k + "px";
    s.d.classList.toggle("smooth", k < 1);
  }
}

// ---- frame loop ------------------------------------------------------------------
function frame(now) {
  requestAnimationFrame(frame);
  const dt = Math.min(100, now - (last || now)); last = now;
  if (!state.paused) state.t += dt / 1000;
  clock += dt;
  feed();
  let drawn = false;
  screens.forEach((s, i) => {
    slot(i);
    // The display runs no faster than its bus allows, as on the real device.
    const fps = Math.min(W.options_get(5), W.stat(0));
    if (now < due[i]) return;
    due[i] = Math.max(due[i] + 1000 / fps, now - 1000 / fps);
    W.render(clock);
    const px = new Uint8ClampedArray(W.memory.buffer, W.framebuffer(), s.w * s.h * 4);
    s.ctx.putImageData(new ImageData(px, s.w, s.h), 0, 0);
    drawn = true;
  });
  slot(state.sel);
  if (drawn) refreshLive(now);
}
function feed() {
  const sc = state.scenario;
  if (sc !== "frozen" || state.wasT === undefined) { if (sc !== "manual" && !(sc === "frozen")) W.demo(state.t); }
  if (sc === "manual") for (const [id, v] of Object.entries(state.manual)) W.signal_set(sigIds.indexOf(id), v);
  if (sc === "fire") W.signal_set(sigIds.indexOf("oil"), Math.max(0.4, 5 - state.t % 20 * 0.6));
  if (sc === "failure") for (const id of ["pitch", "roll", "oil"]) W.signal_invalidate(sigIds.indexOf(id));
  for (const id of state.off) W.signal_invalidate(sigIds.indexOf(id));
}
function setScenario(v) {
  state.scenario = v;
  if (v === "manual") sigIds.forEach((id, i) => { state.manual[id] = clampN(W.signal_value(i, clock), W.signal_limit(i, 0), W.signal_limit(i, 1)); });
  W.alert_set(0, v === "fire"); W.alert_set(2, v === "fire");
  if (state.tab === "data") renderPanel();
}
const clampN = (v, a, b) => Math.min(b, Math.max(a, v));

let liveAt = 0, reportKey = "";
function refreshLive(now) {
  if (now - liveAt < 200) return;
  liveAt = now;
  const full = W.stat(6), bps = W.stat(7), sent = W.stat(1), target = W.options_get(5), max = W.stat(0), rows = W.stat(5), w = W.panel_get(0), f = W.panel_get(4);
  const strip = w * rows * (f === 1 ? 3 : f < 3 ? 2 : 1), ram = 2 * strip + W.stat(4);
  $("#hw").replaceChildren(
    stat("Bus schafft höchstens", fmt(max) + " fps", max >= target ? "ok" : "bad"), stat("Vollbild", fmt(full * 8 / bps * 1000, 1) + " ms"),
    stat("Letztes Bild", fmt(sent * 8 / bps * 1000, 1) + " ms, " + W.stat(3) + " von " + W.stat(2) + " Streifen"), stat("Speicher der Anzeige", fmt(ram / 1024, 1) + " KiB"),
    stat("Rechenzeit auf dem Board", "nicht gemessen"));
  const n = W.finding_count(), bad = Array.from({ length: n }, (_, i) => i).filter(i => W.finding(i, 4) === 0 && !W.finding(i, 5)).length;
  $("#badge").textContent = n ? n : ""; $("#badge").className = bad ? "shall" : "should";
  if (state.tab === "norm") { const k = findingsKey(); if (k !== reportKey) renderPanel(); }
  if (state.tab === "data") refreshData();
}
const stat = (k, v, c = "") => el("span", {}, k + " ", el("b", { class: c }, v));
const findingsKey = () => Array.from({ length: W.finding_count() }, (_, i) => [0, 1, 2].map(k => W.finding(i, k).toFixed(1)).join()).join("|") + state.sel;

// ---- left column --------------------------------------------------------------------
function renderLeft() {
  const nav = $("#left");
  if (state.mode === "examples") {
    const list = a => a.map(id => el("button", { "aria-current": String(id === state.ex), title: EX[id]?.[1] || "", onclick: () => loadExample(id) }, EX[id]?.[0] || id)), cut = exIds.indexOf("ecam");
    nav.replaceChildren(el("h2", {}, "Beispiele"), ...list(exIds.slice(0, cut)), el("h2", {}, "Verkehrsflugzeug"), ...list(exIds.slice(cut)));
  } else {
    nav.replaceChildren(el("h2", {}, "Instrument hinzufügen"), ...KINDS.slice(0, 32).map((k, i) => el("button", { onclick: () => addKit(i) }, k[0])), el("h2", {}, "Fertige Gruppe hinzufügen"), ...KINDS.slice(32).map((k, i) => el("button", { onclick: () => addKit(i + 32) }, k[0])));
  }
}

// ---- right column ----------------------------------------------------------------------
function renderPanel() {
  const p = $("#panel");
  document.querySelectorAll("#tabs button").forEach(b => b.setAttribute("aria-pressed", String(b.dataset.tab === state.tab)));
  slot(state.sel);
  p.replaceChildren(...({ display: displayTab, data: dataTab, norm: normTab, code: codeTab })[state.tab]());
  screens.forEach(s => s.d.querySelectorAll(".mark").forEach(m => m.remove()));
}
const row = (name, ctl) => el("label", { class: "row" }, el("span", {}, name), ctl);
const select = (opts, v, on) => { const s = el("select", { onchange: e => on(+e.target.value) }, ...opts.map((o, i) => el("option", { value: i }, o))); s.value = v; return s; };
const number = (v, on, o = {}) => el("input", { type: "number", value: +(+v).toFixed(3), onchange: e => { const n = parseFloat(e.target.value); if (Number.isFinite(n)) on(n); }, ...o });
const slider = (v, a, b, step, show, on) => { const o = el("output", {}, show(v)); return el("span", { class: "pair" }, el("input", { type: "range", min: a, max: b, step, value: v, style: "flex:1", oninput: e => { o.textContent = show(+e.target.value); on(+e.target.value); } }), o); };

function setPanel(v) { slot(state.sel); W.panel_set(...v); rebuildCurrent(); buildScreens(); renderPanel(); saveKit(); }
function rebuildCurrent() { if (state.mode === "kit") applyKit(); else { W.example_load(exIndex(state.slots[state.sel]), 1); W.show_page(state.page); } }
const panelNow = () => Array.from({ length: 10 }, (_, i) => W.panel_get(i));
const opt = (k, v) => { slot(state.sel); W.options_set(k, v); saveKit(); };

function displayTab() {
  const v = panelNow(), o = Array.from({ length: 11 }, (_, i) => W.options_get(i));
  const known = PANELS.findIndex(p => p.slice(1).every((x, i) => Math.abs(x - v[i]) < 0.01));
  const change = (i, x) => { const n = panelNow(); n[i] = x; if (i === 4) n[6] = x === 5 && n[0] <= 256 ? 1 : 0; setPanel(n); };
  const out = [el("h2", {}, "Hardware"),
    row("Vorlage", (() => { const s = el("select", { onchange: e => { if (e.target.value !== "") setPanel(PANELS[+e.target.value].slice(1)); } }, el("option", { value: "" }, "Eigenes Display"), ...PANELS.map((p, i) => el("option", { value: i }, p[0]))); s.value = known < 0 ? "" : known; return s; })()),
    row("Pixel", el("span", { class: "pair" }, number(v[0], x => change(0, x), { min: 16, max: 1024, "aria-label": "Breite in Pixeln" }), "×", number(v[1], x => change(1, x), { min: 16, max: 768, "aria-label": "Höhe in Pixeln" }))),
    row("Aktive Fläche, mm", el("span", { class: "pair" }, number(v[2], x => change(2, x), { step: 0.1, "aria-label": "Breite in mm" }), "×", number(v[3], x => change(3, x), { step: 0.1, "aria-label": "Höhe in mm" }))),
    row("Pixelformat", select(FORMATS, v[4], x => change(4, x))), row("Bus", select(BUSES, v[7], x => change(7, x))), row("Takt, MHz", number(v[8] / 1e6, x => change(8, x * 1e6), { step: 0.1, min: 0.1 })),
    el("label", { class: "check" }, el("input", { type: "checkbox", checked: !!v[5], onchange: e => change(5, +e.target.checked) }), "Rundes Display"),
    el("h2", {}, "Darstellung"),
    row("Einsatz", select(CONTEXTS, o[0], x => opt(0, x))), row("Theme", select(THEMES, o[1], x => opt(1, x))),
    row("Abstand", slider(o[2], 150, 1500, 10, x => fmt(x / 10) + " cm", x => opt(2, x))),
    row("Schriftgröße", slider(o[3], 0.3, 2, 0.05, x => fmt(x * 100) + " %", x => opt(3, x))),
    row("Skalenstriche", slider(o[4], 0.3, 2, 0.05, x => fmt(x * 100) + " %", x => opt(4, x))),
    el("p", { class: "hint" }, "100 % ist das Normmaß für Abstand und Einsatz. Kleiner geht, wird aber unter „Norm“ gemeldet."),
    row("Ziel-Bildrate", slider(o[5], 10, 60, 5, x => fmt(x) + " fps", x => opt(5, x))),
    row("Genaue Ziffern", slider(o[6], 0.5, 10, 0.5, x => fmt(x, 1) + " Hz", x => opt(6, x))), row("Trendziffern", slider(o[7], 1, 10, 0.5, x => fmt(x, 1) + " Hz", x => opt(7, x))),
    el("label", { class: "check" }, el("input", { type: "checkbox", checked: !!o[8], onchange: e => opt(8, +e.target.checked) }), "Alarme blinken"),
    row("Blinken schnell", slider(o[9], 1, 8, 0.25, x => fmt(x, 2) + " Hz", x => opt(9, x))), row("Blinken langsam", slider(o[10], 0.5, 4, 0.25, x => fmt(x, 2) + " Hz", x => opt(10, x)))];
  if (state.mode === "examples") {
    const pages = [0, 1, 2, 3, 4, 5].filter(i => W.page_size(i) > 0);
    if (pages.length > 1) out.unshift(el("h2", {}, "Seite"), el("div", { class: "seg", style: "margin-bottom:12px" }, ...pages.map(i => el("button", { "aria-pressed": String(i === state.page), onclick: () => { state.page = i; W.show_page(i); renderPanel(); } }, String(i + 1)))));
  } else out.unshift(...kitTab());
  return out;
}

function dataTab() {
  const manual = state.scenario === "manual";
  return [el("p", { class: "hint" }, manual ? "Werte mit den Reglern setzen. Das Häkchen schaltet ein Signal gültig oder ungültig." : "Die Werte laufen aus dem Szenario. Sobald du einen Regler bewegst, wechselt es auf „Manuell“."),
    el("h2", {}, "Signale"),
    ...sigIds.map((id, i) => {
      const a = W.signal_limit(i, 0), b = W.signal_limit(i, 1), v = manual ? state.manual[id] : W.signal_value(i, clock), name = umlaut(str(W.signal_text(i, 1)));
      return el("div", { class: "sig", "data-sig": id }, el("span", {}, name),
        el("input", { type: "range", min: a, max: b, step: (b - a) / 200, value: v, "aria-label": name, oninput: e => { if (state.scenario !== "manual") { setScenarioUi("manual", false); } state.manual[id] = +e.target.value; } }),
        el("output", {}, ""), el("input", { type: "checkbox", checked: !state.off.has(id), title: "Signal gültig", "aria-label": name + " gültig", onchange: e => { e.target.checked ? state.off.delete(id) : state.off.add(id); } }));
    }),
    el("h2", {}, "Alarme"),
    ...Array.from({ length: W.alert_count() }, (_, i) => el("label", { class: "check" }, el("input", { type: "checkbox", checked: !!W.alert_active(i), onchange: e => W.alert_set(i, +e.target.checked) }), str(W.alert_name(i)), el("span", { class: ["shall", "should", "project"][W.alert_level(i)] }, ["Warnung", "Vorsicht", "Hinweis"][W.alert_level(i)]))),
    el("h2", {}, "Schalter"),
    ...FLAGS.map((n, i) => el("label", { class: "check" }, el("input", { type: "checkbox", checked: !!W.flag_get(i), onchange: e => W.flag_set(i, +e.target.checked) }), n))];
}
const umlaut = s => s.replace(/oe/g, "ö").replace(/ae/g, "ä").replace(/Oe/g, "Ö").replace(/luegel/g, "lügel");
function setScenarioUi(v, rebuild = true) { $("#scenario").value = v; const t = state.tab; if (!rebuild) state.tab = ""; setScenario(v); state.tab = t; }
function refreshData() {
  document.querySelectorAll("[data-sig]").forEach(r => {
    const i = sigIds.indexOf(r.dataset.sig), st = W.signal_state(i, clock), v = W.signal_value(i, clock), b = W.signal_limit(i, 1);
    const out = r.querySelector("output"), inp = r.querySelector("input[type=range]");
    out.textContent = st && st !== 4 ? "–" : fmt(v, b <= 40 ? 1 : 0);
    r.classList.toggle("off", !!st); r.title = STATES[st];
    if (state.scenario !== "manual" && document.activeElement !== inp) inp.value = v;
  });
}

function normTab() {
  reportKey = findingsKey();
  const n = W.finding_count(), s = screens[state.sel];
  if (!n) return [el("p", {}, "Keine Abweichung gefunden."), el("p", { class: "hint" }, "Geprüft werden Größen, Skalen, Raten, Blinken, Platz und Bus. Helligkeit und Kontrast des echten Displays muss man messen.")];
  const items = Array.from({ length: n }, (_, i) => ({ rule: W.finding(i, 0), inst: W.finding(i, 1), m: W.finding(i, 2), l: W.finding(i, 3), sev: W.finding(i, 4), waived: W.finding(i, 5) })).sort((a, b) => a.waived - b.waived || a.sev - b.sev);
  const mark = (f, on) => {
    s.d.querySelectorAll(".mark").forEach(m => m.remove());
    if (!on || f.inst < 0) return;
    slot(state.sel);
    const r = [0, 1, 2, 3].map(k => W.instrument_rect(f.inst, k) * s.k);
    s.d.append(el("div", { class: "mark", style: `left:${r[0]}px;top:${r[1]}px;width:${r[2]}px;height:${r[3]}px` }));
  };
  return [el("p", { class: "hint" }, "Zeige auf eine Meldung, um das Instrument zu markieren."), ...items.map(f => {
    const en = str(W.rule_text(f.rule, 2)), cls = ["shall", "should", "project"][f.sev];
    if (f.waived) return el("div", { class: "find", tabIndex: 0, onmouseenter: () => mark(f, 1), onmouseleave: () => mark(f, 0), onfocus: () => mark(f, 1), onblur: () => mark(f, 0) }, el("span", { class: "id" }, str(W.rule_text(f.rule, 0))), "begründet", el("div", {}, RULES[en] || en), el("p", {}, (f.inst >= 0 ? `Instrument ${f.inst + 1}. ` : "") + str(W.rule_text(f.rule, 1))));
    const vals = f.m || f.l ? `Ist ${fmt(f.m, 1)}, Grenze ${fmt(f.l, 1)}. ` : "";
    return el("div", { class: "find", tabIndex: 0, onmouseenter: () => mark(f, 1), onmouseleave: () => mark(f, 0), onfocus: () => mark(f, 1), onblur: () => mark(f, 0) },
      el("span", { class: "id " + cls }, str(W.rule_text(f.rule, 0))), el("span", { class: cls }, ["Pflicht", "Empfehlung", "Technik"][f.sev]), el("div", {}, RULES[en] || en), el("p", {}, vals + (f.inst >= 0 ? `Instrument ${f.inst + 1}. ` : "") + str(W.rule_text(f.rule, 1))));
  })];
}

// ---- code ---------------------------------------------------------------------------------
function setupCode() {
  const v = panelNow(), o = Array.from({ length: 11 }, (_, i) => W.options_get(i)), f = x => { const s = String(+x.toFixed(2)); return s.includes(".") ? s + "f" : s; };
  const def = [0, 0, 600, 1, 1, 30, 1, 4, 0, 3.75, 1.25], names = ["context", "theme", "viewing_mm", "text_scale", "mark_scale", "target_fps", "digit_hz", "gross_hz", "flash_alerts", "flash_fast_hz", "flash_slow_hz"];
  const lines = names.map((n, i) => i === 0 ? `    o.context = Context::${CONTEXT_CPP[o[0]]};` : i === 1 ? `    o.theme = &themes::${THEME_CPP[o[1]]};` : Math.abs(o[i] - def[i]) < 1e-3 ? null : `    o.${n} = ${i === 8 ? "true" : f(o[i])};`).filter(Boolean);
  if (state.roll) lines.push("    o.rolling_digits = true;");
  return `PanelDesc panel_desc() {\n    PanelDesc p;\n    p.w = ${v[0]}; p.h = ${v[1]};\n    p.mm_w = ${f(v[2])}; p.mm_h = ${f(v[3])};\n    p.format = PixelFormat::${FORMAT_CPP[v[4]]};\n` +
    (v[5] ? "    p.round = true;\n" : "") + (v[6] ? "    p.page_layout = true;\n" : "") + `    p.bus = {BusKind::${BUS_CPP[v[7]]}, ${Math.round(v[8])}};\n    p.te = ${v[9] ? "true" : "false"};\n    return p;\n}\n\nOptions options() {\n    Options o;\n${lines.join("\n")}\n    return o;\n}`;
}
function codeTab() {
  const body = state.mode === "kit" ? kitCode() : SNIPPETS[state.slots[state.sel]] || "";
  const all = `#include <rmui/rmui.hpp>\n#include <rmui/clusters.hpp>\nusing namespace rmui;\nusing clusters::Data;\n\n${setupCode()}\n\n${body}\n`;
  return [el("p", { class: "hint" }, "Dieser Code läuft unverändert auf dem Board. „Data“ enthält deine Signale."),
    el("div", { class: "btns" }, el("button", { onclick: e => copy(all, e.target) }, "Kopieren"), el("button", { onclick: () => download("cluster.hpp", all) }, "Als Datei speichern"), el("button", { onclick: savePng }, "Bild speichern")),
    el("pre", {}, body), el("h2", {}, "Display und Optionen"), el("pre", {}, setupCode())];
}
async function copy(t, b) { const old = b.textContent; try { await navigator.clipboard.writeText(t); b.textContent = "Kopiert"; } catch { b.textContent = "Kopieren nicht erlaubt"; } setTimeout(() => b.textContent = old, 1500); }
function download(name, t) { const a = el("a", { href: URL.createObjectURL(new Blob([t])), download: name }); a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 1000); }
const savePng = () => { const a = el("a", { href: screens[state.sel].cv.toDataURL("image/png"), download: (state.mode === "kit" ? "baukasten" : state.ex) + ".png" }); a.click(); };

// ---- construction kit -------------------------------------------------------------------------
const kitDefault = () => ({ panel: PANELS[7].slice(1), options: [0, 0, 400, 1, 1, 30, 1, 4, 0, 3.75, 1.25], items: [
  { kind: 0, x: 10, y: 10, w: 380, h: 380, s: "rpm1", aux: "", lo: 0, hi: 100, step: 0, caution: 80, warning: 90, text: 1, opts: 1, label: "RPM" },
  { kind: 8, x: 420, y: 10, w: 150, h: 380, s: "ias", aux: "ias_cmd", lo: 0, hi: 100, step: 0, caution: null, warning: null, text: 1, opts: 0, label: "" },
  { kind: 19, x: 10, y: 400, w: 560, h: 70, s: "ias", aux: "", lo: 0, hi: 0, step: 0, caution: null, warning: null, text: 1, opts: 0, label: "" }] });
function loadKit() { try { state.kit = JSON.parse(localStorage.getItem("rmui-kit")); } catch { } if (!validKit(state.kit)) state.kit = kitDefault(); }
function saveKit() { if (state.mode !== "kit") return; state.kit.panel = panelNow(); state.kit.options = Array.from({ length: 11 }, (_, i) => W.options_get(i)); try { localStorage.setItem("rmui-kit", JSON.stringify(state.kit)); } catch { } }
function validKit(k) {
  if (Array.isArray(k?.items)) for (const e of k.items) if (e?.block) e.kind = KINDS.findIndex(q => q[5] === e.block);   // the list of clusters may grow
  const num = x => typeof x === "number" && Number.isFinite(x);
  return !!k && Array.isArray(k.panel) && k.panel.length === 10 && k.panel.every(num) && Array.isArray(k.options) && k.options.length === 11 && k.options.every(num) && Array.isArray(k.items) && k.items.length <= 48 &&
    k.items.every(e => KINDS[e.kind] && [e.x, e.y, e.w, e.h, e.lo, e.hi, e.step, e.text, e.opts].every(num) && sigIds.includes(e.s) && (e.aux === "" || sigIds.includes(e.aux)) && typeof e.label === "string");
}
function openKit() {
  state.slots = ["kit"]; state.sel = 0; slot(0);
  W.panel_set(...state.kit.panel); state.kit.options.forEach((v, i) => W.options_set(i, v));
  applyRoll();
  applyKit(); buildScreens(); renderLeft(); renderPanel();
}
function applyKit() {
  slot(0); W.kit_clear();
  state.kit.items.forEach((e, i) => {
    const p = W.kit_text(i), b = new TextEncoder().encode(e.label.replace(/[^\x20-\x7e]/g, "").slice(0, 23));
    new Uint8Array(W.memory.buffer).set([...b, 0], p);
    const n = x => x == null || x === "" ? 1e20 : x;
    W.kit_add(e.kind, i, e.x, e.y, e.w, e.h, sigIds.indexOf(e.s), e.aux ? sigIds.indexOf(e.aux) : -1, e.lo, e.hi, e.step, n(e.caution), n(e.warning), e.text, e.opts);
  });
}
function addKit(kind) {
  if (state.kit.items.length >= 48) return;
  const k = KINDS[kind], W0 = W.panel_get(0), H0 = W.panel_get(1);
  state.kit.items.push({ kind, x: 0, y: 0, w: W0, h: H0, s: k[4] || "rpm1", aux: "", lo: k[2], hi: k[3], step: 0, caution: null, warning: null, text: 1, opts: kind < 32 && kind !== 25 && k[1].includes("r") ? 257 : 256, label: kind === 25 ? "NAV" : "", ...(k[5] ? { block: k[5] } : {}) });
  applyKit();
  const n0 = natural(state.kit.items.length - 1), fit = Math.min(1, W0 / n0[0], H0 / n0[1]), w = n0[0] * fit, h = n0[1] * fit;
  Object.assign(state.kit.items.at(-1), { w: Math.round(w), h: Math.round(h) });
  const e = state.kit.items.at(-1), free = (x, y, w, h) => !state.kit.items.some(o => o !== e && x < o.x + o.w && o.x < x + w && y < o.y + o.h && o.y < y + h);
  search: for (const k of [1, .75, .55]) {   // first free place, smaller if necessary
    const a = Math.round(w * k), b = Math.round(h * k);
    for (let y = 0; y + b <= H0; y += 8) for (let x = 0; x + a <= W0; x += 8) if (free(x, y, a, b)) { Object.assign(e, { x, y, w: a, h: b }); break search; }
  }
  state.kitSel = state.kit.items.length - 1; state.tab = "display";
  kitChanged(true);
}
// Size of item i at zoom 1 (the size of the norm), and the zoom it has now.
const natural = i => [Math.max(1, W.kit_natural(i, 0)), Math.max(1, W.kit_natural(i, 1))];
const zoomOf = (e, i) => { const n = natural(i); return e.w === Math.round(n[0]) && e.h === Math.round(n[1]) ? 1 : Math.min(e.w / n[0], e.h / n[1]); };
function setZoom(e, i, z) { const n = natural(i), s = screens[0]; z = clampN(z, 8 / Math.min(...n), Math.min((s.w - e.x) / n[0], (s.h - e.y) / n[1])); e.w = Math.round(n[0] * z); e.h = Math.round(n[1] * z); }
const scaled = e => !!(e.opts & 256) || e.kind >= 32;
function kitChanged(rebuild) { applyKit(); saveKit(); kitOverlay(); if (rebuild) renderPanel(); }
function kitOverlay() {
  const s = screens[0];
  s.d.querySelectorAll(".box").forEach(b => b.remove());
  state.kit.items.forEach((e, i) => {
    const b = el("div", { class: "box" + (i === state.kitSel ? " sel" : ""), tabIndex: 0, title: KINDS[e.kind][0] }, el("i"));
    const place = () => { b.style.left = e.x * s.k + "px"; b.style.top = e.y * s.k + "px"; b.style.width = e.w * s.k + "px"; b.style.height = e.h * s.k + "px"; };
    place();
    b.addEventListener("pointerdown", ev => {
      ev.preventDefault();
      if (state.kitSel !== i) { state.kitSel = i; state.tab = "display"; s.d.querySelectorAll(".box").forEach((x, j) => x.classList.toggle("sel", j === i)); renderPanel(); }
      b.focus();
      const size = ev.target.tagName === "I", x0 = ev.clientX, y0 = ev.clientY, o = { ...e };
      b.setPointerCapture(ev.pointerId);
      const move = m => {
        const dx = Math.round((m.clientX - x0) / s.k), dy = Math.round((m.clientY - y0) / s.k);
        if (size && scaled(e)) setZoom(e, i, Math.max((o.w + dx) / natural(i)[0], (o.h + dy) / natural(i)[1])); else if (size) { e.w = clampN(o.w + dx, 16, s.w - e.x); e.h = clampN(o.h + dy, 16, s.h - e.y); } else { e.x = clampN(o.x + dx, 0, s.w - e.w); e.y = clampN(o.y + dy, 0, s.h - e.h); }
        place(); applyKit();
      };
      b.addEventListener("pointermove", move);
      const up = () => { b.removeEventListener("pointermove", move); b.removeEventListener("pointerup", up); b.removeEventListener("pointercancel", up); saveKit(); renderPanel(); };
      b.addEventListener("pointerup", up); b.addEventListener("pointercancel", up);
    });
    b.addEventListener("keydown", ev => {
      const d = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1] }[ev.key], q = ev.altKey ? 10 : 1;
      if (d) { ev.preventDefault(); if (ev.shiftKey && scaled(e)) setZoom(e, i, zoomOf(e, i) + (d[0] + d[1]) * q * .02); else if (ev.shiftKey) { e.w = clampN(e.w + d[0] * q, 16, s.w - e.x); e.h = clampN(e.h + d[1] * q, 16, s.h - e.y); } else { e.x = clampN(e.x + d[0] * q, 0, s.w - e.w); e.y = clampN(e.y + d[1] * q, 0, s.h - e.h); } place(); applyKit(); saveKit(); }
      if (ev.key === "Delete") removeKit(i);
    });
    b.addEventListener("focus", () => { if (state.kitSel !== i) { state.kitSel = i; s.d.querySelectorAll(".box").forEach((x, j) => x.classList.toggle("sel", j === i)); renderPanel(); } });
    s.d.append(b);
  });
}
function removeKit(i) { state.kit.items.splice(i, 1); state.kitSel = -1; kitChanged(true); }
function kitTab() {
  const i = state.kitSel, e = state.kit.items[i];
  const io = el("div", { class: "btns" },
    el("button", { onclick: () => download("cluster.json", JSON.stringify(state.kit, null, 1)) }, "JSON speichern"),
    el("button", { onclick: () => { const f = el("input", { type: "file", accept: ".json", onchange: async () => { let k = null; try { k = JSON.parse(await f.files[0].text()); } catch { } if (validKit(k)) { state.kit = k; state.kitSel = -1; openKit(); saveKit(); } else $("#kitmsg").textContent = "Die Datei ist kein gültiges Layout."; } }); f.click(); } }, "JSON öffnen"),
    el("button", { onclick: () => { state.kit.items = []; state.kitSel = -1; kitChanged(true); } }, "Leeren"));
  const msg = el("p", { class: "hint", id: "kitmsg" }, e ? "" : "Links ein Instrument wählen, dann verschieben. Pfeiltasten verschieben genau, mit Umschalt ändern sie die Größe.");
  if (!e) return [el("h2", {}, "Baukasten"), msg, io];
  const k = KINDS[e.kind], f = k[1], set = (n, v) => { e[n] = v; kitChanged(false); }, bit = (n, b) => el("label", { class: "check" }, el("input", { type: "checkbox", checked: !!(e.opts & b), onchange: x => set("opts", x.target.checked ? e.opts | b : e.opts & ~b) }), n);
  const sigSel = (v, on, none) => { const s = el("select", { onchange: x => on(x.target.value) }, none ? el("option", { value: "" }, "keiner") : null, ...sigIds.map((id, j) => el("option", { value: id }, umlaut(str(W.signal_text(j, 1)))))); s.value = v; return s; };
  const maybe = n => el("input", { type: "number", value: e[n] ?? "", placeholder: "keine", onchange: x => set(n, x.target.value === "" ? null : parseFloat(x.target.value)) });
  const out = [el("h2", {}, k[0])];
  if (f.includes("s")) out.push(row("Signal", sigSel(e.s, v => set("s", v))));
  const spot = () => { e.x = clampN(e.x, 0, screens[0].w - e.w); e.y = clampN(e.y, 0, screens[0].h - e.h); kitChanged(false); };
  out.push(row("X", number(e.x, v => { e.x = Math.round(v); spot(); })), row("Y", number(e.y, v => { e.y = Math.round(v); spot(); })));
  if (scaled(e)) out.push(row("Zoom", number(+zoomOf(e, i).toFixed(2), v => { setZoom(e, i, v); kitChanged(false); }, { min: 0.05, step: 0.05 })), el("p", { class: "hint" }, "1 = Größe nach Norm. Schrift, Striche und Linien wachsen mit."));
  if (e.kind < 32) out.push(el("label", { class: "check" }, el("input", { type: "checkbox", checked: scaled(e), onchange: x => { e.opts = x.target.checked ? e.opts | 256 : e.opts & ~256; if (x.target.checked) setZoom(e, i, zoomOf(e, i)); kitChanged(true); } }), "Als Ganzes skalieren"));
  if (e.kind >= 32) { out.push(el("div", { class: "btns" }, el("button", { onclick: () => removeKit(i) }, "Entfernen")), msg, io); return out; }
  if (e.kind !== 25) out.push(row("Beschriftung", el("input", { type: "text", maxLength: 23, value: e.label, oninput: x => set("label", x.target.value) }))); else out.push(row("Text", el("input", { type: "text", maxLength: 23, value: e.label, oninput: x => set("label", x.target.value) })));
  if (f.includes("l")) out.push(row("Skala von", number(e.lo, v => set("lo", v))), row("Skala bis", number(e.hi, v => set("hi", v))));
  if (f.includes("t")) out.push(row("Teilung", el("input", { type: "number", min: 0, value: e.step || "", placeholder: "nach Norm", onchange: x => set("step", Math.max(0, parseFloat(x.target.value) || 0)) })));
  if (f.includes("c")) out.push(row("Vorsicht ab", maybe("caution")));
  if (f.includes("w")) out.push(row("Warnung ab", maybe("warning")));
  if (f.includes("u")) out.push(row("Je Umdrehung", number(e.hi, v => set("hi", v), { min: 1 })));
  if (f.includes("f")) out.push(row("Sichtbarer Bereich", number(e.hi, v => set("hi", v), { min: 1 })));
  if (f.includes("p")) out.push(row("Stellen", number(e.hi, v => set("hi", v), { min: 1, max: 7 })));
  if (f.includes("d")) out.push(row("Nachkommastellen", number(e.step, v => set("step", v), { min: 0, max: 3 })));
  if (f.includes("n")) out.push(row("Spalten", number(e.hi, v => set("hi", v), { min: 1, max: 6 })));
  if (f.includes("a")) out.push(row("Sollwert", sigSel(e.aux, v => set("aux", v), true)));
  if (f.includes("r")) out.push(bit("Zahlenwert anzeigen", 1));
  if (f.includes("j")) out.push(bit("Rollende Ziffern", 64));
  if (f.includes("q")) out.push(bit("Letzte Ziffer stufenlos", 128));
  if (f.includes("b")) out.push(bit("Balken statt Zeiger", 4));
  if (f.includes("m")) out.push(bit("Striche links", 8));
  if (f.includes("o")) out.push(bit("Rund", 16));
  if (f.includes("x")) out.push(bit("Rahmen (aktiver Modus)", 32));
  if (e.kind === 1) out.push(bit("Null oben statt links", 2));
  out.push(row("Schriftgröße", slider(e.text, 0.3, 3, 0.05, x => fmt(x * 100) + " %", v => set("text", v))),
    el("div", { class: "btns" }, el("button", { onclick: () => { state.kit.items.push({ ...e, x: Math.min(e.x + 10, screens[0].w - e.w), y: Math.min(e.y + 10, screens[0].h - e.h) }); state.kitSel = state.kit.items.length - 1; kitChanged(true); } }, "Duplizieren"), el("button", { onclick: () => removeKit(i) }, "Entfernen")), msg, io);
  return out;
}
function kitCode() {
  const f = x => { const s = String(+(+x).toFixed(3)); return s.includes(".") ? s + "f" : s; }, q = s => JSON.stringify(s.replace(/[^\x20-\x7e]/g, ""));
  const out = [];
  for (const e of state.kit.items) {
    const spot = `.place(${e.x}, ${e.y}, ${f(zoomOf(e, state.kit.items.indexOf(e)))})`;
    if (e.kind >= 32) { out.push(`    d.add(clusters::${e.block}, v)${spot};`); continue; }
    const at = scaled(e) ? spot : `.at({${e.x}, ${e.y}, ${e.w}, ${e.h}})`, sig = `v.${e.s}`, sc = `.scale(${f(e.lo)}, ${f(e.hi)}${e.step ? ", " + f(e.step) : ""})`, o = e.opts;
    const tail = (e.text !== 1 ? `.text(${f(e.text)})` : "") + (e.label && e.kind !== 25 ? `.named(${q(e.label)})` : "");
    const c = e.caution, w = e.warning, ok = x => x != null && x > e.lo && x < e.hi;
    const zone = (ok(c) ? `.zone(${f(c)}, ${f(w != null && w > c ? Math.min(w, e.hi) : e.hi)}, Role::Caution)` : "") + (ok(w) ? `.zone(${f(w)}, ${f(e.hi)}, Role::Warning)` : "");
    const ro = o & 1 ? ".readout()" : "", bug = e.aux ? `.bug(v.${e.aux})` : "", num = `.places(${Math.round(e.hi)})${e.step ? `.decimals(${Math.round(e.step)})` : ""}`;
    const dig = Math.min(7, String(Math.trunc(Math.max(Math.abs(e.lo), Math.abs(e.hi)))).length), dr = (n, x = "") => `.drum(Drum{${n}}${o & 128 ? ".smooth()" : ""}${x})`, dd = n => o & 64 ? dr(n) : "", feet = str(W.signal_text(sigIds.indexOf(e.s), 2)) === "FT";
    const s = [() => `Dial{${sig}}${at}${sc}${zone}${ro}${dd(dig)}${bug}`, () => `Dial{${sig}}${at}${sc}.zero(Clock::${o & 2 ? "Twelve" : "Nine"})${zone}${ro}${dd(dig)}${bug}`, () => `Dial{${sig}}${at}.revolution(${f(e.hi)}).second_pointer(${f(e.hi * 10)})${ro}${dd(5)}${bug}`, () => `Dial{${sig}}${at}.azimuth()${bug}`, () => `Dial{${sig}}${at}.moving_card()${bug}`, () => `ArcScale{${sig}}${at}${sc}${zone}${ro}${dd(dig)}${bug}`,
      () => `LinearScale{${sig}}${at}${sc}${o & 4 ? ".bar()" : ""}${zone}${ro}`, () => `LinearScale{${sig}}${at}.horizontal()${sc}${o & 4 ? ".bar()" : ""}${zone}${ro}`, () => `Tape{${sig}}${at}.window(${f(e.hi)})${o & 8 ? ".mirrored()" : ""}${o & 64 ? dr(feet ? 5 : 3, ".glass()") : ""}${bug}`, () => `Tape{${sig}}${at}.horizontal().window(${f(e.hi)})${bug}`, () => `Tape{${sig}}${at}.heading().window(${f(Math.max(30, e.hi))})${bug}`,
      () => `CounterPointer{${sig}}${at}.revolution(${f(e.hi)})${e.hi >= 1000 ? ".thousands()" : ""}${o & 64 ? dr(e.hi >= 1000 ? 5 : 3, ".glass()") : ""}${e.aux ? `.command(v.${e.aux})` : ""}`, () => `Readout{${sig}}${at}${num}`, () => `Readout{${sig}}${at}${num}.style(Digit::Segment7)`, () => `Readout{${sig}}${at}${o & 128 ? `.drum(Drum{${Math.round(e.hi)}, ${Math.round(e.step)}}.smooth())` : num + ".style(Digit::Drum)"}`,
      () => `Attitude{v.pitch, v.roll}${at}.slip(v.slip)${o & 16 ? ".round()" : ""}`, () => `Attitude{v.pitch, v.roll}${at}.ladder().flight_path(v.fpa)`, () => `Hsi{v.hdg}${at}.course(v.course, v.dev).bearing(v.bearing)`, () => `TrendGraph{${sig}}${at}${sc}.seconds(30)${ok(w) ? `.limit(${f(w)})` : ""}`, () => `AlertList{v.alerts}${at}`, () => `AlertPanel{v.alerts}${at}.columns(${Math.round(e.hi)})`,
      () => `MasterLight{v.alerts, Level::Warning}${at}`, () => `MasterLight{v.alerts, Level::Caution}${at}`, () => `HoverDisplay{v.vx, v.vy}${at}.acceleration(v.ax, v.ay).position(v.px, v.py)`, () => `TacticalMap{v.tracks, 6}${at}.range(6000).heading_up(v.hdg)`, null,
      () => `EngineDial{${sig}}${at}${sc.replace(".scale", ".range").replace(/(\([^,]*,[^,)]*).*\)$/, "$1)")}${o & 1 ? "" : ".readout(0, 0, 0, 0, 0)"}${o & 64 ? dr(dig, ".bare()") : ""}${zone}${bug}`,
      () => `StripGauge{${sig}}${at}.scale(${f(e.lo)}, ${f(e.hi)})${o & 1 ? ".readout(StripGauge::Value::Below)" : ""}${zone}`, () => `VerticalSpeed{v.vs}${at}`, () => `DeviationScale{v.glide}${at}`, () => `FlapIndicator{v.slats, v.flaps, v.flap_text}${at}`, () => `CompassArc{v.hdg}${at}.bug(v.course)`][e.kind];
    if (e.kind === 25) out.push(`    static const char* text${out.length} = ${q(e.label)};\n    p.add(TextField{text${out.length}}${at}${o & 32 ? ".framed()" : ""}${tail});`);
    else out.push(`    p.add(${s()}${tail});`);
  }
  return `void cluster(Frame& d, clusters::Data& v) {   // aufrufen mit cluster(display.whole(), data)\n    auto p = d.page(0);\n${out.join("\n")}\n}`;
}

// ---- header --------------------------------------------------------------------------------------
function bindHeader() {
  $("#mode").addEventListener("click", e => { const m = e.target.dataset.mode; if (!m || m === state.mode) return; state.mode = m; document.querySelectorAll("#mode button").forEach(b => b.setAttribute("aria-pressed", String(b.dataset.mode === m))); m === "kit" ? openKit() : loadExample(state.ex); });
  $("#tabs").addEventListener("click", e => { const t = e.target.closest("button")?.dataset.tab; if (t) { state.tab = t; renderPanel(); } });
  $("#scenario").addEventListener("change", e => setScenario(e.target.value));
  $("#pause").addEventListener("click", e => { state.paused = !state.paused; e.target.setAttribute("aria-pressed", String(state.paused)); });
  $("#roll").addEventListener("click", e => { state.roll = !state.roll; e.target.setAttribute("aria-pressed", String(state.roll)); applyRoll(); renderPanel(); });
  $("#ack").addEventListener("click", () => W.alert_ack());
  $("#zoom").addEventListener("change", e => { state.zoom = e.target.value; buildScreens(); });
  $("#view").addEventListener("change", e => { $("#screens").className = e.target.value; });
  new ResizeObserver(() => { fitScreens(); if (state.mode === "kit") kitOverlay(); }).observe($("#screens"));
}
boot().catch(e => { $("#screens").textContent = "Der Emulator konnte nicht starten: " + e.message; });
