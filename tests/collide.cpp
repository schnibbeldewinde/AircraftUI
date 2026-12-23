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
    printf("%d collisions\n", bad);
    return bad != 0;
}
