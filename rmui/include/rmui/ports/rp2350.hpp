// Port for the RP2350 (also RP2040) with the Pico SDK 2.x: SPI with DMA, I2C, clock, second core.
//
// CMake: target_link_libraries(... rmui pico_stdlib pico_multicore hardware_spi hardware_i2c hardware_dma hardware_clocks)
//
// Typical start, see examples/boards/rp2350/main.cpp:
//     rp2350::tune_spi_clock(62'500'000);   // first line of main()
//     stdio_init_all();
//     rp2350::run_on_core1(draw);           // draw(): creates SpiIo, panel and Display, then polls for ever
//
// Rules on two cores:
//   - Everything that touches a display runs on ONE core: Io, panel, Display. The other core only calls Signal::set() and Alerts.
//   - Whoever writes to the flash while the program runs has to stop the drawing core meanwhile (flash_safe_execute in the SDK),
//     because its code is read from that same flash.
//
// The names and behaviour used here were compared with the source of the SDK. Not yet compiled with the SDK, not yet run on a board.
#pragma once
#include <cstdio>

#include "../drivers.hpp"
#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/i2c.h"
#include "hardware/spi.h"
#include "pico/multicore.h"
#include "pico/time.h"

namespace rmui::rp2350 {

// Time for Display::poll() and Display::clock(). Wraps after 71 minutes; the library copes with that.
inline uint32_t micros() { return time_us_32(); }

// ---- Clock -----------------------------------------------------------------------------------------

// The SPI block divides its input clock by an even number, so only few rates exist. This is the highest one not above `hz`.
constexpr uint32_t spi_rate(uint32_t input_hz, uint32_t hz) {
    uint32_t divider = hz ? (input_hz + hz - 1) / hz : 254;   // rounded up: never faster than wanted
    divider += divider & 1;
    return input_hz / (divider < 2 ? 2 : divider);
}

// Makes a fast display clock reachable. Call it first in main(), before stdio_init_all() and before any SPI, I2C or UART is set up.
//
// Out of the box the RP2350 runs at 150 MHz: a request for 62.5 MHz ends at 150 / 4 = 37.5 MHz, because 150 / 2 = 75 MHz would be too fast.
// At 125 MHz the same request gives exactly 62.5 MHz. The CPU gets 17 % slower, the bus 67 % faster.
// Nothing changes if the present clock is about as good, for example for 40 MHz. Returns the rate the display will get.
inline uint32_t tune_spi_clock(uint32_t hz) {
    constexpr uint32_t kSys = 125'000'000;
    uint32_t now = spi_rate(clock_get_hz(clk_peri), hz), tuned = spi_rate(kSys, hz);
    if (tuned / 5 <= now / 4) return now;                      // less than a quarter faster: not worth it
    set_sys_clock_khz(kSys / 1000, true);
    // The SDK parks the peripheral clock at 48 MHz whenever the system clock changes. Tie it to the system clock again.
    clock_configure(clk_peri, 0, CLOCKS_CLK_PERI_CTRL_AUXSRC_VALUE_CLK_SYS, kSys, kSys);
    return tuned;
}

// ---- Second core -----------------------------------------------------------------------------------

// Starts `entry` on core 1 with a stack that is large enough. Do NOT use multicore_launch_core1() for drawing:
// its stack has 2 KB, a frame needs about 3.5 KB and building a large page up to 8 KB (measured with tools/stack.py).
template <size_t StackBytes = 16 * 1024>
void run_on_core1(void (*entry)()) {
    static_assert(StackBytes % 8 == 0 && StackBytes >= 8 * 1024, "whole multiples of 8 bytes, 8 KB or more");
    alignas(8) static uint32_t stack[StackBytes / 4];
    multicore_launch_core1_with_stack(entry, stack, sizeof stack);
}

// ---- Measurements ---------------------------------------------------------------------------------

// What no emulator can tell: real times of the last frame. Needs display.clock(rp2350::micros).
// May run on the other core; the numbers can then belong to two neighbouring frames, which does no harm.
inline void print_times(const DisplayBase& d) {
    const Stats& s = d.stats();
    printf("frame %lu us, of this waiting for the bus %lu us, %d of %d strips sent, %lu frames, %lu late\n", (unsigned long)s.frame_us, (unsigned long)s.wait_us,
           int(s.strips_sent), int(s.strips), (unsigned long)s.frames, (unsigned long)s.missed);
}
// Everything that deviates from the norms, one line each.
inline void print_report(const DisplayBase& d) {
    const Report& r = d.report();
    for (int i = 0; i < r.size(); ++i) printf("%s: %s (%.1f / %.1f)\n", info(r[i].rule).id, info(r[i].rule).text, double(r[i].measured), double(r[i].limit));
}

// ---- SPI ------------------------------------------------------------------------------------------

// GPIO numbers. sck and mosi have to belong to the chosen SPI block:
//   spi0: SCK 2, 6, 18, 22   MOSI 3, 7, 19, 23        spi1: SCK 10, 14, 26   MOSI 11, 15, 27
// cs, dc, rst and te are ordinary outputs and inputs: any free pin (RP2350A: GPIO 0 to 29). rst or te = -1: not connected.
struct SpiPins { uint sck, mosi, cs, dc; int rst = -1, te = -1; };

class SpiIo final : public Io {
public:
    // Create it on the core that draws. Takes one DMA channel for good.
    SpiIo(spi_inst_t* spi, SpiPins p, uint32_t hz = 62'500'000) : spi_(spi), p_(p) {
        hz_ = spi_init(spi, hz);                                                    // returns the rate really reached
        spi_set_format(spi, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);              // mode 0, as all supported controllers want it
        gpio_set_function(p.sck, GPIO_FUNC_SPI);
        gpio_set_function(p.mosi, GPIO_FUNC_SPI);
        out(p.cs, true); out(p.dc, true);
        if (p.rst >= 0) out(uint(p.rst), true);
        if (p.te >= 0) { gpio_init(uint(p.te)); gpio_set_dir(uint(p.te), GPIO_IN); }   // the display drives this line; no pull resistor
        dma_ = uint(dma_claim_unused_channel(true));
    }
    Bus bus() const { return {BusKind::Spi, hz_}; }   // for the panel: the norm check then calculates with the real rate

