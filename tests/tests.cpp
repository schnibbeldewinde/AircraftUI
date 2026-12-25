// Self-contained checks: numbers, signals, alerts, norm rules, rendering invariants, image checksums.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <limits>

#include "../emulator/wasm/virtual_panel.hpp"
#include <rmui/clusters.hpp>
#include <rmui/clusters_link.hpp>

using namespace rmui;
static int failed = 0, total = 0;
#define CHECK(c) do { ++total; if (!(c)) { ++failed; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)

static VirtualPanel panel, panel2;
using Disp = Display<1024 * 3 * 16, 24576>;

static uint32_t fb_hash(const VirtualPanel& p) {
    uint32_t h = 2166136261u;
    for (int i = 0; i < p.desc().w * p.desc().h * 4; ++i) h = (h ^ p.rgba()[i]) * 16777619u;
    return h;
}
static bool has(const Report& r, Rule rule) { for (int i = 0; i < r.size(); ++i) if (r[i].rule == rule) return true; return false; }
static PanelDesc big() { PanelDesc d; d.w = 480; d.h = 480; d.mm_w = d.mm_h = 90; d.bus = {BusKind::Parallel16, 20000000}; return d; }

static void numbers() {
    char t[24];
    auto eq = [&](float v, int d, bool th, const char* s) { format(t, v, d, th); if (strcmp(t, s)) printf("  got %s want %s\n", t, s); return !strcmp(t, s); };
    CHECK(eq(0, 0, false, "0")); CHECK(eq(-0.2f, 0, false, "0")); CHECK(eq(-12.5f, 1, false, "-12.5")); CHECK(eq(12345, 0, true, "12,345"));
    CHECK(eq(1000000, 0, true, "1,000,000")); CHECK(eq(9.96f, 1, false, "10.0")); CHECK(eq(0.05f, 2, false, "0.05"));
    CHECK(eq(std::numeric_limits<float>::quiet_NaN(), 0, false, "--"));
    for (int d = -720; d <= 720; d += 15) {
        float s = sin_deg(float(d)), c = cos_deg(float(d));
        CHECK(absf(s * s + c * c - 1) < 1e-4f);
    }
    CHECK(absf(sin_deg(30) - 0.5f) < 1e-5f); CHECK(absf(wrap180(359) + 1) < 1e-3f); CHECK(absf(wrap360(-10) - 350) < 1e-3f);
}
struct Kmh { static constexpr const char* name = "KM/H"; };   // a unit of the user
static void signals() {
    Signal<Knots> s{{0, 500, 200}};
    CHECK(s.read(0).state == State::NoData);
    s.set(100); CHECK(s.read(1000).ok()); CHECK(s.read(1200).ok()); CHECK(s.read(1201).state == State::Stale);
    s.set(100); CHECK(s.read(1300).ok());                       // same value again counts as fresh
    s.set(501); CHECK(s.read(1310).state == State::OutOfRange);
    s.set(std::numeric_limits<float>::quiet_NaN()); CHECK(!s.read(1320).ok());
    s.set(std::numeric_limits<float>::infinity()); CHECK(!s.read(1330).ok());
    s.invalidate(); CHECK(s.read(1340).state == State::Invalid);
    s.set(5); CHECK(s.read(0xFFFFFFF0u).ok()); CHECK(s.read(0x00000010u).ok());   // clock overflow
    float var = 3; bool ok = true;
    auto b = bind<Bar>(var, ok, {0, 10});
    CHECK(b.read(0).ok()); var = 4; CHECK(b.read(0).value == 4); ok = false; CHECK(!b.read(0).ok());
    Signal<Kmh> fast; fast.set(120);
    CHECK(&as<Knots>(fast) == static_cast<SignalBase*>(&fast) && as<Knots>(fast).read(0).value == 120);   // the same signal under another unit
}
static void alerts() {
    Alerts a;
    CHECK(a.define(1, Level::Caution, "C1")); CHECK(a.define(2, Level::Warning, "W1")); CHECK(a.define(3, Level::Warning, "W2")); CHECK(!a.define(3, Level::Warning, "DUP"));
    a.raise(1); a.raise(2); a.raise(3);
    const Alert* o[2];
    CHECK(a.sorted(o, 2) == 2); CHECK(o[0]->id == 3); CHECK(o[1]->id == 2);    // newest warning first, caution drops out
    CHECK(a.master(Level::Warning)); a.acknowledge(); CHECK(!a.master(Level::Warning)); CHECK(a.active() == 3);
    a.raise(2); CHECK(!a.master(Level::Warning));                              // still active, already acknowledged
    a.clear(2); a.raise(2); CHECK(a.master(Level::Warning));                   // armed again
}
static const float zooms[] = {0.37f, 0.8f, 1.0f, 1.63f};
static void rules() {
    Signal<Percent> v; v.set(50);
    Signal<Degrees> h; h.set(10);
    Options o; o.viewing_mm = 300;
    panel.configure(big());
    { Disp d(panel, o); d.page(0).add(Dial{v}.at({0, 0, 480, 480}).scale(0, 100)); CHECK(d.begin()); CHECK(d.report().size() == 0); }
    { Disp d(panel, o); d.page(0).add(Dial{v}.at({0, 0, 480, 480}).scale(10, 100, 30)); d.begin(); CHECK(has(d.report(), Rule::Graduation)); CHECK(has(d.report(), Rule::ScaleOrigin)); CHECK(d.report().violations() >= 2); }
    { Disp d(panel, o); d.page(0).add(Dial{v}.at({0, 0, 480, 480}).scale(0, 100).ends(180, 535)); d.begin(); CHECK(has(d.report(), Rule::DialSweep)); CHECK(has(d.report(), Rule::DialBreak)); }
    { Disp d(panel, o); d.page(0).add(Dial{h}.at({0, 0, 480, 480}).moving_card()); d.waive(Rule::MovingScale, "compass card"); d.begin(); CHECK(has(d.report(), Rule::MovingScale)); CHECK(d.report().violations() == 0); }
    { Options q = o; q.text_scale = 0.5f; Disp d(panel, q); d.page(0).add(Dial{v}.at({0, 0, 480, 480}).scale(0, 100)); d.begin(); CHECK(has(d.report(), Rule::TextHeight)); }
    { Options q = o; q.text_scale = 1.5f; q.viewing_mm = 200; Disp d(panel, q); d.page(0).add(Dial{v}.at({0, 0, 480, 480}).scale(0, 100)); d.begin(); CHECK(!has(d.report(), Rule::TextHeight)); }
    { Options q = o; q.flash_alerts = true; q.flash_fast_hz = 3; q.flash_slow_hz = 1.5f; Alerts a; a.define(1, Level::Warning, "X"); Disp d(panel, q); d.page(0).add(AlertPanel{a}.at({0, 0, 480, 480})); d.begin(); CHECK(has(d.report(), Rule::FlashSpacing)); CHECK(has(d.report(), Rule::FlashAlert)); }
    { Disp d(panel, o); d.page(0).add(Readout{v}.at({0, 0, 200, 100})); d.page(0).add(Readout{v}.at({100, 50, 200, 100})); d.begin(); CHECK(has(d.report(), Rule::Overlap)); }
    { PanelDesc p = big(); p.bus = {BusKind::Spi, 40000000}; panel.configure(p); Disp d(panel, o); d.begin(); CHECK(has(d.report(), Rule::BusRate)); panel.configure(big()); }
    // Default sizes never fall below the limit, whatever the panel and distance.
    for (float mm = 200; mm <= 1500; mm += 37) { Options q; q.viewing_mm = mm; Style s = make_style(q, 5.3f, PixelFormat::RGB565); CHECK(s.text / s.ppa >= 23.99f); CHECK(s.major_len / s.ppa >= 26.9f); }
}
// Every single airliner instrument: fits, follows the norm check with its reasons, and draws something at any zoom.
static void single_parts() {
    static clusters::Data v;
    demo_flight(v, 7);
    int n;
    const Block<clusters::Data>* e = clusters::parts::list(n);
    CHECK(n > 90);
    static Display<1024 * 3 * 16, 65536> d(panel);
    for (int i = 0; i < n; ++i) for (float zoom : zooms) {
        PanelDesc p = e[i].design;
        if (float(max(p.w, p.h)) * zoom > 1020) continue;   // larger than the test panel
        d.clear_pages(); d.options(e[i].options);
        p.w = int16_t(min(1024.0f, float(p.w) * zoom + 2)); p.h = int16_t(min(1024.0f, float(p.h) * zoom + 2));
        p.mm_w = e[i].design.mm_w * float(p.w) / float(e[i].design.w); p.mm_h = e[i].design.mm_h * float(p.h) / float(e[i].design.h);
        panel.configure(p);
        uint32_t empty = (d.begin(), d.render(7000), fb_hash(panel));
        d.add(e[i], v).place(1, 1, zoom);
        CHECK(d.begin());
        d.render(7000);
        CHECK(fb_hash(panel) != empty);
        CHECK(!has(d.report(), Rule::Capacity)); CHECK(!has(d.report(), Rule::Overlap));
        if (zoom == 1.0f) { CHECK(d.report().violations() == 0); if (d.report().violations()) printf("  %s\n", e[i].id); }
    }
}
static void rendering() {
    Options o; o.viewing_mm = 300;
    clusters::Data v;
    clusters::define_alerts(v.alerts);
    v.alerts.raise(clusters::ENG_FIRE);
    int n;
    const clusters::Example* e = clusters::list(n);
    for (int roll = 0; roll < 2; ++roll) for (int i = 0; i < n; ++i) {
        // The strip height must not influence the picture.
        PanelDesc p = e[i].design;
        panel.configure(p); panel2.configure(p);
        static Display<1024 * 3 * 16, 65536> a(panel); static Display<1024 * 3 * 8, 65536> b(panel2);
        a.clear_pages(); b.clear_pages(); Options q = e[i].options; q.rolling_digits = roll; a.options(q); b.options(q);
        demo_flight(v, 7);
        e[i].build(a.whole(), v); e[i].build(b.whole(), v);
        CHECK(a.begin()); CHECK(b.begin());
        a.render(7000); b.render(7000);
        bool same = fb_hash(panel) == fb_hash(panel2);
        if (!same) {
            printf("  strip height changes %s\n", e[i].id);
            int left = 5;
            for (int k = 0; k < p.w * p.h * 4 && left; ++k) if (panel.rgba()[k] != panel2.rgba()[k]) { printf("    x %d y %d: %d %d\n", k / 4 % p.w, k / 4 / p.w, panel.rgba()[k], panel2.rgba()[k]); --left; }
        }
        CHECK(same);
        a.render(7010);                                         // nothing changed -> nothing sent
        if (roll) continue;
        if (strncmp(e[i].id, "charts", 6) && strcmp(e[i].id, "drums") && e[i].options.theme != &themes::Airliner) CHECK(a.stats().strips_sent == 0);
        if (i != n - 1) { if (a.report().violations()) printf("  %s has %d violations\n", e[i].id, a.report().violations()); CHECK(a.report().violations() == 0); }
        else CHECK(a.report().violations() >= 8);
    }
    // Every page of every example, every format, odd sizes, bad data: must not crash or write outside.
    static const int size[][2] = {{128, 64}, {135, 240}, {240, 240}, {320, 170}, {801, 479}, {17, 16}};
    static const float bad[] = {0, -1e30f, 1e30f, 359.9f, std::numeric_limits<float>::quiet_NaN()};
    for (int i = 0; i < n; ++i)
        for (int f = 0; f < 6; ++f)
            for (auto& s : size) {
                PanelDesc p; p.w = s[0]; p.h = s[1]; p.mm_w = float(s[0]) / 7; p.mm_h = float(s[1]) / 7; p.format = PixelFormat(f); p.page_layout = f == 5 && s[0] == 128;
                panel.configure(p);
                static Disp d(panel);
                d.clear_pages(); { Options q = e[i].options; q.rolling_digits = f & 1; d.options(q); }
                e[i].build(d.whole(), v);
                CHECK(d.begin());
                for (float x : bad) {
                    v.ias.set(x); v.alt.set(x); v.pitch.set(x); v.roll.set(x); v.hdg.set(x); v.rpm1.set(x); v.egt.set(x); v.vs.set(x); v.fuel_l.set(x); v.dev.set(x); v.volts.set(x);
                    for (int g = 0; g < 3; ++g) { d.show(g); d.render(100); }
                }
            }
}
static bool rgba_equal(VirtualPanel& a, VirtualPanel& b) { return !memcmp(a.rgba(), b.rgba(), size_t(a.desc().w * a.desc().h * 4)); }
static void blocks() {
    static clusters::Data v;
    clusters::define_alerts(v.alerts);
    demo_flight(v, 7);
    int n;
    const clusters::Example* e = clusters::list(n);
    static Display<1024 * 3 * 16, 65536> a(panel); static Display<1024 * 3 * 8, 65536, 1> b(panel2);
    // A cluster used as a block on its own display is the same picture as the cluster itself.
    for (int i = 0; i < n; ++i) {
        if (e[i].design.round) continue;
        panel.configure(e[i].design); panel2.configure(e[i].design);
        a.clear_pages(); b.clear_pages(); a.options(e[i].options); b.options(e[i].options);
        e[i].build(a.whole(), v); b.add(e[i], v);
        CHECK(a.begin()); CHECK(b.begin()); a.render(7000); b.render(7000);
        bool ok = rgba_equal(panel, panel2) && a.report().violations() == b.report().violations();
        if (!ok) printf("  block differs: %s, violations %d / %d\n", e[i].id, a.report().violations(), b.report().violations());
        CHECK(ok);
    }
    // Any zoom, any place: independent of the strips.
    for (int i = 0; i < n; ++i) for (float zoom : zooms) {
        PanelDesc p = big(); panel.configure(p); panel2.configure(p);
        Options o; o.viewing_mm = 300;
        a.clear_pages(); b.clear_pages(); a.options(o); b.options(o);
        a.add(e[i], v).place(13, 7, zoom); b.add(e[i], v).place(13, 7, zoom);
        CHECK(a.begin()); CHECK(b.begin()); a.render(7000); b.render(7000);
        bool ok = rgba_equal(panel, panel2);
        if (!ok) {
            int left = 3;
            printf("  strips differ: %s zoom %.2f\n", e[i].id, double(zoom));
            for (int k = 0; k < p.w * p.h * 4 && left; ++k) if (panel.rgba()[k] != panel2.rgba()[k]) { printf("    x %d y %d: %d %d\n", k / 4 % p.w, k / 4 / p.w, panel.rgba()[k], panel2.rgba()[k]); --left; }
        }
        CHECK(ok);
    }
    // Every instrument at zoom 1 satisfies the norms, at zoom 2 it is twice as large.
    auto one = [&](const char* name, auto make) {
        PanelDesc p = big(); p.w = 1000; p.h = 800; p.mm_w = 200; p.mm_h = 160; panel.configure(p);
        a.clear_pages(); a.options({}); a.waive(Rule::MovingScale, "compass"); a.add(make()).place(5, 6, 1); a.begin();
        Rect r = a.page(0)[0].bounds;
        for (int k = 0; k < a.report().size(); ++k) if (!a.report()[k].waived && info(a.report()[k].rule).severity == Severity::Shall) printf("  %s at zoom 1: %s %.1f / %.1f\n", name, info(a.report()[k].rule).id, double(a.report()[k].measured), double(a.report()[k].limit));
        CHECK(a.report().violations() == 0);
        a.clear_pages(); a.add(make()).place(5, 6, 2); a.begin();
        Rect q = a.page(0)[0].bounds;
        CHECK(r.x == 5 && r.y == 6 && absf(float(q.w - 2 * r.w)) <= 1 && absf(float(q.h - 2 * r.h)) <= 1);
        a.clear_pages(); a.add(make()); a.begin();     // nothing given: fills the display
        q = a.page(0)[0].bounds;
        CHECK(q.x >= 0 && q.y >= 0 && q.right() <= 1000 && q.bottom() <= 800 && (q.w >= 999 || q.h >= 799));
        a.render(0);
        a.clear_pages(); a.add(make()).place(5, 6, 0.5f); a.begin();   // too small is reported
        CHECK(has(a.report(), Rule::TextHeight));
    };
    one("dial", [&] { return Dial{v.rpm1}.range(0, 100).caution(80).warning(90).readout().named("RPM"); });
    one("dial 1000", [&] { return Dial{v.egt}.range(0, 1000).readout().named("EGT"); });
    one("card", [&] { return Dial{v.hdg}.azimuth(); });
    one("linear", [&] { return LinearScale{v.rpm1}.range(0, 100).warning(90).named("N1"); });
    one("linear h", [&] { return LinearScale{v.rpm1}.horizontal().range(0, 100).named("N1"); });
    one("tape", [&] { return Tape{v.ias}; });
    one("altitude", [&] { return Tape{v.alt}; });
    one("counter", [&] { return CounterPointer{v.ias}; });
    one("readout", [&] { return Readout{v.fob}.places(5).named("FUEL"); });
    one("attitude", [&] { return Attitude{v.pitch, v.roll}; });
    one("hsi", [&] { return Hsi{v.hdg}.course(v.course, v.dev); });
    one("bars", [&] { return BarChart{}.bar("A", v.rpm1).bar("B", v.rpm2).range(0, 100).warning(90); });
    one("trend", [&] { return TrendGraph{v.egt}.scale(0, 1000); });
    one("engine", [&] { return EngineDial{v.egt}.range(0, 1000).warning(850).named("EGT"); });
    one("round gauge", [&] { return RoundGauge{v.egt}.range(0, 1000).warning(850).named("ITT\n^C"); });
    one("flat gauge", [&] { return FlatGauge{v.oil_p1}.range(0, 200).warning(190).named("OIL P"); });
    one("flat gauge, two engines", [&] { return FlatGauge{v.oil_p1}.second(v.oil_p2).range(0, 200, 50).named("OIL P"); });
    one("cylinders", [&] { return clusters::build::gauge::cylinders(v); });
    one("strip", [&] { return StripGauge{v.oil_p1}.range(0, 200).warning_below(25).readout(StripGauge::Value::Below).named("PSI"); });
    one("flaps", [&] { return FlapIndicator{v.slats, v.flaps, v.flap_text}; });
    one("climb", [&] { return VerticalSpeed{v.vs}; });
    one("deviation", [&] { return DeviationScale{v.glide}; });
    one("compass", [&] { return CompassArc{v.hdg}; });
    one("slip", [&] { return SlipIndicator{v.slip}; });
    one("hover", [&] { return HoverDisplay{v.vx, v.vy}; });
    one("alerts", [&] { return AlertPanel{v.alerts}; });
    one("alert list", [&] { return AlertList{v.alerts}; });
    one("master", [&] { return MasterLight{v.alerts, Level::Warning}; });
    one("text", [&] { return TextField{v.mode}.framed(); });
    one("keys", [&] { return SoftKeys{SoftKeys::Edge::Bottom}.key("NAV").key("ENG").key("FUEL"); });
    one("map", [&] { return TacticalMap{v.tracks, 6}.range(6000).heading_up(v.hdg); });
    // Reasons given inside a block do not excuse its neighbours; pages work inside blocks.
    panel.configure(big());
    static int sub = 0;
    static const Block<clusters::Data> odd{"odd", [](Frame& f, clusters::Data& x) {
        f.waive(Rule::ScaleOrigin, "test");
        f.follow(sub);
        f.page(0).add(Dial{x.rpm1}.at({0, 0, 300, 300}).scale(20, 120));
        f.page(1).add(Readout{x.rpm1}.at({0, 0, 300, 300}));
    }, {300, 300, 60, 60, PixelFormat::RGB565, false, false, {}, true}, {}};
    Options o; o.viewing_mm = 300;
    a.clear_pages(); a.options(o); a.add(odd, v).place(0, 0, 1); a.begin();
    CHECK(has(a.report(), Rule::ScaleOrigin)); int before = a.report().violations();
    a.add(Dial{v.rpm1}.scale(20, 120)).place(400, 0, 1); a.begin();
    CHECK(a.report().violations() == before + 1);
    a.render(0); uint32_t h0 = fb_hash(panel); sub = 1; a.render(1); CHECK(fb_hash(panel) != h0); sub = 0; a.render(2); CHECK(fb_hash(panel) == h0);
    a.clear_pages();
    for (int i = 0; i < 100; ++i) a.add(Readout{v.rpm1}).place(float(i % 10) * 80, float(i / 10) * 48, 0.4f);
    CHECK(a.begin()); CHECK(a.page(0).size() == 100); CHECK(!has(a.report(), Rule::Capacity));
    { Display<800 * 2 * 16, 512> tiny(panel, o); for (int i = 0; i < 9; ++i) tiny.add(Dial{v.rpm1}); tiny.begin(); tiny.render(0); CHECK(has(tiny.report(), Rule::Capacity)); }
}
// ---- settings of finished blocks ----
struct Listing : Editor {   // all properties of a block, in order
    struct Item { Prop p; int n; int kind; float v; const char* t; const SignalBase* s; };
    Item item[900]; int size = 0, seen[int(Prop::Count)] = {};
    void put(Prop p, int kind, float v, const char* t, const SignalBase* s) { if (size < 900) item[size++] = {p, seen[int(p)]++, kind, v, t, s}; }
    bool number(Prop p, float& v) override { put(p, 0, v, nullptr, nullptr); return false; }
    void text(Prop p, const char*& t) override { put(p, 1, 0, t, nullptr); }
    void input(Prop p, Input& i) override { put(p, 2, 0, nullptr, i.s); }
    void flag(Prop p, const bool*&) override { put(p, 3, 0, nullptr, nullptr); }
};
static void settings() {
    static clusters::Data v;
    clusters::define_alerts(v.alerts);
    demo_flight(v, 7);
    static Display<1024 * 3 * 16, 65536> d(panel);
    PanelDesc pd = big(); pd.w = 800; pd.mm_w = 150; panel.configure(pd);
    Options o; o.viewing_mm = 400; o.theme = &themes::Airliner;
    int n;
    const Block<clusters::Data>* e = clusters::parts::list(n);
    auto put = [&](int i) -> Frame& { d.clear_pages(); d.options(o); return d.add(e[i], v).fit({10, 10, 780, 460}); };
    auto picture = [&](uint32_t t = 7000) { d.begin(); d.render(t); return fb_hash(panel); };
    static const float odd[] = {-1e30f, 1e30f, std::numeric_limits<float>::quiet_NaN(), -1, 0, 1, 99, 0.001f};
    int changed = 0, tried = 0;
    for (int i = 0; i < n; ++i) {
        static Listing q; q = Listing{};
        put(i).edit(q);
        CHECK(q.size > 0); CHECK(q.size < 900);
        uint32_t as_designed = picture();
        // Writing back what is there changes nothing.
        Frame& f = put(i);
        for (int k = 0; k < q.size; ++k) if (q.item[k].kind == 0) CHECK(f.change({q.item[k].p, q.item[k].n, q.item[k].v}));
        bool same = picture() == as_designed;
        if (!same) printf("  rewriting changes %s\n", e[i].id);
        CHECK(same); CHECK(!has(d.report(), Rule::NoProperty));
        // Every property on its own, with sensible and with absurd values.
        for (int k = 0; k < q.size; ++k) {
            const auto& t = q.item[k];
            Frame& g = put(i);
            if (t.kind == 0) for (float x : odd) { CHECK(g.change({t.p, t.n, x})); d.begin(); d.render(7000); }
            if (t.kind == 1) { CHECK(g.change({t.p, t.n, "A MUCH LONGER TEXT THAN BEFORE"})); d.begin(); d.render(7000); CHECK(g.change({t.p, t.n, static_cast<const char*>(nullptr)})); d.begin(); d.render(7000); }
            if (t.kind == 2) CHECK(g.change({t.p, t.n, v.volts}));
            if (t.kind == 3) CHECK(g.change({t.p, t.n, v.no}));
            ++tried; changed += picture() != as_designed;
        }
    }
    printf("  %d properties, %d change the picture\n", tried, changed);
    CHECK(changed > tried / 2);
    // The words of the single instruments.
    auto part = [&](const Block<clusters::Data>& b) -> Frame& { d.clear_pages(); d.options(o); return d.add(b, v).fit({10, 10, 780, 460}); };
    namespace P = clusters::parts;
    part(P::ecam_egt1); uint32_t egt = picture();
    v.egt2.set(431); part(P::ecam_egt1).signal(v.egt2); uint32_t egt2 = picture(); CHECK(egt2 != egt);
    part(P::ecam_egt2); CHECK(picture() == egt2);
    part(P::ecam_egt1).warning(900); uint32_t w900 = picture(); CHECK(w900 != egt);
    part(P::ecam_egt1).set(Prop::ZoneFrom, 900); CHECK(picture() == w900);
    part(P::ecam_egt1).range(0, 1200).named("TGT").decimals(1).text(0.8f); CHECK(picture() != egt); CHECK(!has(d.report(), Rule::NoProperty));
    part(P::ecam_epr1).caution(1.5f).warning(1.6f); { static Listing q; q = Listing{}; d.whole().edit(q); int red = 0; for (int k = 0; k < q.size; ++k) red += q.item[k].p == Prop::ZoneColor && q.item[k].v == float(int(Role::Warning)); CHECK(red == 1); }
    part(P::ecam_epr1).set(Prop::Text, "X"); picture(); CHECK(has(d.report(), Rule::NoProperty));
    part(P::ecam_epr1); picture(); CHECK(!has(d.report(), Rule::NoProperty));
    part(P::pack1).set(Prop::Text, "K").set(Prop::Signal, v.volts, 1).set(Prop::Color, Role::Command, 4); picture(); CHECK(!has(d.report(), Rule::NoProperty));
    d.clear_pages(); d.add(EngineDial{v.egt}).fit({0, 0, 400, 400}).set(Prop::High, 1000).set(Prop::Label, "EGT"); uint32_t a = picture();
    d.clear_pages(); d.add(EngineDial{v.egt}.range(0, 1000).named("EGT")).fit({0, 0, 400, 400}); CHECK(picture() == a);
    // Dark border or shadow behind the pointers: visible, both kinds differ, the same as a word and as a property.
    auto shadows = [&](const char* name, auto make) {
        auto shot = [&](auto t) { d.clear_pages(); d.add(t).at({0, 0, 400, 400}); return picture(); };
        uint32_t none = shot(make()), edge = shot(make().shadow()), drop = shot(make().shadow(Shadow::Drop));
        bool good = none != edge && none != drop && edge != drop && shot(make().set(Prop::Shadow, Shadow::Edge)) == edge && shot(make().set(Prop::Shadow, Shadow::Drop)) == drop && shot(make().shadow(Shadow::None)) == none;
        uint32_t way = shot(make().shadow(Shadow::Trail));
        good = good && way != none && way != edge && way != drop && shot(make().set(Prop::Shadow, Shadow::Trail)) == way;
        if (!good) printf("  shadow of %s\n", name);
        CHECK(good); CHECK(!has(d.report(), Rule::NoProperty));
    };
    shadows("round gauge", [&] { return RoundGauge{v.egt}.range(0, 1000).zone(0, 1000, Role::Normal).arrow(Role::Primary, 960); });
    shadows("engine gauge", [&] { return EngineGauge{v.egt}.scale(0, 1000).zone(0, 1000, Role::Normal); });
    shadows("flat gauge", [&] { return FlatGauge{v.egt}.scale(0, 1000).zone(0, 1000, Role::Normal).thick(400); });
    shadows("strip", [&] { return StripGauge{v.egt2}.scale(0, 1000).limit(431, Role::Warning).limit(422, Role::Warning).limit(410, Role::Warning); });      // on limit marks: beside the scale there is nothing to cover
    shadows("strip, arrow", [&] { return StripGauge{v.egt2}.scale(0, 1000).limit(431, Role::Warning).limit(422, Role::Warning).limit(410, Role::Warning).arrow(Role::Advisory); });
    d.options([&] { Options q = o; q.theme = &themes::Classic; return q; }());       // its background is not quite black
    shadows("dial", [&] { return Dial{v.rpm1}.range(0, 100); });
    shadows("linear scale", [&] { return LinearScale{v.rpm1}.range(0, 100); });
    // The area behind the pointer lies on the black dial, not below it.
    d.options(o);
    d.clear_pages(); d.add(RoundGauge{v.egt}.range(0, 1000)).at({0, 0, 400, 400}); uint32_t open = picture();
    d.clear_pages(); d.add(RoundGauge{v.egt}.range(0, 1000).set(Prop::Wedge, true)).at({0, 0, 400, 400}); CHECK(picture() != open);
    // Switches take values, flags take variables.
    part(P::eicas_n1_1).set(Prop::Wedge, false); uint32_t bare = picture(); part(P::eicas_n1_1); CHECK(picture() != bare); CHECK(!has(d.report(), Rule::NoProperty));
    part(P::ram_air).set(Prop::Flag, v.gear, 9); picture(); part(P::ram_air).set(Prop::Flag, true); picture(); CHECK(has(d.report(), Rule::NoProperty));
    // Free proportions: the block fills its rectangle, the lettering keeps its shape.
    part(P::strip_oil_p).at({20, 30, 500, 200}); d.begin();
    { Rect r = d.page(0)[0].bounds; CHECK(r.x == 20 && r.y == 30 && r.w == 500 && absf(float(r.h) - 186) <= 2); }
    part(P::ecam_n1_1).at({20, 30, 500, 200}); d.begin();   // round gauges stay round
    { Rect r = d.page(0)[0].bounds; const PanelDesc& p = P::ecam_n1_1.design; CHECK(absf(r.cx() - 270) <= 1); CHECK(absf(r.cy() - 130) <= 1); CHECK(absf(float(r.w) / float(r.h) - float(p.w) / float(p.h)) < 0.02f); }
    float text = d.page(0)[0].text_px(d.style());
    CHECK(text > 0); CHECK(!has(d.report(), Rule::Overlap));

    // Rolling digits per block: the same picture as with the option for the whole display, and independent of it.
    Options rolling = o; rolling.rolling_digits = true;
    v.tat.set(20.4f); v.fuel_l.set(437.4f); v.utc.set(64680.7f); v.local.set(39480.7f);
    static const Block<clusters::Data>* some[] = {&P::ecam_epr1, &P::ecam_ff, &P::mvp_clocks, &P::strip_oil_p, &P::tank1, &P::b737_n1_1, &P::pfd_speed, &P::permanent_data, &P::eicas_oil_p1};
    for (auto* b : some) {
        part(*b).rolling(); uint32_t own = picture();
        part(*b); d.options(rolling); uint32_t all = picture();
        if (own != all) printf("  rolling differs: %s\n", b->id);
        CHECK(own == all);
        part(*b).rolling(Roll::Off); uint32_t off = picture();
        part(*b).rolling(Roll::Off); d.options(rolling); CHECK(picture() == off); CHECK(off != own); if (off == own) printf("  not rolling: %s\n", b->id);
        part(*b); d.rolling(Roll::Smooth); CHECK(picture() == own);
    }
    // Snap: starts from the old number, rests on the new one exactly like plain digits.
    Signal<Percent> s{{-1000, 100000, 0}};
    static const float pairs[][2] = {{12, 13}, {99, 100}, {100, 99}, {7, 85}, {-5, 5}, {1999, 2000}};
    auto start = [&](Roll r) { d.clear_pages(); d.options(o); d.add(EngineGauge{s}.readout(1, 100, 600, 800, 200)).at({0, 0, 400, 400}).rolling(r); d.begin(); };
    auto at = [&](float x, uint32_t t) { s.set(x); d.render(t); return fb_hash(panel); };
    for (auto& q : pairs) {
        start(Roll::Off); uint32_t from = at(q[0], 1000), to = at(q[1], 3000);
        start(Roll::Snap); CHECK(at(q[0], 1000) == from);
        uint32_t begin = at(q[1], 3000), mid = at(q[1], 3100);
        CHECK(mid != begin && mid != to); CHECK(at(q[1], 3300) == to); CHECK(d.report().violations() == 0 || !has(d.report(), Rule::DigitRate));
    }
}
static void link() {
    Signal<Celsius> t; Signal<Percent> n1; bool gear = false;
    Link<4> l;
    l.add("egt", t).add("n1", n1).add("gear", gear);
    auto send = [&](const char* s) { bool ok = false; for (; *s; ++s) ok = l.feed(*s) || ok; return ok; };
    CHECK(send("egt=640.5 n1=88.25,gear=1\r\n")); CHECK(t.read(0).value == 640.5f); CHECK(n1.read(0).value == 88.25f); CHECK(gear); CHECK(l.lines() == 1); CHECK(l.errors() == 0);
    CHECK(send("egt=-12;gear=0\n")); CHECK(t.read(0).value == -12); CHECK(!gear);
    CHECK(send("egt=-\n")); CHECK(!t.read(0).ok()); CHECK(send("egt=1 other=5\n")); CHECK(l.unknown() == 1);
    static const char* const wrong[] = {"egt=5 n1\n", "egt=5 n1=abc\n", "=5\n", "egt=\n", "egt=5 n1=1x\n", "egt=5*00\n", "egt=5*4\n", "egt=5*zz\n", "   \n"};
    for (auto* w : wrong) { uint32_t before = l.errors(); CHECK(!send(w)); CHECK(l.errors() == before + 1); CHECK(t.read(0).value == 1); }   // nothing of a wrong line counts
    char line[32]; const char* body = "egt=77"; int sum = 0; for (const char* c = body; *c; ++c) sum ^= *c;
    snprintf(line, sizeof line, "%s*%02X\n", body, unsigned(sum)); CHECK(send(line)); CHECK(t.read(0).value == 77);
    for (int i = 0; i < 1000; ++i) l.feed('7'); CHECK(!l.feed('\n')); CHECK(send("egt=3\n")); CHECK(t.read(0).value == 3);
    unsigned r = 1;
    for (int i = 0; i < 200000; ++i) { r = r * 1103515245u + 12345u; l.feed("egt=n1 .-*09AF,\n\0x"[r >> 16 & 15]); }   // noise must not crash
    static clusters::Data v; static Link<clusters::kLinkSize> all; clusters::connect(all, v);
    for (const char* c = "tank_t=12 cg=28.5 armed=1\n"; *c; ++c) all.feed(*c);
    CHECK(v.tank_t.read(0).value == 12); CHECK(v.cg.read(0).value == 28.5f); CHECK(v.armed); CHECK(all.unknown() == 0);
}
static void failure_flags() {   // a dead signal must visibly change the instrument
    clusters::Data v;
    clusters::define_alerts(v.alerts);
    panel.configure(big());
    Options o; o.viewing_mm = 300;
    auto probe = [&](const char* name, auto make, SignalBase& s) {
        static Disp d(panel);
        d.clear_pages(); d.options(o); d.page(0).add(make()); d.begin();
        demo_flight(v, 3); d.render(1000);
        uint32_t good = fb_hash(panel);
        s.invalidate(); d.render(1100);
        bool changed = fb_hash(panel) != good;
        if (!changed) printf("  no failure flag: %s\n", name);
        CHECK(changed);
    };
    Rect r{0, 0, 480, 480};
    probe("dial", [&] { return Dial{v.rpm1}.at(r); }, v.rpm1);
    probe("card", [&] { return Dial{v.hdg}.at(r).moving_card(); }, v.hdg);
    probe("linear", [&] { return LinearScale{v.rpm1}.at(r); }, v.rpm1);
    probe("tape", [&] { return Tape{v.ias}.at(r); }, v.ias);
    probe("counter", [&] { return CounterPointer{v.ias}.at(r); }, v.ias);
    probe("readout", [&] { return Readout{v.ias}.at(r); }, v.ias);
    probe("attitude", [&] { return Attitude{v.pitch, v.roll}.at(r); }, v.roll);
    probe("hsi", [&] { return Hsi{v.hdg}.at(r).course(v.course, v.dev); }, v.dev);
    probe("bars", [&] { return BarChart{}.at(r).bar("A", v.rpm1); }, v.rpm1);
    probe("trend", [&] { return TrendGraph{v.egt}.at(r).scale(0, 1000); }, v.egt);
    probe("hover", [&] { return HoverDisplay{v.vx, v.vy}.at(r); }, v.vy);
    probe("dial drum", [&] { return Dial{v.rpm1}.at(r).drum(Drum{3}); }, v.rpm1);
    probe("tape drum", [&] { return Tape{v.ias}.at(r).drum(Drum{3}.smooth().glass()); }, v.ias);
    probe("engine", [&] { return EngineGauge{v.egt}.at(r).scale(0, 1000).readout(0, 500, 600, 400, 200); }, v.egt);
    probe("engine, no value", [&] { return EngineGauge{v.egt}.at(r).scale(0, 1000); }, v.egt);
    probe("round gauge", [&] { return RoundGauge{v.egt}.at(r).scale(0, 1000); }, v.egt);
    probe("flat gauge", [&] { return FlatGauge{v.oil_p1}.at(r).scale(0, 200); }, v.oil_p1);
    probe("strip", [&] { return StripGauge{v.oil_p1}.at(r).scale(0, 200); }, v.oil_p1);
    probe("sketch", [&] { return Sketch{}.at(r).value(500, 500, v.fob); }, v.fob);
    probe("flaps", [&] { return FlapIndicator{v.slats, v.flaps, v.flap_text}.at(r); }, v.flaps);
    probe("climb", [&] { return VerticalSpeed{v.vs}.at(r); }, v.vs);
    probe("deviation", [&] { return DeviationScale{v.glide}.at(r); }, v.glide);
    probe("compass", [&] { return CompassArc{v.hdg}.at(r); }, v.hdg);
    probe("slip", [&] { return SlipIndicator{v.slip}.at(r); }, v.slip);
}
static void golden(const char* path) {   // image checksums; `tests --update` accepts new pictures
    bool update = path != nullptr;
    FILE* f = fopen("tests/golden.txt", update ? "wb" : "rb");
    if (!f) { printf("no golden.txt, run with --update\n"); ++failed; return; }
    clusters::Data v;
    clusters::define_alerts(v.alerts);
    v.alerts.raise(clusters::ENG_FIRE); v.alerts.raise(clusters::FUEL_LOW);
    int n;
    const clusters::Example* e = clusters::list(n);
    for (int i = 0; i < n; ++i) {
        panel.configure(e[i].design);
        static Disp d(panel);
        d.clear_pages(); d.options(e[i].options); e[i].build(d.whole(), v); d.begin();
        for (int t = 0; t < 5; ++t) { demo_flight(v, float(t)); d.render(uint32_t(t) * 1000); }
        unsigned h = fb_hash(panel) & 0xFFFFFF, want = 0;
        char id[32];
        if (update) { fprintf(f, "%s %06x\n", e[i].id, h); continue; }
        bool ok = fscanf(f, "%31s %x", id, &want) == 2 && !strcmp(id, e[i].id) && want == h;
        if (!ok) printf("  picture changed: %s\n", e[i].id);
        CHECK(ok);
    }
    fclose(f);
}

