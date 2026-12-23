// RP2350 / RP2040 with the Pico SDK: SPI with DMA, I2C. Link: hardware_spi hardware_i2c hardware_dma pico_time
// Written against the SDK documentation; not yet compiled with the SDK and not yet run on a board.
#pragma once
#include "../drivers.hpp"
#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/i2c.h"
#include "hardware/spi.h"
#include "pico/time.h"

namespace rmui::rp2350 {

inline uint32_t micros() { return time_us_32(); }

struct SpiPins { uint sck, mosi, cs, dc; int rst = -1, te = -1; };

class SpiIo final : public Io {
public:
    SpiIo(spi_inst_t* spi, SpiPins p, uint32_t hz = 62'500'000) : spi_(spi), p_(p) {
        hz_ = spi_init(spi, hz);
        spi_set_format(spi, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
        gpio_set_function(p.sck, GPIO_FUNC_SPI);
        gpio_set_function(p.mosi, GPIO_FUNC_SPI);
        out(p.cs, true); out(p.dc, true);
        if (p.rst >= 0) out(uint(p.rst), true);
        if (p.te >= 0) { gpio_init(uint(p.te)); gpio_set_dir(uint(p.te), GPIO_IN); }
        dma_ = uint(dma_claim_unused_channel(true));
    }
    Bus bus() const { return {BusKind::Spi, hz_}; }   // the clock really reached
    void reset(bool on) override { if (p_.rst >= 0) gpio_put(uint(p_.rst), !on); }
    void delay_ms(uint32_t ms) override { sleep_ms(ms); }
    void command(uint8_t c, const uint8_t* a, size_t n) override {
        wait();
        select(c);
        // OLED controllers expect arguments with DC low, MIPI controllers with DC high.
        if (n) { gpio_put(p_.dc, !args_as_command); spi_write_blocking(spi_, a, n); }
        gpio_put(p_.cs, true);
    }
    void pixels(uint8_t c, const uint8_t* d, size_t n) override {
        wait();
        if (c) select(c); else gpio_put(p_.cs, false);
        gpio_put(p_.dc, true);
        dma_channel_config k = dma_channel_get_default_config(dma_);
        channel_config_set_transfer_data_size(&k, DMA_SIZE_8);
        channel_config_set_dreq(&k, spi_get_dreq(spi_, true));
        dma_channel_configure(dma_, &k, &spi_get_hw(spi_)->dr, d, n, true);
        busy_ = true;
    }
    void wait() override {
        if (!busy_) return;
        dma_channel_wait_for_finish_blocking(dma_);
        while (spi_is_busy(spi_)) tight_loop_contents();
        while (spi_is_readable(spi_)) (void)spi_get_hw(spi_)->dr;
        spi_get_hw(spi_)->icr = SPI_SSPICR_RORIC_BITS;
        gpio_put(p_.cs, true);
        busy_ = false;
    }
    void wait_te() override {
        if (p_.te < 0) return;
        uint32_t t = time_us_32();
        while (gpio_get(uint(p_.te)) && time_us_32() - t < 25000) tight_loop_contents();
        while (!gpio_get(uint(p_.te)) && time_us_32() - t < 25000) tight_loop_contents();
    }
    bool args_as_command = false;   // true for SSD1306, SSD1309, SH1106, ST7565, SSD1327

private:
    static void out(uint pin, bool v) { gpio_init(pin); gpio_put(pin, v); gpio_set_dir(pin, GPIO_OUT); }
    void select(uint8_t c) { gpio_put(p_.dc, false); gpio_put(p_.cs, false); spi_write_blocking(spi_, &c, 1); }
    spi_inst_t* spi_;
    SpiPins p_;
    uint32_t hz_;
    uint dma_;
    bool busy_ = false;
};

// Small OLEDs. Control byte 0x00 = commands, 0x40 = data.
class I2cIo final : public Io {
public:
    I2cIo(i2c_inst_t* i2c, uint sda, uint scl, uint8_t address = 0x3C, uint32_t hz = 400'000, int rst = -1) : i2c_(i2c), addr_(address), rst_(rst) {
        hz_ = i2c_init(i2c, hz);
        gpio_set_function(sda, GPIO_FUNC_I2C); gpio_set_function(scl, GPIO_FUNC_I2C);
        gpio_pull_up(sda); gpio_pull_up(scl);
        if (rst >= 0) { gpio_init(uint(rst)); gpio_put(uint(rst), true); gpio_set_dir(uint(rst), GPIO_OUT); }
    }
    Bus bus() const { return {BusKind::I2c, hz_}; }
    void reset(bool on) override { if (rst_ >= 0) gpio_put(uint(rst_), !on); }
    void delay_ms(uint32_t ms) override { sleep_ms(ms); }
    void command(uint8_t c, const uint8_t* a, size_t n) override {
        uint8_t b[18] = {0x00, c};
        if (n > 16) n = 16;
        for (size_t i = 0; i < n; ++i) b[2 + i] = a[i];
        i2c_write_blocking(i2c_, addr_, b, n + 2, false);
    }
    void pixels(uint8_t, const uint8_t* d, size_t n) override {
        uint8_t b[33] = {0x40};
        while (n) {
            size_t k = n < 32 ? n : 32;
            for (size_t i = 0; i < k; ++i) b[1 + i] = d[i];
            i2c_write_blocking(i2c_, addr_, b, k + 1, false);
            d += k; n -= k;
        }
    }
private:
    i2c_inst_t* i2c_;
    uint8_t addr_;
    int rst_;
    uint32_t hz_;
};

}  // namespace rmui::rp2350
