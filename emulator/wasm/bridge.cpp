// C interface between the unchanged C++ core and the browser. No drawing logic lives here.
#include "virtual_panel.hpp"

using namespace rmui;
#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

namespace {
constexpr int kSlots = 5;
clusters::Data data;
VirtualPanel panel[kSlots];
using Disp = Display<1024 * 3 * 16, 65536>;
alignas(Disp) uint8_t disp_mem[kSlots][sizeof(Disp)];
Disp* disp[kSlots];
Options opt[kSlots];
int cur = 0;
char text_buf[64][24];
Vec natural_px[64];   // size at zoom 1, for the construction kit
const char* text_ptr[64];
char key_buf[64][24], id_upper[128][12];   // soft-key legends cut at the commas; signal names for tables
int more_sig[2], more_n = 0;               // third and fourth signal of the next kit_add()
const Theme* const kThemes[] = {&themes::ColorMfd, &themes::HudGreen, &themes::Classic, &themes::NvisA, &themes::NvisB,
                                &themes::MonoGreen, &themes::MonoYellow, &themes::MonoOrange, &themes::MonoRed, &themes::MonoWhite, &themes::MonoBlue, &themes::Airliner};
constexpr int kThemeCount = int(sizeof kThemes / sizeof kThemes[0]);

#define SIGNALS(X) \
    X(ias, "Fahrt", 0, 800) X(ias_cmd, "Sollfahrt", 0, 800) X(accel, "Fahrttrend je s", -20, 20) X(alt, "Hoehe", 0, 40000) X(alt_cmd, "Sollhoehe", 0, 40000) \
    X(ralt, "Radarhoehe", 0, 1000) X(vs, "Steigrate", -4000, 4000) X(pitch, "Laengsneigung", -90, 90) X(roll, "Querneigung", -180, 180) \
    X(hdg, "Kurs", 0, 360) X(fpa, "Flugwegwinkel", -90, 90) X(course, "Sollkurs", 0, 360) X(bearing, "Peilung", 0, 360) X(dev, "Kursablage", -2.5f, 2.5f) \
    X(slip, "Schieben", -1, 1) X(g, "Lastvielfaches", -3, 9) X(rpm1, "Drehzahl 1", 0, 125) X(rpm2, "Drehzahl 2", 0, 125) X(torque, "Drehmoment", 0, 125) \
    X(egt, "Abgastemperatur", 0, 1000) X(oil, "Oeldruck", 0, 10) X(volts, "Spannung", 0, 32) X(flaps, "Klappen", 0, 100) \
    X(fuel_l, "Kraftstoff links", 0, 1000) X(fuel_r, "Kraftstoff rechts", 0, 1000) X(vx, "Drift laengs", -20, 20) X(vy, "Drift quer", -20, 20) \
    X(ax, "Beschl. laengs", -1, 1) X(ay, "Beschl. quer", -1, 1) X(px, "Position laengs", -20, 20) X(py, "Position quer", -20, 20) X(sweep, "Radarstrahl", -60, 60) \
    X(epr1, "EPR 1", 1, 1.7f) X(epr2, "EPR 2", 1, 1.7f) X(egt2, "Abgastemperatur 2", 0, 1000) X(n2_1, "Kerndrehzahl 1", 0, 110) X(n2_2, "Kerndrehzahl 2", 0, 110) \
    X(ff1, "Durchfluss 1", 0, 6000) X(ff2, "Durchfluss 2", 0, 6000) X(fob, "Kraftstoff gesamt", 0, 20000) X(slats, "Vorfluegel", 0, 100) X(prop, "Propeller", 0, 2600) \
    X(oil_p1, "Oeldruck 1, PSI", 0, 200) X(oil_p2, "Oeldruck 2, PSI", 0, 200) X(oil_t1, "Oeltemperatur 1", 0, 160) X(oil_t2, "Oeltemperatur 2", 0, 160) \
    X(vib1, "Vibration 1", 0, 5) X(vib2, "Vibration 2", 0, 5) X(hyd_a, "Hydraulik A", 0, 4000) X(hyd_b, "Hydraulik B", 0, 4000) X(glide, "Gleitpfad", -2.5f, 2.5f) \
    X(fd_pitch, "Flugkommando laengs", -30, 30) X(fd_roll, "Flugkommando quer", -60, 60) X(epr_cmd, "Soll-EPR", 1, 1.7f) X(epr_lim, "Grenz-EPR", 1, 1.7f) \
    X(local, "Ortszeit, s", 0, 86399) X(utc, "UTC, s", 0, 86399) \
    X(n1_ref, "Soll-N1", 0, 110) X(load1, "Last Generator 1", 0, 100) X(load2, "Last Generator 2", 0, 100) X(gen_v1, "Spannung Generator 1", 0, 130) X(gen_v2, "Spannung Generator 2", 0, 130) \
    X(gen_hz1, "Frequenz Generator 1", 0, 440) X(gen_hz2, "Frequenz Generator 2", 0, 440) X(idg1, "IDG-Temperatur 1", 0, 200) X(idg2, "IDG-Temperatur 2", 0, 200) \
    X(pack_mix1, "Pack 1, Mischung", 0, 100) X(pack_mix2, "Pack 2, Mischung", 0, 100) X(pack_flow1, "Pack 1, Durchfluss", 0, 100) X(pack_flow2, "Pack 2, Durchfluss", 0, 100) \
    X(pack_out1, "Pack 1, Austritt", -50, 250) X(pack_out2, "Pack 2, Austritt", -50, 250) X(pack_in1, "Pack 1, Eintritt", -50, 250) X(pack_in2, "Pack 2, Eintritt", -50, 250) \
    X(bleed_p1, "Zapfluftdruck 1", 0, 60) X(bleed_p2, "Zapfluftdruck 2", 0, 60) X(bleed_t1, "Zapflufttemperatur 1", 0, 300) X(bleed_t2, "Zapflufttemperatur 2", 0, 300) \
    X(tat, "Gesamttemperatur TAT", -80, 60) X(sat, "Aussentemperatur SAT", -80, 60) X(gw, "Fluggewicht", 0, 400000) X(cg, "Schwerpunkt", 0, 50) \
    X(tank2, "Tank 2", 0, 1000) X(tank3, "Tank 3", 0, 1000) X(tank_c, "Rumpftank", 0, 1000) X(tank_t, "Trimmtank", 0, 1000) X(fuel_used, "Kraftstoff verbraucht", 0, 20000) \
    X(flow, "Kraftstofffluss", 0, 100) X(fuel_p, "Kraftstoffdruck", 0, 60) X(oil_q1, "Oelmenge 1", 0, 25) X(oil_q2, "Oelmenge 2", 0, 25) X(hyd_q1, "Hydraulikmenge 1", 0, 110) X(hyd_q2, "Hydraulikmenge 2", 0, 110) \
    X(boom, "Boom-Druck", 0, 50) X(amps, "Strom", 0, 100) X(baro, "Luftdruck, IN", 28, 31)
#define FLAGS(X) \
    X(valve_l, "Ventil links") X(valve_r, "Ventil rechts") X(valve_x, "Querventil") X(pump_l, "Pumpe links") X(pump_r, "Pumpe rechts") X(gear, "Fahrwerk") X(armed, "Bewaffnung") \
    X(flaps_full, "Klappen voll") X(step[0], "Handlung 1 erledigt") X(step[1], "Handlung 2 erledigt") X(step[2], "Handlung 3 erledigt") X(step[3], "Handlung 4 erledigt") X(step[4], "Handlung 5 erledigt") \
    X(tile[0], "Meldefeld 1") X(tile[1], "Meldefeld 2") X(tile[2], "Meldefeld 3") X(tile[3], "Meldefeld 4") X(tile[4], "Meldefeld 5") X(tile[5], "Meldefeld 6") \
    X(tile[6], "Meldefeld 7") X(tile[7], "Meldefeld 8") X(tile[8], "Meldefeld 9") X(tile[9], "Meldefeld 10") X(tile[10], "Meldefeld 11") X(tile[11], "Meldefeld 12") X(yes, "immer") X(no, "nie")

#define UNITS(X) X(Scalar) X(Knots) X(Feet) X(FeetPerMinute) X(Degrees) X(Percent) X(Bar) X(Celsius) X(Volts)
template <class U> constexpr int unit_of() {
    int k = 0;
#define TRY(name) if (std::is_same_v<U, name>) return k; ++k;
    UNITS(TRY)
#undef TRY
    return -1;
}
struct SigMeta { SignalBase* s; const char* id; const char* name; float lo, hi; const char* unit; int u; };
#define META(id, label, lo, hi) {&data.id, #id, label, lo, hi, decltype(data.id)::unit::name, unit_of<decltype(data.id)::unit>()},
SigMeta sig[] = {SIGNALS(META)};
constexpr int kSig = int(sizeof sig / sizeof sig[0]);

// Calls f with the typed signal, so that units stay part of the type.
template <class F> void with_signal(int i, F f) {
    if (i < 0 || i >= kSig) return;
    int k = 0;
#define TRY(name) if (sig[i].u == k++) { f(*static_cast<Signal<name>*>(sig[i].s)); return; }
    UNITS(TRY)
#undef TRY
}
bool feet(const SignalBase&) { return false; }
bool feet(const Signal<Feet>&) { return true; }
struct FlagMeta { bool* f; const char *id, *name; };
#define META_FLAG(id, label) {&data.id, #id, label},
FlagMeta flags[] = {FLAGS(META_FLAG)};
constexpr int kFlags = int(sizeof flags / sizeof flags[0]);
bool* flag(int i) { return i >= 0 && i < kFlags ? flags[i].f : nullptr; }
// What stands in a place of the kit, for the settings made afterwards.
Frame* kit_frame[64];
Instrument* kit_inst[64];
char pool[6000];       // texts set by the user; instruments keep the pointer
int pool_n = 0;
struct PropRow { Prop p; Group g; int n, group_no; PropType type; float v; const char* t; };
PropRow props[900];
int prop_n = 0;
#define TYPE(name, type) PropType::type,
constexpr PropType kPropType[] = {RMUI_PROPS(TYPE)};
#define NAME(name, type) #name,
constexpr const char* kPropName[] = {RMUI_PROPS(NAME)};
#define GROUP(name) #name,
constexpr const char* kGroupName[] = {RMUI_GROUPS(GROUP)};
struct Lister final : Editor {   // copies all properties to a table for the page
    int seen[int(Prop::Count)] = {}, groups = -1;
    Group g = Group::Gauge;
    void group(Group x) override { g = x; ++groups; }
    void put(Prop p, float v, const char* t = nullptr) { if (prop_n < 900) props[prop_n++] = {p, g, seen[int(p)]++, groups, kPropType[int(p)], v, t}; }
    bool number(Prop p, float& v) override { put(p, v); return false; }
    void text(Prop p, const char*& t) override { put(p, 0, t ? t : ""); }
    void input(Prop p, Input& in) override { int i = kSig; while (--i >= 0 && sig[i].s != in.s) {} put(p, float(i)); }
    void flag(Prop p, const bool*& f) override { int i = kFlags; while (--i >= 0 && flags[i].f != f) {} put(p, float(i)); }
};
bool change(int slot, Change c) {
    slot = clamp(slot, 0, 63);
    return kit_frame[slot] ? kit_frame[slot]->change(c) : kit_inst[slot] && kit_inst[slot]->change(c);
}
DisplayBase& d() { return *disp[cur]; }
float hash_fb() {
    uint32_t h = 2166136261u;
    const uint8_t* p = panel[cur].rgba();
    for (int i = 0; i < panel[cur].desc().w * panel[cur].desc().h * 4; ++i) h = (h ^ p[i]) * 16777619u;
    return float(h & 0xFFFFFF);
}
void sync_tint() { panel[cur].tint(is_color(panel[cur].desc().format) ? 0xFFFFFF : opt[cur].theme->rgb[int(Role::Primary)]); }
}  // namespace