static void clock_overflow() {   // a 32-bit microsecond clock wraps after 71 minutes; no value may turn stale
    Signal<Percent> v{{0, 100, 200}};
    panel.configure(big());
    static Disp d(panel);
    d.clear_pages(); Options o; o.viewing_mm = 300; d.options(o);
    d.page(0).add(LinearScale{v}.at({0, 0, 480, 480}));
    d.begin(); v.set(50);
    uint32_t t = 0xFFFFFFFFu - 100000;
    d.poll(t); uint32_t h = fb_hash(panel);
    for (int i = 0; i < 6; ++i) { t += 34000; v.set(50); CHECK(d.poll(t)); if (i < 5) CHECK(fb_hash(panel) == h); }
    t += 34000; d.poll(t); CHECK(fb_hash(panel) == h);      // last set() 34 ms ago
    t += 300000; d.poll(t); CHECK(fb_hash(panel) != h);     // now it really is old
}

static void drum_motion() {
    Signal<Feet> v{{-1000, 99999, 0}};
    panel.configure(big());
    static Disp d(panel);
    Options o; o.viewing_mm = 300;
    auto start = [&](Drum k) { d.clear_pages(); d.options(o); d.page(0).add(Readout{v}.at({0, 0, 480, 480}).drum(k)); d.begin(); };
    auto at = [&](float x, uint32_t t) { v.set(x); d.render(t); return fb_hash(panel); };
    auto fresh = [&](Drum k, float x) { start(k); return at(x, 50000); };
    static const float pairs[][2] = {{12, 13}, {19, 20}, {99, 100}, {100, 99}, {1999, 2000}, {7, 0}, {0, 9999}, {-5, -6}, {3, -2}};
    for (auto& q : pairs) {
        uint32_t b = fresh(Drum{4}, q[1]), a = fresh(Drum{4}, q[0]);
        CHECK(at(q[1], 51000) == a);                    // the roll starts from the old picture
        uint32_t m = at(q[1], 51100);
        CHECK(m != a && m != b);                        // on the way
        CHECK(at(q[1], 51250) == b);                    // comes to rest exactly on the new number
    }
    uint32_t a = fresh(Drum{4}, 5);
    at(6, 51000); uint32_t six = at(6, 51300);
    CHECK(six != a); CHECK(at(7, 51400) == six);        // at most two changes per second
    CHECK(at(7, 51510) == six); CHECK(at(7, 51800) != six);
    start(Drum{4}.smooth());                            // follows without steps
    uint32_t h = at(12.0f, 1000);
    CHECK(at(12.3f, 1010) != h); CHECK(at(12.0f, 1020) == h);
    static const float odd[] = {-1000, 99999, 0, 0.4f, 9.99f, 12345.6f};
    for (int step = 1; step <= 50; ++step) for (int p = 1; p <= 7; p += 3) { start(Drum{p, p % 3}.step(step).smooth().glass()); for (float x : odd) at(x, 2000); start(Drum{p}.step(step)); for (float x : odd) at(x, 2000); }
}
static void rolling_digits() {
    Signal<Percent> v{{-1000, 100000, 0}};
    Signal<Degrees> h;
    panel.configure(big());
    static Disp d(panel);
    Options o; o.viewing_mm = 300; o.rolling_digits = true;
    auto start = [&](auto make) { d.clear_pages(); d.options(o); d.page(0).add(make()); d.begin(); };
    auto at = [&](auto& s, float x) { s.set(x); d.render(1000); return fb_hash(panel); };
    Rect r{0, 0, 480, 480};
    // Seamless: no jump at any carry, nor where the sign or the heading wraps.
    auto diff = [&](auto& s, float a, float b) {
        s.set(a); d.render(1000);
        static uint8_t old[480 * 480 * 4]; memcpy(old, panel.rgba(), sizeof old);
        s.set(b); d.render(1000);
        long sum = 0;
        for (size_t i = 0; i < sizeof old; ++i) sum += std::abs(int(old[i]) - int(panel.rgba()[i]));
        return sum;
    };
    start([&] { return Readout{v}.at(r); });
    long jump = diff(v, 55, 58);
    static const float carry[] = {10, 100, 1000, 0, -10};
    for (float x : carry) CHECK(diff(v, x - 0.004f, x + 0.004f) < jump / 3);
    CHECK(at(v, 12.0f) != at(v, 12.3f));
    CHECK(has(d.report(), Rule::DigitRate));             // exact values: outside the norm, and it says so
    start([&] { return Readout{v}.at(r).gross(); }); CHECK(d.report().violations() == 0);
    start([&] { return Hsi{h}.at(r); });
    CHECK(diff(h, 359.998f, 0.002f) < 200000);
    // Switching off restores the normal picture, also for tapes that got a drum of their own.
    auto same = [&](auto make) {
        o.rolling_digits = false; start(make); uint32_t a = at(v, 47.3f);
        o.rolling_digits = true; d.options(o); CHECK(at(v, 47.3f) != a);
        o.rolling_digits = false; d.options(o); CHECK(at(v, 47.3f) == a);
    };
    same([&] { return Tape{v}.at(r); }); same([&] { return CounterPointer{v}.at(r); }); same([&] { return Dial{v}.at(r).readout(); });
    same([&] { return Sketch{}.at(r).value(500, 500, v); }); same([&] { return Table{}.at(r).row("A", v); });
    same([&] { return StripGauge{v}.at(r).scale(0, 100).readout(StripGauge::Value::Below); }); same([&] { return LinearScale{v}.at(r).readout(); });
}
static void keys_and_reasons() {
    int target = 0;
    panel.configure(big());
    static Disp d(panel);
    d.clear_pages(); Options o; o.viewing_mm = 300; d.options(o);
    d.page(0).add(KeyPanel{target}.at({0, 0, 480, 480}).key("A", 0, 0, 400, 400, 0).key("B", 500, 0, 400, 400, 1).key("X", 0, 500, 400, 400));
    d.follow(target);
    CHECK(d.begin());
    CHECK(d.touch(300, 10)); CHECK(target == 1); CHECK(d.touch(10, 300)); CHECK(target == 1); CHECK(!d.touch(470, 470)); CHECK(!d.touch(-5, 900));
    d.render(0); CHECK(d.shown() == 1);
    d.clear_pages(); d.render(10); CHECK(d.shown() == 0);
    Signal<Percent> v; v.set(50);
    auto bad = [&] { d.page(0).add(EngineGauge{v}.at({0, 0, 480, 480}).dial(500, 500, 700).scale(20, 110)); d.begin(); };
    d.waive(Rule::ScaleOrigin, "test"); bad();
    CHECK(d.report().violations() == 0); CHECK(has(d.report(), Rule::DoesNotFit));   // cut off arc is reported
    d.clear_pages(); bad(); CHECK(d.report().violations() == 1);                     // reasons do not leak into the next layout
}

