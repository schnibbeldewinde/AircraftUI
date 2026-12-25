// The design tool: own signals and alerts, selection of several elements, taking blocks apart, drawing.
// Follows app.js in the same page; project.js comes after it.

// ---- variables of the design, alerts -------------------------------------------------------------------
// A layout brings its own list of variables: { u: place in the core, id: name in the code, unit, lo, hi, name: meaning of an example }.
// The places u1..., f1..., n1... are free; the others hold values that the demonstration of the core moves. The user sees neither:
// the generated code declares the variables that the design uses, under the names of the list.
// `auto` marks an example that came along with an instrument; it leaves again with it, unless the user changed it.
const own = { sig: 0, flag: 0, num: 0 };   // first free place of each kind, set at the start
const INTS = [], INT_NAMES = [], BUILT = [], FLAG_BUILT = [];   // names, unit, range and first value as the core brings them
const LISTS = {
  signals: { at: sigIds, first: "sig", word: "Neue Variable", base: "value" }, flags: { at: FLAG_CPP, first: "flag", word: "Neuer Schalter", base: "lamp" }, ints: { at: INTS, first: "num", word: "Neues Tastenziel", base: "choice" },
};
const CAR = {   // examples: name in the code, meaning, unit, range
  signals: [["boost", "Ladedruck", "BAR", -1, 2], ["battery_volts", "Batteriespannung", "V", 8, 16], ["oil_temp", "Öltemperatur", "^C", 0, 150], ["oil_pressure", "Öldruck", "BAR", 0, 8],
    ["coolant_temp", "Kühlwassertemperatur", "^C", 0, 130], ["engine_rpm", "Motordrehzahl", "1/MIN", 0, 8000], ["speed", "Geschwindigkeit", "KM/H", 0, 260], ["fuel_level", "Tankinhalt", "%", 0, 100],
    ["fuel_pressure", "Kraftstoffdruck", "BAR", 0, 6], ["exhaust_temp", "Abgastemperatur", "^C", 0, 1000], ["intake_temp", "Ansauglufttemperatur", "^C", -20, 80], ["air_fuel", "Luft-Kraftstoff-Verhältnis", "AFR", 10, 20],
    ["throttle", "Drosselklappe", "%", 0, 100], ["gearbox_temp", "Getriebeöltemperatur", "^C", 0, 150], ["outside_temp", "Außentemperatur", "^C", -30, 50], ["trip", "Tageskilometer", "KM", 0, 999], ["consumption", "Verbrauch", "L/100", 0, 25]],
  flags: [["check_engine", "Motorkontrollleuchte"], ["high_beam", "Fernlicht"], ["turn_left", "Blinker links"], ["turn_right", "Blinker rechts"], ["handbrake", "Handbremse"], ["fan", "Lüfter"]], ints: [],
};
const CONSTANT = ["yes", "no"];   // switches that are always on, always off
const inKit = () => state.mode === "kit" && !!state.kit;
const mine = list => inKit() && state.kit[list] || [];
const entry = (list, u) => mine(list).find(q => q.u === u);
const shown = (list, j) => inKit() ? !!entry(list, LISTS[list].at[j]) : j < own[LISTS[list].first];
const about = (list, j) => list === "signals" ? BUILT[j].name : (list === "flags" ? FLAGS : INT_NAMES)[j];   // what the core calls it
const labelOf = (list, j) => { const q = entry(list, LISTS[list].at[j]); return q ? q.name || q.id : about(list, j) || LISTS[list].at[j]; };
const sigShown = j => shown("signals", j), flagShown = j => shown("flags", j), sigLabel = j => labelOf("signals", j), flagLabel = j => labelOf("flags", j);
// Everything a selection offers: the variables of the design, a new one, examples. take() turns the choice into a place.
function varOptions(list) {
  const at = LISTS[list].at, all = mine(list), names = new Set(all.map(q => q.id)), taken = new Set(all.map(q => q.u)), opt = (v, t) => el("option", { value: v }, t), group = (label, items) => items.length ? [el("optgroup", { label }, ...items)] : [];
  return [...group("In diesem Design", all.map(q => opt(q.u, q.name ? `${q.id}, ${q.name}` : q.id))), opt("+", LISTS[list].word + " …"),
    ...(list === "flags" ? group("Fest", CONSTANT.map(u => opt(u, labelOf(list, at.indexOf(u))))) : []),
    ...group("Beispiele KFZ", CAR[list].filter(q => !names.has(q[0])).map(q => opt("+" + q[0], q[1]))),
    ...group("Beispiele Luftfahrt", at.slice(0, own[LISTS[list].first]).flatMap((u, j) => taken.has(u) || CONSTANT.includes(u) ? [] : [opt(u, about(list, j))]))];
}
function take(list, v) {   // "+" = a new variable, "+name" = an example; undefined = no room
  if (!v.startsWith("+")) return v;
  const { at, first, base } = LISTS[list], all = mine(list), u = at.slice(own[first]).find(x => !all.some(q => q.u === x)), ex = CAR[list].find(q => "+" + q[0] === v), signal = list === "signals";
  if (!u) return undefined;
  (state.kit[list] ??= []).push(ex ? { u, id: freeName(ex[0]), name: ex[1], ...(signal ? { unit: ex[2], lo: ex[3], hi: ex[4] } : {}), auto: 1 } : { u, id: freeName(base), ...(signal ? { unit: "", lo: 0, hi: 100 } : {}) });
  applyOwn();
  return u;
}
function freeName(base) {
  const all = Object.keys(LISTS).flatMap(l => state.kit[l] || []).map(q => q.id), ok = t => validName(t) && !all.includes(t);
  base = base.replace(/\W/g, "");
  if (ok(base)) return base;
  let n = 2; while (!ok(base + n)) n++;
  return base + n;
}
const listOfType = t => t === T.Signal ? "signals" : t === T.Flag ? "flags" : t === T.Variable ? "ints" : null;
const inputs = i => Array.from({ length: W.kit_props(i) }, (_, k) => [listOfType(props[W.kit_prop(k, 0)][1]), W.kit_prop(k, 4)]).flatMap(([l, v]) => l && v >= 0 ? [[l, LISTS[l].at[v]]] : []);
function hiddenInputs(e) {   // an element that is not drawn: what its fields name
  const f = KINDS[e.kind][1], out = (e.props || []).flatMap(([name, , v]) => { const l = listOfType(props.find(q => q[0] === name)[1]); return l ? [[l, v]] : []; });
  if (e.kind >= SINGLES) return out;
  if (/[syz]/.test(f)) out.push(["signals", e.s]);
  if (/[ayz]/.test(f)) out.push(...[e.aux, ...(e.more || [])].filter(Boolean).map(u => ["signals", u]));
  if (f.includes("g")) out.push(["flags", FLAG_CPP[e.hi]]);
  if (f.includes("F") && e.lo > 0) out.push(["flags", FLAG_CPP[e.lo - 1]]);
  return out;
}
const inUse = { signals: new Set(), flags: new Set(), ints: new Set() };
function ensureVars() {   // the list follows the design; called at the end of applyKit()
  for (const s of Object.values(inUse)) s.clear();
  state.kit.items.forEach((e, i) => { for (const [l, u] of e.hide ? hiddenInputs(e) : inputs(i)) if (!CONSTANT.includes(u)) inUse[l].add(u); });
  let changed = false;
  for (const [l, { at }] of Object.entries(LISTS)) {
    const all = state.kit[l] || [], keep = all.filter(q => !q.auto || inUse[l].has(q.u)), have = new Set(keep.map(q => q.u));
    if (keep.length !== all.length) { state.kit[l] = keep; changed = true; }
    for (const u of inUse[l]) {
      if (have.has(u)) continue;
      const j = at.indexOf(u), { unit, lo, hi } = BUILT[j] || {};
      (state.kit[l] ??= []).push({ u, id: freeName(u), ...(about(l, j) ? { name: about(l, j) } : {}), ...(l === "signals" ? { unit, lo, hi } : {}), auto: 1 }); changed = true;
    }
    if (state.kit[l] && !state.kit[l].length) delete state.kit[l];
  }
  if (changed) applyOwn();
}
let alertsAsBuilt = [];
const alertsNow = () => Array.from({ length: W.alert_count() }, (_, i) => ({ id: W.alert_id(i), level: W.alert_level(i), text: str(W.alert_name(i)), on: W.alert_active(i) }));
function setAlerts(list) {
  const lit = alertsNow().filter(a => a.on).map(a => a.id);
  W.alert_clear();
  list.forEach((a, i) => { new Uint8Array(W.memory.buffer).set([...new TextEncoder().encode(asText(a.text).slice(0, 31)), 0], W.alert_text(i)); W.alert_define(i, a.id, a.level); });
  list.forEach((a, i) => { if (lit.includes(a.id)) W.alert_set(i, 1); });
}
const alertById = (id, on) => { const i = alertsNow().findIndex(a => a.id === id); if (i >= 0) W.alert_set(i, on); };
function applyOwn() {   // hands the names and ranges of the layout to the core
  const put = (p, s) => new Uint8Array(W.memory.buffer).set([...new TextEncoder().encode(s), 0], p);
  sigIds.forEach((u, j) => {
    const b = BUILT[j], { id = u, unit = "", lo, hi } = entry("signals", u) || b, now = [id, unit, lo, hi].join();
    if (b.now === now) return;
    b.now = now;
    W.signal_range(j, lo, hi); put(W.signal_label(j), tableName(id)); put(W.signal_unit(j), unit); W.signal_named(j);
  });
  const want = mine("alerts").length ? mine("alerts") : alertsAsBuilt, plain = a => a.map(({ id, level, text }) => [id, level, text]);
  if (!same(plain(want), plain(alertsNow()))) setAlerts(want);
}
const tableName = id => id.toUpperCase().replaceAll("_", " ").slice(0, 31);
// Moves the variables that the demonstration of the core does not know, or knows with another range.
function moveOwn(t) { mine("signals").forEach((q, k) => { const j = sigIds.indexOf(q.u); if (j >= own.sig || q.lo !== BUILT[j].lo || q.hi !== BUILT[j].hi) W.signal_set(j, q.lo + (q.hi - q.lo) * (.5 + .45 * Math.sin(t * (.35 + .07 * (k % 9)) + k))); }); }
const WORDS = "alignas alignof and asm auto bool break case catch char class const continue default delete do double else enum explicit export extern false float for friend goto if inline int long namespace new not nullptr operator or private protected public register return short signed sizeof static struct switch template this throw true try typedef union unsigned using virtual void volatile while xor alerts tracks contacts step tile yes no mode flap_text baro_in baro_std baro_qnh rmui clusters data v d a Design Data Signal Scalar Knots Feet FeetPerMinute Degrees Percent Bar Celsius Volts Track Contact Alerts Affiliation Domain Level as panel display usb io options panel_desc cluster design_alerts HIGH LOW INPUT OUTPUT PI DEC HEX LED_BUILTIN".split(" ");
const validName = id => typeof id === "string" && /^[a-z][a-z0-9_]{0,29}$/i.test(id) && !id.includes("__") && !WORDS.includes(id) && !/^unit_/i.test(id);
function validOwn(k) {
  const names = [], num = x => typeof x === "number" && Number.isFinite(x), text = (x, n) => x === undefined || typeof x === "string" && x.length <= n;
  for (const [list, { at }] of Object.entries(LISTS)) {
    if (k[list] === undefined) continue;
    if (!Array.isArray(k[list]) || new Set(k[list].map(q => q?.u)).size !== k[list].length) return false;
    for (const q of k[list]) { if (!at.includes(q?.u) || CONSTANT.includes(q.u) || !validName(q.id) || names.includes(q.id) || !text(q.name, 60) || !text(q.unit, 11) || q.unit && !/^[\x20-\x7e]*$/.test(q.unit)) return false; names.push(q.id); }
  }
  if (k.signals?.some(q => !num(q.lo) || !num(q.hi) || q.hi <= q.lo)) return false;
  return k.alerts === undefined || Array.isArray(k.alerts) && k.alerts.length <= 24 && new Set(k.alerts.map(a => a?.id)).size === k.alerts.length && k.alerts.every(a => Number.isInteger(a.id) && a.id >= 0 && a.id < 256 && [0, 1, 2].includes(a.level) && typeof a.text === "string");
}
function ownChanged() { applyOwn(); applyKit(); saveKit(true); kitOverlay(); renderPanel(); }
function ownTab() {
  if (state.mode !== "kit") return [];
  const note = t => { const m = $("#ownmsg"); if (m) m.textContent = t; };
  const touched = q => { delete q.auto; ownChanged(); };
  const name = q => el("input", { type: "text", maxLength: 30, value: q.id, "aria-label": "Name im Code", title: (q.name ? q.name + ". " : "") + "Name im Code: Buchstaben, Ziffern, Unterstrich", onchange: x => {
    const v = x.target.value.trim(), others = Object.keys(LISTS).flatMap(l => (state.kit[l] || []).filter(o => o !== q).map(o => o.id));
    if (!validName(v) || others.includes(v)) { x.target.value = q.id; note(`„${v}“ geht nicht: Der Name ist vergeben oder kein C++-Name.`); return; }
    if (v !== q.id) delete q.name;
    q.id = v; touched(q);
  } });
  const unit = q => el("input", { type: "text", class: "unit", maxLength: 11, value: (q.unit || "").replaceAll("^", "°"), placeholder: "Einheit", "aria-label": "Einheit von " + q.id, title: "Einheit, frei wählbar", onchange: x => { q.unit = x.target.value.trim().replaceAll("°", "^").replace(/[^\x20-\x7e]/g, "").slice(0, 11); touched(q); } });
  const rm = (key, q) => { const used = inUse[key].has(q.u); return el("button", { class: "back", disabled: used, title: used ? "Wird von einem Element benutzt" : "Entfernen", "aria-label": q.id + " entfernen", onclick: () => { state.kit[key] = state.kit[key].filter(x => x !== q); if (!state.kit[key].length) delete state.kit[key]; ownChanged(); } }, "✕"); };
  const lim = (q, k) => number(q[k], v => { const n = { ...q, [k]: v }; if (n.hi <= n.lo) { note("Das Ende muss größer als der Anfang sein."); renderPanel(); return; } q[k] = v; touched(q); }, { "aria-label": k === "lo" ? "von" : "bis", step: "any" });
  const add = (key, v) => {
    const u = take(key, v);
    if (u === undefined) { note("Mehr Variablen dieser Art sind nicht möglich."); return false; }
    if (!entry(key, u)) { const j = LISTS[key].at.indexOf(u), { unit, lo, hi } = BUILT[j] || {}; (state.kit[key] ??= []).push({ u, id: freeName(u), name: about(key, j), ...(key === "signals" ? { unit, lo, hi } : {}) }); }
    delete entry(key, u).auto;
    return true;
  };
  const more = key => {
    const pick = v => v === "+cars" ? CAR[key].filter(q => !mine(key).some(o => o.id === q[0])).every(q => add(key, "+" + q[0])) : add(key, v);
    const s = el("select", { "aria-label": "Beispiel hinzufügen", onchange: x => { if (x.target.value && pick(x.target.value)) ownChanged(); } }, el("option", { value: "" }, "Beispiel hinzufügen …"), CAR[key].length ? el("option", { value: "+cars" }, "Alle Beispiele KFZ") : null, ...varOptions(key).filter(o => o.label?.startsWith("Beispiele")));
    s.value = ""; return s;
  };
  const list = (key, title, text) => [el("h2", {}, title), ...(state.kit[key] || []).map(q => el("div", { class: "ownrow" }, el("div", { class: "pair" }, name(q), key === "signals" ? unit(q) : null, rm(key, q)), key === "signals" ? el("div", { class: "pair" }, lim(q, "lo"), "bis", lim(q, "hi")) : null)),
    el("div", { class: "btns" }, el("button", { onclick: () => { if (add(key, "+")) ownChanged(); } }, text), more(key))];
  const alerts = state.kit.alerts || alertsAsBuilt.map(({ id, level, text }) => ({ id, level, text })), keep = a => { state.kit.alerts = a; ownChanged(); };
  return [el("p", { class: "hint", id: "ownmsg", role: "status" }, "Die Variablen dieses Designs. Name, Einheit und Bereich sind frei. Der erzeugte Code enthält genau die, die das Design benutzt."),
    ...list("signals", "Variablen", "Variable anlegen"), ...list("flags", "Schalter", "Schalter anlegen"), ...list("ints", "Tastenziele", "Tastenziel anlegen"),
    el("h2", {}, "Alarme des Designs"),
    ...alerts.map((a, i) => { const set = (k, v) => keep(alerts.map((x, j) => j === i ? { ...x, [k]: v } : x)); return el("div", { class: "pair ownrow" }, el("input", { type: "text", maxLength: 31, value: a.text, "aria-label": "Text des Alarms", onchange: x => set("text", asText(x.target.value) || "ALERT") }), select(["Warnung", "Vorsicht", "Hinweis"], a.level, v => set("level", v)), el("button", { class: "back", title: "Entfernen", "aria-label": a.text + " entfernen", disabled: alerts.length < 2, onclick: () => keep(alerts.filter(x => x !== a)) }, "✕")); }),
    el("div", { class: "btns" }, el("button", { disabled: alerts.length >= 24, onclick: () => { let id = 100; while (alerts.some(a => a.id === id)) id++; keep([...alerts, { id, level: 1, text: "NEW ALERT" }]); } }, "Alarm anlegen"), state.kit.alerts ? el("button", { onclick: () => { delete state.kit.alerts; ownChanged(); } }, "Wie im Original") : null)];
}

