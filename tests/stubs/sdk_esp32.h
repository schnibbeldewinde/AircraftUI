// Hand-written excerpt of the ESP-IDF for a compile check without the SDK. Not complete, not a replacement.
#pragma once
#include <cstddef>
#include <cstdint>
typedef int esp_err_t; constexpr esp_err_t ESP_OK = 0;
#define ESP_ERROR_CHECK(x) (void)(x)
struct esp_lcd_panel_io_t; typedef esp_lcd_panel_io_t* esp_lcd_panel_io_handle_t; struct esp_lcd_panel_io_event_data_t {};
typedef bool (*esp_lcd_panel_io_color_trans_done_cb_t)(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void*);
struct esp_lcd_panel_io_callbacks_t { esp_lcd_panel_io_color_trans_done_cb_t on_color_trans_done; };
esp_err_t esp_lcd_panel_io_register_event_callbacks(esp_lcd_panel_io_handle_t, const esp_lcd_panel_io_callbacks_t*, void*);
esp_err_t esp_lcd_panel_io_tx_param(esp_lcd_panel_io_handle_t, int, const void*, size_t); esp_err_t esp_lcd_panel_io_tx_color(esp_lcd_panel_io_handle_t, int, const void*, size_t);
typedef void* SemaphoreHandle_t; typedef int BaseType_t; typedef uint32_t TickType_t; constexpr BaseType_t pdFALSE = 0, pdTRUE = 1;
SemaphoreHandle_t xSemaphoreCreateBinary(); BaseType_t xSemaphoreGiveFromISR(SemaphoreHandle_t, BaseType_t*); BaseType_t xSemaphoreTake(SemaphoreHandle_t, TickType_t);
#define pdMS_TO_TICKS(x) TickType_t(x)
void vTaskDelay(TickType_t); int64_t esp_timer_get_time();
enum gpio_num_t : int {}; enum gpio_mode_t { GPIO_MODE_INPUT, GPIO_MODE_OUTPUT };
esp_err_t gpio_set_direction(gpio_num_t, gpio_mode_t); esp_err_t gpio_set_level(gpio_num_t, uint32_t); int gpio_get_level(gpio_num_t);
enum spi_host_device_t { SPI2_HOST = 1 }; constexpr int SPI_DMA_CH_AUTO = 3;
struct spi_bus_config_t { int mosi_io_num, miso_io_num, sclk_io_num, quadwp_io_num, quadhd_io_num, max_transfer_sz; };
esp_err_t spi_bus_initialize(spi_host_device_t, const spi_bus_config_t*, int);
typedef void* esp_lcd_spi_bus_handle_t;
struct esp_lcd_panel_io_spi_config_t { gpio_num_t cs_gpio_num, dc_gpio_num; int spi_mode; unsigned pclk_hz; size_t trans_queue_depth; int lcd_cmd_bits, lcd_param_bits; struct { unsigned quad_mode : 1; } flags; };
esp_err_t esp_lcd_new_panel_io_spi(esp_lcd_spi_bus_handle_t, const esp_lcd_panel_io_spi_config_t*, esp_lcd_panel_io_handle_t*);
typedef void (*TaskFunction_t)(void*); BaseType_t xTaskCreatePinnedToCore(TaskFunction_t, const char*, uint32_t, void*, unsigned, void*, BaseType_t);