static void drawings() {   // own graphics: every form and motion follows its value, stays in its rectangle and comes to rest
    Signal<Percent> v;
    bool shown = true;
    panel.configure(big());
    static Disp d(panel);
    Options o; o.viewing_mm = 300; d.options(o);
    const Rect r{100, 100, 200, 160};
    auto start = [&](auto shape) { d.clear_pages(); d.page(0).add(shape.at(r)); d.begin(); };
    auto at = [&](float x) { v.set(x); d.render(1000); return fb_hash(panel); };
    auto outside = [&] {
        int n = 0;
        for (int y = 0; y < 480; ++y) for (int x = 0; x < 480; ++x) if (x < r.x || y < r.y || x >= r.right() || y >= r.bottom()) { const uint8_t* p = panel.rgba() + (y * 480 + x) * 4; n += p[0] || p[1] || p[2]; }
        return n;
    };
    d.clear_pages(); d.begin(); d.render(1000);
    const uint32_t empty = fb_hash(panel);
    static const Motion motions[] = {Motion::Up, Motion::Right, Motion::Turn, Motion::Sweep, Motion::MoveY, Motion::MoveX};
    for (Motion m : motions) for (int form = 0; form < 4; ++form) {
        auto put = [&](auto s) { start(s.fill(Role::Normal).line(Role::Primary, 2).size(500, 400).follow(v, 0, 100, m, 0, 200).zone(80, 100, Role::Warning).when(shown)); };
        if (form == 0) put(Shape::rect(300)); else if (form == 1) put(Shape::oval()); else if (form == 2) put(Shape::arc(-90, 90)); else put(PathOf{0, 0, 1000, 500, 0, 1000}.closed());
        shown = true;
        uint32_t a = at(20), b = at(60);
        CHECK(a != empty);
        if (m != Motion::Sweep || form == 2) CHECK(a != b);
        CHECK(at(20) == a);                                       // the way there leaves no traces
        CHECK(at(90) != b);                                       // colour of the zone
        if (m != Motion::Turn) CHECK(outside() == 0);
        shown = false; CHECK(at(20) == empty);
        shown = true; CHECK(at(20) == a);
    }
    static const float odd[] = {-1e9f, 1e9f, NAN, INFINITY, 0};
    for (float x : odd) { start(PathOf{-3000, 4000, 1000, 500, 0, 1000}.closed().smooth().arrow().fill(Role::Normal).follow(v, 0, 0, Motion::Turn)); at(x); }
    CHECK(true);
}
static void taken_apart() {   // the elements of a block, placed one by one, make up the block
    static clusters::Data v;
    clusters::define_alerts(v.alerts);
    int n;
    const clusters::Example* e = clusters::list(n);
    for (int i = 0; i < n; ++i) {
        if (strcmp(e[i].id, "mvp")) continue;
        panel.configure(e[i].design);
        static Disp d(panel);
        const Block<clusters::Data> block{e[i].id, e[i].build, e[i].design, e[i].options};
        d.clear_pages(); d.options(e[i].options); d.add(block, v); d.begin();
        demo_flight(v, 3); d.render(1000);
        CHECK(fb_hash(panel) != 0);
        d.clear_pages(); d.add(only(block, 0), v); CHECK(d.begin());
        d.render(2000); uint32_t one = fb_hash(panel);
        d.clear_pages(); d.add(only(block, 1), v); CHECK(d.begin());
        d.render(3000); CHECK(fb_hash(panel) != one);
        d.clear_pages(); d.add(only(block, 200), v); d.begin(); d.render(4000);   // no such element: nothing drawn, no crash
    }
}

