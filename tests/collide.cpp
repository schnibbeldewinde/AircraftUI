// Host tool: finds rolling digits whose windows touch other graphics or each other.
// Build with -DRMUI_TRACE_NUMBERS: draw_number() then reports its windows instead of drawing.
#include <cstdio>
#include <cstring>
#include <vector>

#include "../emulator/wasm/virtual_panel.hpp"
#include <rmui/clusters.hpp>

using namespace rmui;
static std::vector<Rect> found;
namespace rmui {
void trace_number(Rect r, Canvas&) {
    for (auto& q : found) if (!memcmp(&q, &r, sizeof r)) return;
    found.push_back(r);
}
}

int main() {
    int n, bad = 0;
    static VirtualPanel panel;
    static clusters::Data data;
    clusters::define_alerts(data.alerts);
    for (int set = 0; set < 2; ++set) {
    const clusters::Example* e = set ? clusters::parts::list(n) : clusters::list(n);
    for (int i = 0; i < n - !set; ++i) {   // the last example is wrong on purpose
        panel.configure(e[i].design);
        Options o = e[i].options;
        o.rolling_digits = true;
        static Display<1024 * 480 * 2, 24576> d(panel);   // whole picture in few strips
        for (int page = 0; page < 6; ++page) {
            int hits = 0;
            for (int t = 0; t < 40; ++t) {
                d.clear_pages(); d.options(o); e[i].build(d.whole(), data); d.begin(); d.show(page);
                found.clear();
                demo_flight(data, float(t) * 0.73f);
                d.render(uint32_t(t * 730));
                const PanelDesc& p = panel.desc();
                auto lit = [&](int x, int y) { const uint8_t* a = panel.rgba() + (y * p.w + x) * 4; return a[0] > 40 || a[1] > 40 || a[2] > 40; };
                for (size_t k = 0; k < found.size(); ++k) {
                    Rect r = found[k];
                    int c = 0;
                    if (r.x < 0 || r.y < 0 || r.right() > p.w || r.bottom() > p.h) c = 9999;
                    else for (int y = r.y; y < r.bottom(); ++y) for (int x = r.x; x < r.right(); ++x) c += lit(x, y);
                    for (size_t m = 0; m < k; ++m) {
                        Rect q = found[m];
                        if (min(q.right(), r.right()) - max(q.x, r.x) > 1 && min(q.bottom(), r.bottom()) > max(q.y, r.y)) c += 1000;
                    }
                    if (c && hits < 12) { printf("%-11s page %d t %d  %d,%d %dx%d  %d\n", e[i].id, page, t, r.x, r.y, r.w, r.h, c); ++hits; ++bad; }
                }
                if (hits) break;
            }
        }
    }
    }
    // Frames that grow with their number: any value, number of digits and size of type keeps clear of the frame and of the scale.
    static Signal<Percent> v{{-1000000, 1000000, 0}};
    PanelDesc big; big.w = 480; big.h = 480; big.mm_w = 80; big.mm_h = 80; big.format = PixelFormat::RGB565;
    panel.configure(big);
    static Display<1024 * 480 * 2, 24576> d(panel);
    static const float tops[] = {9, 100, 1000, 99999};
    for (int kind = 0; kind < 6; ++kind) for (float top : tops) for (int dec = 0; dec < 3; ++dec) for (int size = 0; size < 3; ++size) {
        Options o; o.viewing_mm = 300; o.rolling_digits = true;
        float text = 0.8f + 0.5f * float(size);
        d.clear_pages(); d.options(o);
        auto put = [&](auto g) { d.page(0).add(g.text(text).set(Prop::Decimals, dec)); };
        const Rect r{40, 40, 400, 400};
        if (kind == 0) put(EngineGauge{v}.scale(0, top).readout(0, 500, 600, 400, 200).at(r));
        else if (kind == 1) put(ValueField{"EGT", v, top < 100 ? 1 : top < 1000 ? 3 : top < 9999 ? 4 : 5, dec, Role::Normal, true}.at({40, 200, 400, 60}));
        else if (kind == 2) put(Readout{v}.places(top < 9999 ? 4 : 5).at(r));
        else if (kind == 3) put(Dial{v}.scale(0, top).readout().at(r));
        else if (kind == 4) put(StripGauge{v}.scale(0, top).readout(StripGauge::Value::Below).at({180, 40, 120, 400}));
        else put(LinearScale{v}.scale(0, top).readout().at(r));
        d.begin();
        static const float parts[] = {0, 0.1234f, 0.5f, 0.87f, 0.99999f, 1};
        int hits = 0;
        for (float k : parts) {
            found.clear(); v.set(top * k); d.render(1000);
            for (size_t m = 0; m < found.size(); ++m) {
                Rect q = found[m];
                int c = 0;
                if (q.x < 0 || q.y < 0 || q.right() > 480 || q.bottom() > 480) c = 9999;
                else for (int y = q.y; y < q.bottom(); ++y) for (int x = q.x; x < q.right(); ++x) { const uint8_t* a = panel.rgba() + (y * 480 + x) * 4; c += a[0] > 40 || a[1] > 40 || a[2] > 40; }
                if (c && !hits++) { printf("frame: kind %d, 0 to %g, %d decimals, text %.1f, value %g  %d,%d %dx%d  %d\n", kind, double(top), dec, double(text), double(top * k), q.x, q.y, q.w, q.h, c); ++bad; }
            }
        }
    }
    // Digits moved and resized by the user: nothing runs through them, and they stay inside their instrument.
    static Signal<Degrees> hdg{{0, 360, 0}};
    static const float spots[][3] = {{0, 0, 40}, {0, 0, 100}, {0, 0, -40}, {30, -20, 0}, {-30, 25, 60}, {100, 100, 0}, {-100, -100, 50}, {0, -28, 80}, {-100, 100, 100}, {12, 3, -60}};
    for (int kind = 0; kind < 12; ++kind) for (auto& q : spots) for (int framed = 0; framed < 2; ++framed) for (int place = 0; place < 2; ++place) {
        Options o; o.viewing_mm = 300; o.rolling_digits = true;
        d.clear_pages(); d.options(o);
        const Rect r = place ? Rect{100, 60, 220, 300} : Rect{40, 40, 400, 400};
        auto put = [&](auto g) { d.page(0).add(g.at(r).digits(q[0], q[1], q[2]).framed(framed)); };
        switch (kind) {
            case 0: put(EngineGauge{v}.scale(0, 1000).readout(0, 500, 600, 400, 200)); break;
            case 1: put(EngineDial{v}.range(0, 1000).named("EGT")); break;
            case 2: put(Dial{v}.scale(0, 1000).readout().named("RPM")); break;
            case 3: put(Dial{v}.scale(0, 1000).readout()); break;
            case 4: put(Dial{v}.scale(-1000, 1000).readout().named("VS")); break;
            case 5: put(Dial{v}.revolution(1000).second_pointer(10000).readout()); break;
            case 6: put(ArcScale{v}.scale(0, 1000).readout().named("N1")); break;
            case 7: put(CounterPointer{v}.revolution(1000).thousands()); break;
            case 8: put(Hsi{hdg}); break;
            case 9: put(Dial{hdg}.azimuth().readout()); break;
            case 10: put(Dial{hdg}.moving_card().readout()); break;
            default: put(EngineDial{v}.range(0, 10).drum(Drum{2, 1}.bare())); break;
        }
        d.begin();
        static const float parts[] = {0, 0.1234f, 0.5f, 0.87f, 0.99999f, 1};
        int hits = 0;
        for (float k : parts) {
            found.clear(); v.set((kind == 11 ? 10 : 1000) * k); hdg.set(360 * k); d.render(1000);
            for (size_t m = 0; m < found.size(); ++m) {
                Rect a = found[m];
                int c = 0;
                if (a.x < r.x - 1 || a.y < r.y - 1 || a.right() > r.right() + 1 || a.bottom() > r.bottom() + 1) c = 9999;
                else for (int y = a.y; y < a.bottom(); ++y) for (int x = a.x; x < a.right(); ++x) { const uint8_t* p = panel.rgba() + (y * 480 + x) * 4; c += p[0] > 40 || p[1] > 40 || p[2] > 40; }
                if (c && !hits++) { printf("moved: kind %d at %g %g %g, framed %d, place %d, value part %g  %d,%d %dx%d  %d\n", kind, double(q[0]), double(q[1]), double(q[2]), framed, place, double(k), a.x, a.y, a.w, a.h, c); ++bad; }
            }
            if (found.empty() && !hits++) { printf("moved: kind %d shows no digits\n", kind); ++bad; }
        }
    }
    printf("%d collisions\n", bad);
    return bad != 0;
}
