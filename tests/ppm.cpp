// Host tool: renders every example to a PPM file through the real panel byte format.
// usage: ppm <outdir> [seconds] [roll] [parts]   (roll 0 or 1; parts = the single airliner instruments)
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "../emulator/wasm/virtual_panel.hpp"
#include <rmui/clusters.hpp>

using namespace rmui;
using Disp = Display<800 * 2 * 16, 65536>;
static Disp* disp;

int main(int argc, char** argv) {
    std::string dir = argc > 1 ? argv[1] : ".";
    float sec = argc > 2 ? float(atof(argv[2])) : 3;
    bool roll = argc > 3 && argv[3][0] != '0';
    int n;
    const clusters::Example* e = argc > 4 ? clusters::parts::list(n) : clusters::list(n);
    static VirtualPanel panel;
    static clusters::Data data;
    clusters::define_alerts(data.alerts);
    data.alerts.raise(clusters::ENG_FIRE);
    data.alerts.raise(clusters::FUEL_LOW);
    data.alerts.raise(clusters::AUTOPILOT);
    for (int i = 0; i < n; ++i) {
        panel.configure(e[i].design);
        Options o = e[i].options;
        o.rolling_digits = roll;
        disp = new Disp(panel, o);
        e[i].build((*disp).whole(), data);
        if (!disp->begin()) { printf("%s: begin failed\n", e[i].id); continue; }
        for (float t = 0; t < sec; t += 0.1f) { demo_flight(data, t); disp->render(uint32_t(t * 1000)); }
        FILE* f = fopen((dir + "/" + e[i].id + ".ppm").c_str(), "wb");
        fprintf(f, "P6\n%d %d\n255\n", e[i].design.w, e[i].design.h);
        for (int k = 0; k < e[i].design.w * e[i].design.h; ++k) fwrite(panel.rgba() + k * 4, 1, 3, f);
        fclose(f);
        const Report& r = disp->report();
        printf("%-11s findings %d, violations %d, arena %u, strips %u/%u\n", e[i].id, r.size(), r.violations(), unsigned(disp->stats().arena_used), unsigned(disp->stats().strips_sent), unsigned(disp->stats().strips));
        for (int k = 0; k < r.size(); ++k) if (!r[k].waived) printf("   #%d %-8s %.1f / %.1f  %s\n", r[k].instrument, info(r[k].rule).id, double(r[k].measured), double(r[k].limit), info(r[k].rule).text);
        delete disp;
    }
}