EXPORT(init) void init() {
    static bool done = false;
    if (done) return;
    done = true;
    clusters::define_alerts(data.alerts);
    for (int i = 0; i < kSlots; ++i) { panel[i].configure({}); disp[i] = new (disp_mem[i]) Disp(panel[i], opt[i]); }
    for (int i = 0; i < 64; ++i) text_ptr[i] = text_buf[i];
    static_assert(kSig <= 128);
    for (int i = 0; i < kSig; ++i)
        for (int k = 0; k < 11 && sig[i].id[k]; ++k) id_upper[i][k] = sig[i].id[k] == '_' ? ' ' : char(sig[i].id[k] >= 'a' ? sig[i].id[k] - 32 : sig[i].id[k]);
}
EXPORT(select_slot) void select_slot(int i) { cur = clamp(i, 0, kSlots - 1); }

// ---- examples -------------------------------------------------------------------
EXPORT(example_count) int example_count() { int n; clusters::list(n); return n; }
EXPORT(example_id) const char* example_id(int i) { int n; return clusters::list(n)[i].id; }
EXPORT(example_load) int example_load(int i, int keep_panel) {
    int n;
    const clusters::Example& e = clusters::list(n)[clamp(i, 0, n - 1)];
    if (!keep_panel) { panel[cur].configure(e.design); opt[cur] = e.options; }
    d().clear_pages();
    d().options(opt[cur]);
    e.build(d().whole(), data);
    sync_tint();
    return d().begin();
}