// ---- fields and properties -------------------------------------------------------------------------------
// Properties of single elements that are kept in the plain fields of the item: the generated code then uses the short words.
const FOLD = {
  25: { Text0: "label", Framed0: 32 }, 46: { Text0: "label", Color0: "hi" }, 47: { Signal0: "s", Text0: "label", Color1: "hi", Decimals0: "step", Places0: "caution", Framed0: 32 }, 48: { Color0: "hi", Weight0: "lo" }, 49: { Text0: "label", Color0: "hi" }, 50: { Text0: "label", Color1: "hi" },
  51: { Direction0: "step", Color0: "hi" }, 52: { Color1: "hi", Flag1: "lo" }, 53: { Text0: "label", Color0: "hi", Flag0: "lo" }, 54: { Signal0: "s", Color0: "hi" }, 55: { Text0: "label", Value0: "step", Color0: "hi" }, 58: { AngleFrom0: "lo", AngleTo0: "hi" }, 60: { Text0: "label", Alert0: "hi" },
};
const COLOUR_ROLE = [1, 2, 4, 7, 3, 5, 6];   // COLOURS to ROLES
const roleIndex = e => e.hi >= 10 ? e.hi - 10 : e.kind === 55 ? (e.hi === 6 ? 6 : 0) : COLOUR_ROLE[e.hi];
function foldProp(e, name, n, v) {   // true = the value found its place in the item itself
  const to = FOLD[e.kind]?.[name + n];
  if (to === undefined || v === undefined) return false;
  if (to === 32) e.opts = v ? e.opts | 32 : e.opts & ~32;
  else if (name === "Text") { const t = String(v).replace(/[^\x20-\x7e]/g, ""); if (t.length > 60 || [53, 55].includes(e.kind) && t.includes(",")) return false; e.label = [53, 55].includes(e.kind) ? t.replaceAll("|", ",") : t; }
  else if (name === "Color") { const short = e.kind === 55 ? -1 : COLOUR_ROLE.indexOf(v); e.hi = short >= 0 ? short : v + 10; }
  else if (name === "Flag") e.lo = FLAG_CPP.indexOf(v) + 1;
  else if (name === "Weight") { if (v < 1 || v > 8) return false; e.lo = v; }
  else if (name === "Places") { if (v < 1 || v > 7) return false; e.caution = v; }
  else if (name === "Decimals") { if (v < 0 || v > 3) return false; e.step = v; }
  else e[to] = v;
  return true;
}
const putProp = (e, name, n, v) => {
  const rest = (e.props || []).filter(q => q[0] !== name || q[1] !== n);
  if (v !== undefined && !foldProp(e, name, n, v)) rest.push([name, n, v]);
  if (rest.length) e.props = rest; else delete e.props;
};
const SHAPES = [56, 57, 58, 59], INNER = ["X", "Y", "W", "H", "X2", "Y2"];
const r3 = x => Math.round(x * 1000) / 1000;
// Elements taken out of a block keep its lettering and line widths: `z` is their scale, width and height stay free.
const shapeOf = e => { const u = W.kit_unit() * e.z; return [Math.max(.1, r3(e.w / u)), Math.max(.1, r3(e.h / u))]; };
const textWidth = t => { new Uint8Array(W.memory.buffer).set([...new TextEncoder().encode(asText(t)), 0], W.kit_scratch()); return W.kit_width(); };
const partOf = (i, k = 0) => { const v = Array.from({ length: 8 }, (_, n) => W.kit_part(i, k, n)); return { x: v[0], y: v[1], w: v[2], h: v[3], z: r3(v[4]), text: r3(v[5]), page: v[6], th: v[7] }; };
function changeKept(e, change) {   // changes an item whose natural size may follow, e.g. a longer text: the zoom stays, the size grows
  const i = state.kit.items.indexOf(e), whole = scaled(e), zoom = whole ? zoomOf(e, i) : 0, before = e.kind === 46 && e.z ? textWidth(e.label) : 0;
  change();
  if (e.hide) return;
  applyKit();
  if (whole && Math.abs(zoomOf(e, i) - zoom) > .002) { setZoom(e, i, zoom); applyKit(); }
  if (before && textWidth(e.label) !== before) { const w = Math.max(12, Math.round(e.w * (textWidth(e.label) + .6) / (before + .6))); e.x = Math.round(e.x + (e.w - w) / 2); e.w = w; settle(e); applyKit(); }
}

