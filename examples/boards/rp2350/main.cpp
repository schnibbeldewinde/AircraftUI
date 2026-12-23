// RP2350 with ST7789 320x240 (SPI) and SSD1306 128x64 (I2C). Not yet run on a board.
// Core 1 draws, core 0 is free for your sensors. Values may also come over USB, see rmui/link.hpp.
#include <cstdio>

#include "pico/multicore.h"
#include "pico/stdlib.h"
#include <rmui/rmui.hpp>
#include <rmui/ports/rp2350.hpp>

#include <rmui/clusters.hpp>
#include <rmui/clusters_link.hpp>

using namespace rmui;

static clusters::Data data;
static const DisplayBase* measured = nullptr;

static Options options(const Theme& theme, float viewing_mm) {
    Options o;
    o.theme = &theme;
    o.viewing_mm = viewing_mm;
    return o;
}

static void draw() {   // core 1: everything that touches the displays
    static rp2350::SpiIo spi(spi0, {.sck = 18, .mosi = 19, .cs = 17, .dc = 20, .rst = 22, .te = 21});
    static auto tft = panels::st7789_320x240(spi, spi.bus(), true);
    static rp2350::I2cIo i2c(i2c0, 4, 5);
    static auto oled = panels::ssd1306_128x64(i2c, i2c.bus());
    tft.begin();
    oled.begin();

    static Display<320 * 2 * 16, 8192> main_display(tft, options(themes::Airliner, 300));
    static Display<128 * 8, 2048> small_display(oled, options(themes::MonoGreen, 300));
    // Two ready-made gauges, one of them with other settings, and a horizon below.
    main_display.add(clusters::parts::ecam_n1_1, data).fit({0, 0, 160, 100});
    main_display.add(clusters::parts::ecam_egt1, data).fit({160, 0, 160, 100}).range(0, 1200).warning(950).rolling(Roll::Snap);
    main_display.add(Attitude{data.pitch, data.roll}.slip(data.slip)).at({0, 104, 320, 136});
    clusters::mono.build(small_display.whole(), data);
    main_display.clock(rp2350::micros);

    DisplayGroup cockpit{main_display, small_display};
    cockpit.begin();
    const Report& r = main_display.report();
    for (int i = 0; i < r.size(); ++i) printf("%s: %s (%.1f / %.1f)\n", info(r[i].rule).id, info(r[i].rule).text, double(r[i].measured), double(r[i].limit));
    measured = &main_display;
    for (;;) cockpit.poll(rp2350::micros());
}

int main() {
    stdio_init_all();
    clusters::define_alerts(data.alerts);
    multicore_launch_core1(draw);

    static Link<clusters::kLinkSize> link;    // "egt=640 n2_1=88.5" over USB
    clusters::connect(link, data);
    uint32_t last = 0, heard = 0;
    for (;;) {
        for (int c; (c = getchar_timeout_us(0)) != PICO_ERROR_TIMEOUT;) if (link.feed(char(c))) heard = rp2350::micros() | 1;
        uint32_t now = rp2350::micros();
        if (heard && now - heard > 2000000) heard = 0;
        if (!heard) {                         // nobody sends: simulated values; put your sensors here
            float t = float(now) * 1e-6f;
            data.pitch.set(8 * sin_deg(t * 30));
            data.roll.set(35 * sin_deg(t * 20));
            data.slip.set(0.3f * sin_deg(t * 45));
            data.rpm1.set(80 + 15 * sin_deg(t * 25));
            data.egt.set(700 + 200 * sin_deg(t * 10));
        }
        if (measured && now - last > 2000000) {   // the measurement the emulator cannot provide
            last = now;
            const Stats& s = measured->stats();
            printf("frame %lu us, waiting for bus %lu us, missed %lu\n", (unsigned long)s.frame_us, (unsigned long)s.wait_us, (unsigned long)s.missed);
        }
        sleep_ms(5);
    }
}