static void looks() {   // surfaces, trail and small letters
    CHECK(Canvas::text_width("~FUEL", 20) == Canvas::text_width("fuel", 20)); CHECK(Canvas::text_width("~fuel", 20) < Canvas::text_width("fuel", 20));
    static Signal<Percent> v{{-1000, 1000, 0}};
    v.set(75);
    panel.configure(big());
    static Display<480 * 2 * 16, 8192> d(panel);
    static Display<480 * 2 * 7, 8192> thin(panel);      // other strips: the pattern must not depend on them
    auto light = [](int x, int y) { const uint8_t* p = panel.rgba() + (y * 480 + x) * 4; return p[0] + p[1] + p[2]; };
    for (const Theme* t : {&themes::GeneralAviation, &themes::MonoGreen}) for (int kind = 0; kind < 5; ++kind) {
        uint32_t sum[2];
        for (int k = 0; k < 2; ++k) {
            DisplayBase& e = k ? static_cast<DisplayBase&>(thin) : d;
            Options o; o.viewing_mm = 300; o.theme = t;
            e.clear_pages(); e.options(o);
            if (kind == 0) e.add(Shape::rect(200).fill(Role::Shade).finish(Finish::Metal)).at({20, 20, 440, 440});
            else if (kind == 1) e.add(Shape::rect(200).fill(Role::Key).finish(Finish::Key)).at({20, 20, 440, 440});
            else if (kind == 2) e.add(RoundGauge{v}.range(0, 100).shadow(Shadow::Trail)).at({20, 20, 440, 380});
            else if (kind == 3) e.add(FlatGauge{v}.scale(0, 100).shadow(Shadow::Trail)).at({20, 20, 440, 100});
            else e.add(Symbol{}.at({20, 20, 440, 440}).fill(0, 0, 1000, 1000, Role::Shade).finish(Finish::Metal).rounded(20));
            e.begin(); e.refresh(); e.render(1000);
            sum[k] = fb_hash(panel);
        }
        CHECK(sum[0] == sum[1]);
        if (t->single_hue) continue;
        if (kind == 1) { CHECK(light(240, 26) > light(240, 100)); CHECK(light(240, 100) > light(240, 400)); CHECK(light(240, 400) == 0); }
        if (kind == 0) { int lo = 999, hi = 0; for (int y = 100; y < 300; ++y) { lo = min(lo, light(240, y)); hi = max(hi, light(240, y)); } CHECK(hi > lo); CHECK(hi - lo < 90); }
    }
    // The trail lies behind the pointer, not in front of it, and is stronger close to it: ring in the middle of the track.
    auto ring = [&](float deg) { Vec p = polar({240, 240}, 170, deg); return light(ifloor(p.x), ifloor(p.y)); };
    Options o; o.viewing_mm = 300; o.theme = &themes::GeneralAviation;
    for (float value : {75.0f, 25.0f}) {
        v.set(value);
        d.clear_pages(); d.options(o);
        d.add(EngineGauge{v}.dial(500, 500, 450).arc(270, 450).scale(0, 100).arrow().shadow(Shadow::Trail)).at({20, 20, 440, 440});
        d.begin(); d.render(1000);
        float a = 270 + value * 1.8f;
        CHECK(ring(a - 14) > ring(a - 35)); CHECK(ring(a - 35) > 0); CHECK(ring(a + 14) == 0); CHECK(ring(260) == 0);
    }
}