// ---- panel and options --------------------------------------------------------------
EXPORT(panel_set) int panel_set(int w, int h, float mw, float mh, int fmt, int round, int pages, int bus, float hz, int te) {
    PanelDesc p;
    p.w = clamp(w, 16, 1024); p.h = clamp(h, 16, 768); p.mm_w = max(1.0f, mw); p.mm_h = max(1.0f, mh);
    p.format = PixelFormat(clamp(fmt, 0, 5)); p.round = round; p.page_layout = pages && p.format == PixelFormat::Mono1;
    p.bus = {BusKind(clamp(bus, 0, 4)), uint32_t(hz)}; p.te = te;
    panel[cur].configure(p);
    sync_tint();
    return d().begin();
}
EXPORT(panel_get) float panel_get(int k) {
    const PanelDesc& p = panel[cur].desc();
    const float v[] = {float(p.w), float(p.h), p.mm_w, p.mm_h, float(p.format), float(p.round), float(p.page_layout), float(p.bus.kind), float(p.bus.hz), float(p.te)};
    return v[clamp(k, 0, 9)];
}
EXPORT(options_set) void options_set(int k, float v) {
    Options& o = opt[cur];
    switch (k) {
        case 0: o.context = Context(clamp(int(v), 0, 3)); break;
        case 1: o.theme = kThemes[clamp(int(v), 0, kThemeCount - 1)]; break;
        case 2: o.viewing_mm = clamp(v, 100.0f, 5000.0f); break;
        case 3: o.text_scale = clamp(v, 0.2f, 4.0f); break;
        case 4: o.mark_scale = clamp(v, 0.2f, 4.0f); break;
        case 5: o.target_fps = clamp(v, 1.0f, 120.0f); break;
        case 6: o.digit_hz = clamp(v, 0.2f, 60.0f); break;
        case 7: o.gross_hz = clamp(v, 0.2f, 60.0f); break;
        case 8: o.flash_alerts = v > 0; break;
        case 9: o.flash_fast_hz = clamp(v, 0.2f, 15.0f); break;
        case 10: o.flash_slow_hz = clamp(v, 0.2f, 15.0f); break;
        case 11: o.rolling_digits = v > 0; break;
    }
    d().options(o);
    sync_tint();
}
EXPORT(options_get) float options_get(int k) {
    const Options& o = opt[cur];
    int th = 0;
    while (th < kThemeCount - 1 && kThemes[th] != o.theme) ++th;
    const float v[] = {float(o.context), float(th), o.viewing_mm, o.text_scale, o.mark_scale, o.target_fps, o.digit_hz, o.gross_hz, float(o.flash_alerts), o.flash_fast_hz, o.flash_slow_hz, float(o.rolling_digits)};
    return v[clamp(k, 0, 11)];
}