    void reset(bool on) override {                    // RESET is active low
        if (p_.rst >= 0) gpio_put(uint(p_.rst), !on);
        te_missed_ = 0;                               // give the TE line another chance
    }
    void delay_ms(uint32_t ms) override { sleep_ms(ms); }

    // Command and arguments, sent by the CPU: a few bytes are done before a DMA transfer would be set up.
    void command(uint8_t c, const uint8_t* a, size_t n) override {
        wait();
        select(c);
        // D/C selects: low = command, high = data. OLED controllers take arguments as commands, MIPI controllers as data.
        if (n) { gpio_put(p_.dc, !args_as_command); spi_write_blocking(spi_, a, n); }
        gpio_put(p_.cs, true);
    }
    // Picture data by DMA. Returns at once; meanwhile the CPU draws the next strip into the other buffer.
    void pixels(uint8_t c, const uint8_t* d, size_t n) override {
        wait();
        if (c) select(c); else gpio_put(p_.cs, false);   // command 0: the controller takes data without a command byte
        gpio_put(p_.dc, true);
        auto k = dma_channel_get_default_config(dma_);   // default: read address counts up, write address stays
        channel_config_set_transfer_data_size(&k, DMA_SIZE_8);
        channel_config_set_dreq(&k, spi_get_dreq(spi_, true));   // the SPI asks for the next byte
        dma_channel_configure(dma_, &k, &spi_get_hw(spi_)->dr, d, n, true);
        busy_ = true;
    }
    // Ends a DMA transfer. The order matters: the DMA is done several bytes before the last bit has left the SPI.
    void wait() override {
        if (!busy_) return;
        dma_channel_wait_for_finish_blocking(dma_);
        while (spi_is_busy(spi_)) tight_loop_contents();
        // Every byte sent also received one that nobody read. Empty that queue and clear its overrun flag.
        while (spi_is_readable(spi_)) (void)spi_get_hw(spi_)->dr;
        spi_get_hw(spi_)->icr = SPI_SSPICR_RORIC_BITS;
        gpio_put(p_.cs, true);
        busy_ = false;
    }
    // Waits for the start of the next TE pulse (the controller begins a new picture), so that no torn picture is visible.
    // A line that stays silent, e.g. a loose wire, must not cost 25 ms in every frame: after three misses it is ignored until reset().
    void wait_te() override {
        if (p_.te < 0 || te_missed_ >= 3) return;
        uint32_t t = time_us_32();
        auto late = [&] { return time_us_32() - t >= 25000; };   // slowest usual refresh: 40 pictures per second
        while (gpio_get(uint(p_.te)) && !late()) tight_loop_contents();
        while (!gpio_get(uint(p_.te)) && !late()) tight_loop_contents();
        te_missed_ = late() ? te_missed_ + 1 : 0;
    }
    bool te_lost() const { return te_missed_ >= 3; }

