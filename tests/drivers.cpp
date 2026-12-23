// Drivers against simulated controllers: every byte a driver sends is decoded like the chip would do it,
// and the result must equal the picture of the virtual panel.
#include <cstdio>
#include <cstring>
#include <vector>

#include <rmui/drivers.hpp>

#include "../emulator/wasm/virtual_panel.hpp"
#include <rmui/clusters.hpp>

using namespace rmui;
static int failed = 0, total = 0;
#define CHECK(c) do { ++total; if (!(c)) { ++failed; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)

enum class Chip { Mipi, Window, Page, S1322, S1327 };
struct Sim final : Io {   // controller memory of 1024 x 800 bytes-per-cell
    Chip chip;
    std::vector<uint8_t> ram = std::vector<uint8_t>(1024 * 800 * 3);
    int x0 = 0, x1 = 0, y0 = 0, y1 = 0, page = 0, col = 0, bpp = 2;
    bool on = false, in_reset = false, was_reset = false, awake = false;
    const uint8_t* pend = nullptr;       // emulates DMA: data is read only at wait()
    size_t pend_n = 0;
    uint8_t pend_c = 0;
    int bad = 0;
    explicit Sim(Chip c) : chip(c) {}
    void reset(bool a) override { in_reset = a; was_reset = true; }
    void delay_ms(uint32_t) override {}
    void command(uint8_t c, const uint8_t* a, size_t n) override {
        if (in_reset || pend) ++bad;
        auto w16 = [&](int i) { return a[i] << 8 | a[i + 1]; };
        if (chip == Chip::Mipi) {
            if (c == 0x2A && n == 4) { x0 = w16(0); x1 = w16(2); }
            if (c == 0x2B && n == 4) { y0 = w16(0); y1 = w16(2); }
            if (c == 0x3A && n == 1) bpp = a[0] == 0x66 ? 3 : 2;
            if (c == 0x29) on = true;
        } else if (chip == Chip::Window) {
            if (c == 0x21 && n == 2) { x0 = a[0]; x1 = a[1]; }
            if (c == 0x22 && n == 2) { y0 = a[0]; y1 = a[1]; }
            if (c == 0xAF) on = true;
        } else if (chip == Chip::Page) {
            if ((c & 0xF0) == 0xB0) page = c & 15;
            if ((c & 0xF0) == 0x10) col = (col & 15) | (c & 15) << 4;
            if ((c & 0xF0) == 0x00) col = (col & 0xF0) | c;
            if (c == 0xAF) on = true;
        } else {
            if (c == 0x15 && n == 2) { x0 = a[0]; x1 = a[1]; }
            if (c == 0x75 && n == 2) { y0 = a[0]; y1 = a[1]; }
            if (c == 0xAF) on = true;
        }
    }
    void pixels(uint8_t c, const uint8_t* d, size_t n) override { if (pend) ++bad; pend = d; pend_n = n; pend_c = c; }
    void wait() override {
        if (!pend) return;
        const uint8_t* d = pend;
        size_t n = pend_n;
        pend = nullptr;
        if (chip == Chip::Mipi) {
            if (pend_c != 0x2C || n != size_t((x1 - x0 + 1) * (y1 - y0 + 1) * bpp)) ++bad;
            size_t i = 0;
            for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) for (int b = 0; b < bpp && i < n; ++b) ram[size_t((y * 1024 + x) * 3 + b)] = d[i++];
        } else if (chip == Chip::Window) {
            if (n != size_t((x1 - x0 + 1) * (y1 - y0 + 1))) ++bad;
            size_t i = 0;
            for (int p = y0; p <= y1; ++p) for (int x = x0; x <= x1 && i < n; ++x) ram[size_t(p * 1024 + x)] = d[i++];
        } else if (chip == Chip::Page) {
            for (size_t i = 0; i < n; ++i) ram[size_t(page) * 1024 + size_t(col) + i] = d[i];
        } else {
            int per = chip == Chip::S1322 ? 2 : 1;   // bytes per column address
            if (n != size_t((x1 - x0 + 1) * per * (y1 - y0 + 1)) || pend_c != (chip == Chip::S1322 ? 0x5C : 0)) ++bad;
            size_t i = 0;
            for (int y = y0; y <= y1; ++y) for (int x = x0 * per; x < (x1 + 1) * per && i < n; ++x) ram[size_t(y * 1024 + x)] = d[i++];
        }
    }
};

