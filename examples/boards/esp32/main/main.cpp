// ESP32-S3 with ST7789 320x240 on SPI, ESP-IDF 5.x. Not yet built with the IDF and not yet run on a board.
// One task on core 1 draws; other tasks set the values.
#include <cstdio>

#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include <rmui/rmui.hpp>
#include <rmui/ports/esp32.hpp>

#include <rmui/clusters.hpp>

using namespace rmui;

static clusters::Data data;
static constexpr int kSck = 12, kMosi = 11, kCs = 10, kDc = 9, kRst = 8, kTe = 7;
static constexpr uint32_t kHz = 40000000;

static esp_lcd_panel_io_handle_t open_spi() {
    spi_bus_config_t bus = {};
    bus.mosi_io_num = kMosi; bus.sclk_io_num = kSck;
    bus.miso_io_num = bus.quadwp_io_num = bus.quadhd_io_num = -1;
    bus.max_transfer_sz = 320 * 2 * 16;          // one strip
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
    esp_lcd_panel_io_spi_config_t io = {};
    io.cs_gpio_num = gpio_num_t(kCs); io.dc_gpio_num = gpio_num_t(kDc);
    io.pclk_hz = kHz; io.trans_queue_depth = 2;
    io.lcd_cmd_bits = io.lcd_param_bits = 8;
    esp_lcd_panel_io_handle_t h = nullptr;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io, &h));
    return h;
}

static void draw(void*) {
    static esp32::LcdIo io(open_spi(), kRst, kTe);
    static auto panel = panels::st7789_320x240(io, {BusKind::Spi, kHz}, true);
    Options o;
    o.theme = &themes::Airliner;
    o.viewing_mm = 300;
    static Display<320 * 2 * 16, 8192> display(panel, o);
    panel.begin();
    display.add(clusters::parts::ecam_n1_1, data).fit({0, 0, 160, 110});
    display.add(clusters::parts::ecam_egt1, data).fit({160, 0, 160, 110}).range(0, 1200).warning(950).rolling(Roll::Snap);
    display.add(clusters::parts::mvp_clocks, data).fit({0, 120, 200, 110}).rolling();
    display.add(clusters::parts::strip_oil_p, data).fit({220, 115, 90, 125});
    display.begin();
    for (;;) {
        display.poll(esp32::micros());
        vTaskDelay(1);                           // lets the other tasks of this core run
    }
}

extern "C" void app_main() {
    xTaskCreatePinnedToCore(draw, "draw", 16384, nullptr, 5, nullptr, 1);
    for (;;) {                                   // put your sensors here
        float t = float(esp32::micros()) * 1e-6f;
        data.rpm1.set(80 + 15 * sin_deg(t * 25));
        data.egt.set(700 + 200 * sin_deg(t * 10));
        data.oil_p1.set(110 + 60 * sin_deg(t * 15));
        data.local.set(36000 + t); data.utc.set(32400 + t);
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