    // Set it before panel.begin(): true for SSD1306, SSD1309, SH1106, ST7565, SSD1327.
    bool args_as_command = false;

private:
    static void out(uint pin, bool v) { gpio_init(pin); gpio_put(pin, v); gpio_set_dir(pin, GPIO_OUT); }   // level first: no short pulse
    void select(uint8_t c) { gpio_put(p_.dc, false); gpio_put(p_.cs, false); spi_write_blocking(spi_, &c, 1); }
    spi_inst_t* spi_;
    SpiPins p_;
    uint32_t hz_;
    uint dma_;
    int te_missed_ = 0;
    bool busy_ = false;   // a DMA transfer is running and CS is low
};

// ---- I2C ------------------------------------------------------------------------------------------

// Small OLEDs. The first byte of a message tells what follows: 0x00 = commands, 0x40 = picture data.
// Everything is sent by the CPU: a full 128 x 64 picture takes about 25 ms at 400 kHz, but only changed strips are sent.
// i2c0: SDA 0, 4, 8, 12, 16, 20, 24, 28   i2c1: SDA 2, 6, 10, 14, 18, 22, 26   SCL is always the next pin.
class I2cIo final : public Io {
public:
    I2cIo(i2c_inst_t* i2c, uint sda, uint scl, uint8_t address = 0x3C, uint32_t hz = 400'000, int rst = -1) : i2c_(i2c), addr_(address), rst_(rst) {
        hz_ = i2c_init(i2c, hz);
        gpio_set_function(sda, GPIO_FUNC_I2C); gpio_set_function(scl, GPIO_FUNC_I2C);
        gpio_pull_up(sda); gpio_pull_up(scl);         // weak ones; OLED modules usually carry the real 4.7 kOhm resistors
        if (rst >= 0) { gpio_init(uint(rst)); gpio_put(uint(rst), true); gpio_set_dir(uint(rst), GPIO_OUT); }
    }
    Bus bus() const { return {BusKind::I2c, hz_}; }
    uint32_t errors() const { return errors_; }       // messages without an answer: wrong address, loose wire, stuck bus

    void reset(bool on) override { if (rst_ >= 0) gpio_put(uint(rst_), !on); }
    void delay_ms(uint32_t ms) override { sleep_ms(ms); }
    void command(uint8_t c, const uint8_t* a, size_t n) override {
        uint8_t b[18] = {0x00, c};
        if (n > 16) n = 16;                           // no supported controller takes more
        for (size_t i = 0; i < n; ++i) b[2 + i] = a[i];
        send(b, n + 2);
    }
    void pixels(uint8_t, const uint8_t* d, size_t n) override {
        uint8_t b[33] = {0x40};
        while (n) {
            size_t k = n < 32 ? n : 32;
            for (size_t i = 0; i < k; ++i) b[1 + i] = d[i];
            if (!send(b, k + 1)) return;              // the display repeats the whole picture every 64 frames, that repairs the gap
            d += k; n -= k;
        }
    }
private:
    // With a time limit: a bus held low by a disturbed display must not stop the program.
    bool send(const uint8_t* b, size_t n) {
        uint32_t limit = 2000 + uint32_t(n + 1) * 9 * 4 * (1'000'000 / (hz_ / 1000 + 1)) / 1000;   // 9 clocks per byte, four times the normal duration
        bool ok = i2c_write_timeout_us(i2c_, addr_, b, n, false, limit) == int(n);
        errors_ += !ok;
        return ok;
    }
    i2c_inst_t* i2c_;
    uint8_t addr_;
    int rst_;
    uint32_t hz_, errors_ = 0;
};

}  // namespace rmui::rp2350
