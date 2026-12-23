// Compile check of the board ports without the vendors' SDKs. The declarations in tests/stubs/sdk_*.h are
// hand-written excerpts, so this finds mistakes in our code, not differences to the real SDK headers.

#if defined(PORT_RP2350)
#include "stubs/sdk_rp2350.h"
#include <rmui/ports/rp2350.hpp>
// The rates the SPI block of the RP2350 can really reach.
static_assert(rmui::rp2350::spi_rate(150'000'000, 62'500'000) == 37'500'000);
static_assert(rmui::rp2350::spi_rate(125'000'000, 62'500'000) == 62'500'000);
static_assert(rmui::rp2350::spi_rate(150'000'000, 40'000'000) == 37'500'000);
static_assert(rmui::rp2350::spi_rate(150'000'000, 10'000'000) == 9'375'000);
static_assert(rmui::rp2350::spi_rate(150'000'000, 200'000'000) == 75'000'000);
void use() {
    (void)rmui::rp2350::tune_spi_clock(62'500'000);
    rmui::rp2350::run_on_core1(+[] {});
    static rmui::rp2350::SpiIo io(spi0, {18, 19, 17, 20, 22, 21});
    static auto panel = rmui::panels::st7789_320x240(io, io.bus(), true);
    static rmui::rp2350::I2cIo io2(i2c0, 4, 5);
    static auto oled = rmui::panels::ssd1306_128x64(io2, io2.bus());
    panel.begin(); oled.begin();
}
#elif defined(PORT_ESP32)
#include "stubs/sdk_esp32.h"
#include <rmui/ports/esp32.hpp>
void use(esp_lcd_panel_io_handle_t h) {
    static rmui::esp32::LcdIo io(h, 8, 9, rmui::esp32::LcdIo::Framing::Qspi);
    static auto panel = rmui::panels::co5300_466(io, {rmui::BusKind::Qspi, 75000000}, true);
    panel.begin();
}
#elif defined(PORT_STM32)
#include "stubs/sdk_stm32.h"
#include <rmui/ports/stm32.hpp>
void use(SPI_HandleTypeDef* h, GPIO_TypeDef* g) {
    static rmui::stm32::SpiIo io(h, {{g, 1}, {g, 2}, {g, 4}, {g, 8}});
    static auto a = rmui::panels::ili9341_320x240(io, {rmui::BusKind::Spi, 40000000}, true);
    static rmui::stm32::FmcIo<uint16_t> f(0x60000000, 0x60020000, {g, 1}, {g, 2});
    static auto b = rmui::panels::ssd1963_800x480(f, {rmui::BusKind::Parallel16, 20000000}, true);
    a.begin(); b.begin(); rmui::stm32::start_clock(); (void)rmui::stm32::micros();
}
#endif