// ---- data -------------------------------------------------------------------------------
EXPORT(signal_count) int signal_count() { return kSig; }
EXPORT(signal_text) const char* signal_text(int i, int k) { return k == 0 ? sig[i].id : k == 1 ? sig[i].name : sig[i].unit; }
EXPORT(signal_limit) float signal_limit(int i, int hi) { return hi ? sig[i].hi : sig[i].lo; }
EXPORT(signal_set) void signal_set(int i, float v) { if (i >= 0 && i < kSig) sig[i].s->set(v); }
EXPORT(signal_invalidate) void signal_invalidate(int i) { if (i >= 0 && i < kSig) sig[i].s->invalidate(); }
EXPORT(signal_value) float signal_value(int i, float now_ms) { return sig[clamp(i, 0, kSig - 1)].s->read(uint32_t(now_ms)).value; }
EXPORT(signal_state) int signal_state(int i, float now_ms) { return int(sig[clamp(i, 0, kSig - 1)].s->read(uint32_t(now_ms)).state); }
EXPORT(demo) void demo(float seconds) { demo_flight(data, seconds); }
EXPORT(flag_get) int flag_get(int i) { bool* f = flag(i); return f && *f; }
EXPORT(flag_set) void flag_set(int i, int v) { if (bool* f = flag(i)) *f = v; }
EXPORT(flag_count) int flag_count() { return kFlags; }
EXPORT(flag_text) const char* flag_text(int i, int k) { return k ? flags[i].name : flags[i].id; }
EXPORT(show_page) void show_page(int i) { d().show(i); data.softkey = data.sys_page = i; }
EXPORT(touch) int touch(int x, int y) { bool used = d().touch(x, y); clusters::handle_keys(data); return used; }
EXPORT(page_now) int page_now() { return d().shown(); }
EXPORT(page_size) int page_size(int i) { return d().page(i).size(); }

EXPORT(alert_count) int alert_count() { return data.alerts.count(); }
EXPORT(alert_name) const char* alert_name(int i) { return data.alerts[i].text; }
EXPORT(alert_level) int alert_level(int i) { return int(data.alerts[i].level); }
EXPORT(alert_active) int alert_active(int i) { return data.alerts[i].active; }
EXPORT(alert_set) void alert_set(int i, int on) { data.alerts.set(data.alerts[i].id, on); }
EXPORT(alert_ack) void alert_ack() { data.alerts.acknowledge(); }

