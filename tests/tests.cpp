// Self-contained checks: numbers, signals, alerts, norm rules, rendering invariants, image checksums.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

#include "../emulator/wasm/virtual_panel.hpp"
#include <rmui/clusters.hpp>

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

int main(int argc, char** argv) {
    drum_motion(); rolling_digits(); keys_and_reasons();
    clock_overflow(); numbers(); signals(); alerts(); rules(); rendering(); blocks(); failure_flags();
    golden(argc > 1 && !strcmp(argv[1], "--update") ? argv[1] : nullptr);
    printf("%d checks, %d failed\n", total, failed);
    return failed ? 1 : 0;
}
