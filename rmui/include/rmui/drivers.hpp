// Panel drivers. They speak to any board through the small Io interface below.
//
//   Display (draws strips) > Panel (knows the controller) > Io (knows the board: pins, SPI, DMA)
//
// Wrong picture on real hardware? Usual causes, most frequent first:
//   nothing at all    supply, backlight, D/C or RESET swapped, clock too high for the wires
//   colours inverted  command 0x21 / 0x20 in the script; red and blue swapped: bit 0x08 of `madctl`
//   mirrored, turned  `madctl` (register 0x36): 0x80 = rows, 0x40 = columns reversed, 0x20 = rows and columns exchanged
//   shifted, noisy edge   x_offset and y_offset: the glass is smaller than the memory of the controller
// Checked against simulated controllers (tests/drivers.cpp), NOT yet against real panels:
// initialisation values follow data sheets and common open drivers and may need tuning per module.
#pragma once
#include "display.hpp"

namespace rmui {

// What a board has to provide. Everything runs in the thread that calls render().
class Io {
public:
    virtual void reset(bool active) = 0;                                   // drives the RESET line
    virtual void delay_ms(uint32_t ms) = 0;
    virtual void command(uint8_t cmd, const uint8_t* args, size_t n) = 0;  // blocking
    // Command followed by many data bytes. May return early (DMA); data stays valid until wait() returned.
    virtual void pixels(uint8_t cmd, const uint8_t* data, size_t n) = 0;
    virtual void wait() {}
    virtual void wait_te() {}                                              // next tearing-effect pulse, with a timeout
protected:
    ~Io() = default;
};

// Initialisation script, kept in flash: command, number of arguments, arguments ... ; kDelay, ms ; kEnd.
namespace init {
constexpr uint8_t kDelay = 0xF8, kEnd = 0xF9;   // not used as commands by the supported controllers

inline constexpr uint8_t st7789[] = {0x01, 0, kDelay, 150, 0x11, 0, kDelay, 120, 0x3A, 1, 0x55, 0x21, 0, 0x13, 0, 0x35, 1, 0x00, 0x29, 0, kDelay, 20, kEnd};
inline constexpr uint8_t st7796[] = {0x01, 0, kDelay, 150, 0x11, 0, kDelay, 120, 0xF0, 1, 0xC3, 0xF0, 1, 0x96, 0x3A, 1, 0x55, 0xB4, 1, 0x01, 0xB6, 3, 0x80, 0x02, 0x3B,
    0xE8, 8, 0x40, 0x8A, 0x00, 0x00, 0x29, 0x19, 0xA5, 0x33, 0xC1, 1, 0x06, 0xC2, 1, 0xA7, 0xC5, 1, 0x18, 0xF0, 1, 0x3C, 0xF0, 1, 0x69, 0x35, 1, 0x00, 0x29, 0, kDelay, 20, kEnd};
inline constexpr uint8_t ili9341[] = {0x01, 0, kDelay, 150, 0xCF, 3, 0x00, 0xC1, 0x30, 0xED, 4, 0x64, 0x03, 0x12, 0x81, 0xE8, 3, 0x85, 0x00, 0x78, 0xCB, 5, 0x39, 0x2C, 0x00, 0x34, 0x02,
    0xF7, 1, 0x20, 0xEA, 2, 0x00, 0x00, 0xC0, 1, 0x23, 0xC1, 1, 0x10, 0xC5, 2, 0x3E, 0x28, 0xC7, 1, 0x86, 0x3A, 1, 0x55, 0xB1, 2, 0x00, 0x18, 0xB6, 3, 0x08, 0x82, 0x27,
    0x35, 1, 0x00, 0x11, 0, kDelay, 120, 0x29, 0, kDelay, 20, kEnd};
inline constexpr uint8_t ili9488[] = {0x01, 0, kDelay, 150, 0xC0, 2, 0x17, 0x15, 0xC1, 1, 0x41, 0xC5, 3, 0x00, 0x12, 0x80, 0xB0, 1, 0x00, 0xB1, 1, 0xA0, 0xB4, 1, 0x02, 0xB6, 3, 0x02, 0x02, 0x3B,
    0xB7, 1, 0xC6, 0xF7, 4, 0xA9, 0x51, 0x2C, 0x82, 0x35, 1, 0x00, 0x11, 0, kDelay, 120, 0x29, 0, kDelay, 20, kEnd};   // 0x3A is added by the driver
inline constexpr uint8_t gc9a01[] = {0xEF, 0, 0xEB, 1, 0x14, 0xFE, 0, 0xEF, 0, 0xEB, 1, 0x14, 0x84, 1, 0x40, 0x85, 1, 0xFF, 0x86, 1, 0xFF, 0x87, 1, 0xFF, 0x88, 1, 0x0A, 0x89, 1, 0x21, 0x8A, 1, 0x00, 0x8B, 1, 0x80,
    0x8C, 1, 0x01, 0x8D, 1, 0x01, 0x8E, 1, 0xFF, 0x8F, 1, 0xFF, 0xB6, 2, 0x00, 0x00, 0x3A, 1, 0x55, 0x90, 4, 0x08, 0x08, 0x08, 0x08, 0xBD, 1, 0x06, 0xBC, 1, 0x00, 0xFF, 3, 0x60, 0x01, 0x04,
    0xC3, 1, 0x13, 0xC4, 1, 0x13, 0xC9, 1, 0x22, 0xBE, 1, 0x11, 0xE1, 2, 0x10, 0x0E, 0xDF, 3, 0x21, 0x0C, 0x02, 0xF0, 6, 0x45, 0x09, 0x08, 0x08, 0x26, 0x2A, 0xF1, 6, 0x43, 0x70, 0x72, 0x36, 0x37, 0x6F,
    0xF2, 6, 0x45, 0x09, 0x08, 0x08, 0x26, 0x2A, 0xF3, 6, 0x43, 0x70, 0x72, 0x36, 0x37, 0x6F, 0xED, 2, 0x1B, 0x0B, 0xAE, 1, 0x77, 0xCD, 1, 0x63, 0x70, 9, 0x07, 0x07, 0x04, 0x0E, 0x0F, 0x09, 0x07, 0x08, 0x03,
    0xE8, 1, 0x34, 0x62, 12, 0x18, 0x0D, 0x71, 0xED, 0x70, 0x70, 0x18, 0x0F, 0x71, 0xEF, 0x70, 0x70, 0x63, 12, 0x18, 0x11, 0x71, 0xF1, 0x70, 0x70, 0x18, 0x13, 0x71, 0xF3, 0x70, 0x70,
    0x64, 7, 0x28, 0x29, 0xF1, 0x01, 0xF1, 0x00, 0x07, 0x66, 10, 0x3C, 0x00, 0xCD, 0x67, 0x45, 0x45, 0x10, 0x00, 0x00, 0x00, 0x67, 10, 0x00, 0x3C, 0x00, 0x00, 0x00, 0x01, 0x54, 0x10, 0x32, 0x98,
    0x74, 7, 0x10, 0x85, 0x80, 0x00, 0x00, 0x4E, 0x00, 0x98, 2, 0x3E, 0x07, 0x35, 1, 0x00, 0x21, 0, 0x11, 0, kDelay, 120, 0x29, 0, kDelay, 20, kEnd};
inline constexpr uint8_t co5300[] = {0xFE, 1, 0x00, 0xC4, 1, 0x80, 0x3A, 1, 0x55, 0x35, 1, 0x00, 0x53, 1, 0x20, 0x51, 1, 0xFF, 0x63, 1, 0xFF, 0x11, 0, kDelay, 120, 0x29, 0, kDelay, 20, kEnd};
// 800x480 glass behind an SSD1963 with a 10 MHz crystal; timing of the usual 7" panel.
inline constexpr uint8_t ssd1963_800x480[] = {0xE2, 3, 0x23, 0x02, 0x54, 0xE0, 1, 0x01, kDelay, 10, 0xE0, 1, 0x03, kDelay, 10, 0x01, 0, kDelay, 100, 0xE6, 3, 0x03, 0xFF, 0xFF,
    0xB0, 7, 0x24, 0x00, 0x03, 0x1F, 0x01, 0xDF, 0x00, 0xB4, 8, 0x03, 0xA0, 0x00, 0x2E, 0x30, 0x00, 0x0F, 0x00, 0xB6, 7, 0x02, 0x0D, 0x00, 0x10, 0x10, 0x00, 0x08,
    0xF0, 1, 0x03, 0x35, 1, 0x00, 0x29, 0, 0xBE, 6, 0x06, 0xF0, 0x01, 0xF0, 0x00, 0x00, kDelay, 20, kEnd};

inline constexpr uint8_t ssd1306[] = {0xAE, 0, 0xD5, 1, 0x80, 0xA8, 1, 0x3F, 0xD3, 1, 0x00, 0x40, 0, 0x8D, 1, 0x14, 0x20, 1, 0x00, 0xA1, 0, 0xC8, 0, 0xDA, 1, 0x12, 0x81, 1, 0xCF, 0xD9, 1, 0xF1, 0xDB, 1, 0x40, 0xA4, 0, 0xA6, 0, 0xAF, 0, kEnd};
inline constexpr uint8_t ssd1306_32[] = {0xAE, 0, 0xD5, 1, 0x80, 0xA8, 1, 0x1F, 0xD3, 1, 0x00, 0x40, 0, 0x8D, 1, 0x14, 0x20, 1, 0x00, 0xA1, 0, 0xC8, 0, 0xDA, 1, 0x02, 0x81, 1, 0x8F, 0xD9, 1, 0xF1, 0xDB, 1, 0x40, 0xA4, 0, 0xA6, 0, 0xAF, 0, kEnd};
inline constexpr uint8_t ssd1309[] = {0xAE, 0, 0xD5, 1, 0xA0, 0xA8, 1, 0x3F, 0xD3, 1, 0x00, 0x40, 0, 0x20, 1, 0x00, 0xA1, 0, 0xC8, 0, 0xDA, 1, 0x12, 0x81, 1, 0xDF, 0xD9, 1, 0x82, 0xDB, 1, 0x34, 0xA4, 0, 0xA6, 0, 0xAF, 0, kEnd};
inline constexpr uint8_t sh1106[] = {0xAE, 0, 0xD5, 1, 0x80, 0xA8, 1, 0x3F, 0xD3, 1, 0x00, 0x40, 0, 0xAD, 1, 0x8B, 0xA1, 0, 0xC8, 0, 0xDA, 1, 0x12, 0x81, 1, 0x80, 0xD9, 1, 0x22, 0xDB, 1, 0x35, 0xA4, 0, 0xA6, 0, 0xAF, 0, kEnd};
inline constexpr uint8_t st7565[] = {0xE2, 0, kDelay, 10, 0xA3, 0, 0xA0, 0, 0xC8, 0, 0x40, 0, 0x2F, 0, kDelay, 50, 0x26, 0, 0x81, 1, 0x18, 0xA4, 0, 0xA6, 0, 0xAF, 0, kEnd};
inline constexpr uint8_t ssd1322[] = {0xFD, 1, 0x12, 0xAE, 0, 0xB3, 1, 0x91, 0xCA, 1, 0x3F, 0xA2, 1, 0x00, 0xA1, 1, 0x00, 0xA0, 2, 0x14, 0x11, 0xB5, 1, 0x00, 0xAB, 1, 0x01, 0xB4, 2, 0xA0, 0xFD, 0xC1, 1, 0x9F, 0xC7, 1, 0x0F, 0xB9, 0,
    0xB1, 1, 0xE2, 0xD1, 2, 0x82, 0x20, 0xBB, 1, 0x1F, 0xB6, 1, 0x08, 0xBE, 1, 0x07, 0xA6, 0, 0xA9, 0, 0xAF, 0, kEnd};
inline constexpr uint8_t ssd1327[] = {0xFD, 1, 0x12, 0xAE, 0, 0x81, 1, 0x80, 0xA0, 1, 0x51, 0xA1, 1, 0x00, 0xA2, 1, 0x00, 0xA4, 0, 0xA8, 1, 0x7F, 0xB1, 1, 0xF1, 0xB3, 1, 0x00, 0xAB, 1, 0x01, 0xB6, 1, 0x0F, 0xBE, 1, 0x0F, 0xBC, 1, 0x08, 0xD5, 1, 0x62, 0xB9, 0, 0xAF, 0, kEnd};
}  // namespace init

class PanelBase : public Panel {
public:
    const PanelDesc& desc() const override { return d_; }
    void begin_frame() override { if (d_.te) io_.wait_te(); }
    void wait() override { io_.wait(); }
protected:
    PanelBase(Io& io, const PanelDesc& d) : io_(io), d_(d) {}
    // 10 ms low, then the time the controllers need before they accept the first command.
    void hard_reset() { io_.reset(true); io_.delay_ms(10); io_.reset(false); io_.delay_ms(120); }
    void run(const uint8_t* s) {   // plays an initialisation script
        while (*s != init::kEnd) {
            if (*s == init::kDelay) { io_.delay_ms(s[1]); s += 2; continue; }
            io_.command(s[0], s + 2, s[1]);
            s += 2 + s[1];
        }
    }
    void cmd(uint8_t c) { io_.command(c, nullptr, 0); }
    void cmd2(uint8_t c, uint8_t a, uint8_t b) { uint8_t v[2] = {a, b}; io_.command(c, v, 2); }
    Io& io_;
    PanelDesc d_;
};

// Colour controllers with the MIPI DCS command set (0x2A, 0x2B, 0x2C).
class MipiPanel final : public PanelBase {
public:
    // madctl: rotation and colour order (register 0x36). offset: first visible column/row in the controller's memory.
    MipiPanel(Io& io, const PanelDesc& d, const uint8_t* script, uint8_t madctl, int x_offset = 0, int y_offset = 0)
        : PanelBase(io, d), s_(script), mad_(madctl), ox_(x_offset), oy_(y_offset) {}
    // Blocks for about half a second. Once per start, or again after a disturbance; then call display.refresh().
    void begin() {
        hard_reset();
        run(s_);
        uint8_t f = d_.format == PixelFormat::RGB666 ? 0x66 : 0x55;
        if (s_ != init::ssd1963_800x480) io_.command(0x3A, &f, 1);
        io_.command(0x36, &mad_, 1);
    }
    // One strip: choose the rectangle (0x2A columns, 0x2B rows), then send its pixels (0x2C). Returns while DMA still sends.
    void write(int y, int rows, const uint8_t* p, size_t n) override {
        io_.wait();
        window(0x2A, ox_, d_.w);
        window(0x2B, oy_ + y, rows);
        io_.pixels(0x2C, p, n);
    }
private:
    void window(uint8_t c, int from, int count) {   // first and last index, high byte first
        int to = from + count - 1;
        uint8_t v[4] = {uint8_t(from >> 8), uint8_t(from), uint8_t(to >> 8), uint8_t(to)};
        io_.command(c, v, 4);
    }
    const uint8_t* s_;
    uint8_t mad_;
    int ox_, oy_;
};

// 1 bit per pixel in pages of eight rows: SSD1306, SSD1309 (window commands), SH1106, ST7565 (page commands).
class PagePanel final : public PanelBase {
public:
    enum class Addressing : uint8_t { Window, PageByPage };
    PagePanel(Io& io, const PanelDesc& d, const uint8_t* script, Addressing a, int column_offset = 0) : PanelBase(io, d), s_(script), a_(a), off_(column_offset) {
        d_.page_layout = true;
        d_.format = PixelFormat::Mono1;
    }
    void begin() { hard_reset(); run(s_); }
    // The controllers need a data write without a command byte: command 0x00 is not sent (see kDataOnly).
    static constexpr uint8_t kDataOnly = 0x00;
    void write(int y, int rows, const uint8_t* p, size_t n) override {
        int first = y / 8, pages = (rows + 7) / 8;
        io_.wait();
        if (a_ == Addressing::Window) {
            cmd2(0x21, uint8_t(off_), uint8_t(off_ + d_.w - 1));
            cmd2(0x22, uint8_t(first), uint8_t(first + pages - 1));
            io_.pixels(kDataOnly, p, n);
            return;
        }
        for (int i = 0; i < pages; ++i) {
            io_.wait();                                  // page number, then column in two halves
            cmd(uint8_t(0xB0 + first + i)); cmd(uint8_t(0x10 | off_ >> 4)); cmd(uint8_t(off_ & 15));
            io_.pixels(kDataOnly, p + i * d_.w, size_t(d_.w));
        }
    }
private:
    const uint8_t* s_;
    Addressing a_;
    int off_;
};

// 16 grey levels: SSD1322 (columns of four pixels, write command 0x5C) and SSD1327 (columns of two pixels).
class GrayPanel final : public PanelBase {
public:
    enum class Chip : uint8_t { Ssd1322, Ssd1327 };
    GrayPanel(Io& io, const PanelDesc& d, Chip c) : PanelBase(io, d), c_(c) { d_.format = PixelFormat::Gray4; }
    void begin() { hard_reset(); run(c_ == Chip::Ssd1322 ? init::ssd1322 : init::ssd1327); }
    void write(int y, int rows, const uint8_t* p, size_t n) override {
        io_.wait();
        int per = c_ == Chip::Ssd1322 ? 4 : 2, off = c_ == Chip::Ssd1322 ? (480 - d_.w) / 8 : 0;   // glass sits centred in 480 columns
        cmd2(0x15, uint8_t(off), uint8_t(off + d_.w / per - 1));
        cmd2(0x75, uint8_t(y), uint8_t(y + rows - 1));
        io_.pixels(c_ == Chip::Ssd1322 ? 0x5C : PagePanel::kDataOnly, p, n);
    }
private:
    Chip c_;
};

// ---- Ready-made panels: pass the Io of your board and the bus clock ---------------------------
namespace panels {
inline PanelDesc describe(int w, int h, float mm_w, float mm_h, Bus bus, bool te, PixelFormat f = PixelFormat::RGB565, bool round = false) {
    PanelDesc d;
    d.w = w; d.h = h; d.mm_w = mm_w; d.mm_h = mm_h; d.bus = bus; d.te = te; d.format = f; d.round = round;
    return d;
}
inline MipiPanel st7789_320x240(Io& io, Bus b, bool te) { return {io, describe(320, 240, 48.96f, 36.72f, b, te), init::st7789, 0x60}; }
inline MipiPanel st7789_240x240(Io& io, Bus b, bool te) { return {io, describe(240, 240, 23.4f, 23.4f, b, te), init::st7789, 0x00}; }
inline MipiPanel ili9341_320x240(Io& io, Bus b, bool te) { return {io, describe(320, 240, 57.6f, 43.2f, b, te), init::ili9341, 0x28}; }
inline MipiPanel st7796_480x320(Io& io, Bus b, bool te) { return {io, describe(480, 320, 83.52f, 55.68f, b, te), init::st7796, 0x28}; }
inline MipiPanel ili9488_480x320(Io& io, Bus b, bool te) {   // over SPI this chip only takes 18 bit
    return {io, describe(480, 320, 73.44f, 48.96f, b, te, b.kind == BusKind::Spi ? PixelFormat::RGB666 : PixelFormat::RGB565), init::ili9488, 0x28};
}
inline MipiPanel gc9a01_240(Io& io, Bus b, bool te) { return {io, describe(240, 240, 32.4f, 32.4f, b, te, PixelFormat::RGB565, true), init::gc9a01, 0x48}; }
inline MipiPanel co5300_466(Io& io, Bus b, bool te) { return {io, describe(466, 466, 36.35f, 36.35f, b, te, PixelFormat::RGB565, true), init::co5300, 0x00, 6}; }
inline MipiPanel ssd1963_800x480(Io& io, Bus b, bool te) { return {io, describe(800, 480, 154.1f, 85.9f, b, te), init::ssd1963_800x480, 0x00}; }
inline PagePanel ssd1306_128x64(Io& io, Bus b) { return {io, describe(128, 64, 21.7f, 10.9f, b, false, PixelFormat::Mono1), init::ssd1306, PagePanel::Addressing::Window}; }
inline PagePanel ssd1306_128x32(Io& io, Bus b) { return {io, describe(128, 32, 22.4f, 5.6f, b, false, PixelFormat::Mono1), init::ssd1306_32, PagePanel::Addressing::Window}; }
inline PagePanel ssd1309_128x64(Io& io, Bus b) { return {io, describe(128, 64, 55.0f, 27.5f, b, false, PixelFormat::Mono1), init::ssd1309, PagePanel::Addressing::Window}; }
inline PagePanel sh1106_128x64(Io& io, Bus b) { return {io, describe(128, 64, 29.4f, 14.7f, b, false, PixelFormat::Mono1), init::sh1106, PagePanel::Addressing::PageByPage, 2}; }
inline PagePanel st7565_128x64(Io& io, Bus b) { return {io, describe(128, 64, 55.0f, 27.5f, b, false, PixelFormat::Mono1), init::st7565, PagePanel::Addressing::PageByPage}; }
inline GrayPanel ssd1322_256x64(Io& io, Bus b) { return {io, describe(256, 64, 79.1f, 19.3f, b, false, PixelFormat::Gray4), GrayPanel::Chip::Ssd1322}; }
inline GrayPanel ssd1327_128x128(Io& io, Bus b) { return {io, describe(128, 128, 26.9f, 26.9f, b, false, PixelFormat::Gray4), GrayPanel::Chip::Ssd1327}; }
}  // namespace panels

}  // namespace rmui