// ---- output ---------------------------------------------------------------------------------
EXPORT(render) void render(double now_ms) { d().render(uint32_t(now_ms)); }
EXPORT(framebuffer) const uint8_t* framebuffer() { return panel[cur].rgba(); }
EXPORT(checksum) float checksum() { return hash_fb(); }
EXPORT(stat) float stat(int k) {
    const Stats& s = d().stats();
    const PanelDesc& p = panel[cur].desc();
    const float v[] = {bus_fps(p), float(s.bytes), float(s.strips), float(s.strips_sent), float(s.arena_used), float(d().strip_rows()),
                       float((p.w * bits_per_pixel(p.format) + 7) / 8 * p.h), p.bus.bits_per_second(), d().style().ppa, d().style().text};
    return v[clamp(k, 0, 9)];
}
EXPORT(finding_count) int finding_count() { return d().report().size(); }
EXPORT(finding) float finding(int i, int k) {
    const Finding& f = d().report()[i];
    const float v[] = {float(int(f.rule)), float(f.instrument), f.measured, f.limit, float(int(info(f.rule).severity)), float(f.waived != nullptr)};
    return v[clamp(k, 0, 5)];
}
EXPORT(rule_text) const char* rule_text(int rule, int k) {
    const RuleInfo& r = info(Rule(clamp(rule, 0, int(Rule::Count) - 1)));
    return k == 0 ? r.id : k == 1 ? r.source : r.text;
}
EXPORT(instrument_rect) int instrument_rect(int i, int k) {
    Page& p = d().page(d().shown());
    if (i < 0 || i >= p.size()) return 0;
    const Rect& r = p[i].bounds;
    const int v[] = {r.x, r.y, r.w, r.h};
    return v[clamp(k, 0, 3)];
}