// ---- selection -----------------------------------------------------------------------------------------------
const pickOnly = i => { state.kitSel = i; state.more = []; };
const sels = () => state.kitSel < 0 ? [] : [...new Set([state.kitSel, ...(state.more || [])])].filter(i => i < state.kit.items.length).sort((a, b) => a - b);
const chosen = () => sels().map(i => state.kit.items[i]);
const family = i => { const n = state.kit.items, g = n[i]?.group; return g ? n.flatMap((o, j) => o.group === g ? [j] : []) : [i]; };
function selectKit(i, add) {
  const now = sels(), next = i < 0 ? [] : add ? now.includes(i) ? now.filter(k => !family(i).includes(k)) : [...now, ...family(i)] : family(i);
  setSel(next, next.includes(i) ? i : next.at(-1) ?? -1);
}
function setSel(list, lead = list.at(-1) ?? -1) {
  if (lead === state.kitSel && same([...list].sort(), [...sels()].sort())) return;
  state.kitSel = lead; state.more = list.filter(k => k !== lead);
  if (lead >= 0) state.tab = "display";
  markBoxes(); decorate(); renderPanel(); kitUi();
}
const markBoxes = () => { const s = sels(); screens[0].d.querySelectorAll(".box:not(.ghost)").forEach(b => { const i = +b.dataset.i; b.classList.toggle("sel", s.includes(i)); b.classList.toggle("lead", i === state.kitSel); }); };
const hull = list => { const x = Math.min(...list.map(e => e.x)), y = Math.min(...list.map(e => e.y)); return { x, y, w: Math.max(...list.map(e => e.x + e.w)) - x, h: Math.max(...list.map(e => e.y + e.h)) - y }; };
function align(how) {   // against each other, a single element against the display
  const list = chosen(), s = screens[0], b = list.length > 1 ? hull(list) : { x: 0, y: 0, w: s.w, h: s.h };
  for (const e of list) {
    if (how === "left") e.x = b.x; else if (how === "center") e.x = Math.round(b.x + (b.w - e.w) / 2); else if (how === "right") e.x = b.x + b.w - e.w;
    else if (how === "top") e.y = b.y; else if (how === "middle") e.y = Math.round(b.y + (b.h - e.h) / 2); else e.y = b.y + b.h - e.h;
  }
  kitChanged(true, true);
}
function distribute(p, l) {
  const list = chosen().sort((a, b) => a[p] - b[p] || a[l] - b[l]), b = hull(list), gap = (b[l] - list.reduce((s, e) => s + e[l], 0)) / (list.length - 1);
  let at = b[p];
  for (const e of list) { e[p] = Math.round(at); at += e[l] + gap; }
  kitChanged(true, true);
}
function sameSize() { const lead = state.kit.items[state.kitSel]; for (const e of chosen()) if (e !== lead) { const i = state.kit.items.indexOf(e); if (scaled(e)) setZoom(e, i, Math.min(lead.w / natural(i)[0], lead.h / natural(i)[1])); else { e.w = lead.w; e.h = lead.h; } settle(e); } kitChanged(true, true); }
function groupSel(on) { const g = on ? 1 + Math.max(0, ...state.kit.items.map(e => e.group || 0)) : 0; for (const e of chosen()) if (g) e.group = g; else delete e.group; kitChanged(true, true); }
function duplicate() { insertCopies(chosen()); }
function insertCopies(list) {
  const s = screens[0], n = state.kit.items;
  if (!list.length || n.length + list.length > FULL) { if (list.length) $("#kithint").textContent = `Mehr als ${FULL} Elemente sind nicht möglich.`; return; }
  const b = hull(list), dx = b.x + b.w + 10 > s.w && b.x >= 10 ? -10 : 10, dy = b.y + b.h + 10 > s.h && b.y >= 10 ? -10 : 10, groups = {}, top = Math.max(0, ...n.map(e => e.group || 0));
  const copies = JSON.parse(JSON.stringify(list)).map(e => { e.x += dx; e.y += dy; if (e.group) e.group = groups[e.group] ??= top + 1 + Object.keys(groups).length; return e; });
  n.push(...copies);
  state.kitSel = n.length - 1; state.more = copies.map((_, k) => n.length - copies.length + k).slice(0, -1);
  kitChanged(true, true); focusBox();
}
function copySel(cut) { const list = chosen(); if (!list.length) return; state.clip = JSON.stringify(list); if (cut) removeSel(); }
function pasteClip() {
  if (!state.clip) return;
  const list = JSON.parse(state.clip).filter(e => validItem(e) && [e.s, e.aux, ...(e.more || [])].every(id => !id || sigIds.indexOf(id) < own.sig || sigShown(sigIds.indexOf(id))));
  list.forEach(settle);
  insertCopies(list);
}
function removeSel(list = sels()) { if (!list.length) return; disarm(); state.kit.items = state.kit.items.filter((_, i) => !list.includes(i)); pickOnly(-1); kitChanged(true, true); }
const removeKit = i => removeSel([i]);
function reorder(way) {   // -2 to the back, -1 one step back, 1 one step up, 2 to the front
  const n = state.kit.items, list = chosen();
  if (Math.abs(way) === 2) { const others = n.filter(e => !list.includes(e)); state.kit.items = way < 0 ? [...list, ...others] : [...others, ...list]; }
  else for (const e of way > 0 ? [...list].reverse() : list) { const i = n.indexOf(e), j = i + way; if (j < 0 || j >= n.length || list.includes(n[j])) continue; n.splice(i, 1); n.splice(j, 0, e); }
  const at = list.map(e => state.kit.items.indexOf(e)); state.kitSel = at.at(-1); state.more = at.slice(0, -1);
  kitChanged(true, true);
}
function multiTab(io) {
  const list = chosen(), b = hull(list), btn = (t, f, title, off) => el("button", { onclick: f, title: title || "", disabled: !!off }, t), all = f => { list.forEach(f); kitChanged(true, true); };
  return [el("h2", {}, `${list.length} Elemente gewählt`),
    row("X", number(b.x, v => { const d = reach(Math.round(v), b.w, screens[0].w) - b.x; all(e => { e.x += d; }); })), row("Y", number(b.y, v => { const d = reach(Math.round(v), b.h, screens[0].h) - b.y; all(e => { e.y += d; }); })),
    el("h2", {}, "Ausrichten"), el("div", { class: "btns" }, btn("Links", () => align("left")), btn("Mitte", () => align("center"), "waagerecht mittig"), btn("Rechts", () => align("right")), btn("Oben", () => align("top")), btn("Mitte senkrecht", () => align("middle")), btn("Unten", () => align("bottom"))),
    el("h2", {}, "Verteilen, Größe"), el("div", { class: "btns" }, btn("Waagerecht", () => distribute("x", "w"), "Gleiche Abstände", list.length < 3), btn("Senkrecht", () => distribute("y", "h"), "Gleiche Abstände", list.length < 3), btn("Gleiche Größe", sameSize, "Wie das zuletzt gewählte Element")),
    el("h2", {}, "Zusammen"), el("div", { class: "btns" }, btn("Gruppieren", () => groupSel(true), "Strg+G. Eine Gruppe wird zusammen gewählt und verschoben."), btn("Gruppe lösen", () => groupSel(false), "Strg+Umschalt+G", !list.some(e => e.group)), btn("Zerlegen", () => explode(sels()), "", !sels().some(splittable))),
    orderButtons(),
    row("Schriftgröße", slider(list.at(-1).text, 0.3, 3, 0.05, x => fmt(x * 100) + " %", v => { list.forEach(e => { e.text = v; }); kitChanged(false); })),
    row("Rollende Ziffern", select(ROLLS, list.at(-1).roll || 0, v => all(e => { if (v) e.roll = v; else delete e.roll; }))),
    el("div", { class: "btns" }, btn("Duplizieren", duplicate), btn("Entfernen", () => removeSel())), io];
}
const orderButtons = () => el("div", { class: "btns" }, ...[["Ganz nach hinten", -2], ["Zurück", -1], ["Vor", 1], ["Ganz nach vorn", 2]].map(([t, w]) => el("button", { onclick: () => reorder(w), title: "Reihenfolge beim Zeichnen" }, t)));