static void flat_fields() {   // lettering shrinks in both directions and never leaves its field
    static Alerts a;
    a.define(1, Level::Warning, "ENG FIRE"); a.define(2, Level::Caution, "FUEL LOW"); a.define(3, Level::Advisory, "AUTOPILOT"); a.define(4, Level::Caution, "GEN OFF");
    a.raise(1); a.raise(2); a.raise(3);
    static int key = 0;
    panel.configure(big());
    static Disp d(panel);
    auto lit = [](int y) { int n = 0; for (int x = 0; x < 480; ++x) { const uint8_t* p = panel.rgba() + (y * 480 + x) * 4; n += p[0] > 40 || p[1] > 40 || p[2] > 40; } return n; };
    for (int h = 24; h <= 200; h += 8) for (int kind = 0; kind < 5; ++kind) {
        d.clear_pages(); Options o; o.viewing_mm = 500; d.options(o);
        const Rect r{20, 100, 440, h};
        if (kind == 0) d.page(0).add(AlertPanel{a}.columns(2).at(r));
        else if (kind == 1) d.page(0).add(AlertField{a, 2}.at(r));
        else if (kind == 2) d.page(0).add(MasterLight{a, Level::Caution}.at(r));
        else if (kind == 3) d.page(0).add(KeySymbol{"FUEL\nPUMP", key, 1}.at(r));
        else d.page(0).add(TextField{"FUEL"}.framed().at(r));
        d.begin(); d.render(1000);
        CHECK(lit(99) == 0); CHECK(lit(100 + h) == 0);
        if (kind == 0) CHECK(lit(100 + h / 2) == 0);      // the gap between the rows
    }
}