// ---- construction kit --------------------------------------------------------------------------
EXPORT(kit_clear) void kit_clear() {
    d().clear_pages();
    for (int i = 0; i < 64; ++i) { kit_frame[i] = nullptr; kit_inst[i] = nullptr; }
    pool_n = 0;
}
// Settings of the instrument in a place, made after kit_add(). Each returns 0 when there is no such property.
EXPORT(kit_number) int kit_number(int slot, int p, int n, float v) { return change(slot, Change{Prop(p), n, v}); }
EXPORT(kit_signal) int kit_signal(int slot, int p, int n, int s) { return s >= 0 && s < kSig && change(slot, Change{Prop(p), n, *sig[s].s}); }
EXPORT(kit_flag) int kit_flag(int slot, int p, int n, int f) { const bool* b = flag(f); return b && change(slot, Change{Prop(p), n, *b}); }
EXPORT(kit_string) int kit_string(int slot, int p, int n) {   // the text was written to kit_scratch()
    int len = text_length(pool + pool_n);
    const char* t = pool + pool_n;
    pool_n = min(pool_n + len + 1, int(sizeof pool) - 200);
    return change(slot, Change{Prop(p), n, t});
}
EXPORT(kit_scratch) char* kit_scratch() { return pool + pool_n; }   // room for 199 characters
EXPORT(kit_roll) void kit_roll(int slot, int mode) {
    slot = clamp(slot, 0, 63);
    Roll r = Roll(clamp(mode, 0, 3));
    if (kit_frame[slot]) kit_frame[slot]->rolling(r);
    if (kit_inst[slot]) kit_inst[slot]->rolls(r);
}
EXPORT(kit_props) int kit_props(int slot) {
    slot = clamp(slot, 0, 63);
    prop_n = 0;
    Lister l;
    if (kit_frame[slot]) kit_frame[slot]->edit(l);
    else if (kit_inst[slot]) kit_inst[slot]->edit(l);
    return prop_n;
}
EXPORT(kit_prop) float kit_prop(int i, int k) {
    const PropRow& r = props[clamp(i, 0, 899)];
    const float v[] = {float(int(r.p)), float(r.n), float(int(r.g)), float(r.group_no), r.v};
    return v[clamp(k, 0, 4)];
}
EXPORT(kit_prop_text) const char* kit_prop_text(int i) { const char* t = props[clamp(i, 0, 899)].t; return t ? t : ""; }
EXPORT(prop_count) int prop_count() { return int(Prop::Count); }
EXPORT(prop_name) const char* prop_name(int p) { return kPropName[clamp(p, 0, int(Prop::Count) - 1)]; }
EXPORT(prop_type) int prop_type(int p) { return int(kPropType[clamp(p, 0, int(Prop::Count) - 1)]); }
EXPORT(group_count) int group_count() { return int(Group::Count); }
EXPORT(group_name) const char* group_name(int g) { return kGroupName[clamp(g, 0, int(Group::Count) - 1)]; }
EXPORT(kit_natural) float kit_natural(int i, int k) { const Vec& n = natural_px[clamp(i, 0, 63)]; return k ? n.y : n.x; }
EXPORT(kit_text) char* kit_text(int i) { return text_buf[clamp(i, 0, 63)]; }
EXPORT(part_index) int part_index(int slot) {   // number of the part whose id was written to kit_text(slot), -1 = unknown
    int n;
    const clusters::Example* e = clusters::parts::list(n);
    const char* t = text_buf[clamp(slot, 0, 63)];
    for (int i = 0; i < n; ++i) {
        int k = 0;
        while (e[i].id[k] && e[i].id[k] == t[k]) ++k;
        if (!e[i].id[k] && !t[k]) return i;
    }
    return -1;
}
EXPORT(kit_more) void kit_more(int s) { if (more_n < 2) more_sig[more_n++] = s; }
// Kinds must match KINDS in app.js. `aux` is a second signal (command value), -1 = none.
// From kGroups on: whole clusters. The page no longer offers them, but layouts saved earlier may contain them.
// From kParts on: single airliner instruments, clusters::parts::list().
constexpr int kGroups = 100, kParts = 200;
// The zoom that the page writes into the generated code: three decimals, so that the board shows the same picture.
static float kit_zoom(Rect r, Vec n) {
    if (r.w == iround(max(1.0f, n.x)) && r.h == iround(max(1.0f, n.y))) return 1;
    return float(iround(min(float(r.w) / max(1.0f, n.x), float(r.h) / max(1.0f, n.y)) * 1000)) / 1000;
}
EXPORT(kit_add) int kit_add(int kind, int slot, int x, int y, int w, int h, int s, int aux, float lo, float hi, float step, float caution, float warning, float text, int opts) {
    Page& p = d().page(0);
    int before = p.size();
    Rect r{x, y, w, h};
    const char* label = text_buf[clamp(slot, 0, 63)][0] ? text_buf[clamp(slot, 0, 63)] : nullptr;
    bool ro = opts & 1;
    int count = 0;
    const clusters::Example* blocks = kind >= kParts ? clusters::parts::list(count) : clusters::list(count);
    float pm = float(panel[cur].desc().w) / panel[cur].desc().mm_w, mm = opt[cur].viewing_mm;
    int all[4] = {s, aux, more_n > 0 ? more_sig[0] : -1, more_n > 1 ? more_sig[1] : -1};
    more_n = 0;
    if (kind >= kGroups) {   // whole clusters
        const clusters::Example& b = blocks[clamp(kind - (kind >= kParts ? kParts : kGroups), 0, count - 1)];
        float k = mm * pm / (b.options.viewing_mm * float(b.design.w) / b.design.mm_w);
        natural_px[clamp(slot, 0, 63)] = {float(b.design.w) * k, float(b.design.h) * k};
        Frame& f = d().add(b, data);
        if (opts & 4096) f.at(r); else f.place(float(x), float(y), kit_zoom(r, natural_px[clamp(slot, 0, 63)]));
        if (text != 1) f.text(text);
        kit_frame[clamp(slot, 0, 63)] = p.size() > before ? &f : nullptr;
        return p.size() > before;
    }
    auto spot = [&](auto& e) -> auto& {
        Vec n = e.size_units();
        float em = 24 * kMinute * mm * pm;
        natural_px[clamp(slot, 0, 63)] = {n.x * em, n.y * em};
        return opts & 256 ? e.place(float(x), float(y), kit_zoom(r, natural_px[clamp(slot, 0, 63)])) : e.at(r);
    };
    auto finish = [&](auto& e) { spot(e).text(text); if (label) e.named(label); };
    auto zones = [&](auto& e) {
        if (finite(caution) && caution > lo && caution < hi) e.zone(caution, finite(warning) && warning > caution ? min(warning, hi) : hi, Role::Caution);
        if (finite(warning) && warning > lo && warning < hi) e.zone(warning, hi, Role::Warning);
    };
    int digits = 1;
    for (float q = max(absf(lo), absf(hi)); q >= 10 && digits < 7; q /= 10) ++digits;
    bool roll = opts & 64;
    auto drum = [&](int places) { Drum k{places}; if (opts & 128) k.smooth(); if (kind == 26) k.bare(); return k; };
    auto aux_to = [&](auto f) { if (aux >= 0) with_signal(aux, f); };
    if (kind <= 5) with_signal(s, [&](auto& v) {
        Dial e{v};
        switch (kind) {
            case 0: e.scale(lo, hi, step); break;
            case 1: e.scale(lo, hi, step).zero((opts & 2) ? Clock::Twelve : Clock::Nine); break;
            case 2: e.revolution(hi).second_pointer(hi * 10); break;
            case 3: e.azimuth(); break;
            case 4: e.moving_card(); break;
            case 5: e.arc().scale(lo, hi, step).arc(); break;
        }
        if (kind < 2 || kind == 5) zones(e);
        e.readout(ro);
        if (roll && kind != 3 && kind != 4) e.drum(drum(kind == 2 ? 5 : digits));
        aux_to([&](auto& b) { e.bug(b); });
        finish(e);
        p.add(e);
    });
    else if (kind <= 7) with_signal(s, [&](auto& v) {
        LinearScale e{v};
        e.scale(lo, hi, step);
        if (kind == 7) e.horizontal();
        if (opts & 4) e.bar();
        if (ro) e.readout();
        zones(e); finish(e); p.add(e);
    });
    else if (kind <= 10) with_signal(s, [&](auto& v) {
        Tape e{v};
        if (kind == 9) e.horizontal();
        if (kind == 10) e.heading();
        if (opts & 8) e.mirrored();
        if (roll && kind == 8) e.drum(drum(feet(v) ? 5 : 3).glass());
        e.window(kind == 10 ? max(hi, 30.0f) : hi);
        aux_to([&](auto& b) { e.bug(b); });
        finish(e); p.add(e);
    });
    else if (kind == 11) with_signal(s, [&](auto& v) {
        CounterPointer e{v};
        e.revolution(hi);
        if (hi >= 1000) e.thousands();
        if (roll) e.drum(drum(hi >= 1000 ? 5 : 3).glass());
        aux_to([&](auto& b) { e.command(b); });
        finish(e); p.add(e);
    });
    else if (kind <= 14) with_signal(s, [&](auto& v) {
        Readout e{v};
        e.places(clamp(int(hi), 1, 7)).decimals(clamp(int(step), 0, 3)).style(kind == 12 ? Digit::Plain : kind == 13 ? Digit::Segment7 : Digit::Drum);
        if (kind == 14 && (opts & 128)) e.drum(Drum{clamp(int(hi), 1, 7), clamp(int(step), 0, 3)}.smooth());
        finish(e); p.add(e);
    });
    else if (kind == 15) { Attitude e{data.pitch, data.roll}; e.slip(data.slip); if (opts & 16) e.round(); finish(e); p.add(e); }
    else if (kind == 16) { Attitude e{data.pitch, data.roll}; e.ladder().flight_path(data.fpa); finish(e); p.add(e); }
    else if (kind == 17) { Hsi e{data.hdg}; e.course(data.course, data.dev).bearing(data.bearing); finish(e); p.add(e); }
    else if (kind == 18) with_signal(s, [&](auto& v) { TrendGraph e{v}; e.scale(lo, hi, step).seconds(30); if (finite(warning) && warning > lo && warning < hi) e.limit(warning); finish(e); p.add(e); });
    else if (kind == 19) { AlertList e{data.alerts}; finish(e); p.add(e); }
    else if (kind == 20) { AlertPanel e{data.alerts}; e.columns(clamp(int(hi), 1, 6)); finish(e); p.add(e); }
    else if (kind == 21 || kind == 22) { MasterLight e{data.alerts, kind == 21 ? Level::Warning : Level::Caution}; finish(e); p.add(e); }
    else if (kind == 23) { HoverDisplay e{data.vx, data.vy}; e.acceleration(data.ax, data.ay).position(data.px, data.py); finish(e); p.add(e); }
    else if (kind == 24) { TacticalMap e{data.tracks, 6}; e.range(6000).heading_up(data.hdg); finish(e); p.add(e); }
    else if (kind == 25) { TextField e{text_ptr[clamp(slot, 0, 63)]}; if (opts & 32) e.framed(); spot(e).text(text); p.add(e); }
    else if (kind == 26) with_signal(s, [&](auto& v) {
        EngineDial e{v};
        e.range(lo, hi);
        if (!ro) e.readout(0, 0, 0, 0, 0);
        if (roll) e.drum(drum(digits));
        zones(e);
        aux_to([&](auto& b) { e.bug(b); });
        finish(e); p.add(e);
    });
    else if (kind == 27) with_signal(s, [&](auto& v) { StripGauge e{v}; e.scale(lo, hi); if (ro) e.readout(StripGauge::Value::Below); zones(e); finish(e); p.add(e); });
    else if (kind == 28) { VerticalSpeed e{data.vs}; finish(e); p.add(e); }
    else if (kind == 29) { DeviationScale e{data.glide}; finish(e); p.add(e); }
    else if (kind == 30) { FlapIndicator e{data.slats, data.flaps, data.flap_text}; finish(e); p.add(e); }
    else if (kind == 31) { CompassArc e{data.hdg}; e.bug(data.course); finish(e); p.add(e); }
    else if (kind == 32) { SlipIndicator e{data.slip}; finish(e); p.add(e); }
    else if (kind == 33) {
        BarChart e;
        e.scale(lo, hi, step);
        if (opts & 512) e.stacked();
        if (opts & 1024) e.histogram();
        for (int i = 0; i < 4; ++i) with_signal(all[i], [&](auto& v) { e.bar(id_upper[all[i]], v); });
        zones(e); finish(e); p.add(e);
    }
    else if (kind == 34) { PieChart e; for (int i = 0; i < 4; ++i) with_signal(all[i], [&](auto& v) { e.part(id_upper[all[i]], v); }); finish(e); p.add(e); }
    else if (kind == 35) {
        // The plot only reads plain numbers, so the units may be dropped; two nested with_signal() would triple the code size.
        const SigMeta &a = sig[clamp(s, 0, kSig - 1)], &b = sig[clamp(aux >= 0 ? aux : s, 0, kSig - 1)];
        ScatterPlot e{*static_cast<Signal<Scalar>*>(a.s), *static_cast<Signal<Scalar>*>(b.s)};
        e.scale_x(a.lo, a.hi).scale_y(b.lo, b.hi);
        finish(e); p.add(e);
    }
    else if (kind == 36) {
        PolarProfile e;
        e.axis("RPM", data.rpm1, 86).axis("TRQ", data.torque, 74).axis("EGT", data.egt, 640).axis("OIL", data.oil, 5.1f).axis("VOLT", data.volts, 28);
        finish(e); p.add(e);
    }
    else if (kind <= 39) { SensorScope e{kind == 37 ? Scope::B : kind == 38 ? Scope::Ppi : Scope::ThreatRing, data.contacts, 4}; e.range(40000); if (kind != 39) e.sweep(data.sweep); finish(e); p.add(e); }
    else if (kind == 40) { Table e; for (int i = 0; i < 4; ++i) with_signal(all[i], [&](auto& v) { e.row(id_upper[all[i]], v, sig[all[i]].hi <= 40 ? 1 : 0); }); finish(e); p.add(e); }
    else if (kind == 41) {
        const Role roles[] = {Role::Normal, Role::Caution, Role::Warning};
        IndicatorLight e{*flag(clamp(int(hi), 0, kFlags - 1)), roles[clamp(int(step), 0, 2)]};
        finish(e); p.add(e);
    }
    else if (kind == 42) {
        SoftKeys e{opts & 2048 ? SoftKeys::Edge::Left : SoftKeys::Edge::Top};
        char* t = key_buf[clamp(slot, 0, 63)];
        int from = 0;
        for (int i = 0; i < 24; ++i) {
            char c = i < 23 ? text_buf[clamp(slot, 0, 63)][i] : '\0';
            t[i] = c == ',' ? '\0' : c;
            if (t[i]) continue;
            if (i > from) e.key(t + from);
            from = i + 1;
            if (!c) break;
        }
        e.active(data.softkey);
        spot(e).text(text); p.add(e);
    }
    else if (kind == 43) { Checklist e; e.item("FUEL PUMPS", data.pump_l).item("CROSSFEED", data.valve_x).item("GEAR DOWN", data.gear).item("ARMAMENT", data.armed); finish(e); p.add(e); }
    else if (kind == 44) {
        Mimic e;
        e.pipe(210, 420, 210, 860, data.valve_l).pipe(790, 420, 790, 860, data.valve_r).pipe(210, 560, 790, 560, data.valve_x)
         .tank("LEFT", 60, 60, 300, 360, data.fuel_l, 1000).tank("RIGHT", 640, 60, 300, 360, data.fuel_r, 1000)
         .valve("V1", 210, 690, true, data.valve_l).valve("V2", 790, 690, true, data.valve_r).valve("X", 500, 560, false, data.valve_x)
         .pump("P1", 210, 880, data.pump_l).pump("P2", 790, 880, data.pump_r);
        finish(e); p.add(e);
    }
    else if (kind == 45) {
        ActionList e;
        e.title("ENG 1 FIRE", Role::Warning).step("THR LEVER 1", "IDLE", data.step[0]).step("ENG MASTER 1", "OFF", data.step[1]).step("FIRE P/B 1", "PUSH", data.step[2]);
        finish(e); p.add(e);
    }
    else if (kind <= 55) {   // single graphic elements: hi = colour, lo = switch (0 = always on), step = direction or decimals
        const Role roles[] = {Role::Primary, Role::Secondary, Role::Normal, Role::Advisory, Role::Command, Role::Caution, Role::Warning};
        const Role role = roles[clamp(int(hi), 0, 6)];
        const bool& on = lo > 0 ? *flag(clamp(int(lo) - 1, 0, kFlags - 1)) : data.yes;
        char* two = key_buf[clamp(slot, 0, 63)];   // a comma starts a second line
        for (int i = 0; i < 24; ++i) { char c = text_buf[clamp(slot, 0, 63)][i]; two[i] = c == ',' ? '\n' : c; }
        const char* t = label ? label : "";
        auto put = [&](auto e) { spot(e).text(text); p.add(e); };
        switch (kind) {
            case 46: put(Caption{t, role}); break;
            case 47: with_signal(s, [&](auto& v) { put(ValueField{t, v, clamp(int(caution), 1, 7), clamp(int(step), 0, 3), role, (opts & 32) != 0}); }); break;
            case 48: put(LineSymbol{LineSymbol::Run(clamp(int(step), 0, 3)), role, clamp(int(lo), 1, 8)}); break;
            case 49: put(FrameSymbol{label, role}); break;
            case 50: put(BusBar{t, role}); break;
            case 51: put(ArrowSymbol{ArrowSymbol::Dir(clamp(int(step), 0, 3)), role}); break;
            case 52: put(ValveSymbol{step > 0, on, role}); break;
            case 53: put(TileSymbol{two, role, on}); break;
            case 54: with_signal(s, [&](auto& v) { put(ClockField{v, role}); }); break;
            case 55: put(KeySymbol{two, data.sys_page, int(step), hi == 6 ? Role::Warning : Role::Background}); break;
        }
    }
    if (p.size() > before) kit_inst[clamp(slot, 0, 63)] = &p[p.size() - 1];
    return p.size() > before;
}
