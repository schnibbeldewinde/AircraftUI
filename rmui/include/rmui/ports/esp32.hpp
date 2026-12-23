// ESP32 family with ESP-IDF 5.x. esp_lcd supplies SPI, QSPI, i80 (8/16 bit) and I2C behind one handle.
// Written against the ESP-IDF documentation; not yet compiled with the IDF and not yet run on a board.
#pragma once
#include "../drivers.hpp"
#include "driver/gpio.h"
#include "esp_lcd_panel_io.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

namespace rmui::esp32 {

// Time for Display::poll(). The task that draws needs a stack of 16 KB, see tools/stack.py.
inline uint32_t micros() { return uint32_t(esp_timer_get_time()); }

// Create the handle with esp_lcd_new_panel_io_spi / _i80 / _i2c, then wrap it.
// Strip buffers must be DMA capable: place the Display object in internal RAM (default for static objects).
class LcdIo final : public Io {
public:
    enum class Framing : uint8_t { Plain, Qspi };   // Qspi: 0x02/0x32 prefix as used by CO5300 and similar
    LcdIo(esp_lcd_panel_io_handle_t io, int rst = -1, int te = -1, Framing f = Framing::Plain) : io_(io), rst_(rst), te_(te), f_(f) {
        done_ = xSemaphoreCreateBinary();
        esp_lcd_panel_io_callbacks_t cb = {};
        cb.on_color_trans_done = [](esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void* self) -> bool {
            BaseType_t woken = pdFALSE;
            xSemaphoreGiveFromISR(static_cast<LcdIo*>(self)->done_, &woken);
            return woken == pdTRUE;
        };
        ESP_ERROR_CHECK(esp_lcd_panel_io_register_event_callbacks(io_, &cb, this));
        if (rst >= 0) { gpio_set_direction(gpio_num_t(rst), GPIO_MODE_OUTPUT); gpio_set_level(gpio_num_t(rst), 1); }
        if (te >= 0) gpio_set_direction(gpio_num_t(te), GPIO_MODE_INPUT);
    }
    void reset(bool on) override { if (rst_ >= 0) gpio_set_level(gpio_num_t(rst_), !on); }
    void delay_ms(uint32_t ms) override { vTaskDelay(pdMS_TO_TICKS(ms) + 1); }
    // Over QSPI every command travels as 32 bits: 0x02 = write on one line, 0x32 = write picture data on four lines, then 00 cc 00.
    void command(uint8_t c, const uint8_t* a, size_t n) override { wait(); esp_lcd_panel_io_tx_param(io_, f_ == Framing::Qspi ? 0x02 << 24 | c << 8 : c, a, n); }
    void pixels(uint8_t c, const uint8_t* d, size_t n) override {
        wait();
        int cmd = f_ == Framing::Qspi ? 0x32 << 24 | c << 8 : c ? c : -1;   // -1: data only
        xSemaphoreTake(done_, 0);                                            // a late signal of a transfer that wait() gave up
        busy_ = esp_lcd_panel_io_tx_color(io_, cmd, d, n) == ESP_OK;
    }
    // The task sleeps until the interrupt reports the end; after 200 ms it goes on, a dead bus must not stop the program.
    void wait() override { if (busy_) { xSemaphoreTake(done_, pdMS_TO_TICKS(200)); busy_ = false; } }
    void wait_te() override {
        if (te_ < 0) return;
        uint32_t t = micros();
        while (gpio_get_level(gpio_num_t(te_)) && micros() - t < 25000) {}
        while (!gpio_get_level(gpio_num_t(te_)) && micros() - t < 25000) {}
    }
private:
    esp_lcd_panel_io_handle_t io_;
    SemaphoreHandle_t done_;
    int rst_, te_;
    Framing f_;
    bool busy_ = false;
};

}  // namespace rmui::esp32