static void moved_digits() {   // digits of round gauges: place, size and frame, for every way of counting
    static Signal<Percent> v{{-1000000, 1000000, 0}};
    static Signal<Degrees> h{{0, 360, 0}};
    panel.configure(big());
    static Disp d(panel);
    const Rect r{60, 60, 360, 360};
    auto shot = [&](auto g, Roll roll, bool quiet = false) {
        Options o; o.viewing_mm = 300;
        d.clear_pages(); d.options(o);
        d.page(0).add(g.at(r).rolling(roll));
        d.begin(); v.set(73); h.set(73); d.render(100000); d.render(200000);
        if (!quiet) for (int y = 0, stray = 0; y < 480; ++y) for (int x = 0; x < 480; ++x) if (x < r.x || y < r.y || x >= r.right() || y >= r.bottom()) { const uint8_t* p = panel.rgba() + (y * 480 + x) * 4; if (p[0] | p[1] | p[2]) { if (!stray++) CHECK(!"drawn outside of the instrument"); } }
        return fb_hash(panel);
    };
    auto all = [&](const char* name, auto make, bool frame_first) {
        for (Roll roll : {Roll::Off, Roll::Snap, Roll::Smooth}) {
            uint32_t plain = shot(make(), roll);
            auto fails = [&](const char* what) { printf("  %s, roll %d: %s\n", name, int(roll), what); return false; };
            CHECK(shot(make().digits(0, 0, 0), roll) == plain || fails("digits(0, 0) moves something"));
            CHECK(shot(make().digits(20, 0), roll) != plain || fails("x"));
            CHECK(shot(make().digits(0, -20), roll) != plain || fails("y"));
            CHECK(shot(make().digits(0, 0, 50), roll) != plain || fails("larger"));
            CHECK(shot(make().digits(0, 0, -50), roll) != plain || fails("smaller"));
            uint32_t none = shot(make().digits(0, 0, -100), roll);
            CHECK(none != plain || fails("not hidden"));
            CHECK(none == shot(make().digits(33, 12, -100), roll) || fails("hidden digits leave something behind"));
            CHECK(shot(make().set(Prop::NumberX, 20).set(Prop::NumberY, -10).set(Prop::NumberSize, 30), roll) == shot(make().digits(20, -10, 30), roll) || fails("properties"));
            uint32_t on = shot(make().framed(), roll), off = shot(make().framed(false), roll);
            CHECK(on != off || fails("frame"));
            CHECK((frame_first ? on : off) == plain || fails("frame by design"));
            CHECK(shot(make().set(Prop::Framed, !frame_first), roll) == (frame_first ? off : on) || fails("frame as property"));
            CHECK(shot(make().digits(1000, -1000, 1000), roll) == shot(make().digits(100, -100, 100), roll) || fails("limits"));
            // Whatever the user does, the frame rate and the digits survive: extreme values in all combinations.
            for (float x : {-100.0f, 37.0f, 100.0f}) for (float y : {-100.0f, 100.0f}) for (float k : {-94.0f, 100.0f}) shot(make().digits(x, y, k).framed(x > 0), roll);
        }
    };
    all("Dial", [] { return Dial{v}.scale(0, 100).readout().named("RPM"); }, false);
    all("Dial +/-", [] { return Dial{v}.scale(-100, 100).readout(); }, false);
    all("Dial, turns", [] { return Dial{v}.revolution(1000).readout(); }, false);
    all("Dial, azimuth", [] { return Dial{h}.azimuth().readout(); }, false);
    all("Dial, card", [] { return Dial{h}.moving_card().readout(); }, false);
    all("Dial, drum", [] { return Dial{v}.scale(0, 100).drum(Drum{3}); }, true);
    all("Dial, glass drum", [] { return Dial{v}.scale(0, 100).drum(Drum{3}.glass().smooth()); }, true);
    all("ArcScale", [] { return ArcScale{v}.scale(0, 100).readout().named("N1"); }, false);
    all("EngineGauge", [] { return EngineGauge{v}.scale(0, 100).readout(0, 500, 600, 400, 200); }, true);
    all("EngineDial", [] { return EngineDial{v}.range(0, 100).named("EGT"); }, true);
    all("EngineDial, drum", [] { return EngineDial{v}.range(0, 100).drum(Drum{3, 1}.bare()); }, true);
    all("CounterPointer", [] { return CounterPointer{v}.revolution(100); }, false);
    all("CounterPointer, drum", [] { return CounterPointer{v}.revolution(100).drum(Drum{3}.glass()); }, true);
    all("Hsi", [] { return Hsi{h}; }, true);
    // The other number blocks: only the frame.
    auto frame = [&](const char* name, auto make, bool by_design) {
        for (Roll roll : {Roll::Off, Roll::Snap, Roll::Smooth}) {
            uint32_t plain = shot(make(), roll), other = shot(make().set(Prop::Framed, !by_design), roll);
            CHECK(plain != other || (printf("  %s, roll %d\n", name, int(roll)), false));
            CHECK(shot(make().set(Prop::Framed, by_design), roll) == plain);
            CHECK(shot(make().framed(!by_design), roll) == other || (printf("  %s, roll %d: framed()\n", name, int(roll)), name[0] == 'R'));   // a drum readout has two frames
        }
    };
    frame("Tape", [] { return Tape{v}.window(100); }, true);
    frame("Tape, horizontal", [] { return Tape{v}.horizontal().window(100); }, true);
    frame("Tape, heading", [] { return Tape{h}.heading(); }, true);
    frame("Tape, drum", [] { return Tape{v}.window(100).drum(Drum{3}.glass().smooth()); }, true);
    frame("LinearScale", [] { return LinearScale{v}.scale(0, 100).readout(); }, false);
    frame("LinearScale, horizontal", [] { return LinearScale{v}.horizontal().scale(0, 100).readout(); }, false);
    frame("StripGauge below", [] { return StripGauge{v}.scale(0, 100).readout(StripGauge::Value::Below); }, false);
    frame("StripGauge left", [] { return StripGauge{v}.scale(0, 100).readout(StripGauge::Value::Left); }, true);
    frame("StripGauge right", [] { return StripGauge{v}.scale(0, 100).readout(StripGauge::Value::Right); }, true);
    frame("Readout", [] { return Readout{v}; }, false);
    frame("Readout, drum", [] { return Readout{v}.style(Digit::Drum); }, true);
    frame("Readout, own drum", [] { return Readout{v}.drum(Drum{4}.glass()); }, true);
    frame("ValueField", [] { return ValueField{"EGT", v, 4, 0, Role::Normal, true}; }, true);
    auto boxed = [](bool on) { Symbol y; y.box(0, 0, 1000, 1000).value(900, 500, v); return y.set(Prop::Framed, on); };
    CHECK(shot(boxed(true), Roll::Off) != shot(boxed(false), Roll::Off));
    // Too small digits, or sizes that can hardly be told apart, are reported.
    shot(Dial{v}.scale(0, 100).readout().digits(0, 0, -70), Roll::Off); CHECK(has(d.report(), Rule::TextHeight));
    shot(Dial{v}.scale(0, 100).readout().digits(0, 0, 20), Roll::Off); CHECK(has(d.report(), Rule::SizeRatio));
    shot(Dial{v}.scale(0, 100).readout().digits(10, 10, 60), Roll::Off); CHECK(!has(d.report(), Rule::SizeRatio) && !has(d.report(), Rule::TextHeight));
}

