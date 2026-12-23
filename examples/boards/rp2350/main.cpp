// RP2350 with ST7789 320x240 (SPI) and SSD1306 128x64 (I2C). Not yet run on a board.
#include <cstdio>

#include "pico/stdlib.h"
#include <rmui/rmui.hpp>
#include <rmui/ports/rp2350.hpp>

#include <rmui/clusters.hpp>

using namespace rmui;

static clusters::Data data;

static Options options(const Theme& theme, float viewing_mm) {
    Options o;
    o.theme = &theme;
    o.viewing_mm = viewing_mm;
    return o;
}

int main() {
    stdio_init_all();
    static rp2350::SpiIo spi(spi0, {.sck = 18, .mosi = 19, .cs = 17, .dc = 20, .rst = 22, .te = 21});
    static auto tft = panels::st7789_320x240(spi, spi.bus(), true);
    static rp2350::I2cIo i2c(i2c0, 4, 5);
    static auto oled = panels::ssd1306_128x64(i2c, i2c.bus());
    tft.begin();
    oled.begin();

    static Display<320 * 2 * 16, 8192> main_display(tft, options(themes::ColorMfd, 300));
    static Display<128 * 8, 2048> small_display(oled, options(themes::MonoGreen, 300));
    clusters::define_alerts(data.alerts);
    clusters::horizon.build(main_display.whole(), data);
    clusters::mono.build(small_display.whole(), data);
    main_display.clock(rp2350::micros);

    DisplayGroup cockpit{main_display, small_display};
    cockpit.begin();
    const Report& r = main_display.report();
    for (int i = 0; i < r.size(); ++i) printf("%s: %s (%.1f / %.1f)\n", info(r[i].rule).id, info(r[i].rule).text, double(r[i].measured), double(r[i].limit));

    uint32_t last = 0;
    for (;;) {
        uint32_t now = rp2350::micros();
        float t = float(now) * 1e-6f;
        data.pitch.set(8 * sin_deg(t * 30));      // replace by your own variables
        data.roll.set(35 * sin_deg(t * 20));
        data.slip.set(0.3f * sin_deg(t * 45));
        data.rpm1.set(80 + 15 * sin_deg(t * 25));
        cockpit.poll(now);
        if (now - last > 2000000) {               // the measurement the emulator cannot provide
            last = now;
            const Stats& s = main_display.stats();
            printf("frame %lu us, waiting for bus %lu us, missed %lu\n", (unsigned long)s.frame_us, (unsigned long)s.wait_us, (unsigned long)s.missed);
        }
    }
}