// ---- taking apart ------------------------------------------------------------------------------------------------
// First step: a block becomes its instruments, each still a part of the block in the code (only(block, n)).
// Second step: texts, numbers, lines, keys and alert fields of one instrument become elements of their own.
const ATOMS = ["Caption", "Number", "Clock", "Line", "Box", "Area", "Tile", "Arrow", "Valve", "Key", "Alert"];
function splittable(i) {
  const e = state.kit.items[i];
  if (!e || e.hide || e.kind >= 46 && e.kind < SINGLES || e.block === "collage") return false;
  if (W.kit_parts(i) > 1) return true;
  const seen = readProps(i);
  return new Set(seen.filter(q => ATOMS.includes(q.g) && (["Key", "Alert"].includes(q.g) || q.name === "X")).map(q => q.no)).size > (seen.some(q => q.g === "Key" || q.g === "Alert") ? 1 : 0) && !seen.some(q => ["Lamp", "Part"].includes(q.g));
}
function explode(list) {
  W.render(clock);   // the places are known after the layout
  const out = [], made = [];
  let full = false;
  state.kit.items.forEach((e, i) => {
    const parts = list.includes(i) && splittable(i) ? pieces(e, i) : null;
    if (parts?.length && out.length + parts.length + state.kit.items.length - i - 1 > FULL) full = true;
    if (!parts?.length || full) { out.push(e); return; }
    for (const p of parts) { made.push(out.length); out.push(p); }
  });
  if (full) $("#kithint").textContent = `Dafür ist kein Platz: Mehr als ${FULL} Elemente sind nicht möglich.`;
  if (!made.length) return;
  state.kit.items = out; state.kitSel = made[0]; state.more = made.slice(1);
  applyKit();
  for (const k of made) { const e = out[k]; if (scaled(e) && e.only !== undefined) { const n = natural(k), z = Math.min(e.w / n[0], e.h / n[1]); if (Math.abs(z - 1) < .002) { e.w = Math.round(n[0]); e.h = Math.round(n[1]); } } }
  kitChanged(true, true);
  if (full) $("#kithint").textContent = `Nicht alles zerlegt: Mehr als ${FULL} Elemente sind nicht möglich.`;
}
const rowName = list => { const t = list.find(q => q.type === T.Text && q.t), s = list.find(q => q.type === T.Signal && q.v >= 0); return `${GROUP_DE[list[0].g]}${t ? " " + t.t.replaceAll("~", "") : s ? " " + sigLabel(s.v) : ""}`.slice(0, 40); };
function pieces(e, i) {
  const rows = readProps(i), parts = W.kit_parts(i);
  if (parts > 1) {
    const found = Array.from({ length: parts }, (_, k) => ({ k, ...partOf(i, k) })), page = found[0].page;
    return found.filter(p => p.page === page && p.w > 1 && p.h > 1).map(p => {
      const { props: old, name, ...rest } = e, own = rows.filter(q => q.inst === p.k), mineToo = (old || []).flatMap(([n, k, v]) => { const q = own.find(x => x.name === n && x.n === k); return q ? [[n, q.nth, v]] : []; });
      return { ...rest, x: Math.round(p.x), y: Math.round(p.y), w: Math.max(1, Math.round(p.w)), h: Math.max(1, Math.round(p.h)), only: p.k, name: own.length ? rowName(own) : `Teil ${p.k + 1}`, ...(mineToo.length ? { props: mineToo } : {}) };
    });
  }
  return atoms(e, rows, partOf(i));
}
function atoms(e, rows, r) {
  const unit = W.kit_unit() * r.z, sets = [], out = [], X = v => r.x + r.w * v / 1000, Y = v => r.y + r.h * v / 1000, s = screens[0];
  for (const q of rows) { if (sets.at(-1)?.no !== q.no) sets.push({ no: q.no, g: q.g, q: {}, raw: [] }); sets.at(-1).q[q.name] = q.type === T.Text ? q.t : q.v; sets.at(-1).raw.push(q); }
  const add = (kind, x, y, w, h, props = [], more = {}) => {
    const a = { kind, x: Math.round(x), y: Math.round(y), w: Math.max(8, Math.round(w)), h: Math.max(8, Math.round(h)), s: "rpm1", aux: "", lo: 0, hi: 0, step: 0, caution: null, warning: null, text: r.text, opts: 0, label: "", z: r.z, ...(e.roll ? { roll: e.roll } : {}), ...(e.group ? { group: e.group } : {}), ...more };
    const L = Math.min(0, Math.round(r.x)), T0 = Math.min(0, Math.round(r.y));   // inside the display, unless the block itself reaches out of it
    a.x = clampN(a.x, L, Math.max(L, Math.max(s.w, Math.round(r.x + r.w)) - a.w)); a.y = clampN(a.y, T0, Math.max(T0, Math.max(s.h, Math.round(r.y + r.h)) - a.h));
    for (const p of props) putProp(a, ...p);
    out.push(a);
    return a;
  };
  const keys = sets.find(g => g.g === "Keys"), panel = sets.find(g => g.g === "Alerts");
  let cell = 0;
  const level = (mid, h, w) => { let H = Math.round(h), y = Math.round(mid - H / 2); if (Math.abs(mid - y - H / 2) > .25) { H++; y = Math.round(mid - H / 2); } return [y, w, H]; };   // top, width and height so that the middle stays
  for (const g of sets) {
    const q = g.q, th = r.th * (q.Size ?? 1), has = v => v !== undefined && v >= 0;
    const cond = [...(has(q.Flag) ? [["Flag", 0, FLAG_CPP[q.Flag]]] : []), ...(has(q.ShownBy) ? [["ShownBy", 0, sigIds[q.ShownBy]], ["ShownBelow", 0, q.ShownBelow]] : [])];
    const size = { text: r3(r.text * (q.Size ?? 1)) };
    if (g.g === "Caption" && q.Text && q.X !== undefined) {
      const w = (textWidth(q.Text) + .6) * th, pad = .3 * th, al = q.Align, x = X(q.X), at = al === 0 ? x - pad : al === 2 ? x - w + pad : x - w / 2, bw = Math.round(w), bx = Math.round(at);
      const mid = Y(q.Y), bh = Math.max(8, Math.round(1.6 * th)), by = Math.round(mid - bh / 2), exact = (v, a, l) => Math.round((v - a) / l * 1000), ex = exact(x, bx, bw), ey = exact(mid, by, bh);   // fractions of a pixel stay as they were
      add(46, bx, by, bw, bh, [["Text", 0, q.Text], ["Color", 0, q.Color], ...cond, ...(al === 1 ? [] : [["Align", 0, al]]), ...(ex === 500 ? [] : [["X", 0, ex]]), ...(ey === 500 ? [] : [["Y", 0, ey]])], size);
    } else if (g.g === "Number" && q.X !== undefined && has(q.Signal)) {
      const top = Math.max(Math.abs(W.signal_limit(q.Signal, 0)), Math.abs(W.signal_limit(q.Signal, 1))), places = String(Math.trunc(top)).length, dec = q.Decimals, w = (textWidth("0".repeat(places) + (dec ? "." + "0".repeat(dec) : "")) + .8 + (q.Plus ? .8 : 0)) * th, x = X(q.X);
      add(47, q.Align === 2 ? x - w + .4 * th : q.Align === 0 ? x - .4 * th : x - w / 2, ...level(Y(q.Y), 1.8 * th, w), [["Signal", 0, sigIds[q.Signal]], ["Text", 0, ""], ["Text", 1, ""], ["Decimals", 0, dec], ["Places", 0, places], ["Color", 1, q.Color], ...(q.Plus ? [["Plus", 0, 1]] : []), ...(q.Below ? [["Below", 0, q.Below]] : []), ...(q.Align === 1 ? [] : [["Align", 0, q.Align]]), ...cond], size);
    } else if (g.g === "Clock" && has(q.Signal)) { const w = 7 * th; add(54, X(q.X) - w, Y(q.Y) - .9 * th, w, 1.8 * th, [["Signal", 0, sigIds[q.Signal]], ["Color", 0, q.Color], ["X", 0, 1000]]); }
    else if (g.g === "Line" && q.Weight > 0) { const a = add(59, 0, 0, 8, 8, [["Color", 0, q.Color], ["Size", 0, q.Weight], ...cond]); setPath(a, [[X(q.X), Y(q.Y)], [X(q.X2), Y(q.Y2)]]); }
    else if (g.g === "Box") add(49, X(q.X), Y(q.Y), Math.trunc(r.w * q.W / 1000), Math.trunc(r.h * q.H / 1000), [["Text", 0, q.Text || ""], ["Color", 0, q.Color], ["Y", 0, 0], ["H", 0, 1000], ...(q.Corner ? [["Corner", 0, q.Corner]] : []), ...cond]);
    else if (g.g === "Area") add(56, X(q.X), Y(q.Y), Math.trunc(r.w * q.W / 1000), Math.trunc(r.h * q.H / 1000), [["Filled", 0, 1], ["FillColor", 0, q.Color], ["Lined", 0, 0], ...(q.Corner ? [["Corner", 0, q.Corner]] : []), ...(q.Finish ? [["Finish", 0, q.Finish]] : []), ...cond]);
    else if (g.g === "Tile") add(53, X(q.X), Y(q.Y), Math.trunc(r.w * q.W / 1000), Math.trunc(r.h * q.H / 1000), [["Text", 0, q.Text], ["Color", 0, q.Color], ...(q.Corner ? [["Corner", 0, q.Corner]] : []), ...cond]);
    else if (g.g === "Arrow") { const b = 1.8 * unit; add(51, X(q.X) - b / 2, Y(q.Y) - b / 2, b, b, [["Direction", 0, q.Direction], ["Color", 0, q.Color], ...cond]); }
    else if (g.g === "Valve") { const b = 1.9 * unit; add(52, X(q.X) - b / 2, Y(q.Y) - b / 2, b, b, [["Weight", 0, 0], ["Color", 1, q.Color], ["Upright", 0, q.Upright], ...(has(q.Flag) ? [["Flag", 1, FLAG_CPP[q.Flag]]] : [])]); }
    else if (g.g === "Key") {
      const target = has(keys?.q.Target) && INTS[keys.q.Target] !== "sys_page" ? [["Target", 0, INTS[keys.q.Target]]] : [];
      if (q.X !== undefined) add(55, r.x + Math.trunc(r.w * q.X / 1000), r.y + Math.trunc(r.h * q.Y / 1000), Math.trunc(r.w * q.W / 1000), Math.trunc(r.h * q.H / 1000), [["Text", 0, q.Text], ["Value", 0, q.Value], ["Color", 0, q.Color], ...target, ...(keys.q.Lamps ? [] : [["Lamps", 0, 0]]), ...(keys.q.Corner ? [["Corner", 0, keys.q.Corner]] : []), ...(keys.q.Finish ? [["Finish", 0, keys.q.Finish]] : [])], q.Color ? {} : { hi: 0 });
      else { const n = sets.filter(k => k.g === "Key").length, down = keys.q.Edge < 2; add(55, r.x + (down ? 0 : r.w * cell / n), r.y + (down ? r.h * cell / n : 0), down ? r.w : r.w / n, down ? r.h / n : r.h, [["Text", 0, q.Text], ["Value", 0, cell], ...target]); cell++; }
    } else if (g.g === "Alert") {
      const n = sets.filter(k => k.g === "Alert").length, cols = panel.q.Columns, lines = Math.ceil(n / cols), c = cell % cols, l = Math.trunc(cell / cols); cell++;
      const x0 = r.x + Math.trunc(r.w * c / cols), x1 = r.x + Math.trunc(r.w * (c + 1) / cols), y0 = r.y + Math.trunc(r.h * l / lines), y1 = r.y + Math.trunc(r.h * (l + 1) / lines), known = alertsNow().find(a => a.id === q.Alert);
      add(60, x0, y0, x1 - x0, y1 - y0, [["Alert", 0, q.Alert], ["Text", 0, known?.text === q.Text ? "" : q.Text], ...(q.Color ? [["Color", 0, q.Color]] : []), ...(panel.q.Look ? [["Look", 0, panel.q.Look]] : []), ...(panel.q.Unlit ? [] : [["Unlit", 0, 0]])]);
    }
  }
  return out;
}
function editExample() {   // the example shown becomes the layout of the kit, taken apart into its instruments
  const id = state.slots[state.sel], kind = KINDS.findIndex(k => k[5] === id && k[1] === "B");
  slot(state.sel);
  const panel = panelNow(), options = Array.from({ length: 11 }, (_, i) => W.options_get(i));
  $("#mode [data-mode=kit]").click();
  state.kit = { panel, options, ...(COLORED.includes(id) ? { opaque: true } : {}), items: [{ kind, block: id, x: 0, y: 0, w: panel[0], h: panel[1], s: "rpm1", aux: "", lo: 0, hi: 0, step: 0, caution: null, warning: null, text: 1, opts: 0, label: "" }] };
  pickOnly(-1); state.layout = ""; showKit();
  explode([0]);
  setSel([]);
  $("#kithint").textContent = "Das Beispiel liegt jetzt im Baukasten. „Rückgängig“ bringt dein voriges Layout zurück.";
}