// Reads the controller memory back in the panel format and lets the virtual panel decode it.
static bool same(Sim& s, const PanelDesc& d, int ox, VirtualPanel& want) {
    static VirtualPanel got;
    got.configure(d);
    int bpr = (d.w * bits_per_pixel(d.format) + 7) / 8;
    std::vector<uint8_t> row(4096);
    if (d.page_layout) { for (int p = 0; p < d.h / 8; ++p) got.write(p * 8, 8, &s.ram[size_t(p * 1024 + ox)], size_t(d.w)); }
    else for (int y = 0; y < d.h; ++y) {
        if (s.chip == Chip::Mipi) for (int x = 0; x < d.w; ++x) for (int b = 0; b < s.bpp; ++b) row[size_t(x * s.bpp + b)] = s.ram[size_t((y * 1024 + x + ox) * 3 + b)];
        else for (int i = 0; i < bpr; ++i) row[size_t(i)] = s.ram[size_t(y * 1024 + ox + i)];
        got.write(y, 1, row.data(), size_t(bpr));
    }
    return !memcmp(got.rgba(), want.rgba(), size_t(d.w * d.h * 4));
}

template <class P> static void run(const char* name, Sim& sim, P panel, int ox) {
    static clusters::Data data;
    static VirtualPanel ref;
    ref.configure(panel.desc());
    static Display<1024 * 3 * 8, 24576> a(ref);
    a.clear_pages();
    auto* b = new Display<1024 * 3 * 8, 24576>(panel);
    Options o; o.viewing_mm = 250; o.context = Context::Ground;
    a.options(o); b->options(o);
    clusters::horizon.build(a.whole(), data); clusters::horizon.build((*b).whole(), data);
    panel.begin();
    CHECK(sim.on); CHECK(sim.was_reset); CHECK(!sim.in_reset);
    CHECK(a.begin()); CHECK(b->begin());
    a.refresh();
    for (int t = 0; t < 4; ++t) { demo_flight(data, float(t)); a.render(uint32_t(t) * 33); b->render(uint32_t(t) * 33); }
    panel.wait();
    bool ok = same(sim, panel.desc(), ox, ref);
    printf("%-18s %s\n", name, ok && !sim.bad ? "ok" : "WRONG");
    CHECK(ok); CHECK(sim.bad == 0);
    delete b;
}

int main() {
    Bus spi{BusKind::Spi, 40000000}, par{BusKind::Parallel8, 20000000};
    { Sim s(Chip::Mipi); run("ST7789 320x240", s, panels::st7789_320x240(s, spi, true), 0); }
    { Sim s(Chip::Mipi); run("ST7789 240x240", s, panels::st7789_240x240(s, spi, true), 0); }
    { Sim s(Chip::Mipi); run("ILI9341", s, panels::ili9341_320x240(s, spi, true), 0); }
    { Sim s(Chip::Mipi); run("ST7796", s, panels::st7796_480x320(s, spi, true), 0); }
    { Sim s(Chip::Mipi); run("ILI9488 SPI", s, panels::ili9488_480x320(s, spi, true), 0); }
    { Sim s(Chip::Mipi); run("ILI9488 parallel", s, panels::ili9488_480x320(s, par, true), 0); }
    { Sim s(Chip::Mipi); run("GC9A01", s, panels::gc9a01_240(s, spi, true), 0); }
    { Sim s(Chip::Mipi); run("CO5300", s, panels::co5300_466(s, {BusKind::Qspi, 75000000}, true), 6); }
    { Sim s(Chip::Mipi); run("SSD1963", s, panels::ssd1963_800x480(s, par, true), 0); }
    { Sim s(Chip::Window); run("SSD1306 128x64", s, panels::ssd1306_128x64(s, spi), 0); }
    { Sim s(Chip::Window); run("SSD1306 128x32", s, panels::ssd1306_128x32(s, spi), 0); }
    { Sim s(Chip::Window); run("SSD1309", s, panels::ssd1309_128x64(s, spi), 0); }
    { Sim s(Chip::Page); run("SH1106", s, panels::sh1106_128x64(s, spi), 2); }
    { Sim s(Chip::Page); run("ST7565", s, panels::st7565_128x64(s, spi), 0); }
    { Sim s(Chip::S1322); run("SSD1322", s, panels::ssd1322_256x64(s, spi), 56); }
    { Sim s(Chip::S1327); run("SSD1327", s, panels::ssd1327_128x128(s, spi), 0); }
    printf("%d checks, %d failed\n", total, failed);
    return failed != 0;
}