static void transparent_black() {   // Options::clear_black: black covers nothing, inside of an instrument it still does
    static Signal<Degrees> pitch{{-90, 90, 0}}, bank{{-180, 180, 0}};
    pitch.set(5); bank.set(10);
    static Signal<Percent> v{{0, 100, 0}};
    static Signal<Knots> w{{0, 400, 0}};
    for (PixelFormat f : {PixelFormat::RGB565, PixelFormat::RGB666, PixelFormat::RGB332, PixelFormat::Gray4, PixelFormat::Gray2, PixelFormat::Mono1}) {
        PanelDesc p = big(); p.format = f;
        panel.configure(p);
        static Display<480 * 3 * 16, 65536> d(panel);
        static uint8_t bar[480 * 480], tape[480 * 480], both[480 * 480];
        const Rect stripe{100, 200, 280, 40}, box{180, 60, 120, 360};
        auto shot = [&](bool clear, bool a, bool b, uint8_t* out) {
            Options o; o.viewing_mm = 400; o.clear_black = clear;
            d.clear_pages(); d.options(o);
            if (a) d.page(0).add(Shape::rect().fill(Role::Primary).no_line().at(stripe));
            if (b) d.page(0).add(Tape{w}.window(100).at(box));
            d.begin(); w.set(200); v.set(50); d.render(100000); d.render(200000);
            for (int i = 0; i < 480 * 480; ++i) out[i] = max(panel.rgba()[i * 4], max(panel.rgba()[i * 4 + 1], panel.rgba()[i * 4 + 2]));
        };
        shot(true, true, false, bar);
        CHECK(d.stats().behind == 0);                      // nothing overlaps: no RAM taken
        shot(true, false, true, tape);
        shot(true, true, true, both);
        CHECK(d.stats().behind > 0);
        CHECK(!has(d.report(), Rule::Capacity));
        int hidden = 0, lost = 0, other = 0;
        for (int i = 0; i < 480 * 480; ++i) {
            if (!tape[i] && both[i] != bar[i]) ++hidden;   // where the tape is black, the bar shows through
            if (!bar[i] && both[i] != tape[i]) ++lost;     // beside the bar the tape is as before, its window included
        }
        CHECK(hidden == 0); CHECK(lost == 0);
        shot(false, true, true, bar);
        for (int i = 0; i < 480 * 480; ++i) other += bar[i] != both[i];
        CHECK(other > 0 && d.stats().behind == 0);         // switched off: the black window covers the bar
    }
    // The number block of a round gauge covers neither scale nor pointer: whatever is lit without it stays lit.
    panel.configure(big());
    static Display<480 * 3 * 16, 65536> g(panel);
    static uint8_t bare[480 * 480];
    auto see = [&](auto make, const char* name) {
        for (Roll roll : {Roll::Off, Roll::Snap, Roll::Smooth}) for (bool framed : {false, true}) for (bool clear : {true, false}) {
            int covered = 0;
            for (float size : {-100.0f, 60.0f}) {
                Options q; q.viewing_mm = 400; q.clear_black = clear;
                g.clear_pages(); g.options(q);
                g.page(0).add(make().digits(0, 0, size).framed(framed).at({40, 40, 400, 400}).rolling(roll));
                g.page(0).add(make().digits(0, 0, size).framed(framed).at({40, 40, 400, 400}).rolling(roll));
                g.begin(); v.set(73); pitch.set(73); g.render(100000); g.render(200000);
                for (int i = 0; i < 480 * 480; ++i) {
                    uint8_t m = panel.rgba()[i * 4 + 1];
                    if (size < 0) bare[i] = m; else covered += bare[i] > 100 && m < 30;
                }
            }
            CHECK(!clear || covered == 0 || (printf("  %s, roll %d, framed %d: %d pixels covered\n", name, int(roll), framed, covered), false));
        }
    };
    see([] { return Dial{v}.scale(0, 100).readout(); }, "Dial");
    see([] { return Dial{v}.revolution(100).readout(); }, "Dial, turns");
    see([] { return Dial{v}.scale(0, 100).drum(Drum{3}); }, "Dial, drum");
    see([] { return Dial{v}.scale(0, 100).drum(Drum{3}.glass().smooth()); }, "Dial, glass drum");
    see([] { return ArcScale{v}.scale(0, 100).readout(); }, "ArcScale");
    see([] { return EngineDial{v}.range(0, 100); }, "EngineDial");
    see([] { return EngineDial{v}.range(0, 100).drum(Drum{3, 1}); }, "EngineDial, drum");
    see([] { return CounterPointer{v}.revolution(100); }, "CounterPointer");
    see([] { return CounterPointer{v}.revolution(100).drum(Drum{3}.glass()); }, "CounterPointer, drum");
    see([] { return Hsi{pitch}; }, "Hsi");
    // Without room for the copy black covers, and the report says so.
    panel.configure(big());
    static Display<480 * 2 * 16, 4096> small(panel);
    Options o; o.clear_black = true;
    small.options(o);
    small.page(0).add(Shape::rect().at({0, 0, 200, 200})); small.page(0).add(Readout{v}.at({50, 50, 100, 60}));
    small.begin(); small.render(1000);
    CHECK(has(small.report(), Rule::Capacity));
    // Larger than the display and partly outside, in every direction: no crash, and what is inside is drawn.
    static Disp d(panel);
    for (float zoom : {2.0f, 6.0f, 20.0f}) for (float x : {-3000.0f, -300.0f, 0.0f, 400.0f}) for (float y : {-3000.0f, -300.0f, 0.0f, 400.0f}) {
        o.viewing_mm = 400;
        d.clear_pages(); d.options(o);
        d.page(0).add(EngineDial{v}.range(0, 100).named("EGT").place(x, y, zoom));
        d.page(0).add(Attitude{pitch, bank}.place(y, x, zoom)); d.page(0).add(Dial{v}.readout().place(x, y, zoom)); d.page(0).add(Tape{w}.place(x, y, zoom));
        d.page(0).add(Readout{w}.style(Digit::Drum).place(x, y, zoom)); d.page(0).add(Shape::rect(300).fill(Role::Shade).place(x, y, zoom)); d.page(0).add(Shape::oval().place(x, y, zoom));
        d.begin(); w.set(200); v.set(50); d.render(100000); d.render(200000);
        if (x == 0 && y == 0) { int lit = 0; for (int i = 0; i < 480 * 480 * 4; i += 4) lit += panel.rgba()[i + 1] > 60; CHECK(lit > 500); }
    }
}

int main(int argc, char** argv) {
    looks(); flat_fields(); moved_digits(); transparent_black();
    drawings(); taken_apart();
    drum_motion(); rolling_digits(); keys_and_reasons();
    clock_overflow(); numbers(); signals(); alerts(); rules(); single_parts(); settings(); link(); rendering(); blocks(); failure_flags();
    golden(argc > 1 && !strcmp(argv[1], "--update") ? argv[1] : nullptr);
    printf("%d checks, %d failed\n", total, failed);
    return failed ? 1 : 0;
}
