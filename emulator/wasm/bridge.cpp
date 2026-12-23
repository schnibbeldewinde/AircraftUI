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
    X(local, "Ortszeit, s", 0, 86399) X(utc, "UTC, s", 0, 86399)

struct SigMeta { SignalBase* s; const char* id; const char* name; float lo, hi; const char* unit; };
#define META(id, label, lo, hi) {&data.id, #id, label, lo, hi, decltype(data.id)::unit::name},
SigMeta sig[] = {SIGNALS(META)};
constexpr int kSig = int(sizeof sig / sizeof sig[0]);

// Calls f with the typed signal, so that units stay part of the type.
template <class F> void with_signal(int i, F f) {
    int k = 0;
#define TRY(id, name, lo, hi) if (i == k++) { f(data.id); return; }
    SIGNALS(TRY)
#undef TRY
}
bool feet(const SignalBase&) { return false; }
bool feet(const Signal<Feet>&) { return true; }
bool* flag(int i) {
    bool* f[] = {&data.valve_l, &data.valve_r, &data.valve_x, &data.pump_l, &data.pump_r, &data.gear, &data.armed};
    return i >= 0 && i < 7 ? f[i] : nullptr;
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
EXPORT(kit_clear) void kit_clear() { d().clear_pages(); }
EXPORT(kit_natural) float kit_natural(int i, int k) { const Vec& n = natural_px[clamp(i, 0, 63)]; return k ? n.y : n.x; }
EXPORT(kit_text) char* kit_text(int i) { return text_buf[clamp(i, 0, 63)]; }
// Kinds must match KINDS in app.js. `aux` is a second signal (command value), -1 = none.
EXPORT(kit_add) int kit_add(int kind, int slot, int x, int y, int w, int h, int s, int aux, float lo, float hi, float step, float caution, float warning, float text, int opts) {
    Page& p = d().page(0);
    int before = p.size();
    Rect r{x, y, w, h};
    const char* label = text_buf[clamp(slot, 0, 63)][0] ? text_buf[clamp(slot, 0, 63)] : nullptr;
    bool ro = opts & 1;
    int count = 0;
    const clusters::Example* blocks = clusters::list(count);
    float pm = float(panel[cur].desc().w) / panel[cur].desc().mm_w, mm = opt[cur].viewing_mm;
    if (kind >= 32) {   // whole clusters
        const clusters::Example& b = blocks[clamp(kind - 32, 0, count - 1)];
        float k = mm * pm / (b.options.viewing_mm * float(b.design.w) / b.design.mm_w);
        natural_px[clamp(slot, 0, 63)] = {float(b.design.w) * k, float(b.design.h) * k};
        d().add(b, data).fit(r);
        return p.size() > before;
    }
    auto spot = [&](auto& e) -> auto& {
        Vec n = e.size_units();
        float em = 24 * kMinute * mm * pm;
        natural_px[clamp(slot, 0, 63)] = {n.x * em, n.y * em};
        return opts & 256 ? e.fit(r) : e.at(r);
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
    return p.size() > before;
}