// ---- drawing ---------------------------------------------------------------------------------------------------------
const TOOLS = [["", "Auswahl", "V"], ["rect", "Rechteck", "R"], ["oval", "Ellipse", "E"], ["line", "Linie", "L"], ["poly", "Linienzug", "P"], ["free", "Freihand", "F"], ["arc", "Bogen", "B"], ["text", "Text", "T"], ["value", "Zahl", "Z"]];
const TOOL_HINT = {
  rect: "Rechteck aufziehen. Umschalt: Quadrat.", oval: "Ellipse aufziehen. Umschalt: Kreis.", line: "Linie ziehen. Umschalt: 45°-Schritte.", poly: "Punkt für Punkt klicken. Doppelklick oder Eingabe beendet, Klick auf den ersten Punkt schließt die Form.",
  free: "Frei zeichnen; die Linie wird geglättet.", arc: "Bogen aufziehen, danach rechts die Winkel einstellen.", text: "An die gewünschte Stelle klicken und rechts den Text eingeben.", value: "An die gewünschte Stelle klicken und rechts das Signal wählen.",
};
const pen = { line: 1, fill: 0, weight: 2 };   // indexes in ROLES, 0 = none
const newShape = (kind, more = {}) => ({ kind, x: 0, y: 0, w: 8, h: 8, s: "rpm1", aux: "", lo: 0, hi: 0, step: 0, caution: null, warning: null, text: 1, opts: 0, label: "", ...more });
function dress(e) {   // colours and weight of the pen
  putProp(e, "Lined", 0, pen.line || !pen.fill ? undefined : 0); putProp(e, "Color", 0, pen.line > 1 ? pen.line : undefined); putProp(e, "Size", 0, pen.weight === 1 ? undefined : pen.weight);
  putProp(e, "Filled", 0, pen.fill ? 1 : undefined); putProp(e, "FillColor", 0, pen.fill ? pen.fill : undefined);
  return e;
}
const lineWidth = e => Math.max(1, W.kit_unit() * (e.z || 1) / 12) * ((e.props || []).find(q => q[0] === "Size")?.[2] ?? 1);
function setPath(e, P) {   // points in pixels; the frame leaves room for the width of the line
  const s = screens[0], arrow = (e.props || []).some(q => q[0] === "Head" && q[2]), pad = Math.ceil(lineWidth(e) / 2) + (arrow ? Math.ceil(W.kit_unit() * (e.z || 1) / 2.4 + lineWidth(e)) : 1), xs = P.map(p => p[0]), ys = P.map(p => p[1]);
  const span = (a, b, full) => { let u = Math.floor(a) - pad, v = Math.ceil(b) + pad; if (v - u < 10) { const m = Math.round((a + b) / 2); u = m - 5; v = m + 5; } const lo = Math.min(0, Math.floor(a)), hi = Math.max(full, Math.ceil(b)); u = clampN(u, lo, hi - 10); return [u, clampN(v, u + 10, hi) - u]; };
  [e.x, e.w] = span(Math.min(...xs), Math.max(...xs), s.w); [e.y, e.h] = span(Math.min(...ys), Math.max(...ys), s.h);
  e.pts = P.flatMap(([x, y]) => [Math.round((x - e.x) / e.w * 1000), Math.round((y - e.y) / e.h * 1000)]);
}
const pathOf = e => Array.from({ length: e.pts.length / 2 }, (_, i) => [e.x + e.w * e.pts[i * 2] / 1000, e.y + e.h * e.pts[i * 2 + 1] / 1000]);
function thin(P, tol) {   // Douglas and Peucker: leaves out points that change the line by less than `tol`
  if (P.length < 3) return P;
  const [a, b] = [P[0], P.at(-1)], l = Math.hypot(b[0] - a[0], b[1] - a[1]);
  let far = 0, at = 0;
  P.forEach((p, i) => { const d = l ? Math.abs((b[0] - a[0]) * (a[1] - p[1]) - (a[0] - p[0]) * (b[1] - a[1])) / l : Math.hypot(p[0] - a[0], p[1] - a[1]); if (d > far) { far = d; at = i; } });
  return far <= tol ? [a, b] : [...thin(P.slice(0, at + 1), tol).slice(0, -1), ...thin(P.slice(at), tol)];
}
function setTool(t) {
  finishPoly(false); disarm(); state.tool = t || ""; state.stroke = null; state.draft = null;
  if (t) setSel([]);
  $("#screens").classList.toggle("drawing", !!t);
  toolUi(); kitUi();
}
function toolUi() {
  const box = $("#tools"); if (!box) return;
  const colour = (key, title, none) => { const s = el("select", { "aria-label": title, title, onchange: e => { pen[key] = +e.target.value; restyle(key); } }, ...ROLES_DE.flatMap((t, j) => j === 0 ? [el("option", { value: 0 }, none)] : [el("option", { value: j }, t)])); s.value = pen[key]; return s; };
  box.replaceChildren(...TOOLS.map(([id, t, k]) => el("button", { "data-tool": id, "aria-pressed": String((state.tool || "") === id), title: `${t} (${k})`, onclick: () => setTool(id) }, t)),
    el("label", {}, "Linie ", colour("line", "Farbe der Linie", "ohne")), el("label", {}, "Füllung ", colour("fill", "Farbe der Füllung", "ohne")),
    el("label", {}, "Stärke ", el("input", { type: "number", min: .5, max: 40, step: .5, value: pen.weight, "aria-label": "Strichstärke", onchange: e => { const v = parseFloat(e.target.value); if (v > 0) { pen.weight = Math.min(v, 200); restyle("weight"); } } })),
    el("label", {}, "Raster ", (() => { const s = el("select", { "aria-label": "Raster", onchange: e => { state.grid = +e.target.value; decorate(); } }, ...[0, 5, 8, 10, 16, 20, 40].map(g => el("option", { value: g }, g ? g + " px" : "aus"))); s.value = state.grid || 0; return s; })()));
}
function restyle(key) {   // the pen also changes the chosen shapes
  const list = chosen().filter(e => SHAPES.includes(e.kind) && !e.lock);
  if (!list.length) return;
  for (const e of list) {
    if (key === "line") { putProp(e, "Lined", 0, pen.line ? undefined : 0); if (pen.line) putProp(e, "Color", 0, pen.line > 1 ? pen.line : undefined); }
    if (key === "fill") { putProp(e, "Filled", 0, pen.fill ? 1 : undefined); putProp(e, "FillColor", 0, pen.fill || undefined); }
    if (key === "weight") { const P = e.kind === 59 && pathOf(e); putProp(e, "Size", 0, pen.weight === 1 ? undefined : pen.weight); if (P) setPath(e, P); }
  }
  kitChanged(true, true);
}
const toGrid = v => state.grid ? Math.round(v / state.grid) * state.grid : Math.round(v);
function spotOf(ev, free) { const s = screens[0], r = s.d.getBoundingClientRect(), x = clampN((ev.clientX - r.left) / s.k, 0, s.w), y = clampN((ev.clientY - r.top) / s.k, 0, s.h); return free || ev.altKey ? [x, y] : [clampN(toGrid(x), 0, s.w), clampN(toGrid(y), 0, s.h)]; }
const steer = (a, b) => { const d = Math.hypot(b[0] - a[0], b[1] - a[1]), w = Math.round(Math.atan2(b[1] - a[1], b[0] - a[0]) / (Math.PI / 4)) * Math.PI / 4; return [clampN(Math.round(a[0] + d * Math.cos(w)), 0, screens[0].w), clampN(Math.round(a[1] + d * Math.sin(w)), 0, screens[0].h)]; };
function toolDown(ev) {
  ev.preventDefault();
  document.activeElement?.blur?.();
  if (state.kit.items.length >= FULL) { $("#kithint").textContent = `Mehr als ${FULL} Elemente sind nicht möglich.`; return; }
  const p = spotOf(ev), t = state.tool;
  if (t === "poly") {
    const P = state.poly ??= [];
    if (P.length > 2 && Math.hypot(P[0][0] - p[0], P[0][1] - p[1]) * screens[0].k < 9) { finishPoly(true, true); return; }
    const q = ev.shiftKey && P.length ? steer(P.at(-1), p) : p;
    if (!P.length || Math.hypot(P.at(-1)[0] - q[0], P.at(-1)[1] - q[1]) > 1) P.push(q);
    if (P.length >= 64) finishPoly(true); else draftPath(P);
    return;
  }
  if (t === "text" || t === "value") {
    const kind = t === "text" ? 46 : 47, e = { ...newItem(kind), label: t === "text" ? "TEXT" : "", x: 0, y: 0 }, i = state.kit.items.length, s = screens[0];
    if (t === "text") putProp(e, "Color", 0, pen.line || 1);
    state.draft = e; applyKit(); const n = natural(i); state.draft = null;
    const z = Math.min(1, s.w / n[0], s.h / n[1]); e.w = Math.round(n[0] * z); e.h = Math.round(n[1] * z);
    e.x = Math.round(clampN(p[0], 0, s.w - e.w)); e.y = Math.round(clampN(p[1] - e.h / 2, 0, s.h - e.h));
    commit(e);
    const f = $("#panel").querySelector(t === "text" ? "input[data-k=Text0]" : "select[data-k=Signal0]"); f?.focus(); f?.select?.();
    return;
  }
  state.stroke = { from: p, P: [spotOf(ev, true)] };
}
function toolMove(ev) {
  if (state.tool === "poly" && state.poly?.length) { const p = spotOf(ev); draftPath([...state.poly, ev.shiftKey ? steer(state.poly.at(-1), p) : p]); return; }
  const k = state.stroke; if (!k) return;
  const p = spotOf(ev), t = state.tool, a = k.from;
  if (t === "free") { const f = spotOf(ev, true), l = k.P.at(-1); if (Math.hypot(f[0] - l[0], f[1] - l[1]) >= 1) k.P.push(f); draftPath(fair(k.P), true); return; }
  if (t === "line") { draftPath([a, ev.shiftKey ? steer(a, p) : p]); return; }
  let w = p[0] - a[0], h = p[1] - a[1];
  if (ev.shiftKey) { const m = Math.min(Math.max(Math.abs(w), Math.abs(h)), w < 0 ? a[0] : screens[0].w - a[0], h < 0 ? a[1] : screens[0].h - a[1]); w = w < 0 ? -m : m; h = h < 0 ? -m : m; }
  const kind = { rect: 56, oval: 57, arc: 58 }[t], e = newShape(kind, kind === 58 ? { lo: -120, hi: 120 } : {});
  Object.assign(e, { x: Math.round(Math.min(a[0], a[0] + w)), y: Math.round(Math.min(a[1], a[1] + h)), w: Math.max(8, Math.round(Math.abs(w))), h: Math.max(8, Math.round(Math.abs(h))) });
  e.x = Math.min(e.x, screens[0].w - e.w); e.y = Math.min(e.y, screens[0].h - e.h);
  state.draft = dress(e); k.moved = Math.hypot(w, h) > 3; applyKit();
}
const fair = P => { let tol = .8, Q = thin(P, tol); while (Q.length > 60) Q = thin(P, tol *= 1.5); return Q; };
function draftPath(P, smooth) {
  if (P.length < 2) { state.draft = null; return; }
  const e = dress(newShape(59, { pts: [] }));
  if (smooth && P.length > 2) putProp(e, "Smooth", 0, 1);
  setPath(e, P); state.draft = e; applyKit();
}
function toolUp() {
  const k = state.stroke; if (!k) return;
  state.stroke = null;
  const e = state.draft; state.draft = null;
  if (e && (k.moved || e.kind === 59 && Math.hypot(...[0, 1].map(j => Math.max(...pathOf(e).map(p => p[j])) - Math.min(...pathOf(e).map(p => p[j])))) > 3)) commit(e); else applyKit();
}
function finishPoly(keep, close) {
  const P = state.poly; if (!P) return;
  state.poly = null; state.draft = null;
  if (!keep || P.length < 2) { applyKit(); return; }
  const e = dress(newShape(59, { pts: [] }));
  if (close) putProp(e, "Closed", 0, 1);
  setPath(e, P); commit(e);
}
function commit(e) {   // the finished drawing is chosen, the tool goes back to the selection
  state.kit.items.push(e); state.tool = ""; $("#screens").classList.remove("drawing");
  pickOnly(state.kit.items.length - 1); state.tab = "display";
  kitChanged(true, true); toolUi(); focusBox();
}
function bandDown(ev) {   // frame around several elements
  const s = screens[0], a = spotOf(ev, true), add = ev.shiftKey || ev.ctrlKey, old = add ? sels() : [], b = el("div", { class: "band" });
  if (!add) setSel([]);
  s.d.append(b);
  const move = m => {
    const p = spotOf(m, true), x = Math.min(a[0], p[0]), y = Math.min(a[1], p[1]), w = Math.abs(a[0] - p[0]), h = Math.abs(a[1] - p[1]);
    Object.assign(b.style, { left: x * s.k + "px", top: y * s.k + "px", width: w * s.k + "px", height: h * s.k + "px" });
    b.hit = w + h < 4 ? [] : state.kit.items.flatMap((e, i) => !e.lock && !e.hide && e.x >= x - 1 && e.y >= y - 1 && e.x + e.w <= x + w + 1 && e.y + e.h <= y + h + 1 ? family(i) : []);
  };
  const up = () => { document.removeEventListener("pointermove", move); document.removeEventListener("pointerup", up); document.removeEventListener("pointercancel", up); b.remove(); if (b.hit?.length) setSel([...new Set([...old, ...b.hit])]); };
  document.addEventListener("pointermove", move); document.addEventListener("pointerup", up); document.addEventListener("pointercancel", up);
}
function pointHandles() {   // of the one chosen path: every point, and between them places for new ones
  const s = screens[0], e = state.kit.items[state.kitSel];
  s.d.querySelectorAll(".pt").forEach(x => x.remove());
  if (sels().length !== 1 || e.kind !== 59 || e.lock || e.hide || state.tool || state.pend) return;
  const P = pathOf(e), closed = (e.props || []).some(q => q[0] === "Closed" && q[2]);
  const put = (p, cls, title, at) => {
    const h = el("div", { class: "pt " + cls, title }), set = q => Object.assign(h.style, { left: q[0] * s.k + "px", top: q[1] * s.k + "px" });
    set(p);
    h.addEventListener("pointerdown", ev => {
      ev.preventDefault(); ev.stopPropagation(); if (ev.button) return;
      const Q = P.map(q => [...q]); let i = at, moved = false;
      if (cls === "mid") { if (Q.length >= 64) return; Q.splice(++i, 0, [...p]); }
      h.setPointerCapture(ev.pointerId);
      const move = m => { let q = spotOf(m); if (m.shiftKey && Q.length > 1) q = steer(Q[i ? i - 1 : 1], q); moved = true; Q[i] = q; set(q); setPath(e, Q); applyKit(); };
      const up = () => { h.removeEventListener("pointermove", move); h.removeEventListener("pointerup", up); h.removeEventListener("pointercancel", up); if (moved) { kitChanged(true, true); focusBox(); } };
      h.addEventListener("pointermove", move); h.addEventListener("pointerup", up); h.addEventListener("pointercancel", up);
    });
    if (cls !== "mid") h.addEventListener("dblclick", ev => { ev.stopPropagation(); if (P.length < 3) return; setPath(e, P.filter((_, i) => i !== at)); kitChanged(true, true); });
    s.d.append(h);
  };
  P.forEach((p, i) => { const n = P[i + 1] || (closed && P.length > 2 ? P[0] : null); if (n && Math.hypot(n[0] - p[0], n[1] - p[1]) * s.k > 26) put([(p[0] + n[0]) / 2, (p[1] + n[1]) / 2], "mid", "Ziehen fügt hier einen Punkt ein", i); });
  P.forEach((p, i) => put(p, "end", "Punkt verschieben. Doppelklick: entfernen", i));
}
// Shapes in the short words of the library.
function shapeCode(e, f) {
  const list = [...(e.props || [])].filter(q => q[0] !== "X" && q[0] !== "Y"), take = n => { const i = list.findIndex(q => q[0] === n && q[1] === 0); return i < 0 ? undefined : list.splice(i, 1)[0][2]; };
  let c = e.kind === 56 ? `Shape::rect(${take("Corner") || ""})` : e.kind === 57 ? "Shape::oval()" : e.kind === 58 ? `Shape::arc(${f(e.lo)}, ${f(e.hi)})` : `PathOf{${e.pts.join(", ")}}`;
  const filled = take("Filled"), colour = take("FillColor"), lined = take("Lined"), line = take("Color"), size = take("Size");
  if (filled > 0) c += `.fill(Role::${ROLES[colour ?? 11]})`;
  if (lined !== undefined && !(lined > 0)) c += ".no_line()"; else if (line !== undefined || size !== undefined) c += `.line(Role::${ROLES[line ?? 1]}${size !== undefined ? ", " + f(clampN(size, .1, 200)) : ""})`;
  for (const [p, w] of [["Dashed", "dashed"], ["Closed", "closed"], ["Smooth", "smooth"], ["Head", "arrow"]]) if (take(p) > 0) c += `.${w}()`;
  const turn = take("Angle"); if (turn) c += `.turned(${f(turn)})`;
  const sig = take("Signal"), motion = take("Motion"), lo = take("Low"), hi = take("High");
  if (sig) c += `.follow(v.${sig}, ${f(lo ?? 0)}, ${f(hi ?? 100)}${motion ? ", Motion::" + CHOICES.Motion[2][motion] : ""})`;
  else for (const [n, v] of [["Motion", motion], ["Low", lo], ["High", hi]]) if (v !== undefined) list.push([n, 0, v]);
  const zones = [];
  for (let n = 0; n < 3; n++) { const z = ["ZoneFrom", "ZoneTo", "ZoneColor"].map(p => list.findIndex(q => q[0] === p && q[1] === n)); if (z.some(i => i < 0)) break; zones.push(z); c += `.zone(${f(list[z[0]][2])}, ${f(list[z[1]][2])}, Role::${ROLES[list[z[2]][2]]})`; }
  return [c, list.filter((_, i) => !zones.flat().includes(i))];
}
