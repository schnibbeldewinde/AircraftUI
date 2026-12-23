// Compile check of the board ports without the vendors' SDKs. The declarations below are hand-written
// excerpts, so this finds mistakes in our code, not differences to the real SDK headers.
#include <cstddef>
#include <cstdint>

#if defined(PORT_RP2350)
typedef unsigned int uint;
struct spi_hw_t { volatile uint32_t dr, icr; };
struct spi_inst_t; struct i2c_inst_t; struct dma_channel_config { uint32_t c; };
extern spi_inst_t* spi0; extern i2c_inst_t* i2c0;
enum spi_cpol_t { SPI_CPOL_0 }; enum spi_cpha_t { SPI_CPHA_0 }; enum spi_order_t { SPI_MSB_FIRST };
enum gpio_function_t { GPIO_FUNC_SPI, GPIO_FUNC_I2C }; enum dma_channel_transfer_size { DMA_SIZE_8 };
constexpr bool GPIO_IN = false, GPIO_OUT = true;
constexpr uint32_t SPI_SSPICR_RORIC_BITS = 1;
uint spi_init(spi_inst_t*, uint); void spi_set_format(spi_inst_t*, uint, spi_cpol_t, spi_cpha_t, spi_order_t);
int spi_write_blocking(spi_inst_t*, const uint8_t*, size_t); spi_hw_t* spi_get_hw(spi_inst_t*); uint spi_get_dreq(spi_inst_t*, bool); bool spi_is_busy(const spi_inst_t*); bool spi_is_readable(const spi_inst_t*);
void gpio_set_function(uint, gpio_function_t); void gpio_init(uint); void gpio_put(uint, bool); bool gpio_get(uint); void gpio_set_dir(uint, bool); void gpio_pull_up(uint);
int dma_claim_unused_channel(bool); dma_channel_config dma_channel_get_default_config(uint); void channel_config_set_transfer_data_size(dma_channel_config*, dma_channel_transfer_size); void channel_config_set_dreq(dma_channel_config*, uint);
void dma_channel_configure(uint, const dma_channel_config*, volatile void*, const volatile void*, uint32_t, bool); void dma_channel_wait_for_finish_blocking(uint);
uint i2c_init(i2c_inst_t*, uint); int i2c_write_blocking(i2c_inst_t*, uint8_t, const uint8_t*, size_t, bool);
void sleep_ms(uint32_t); uint32_t time_us_32(); void tight_loop_contents();
#include <rmui/ports/rp2350.hpp>
void use() {
    static rmui::rp2350::SpiIo io(spi0, {18, 19, 17, 20, 22, 21});
    static auto panel = rmui::panels::st7789_320x240(io, io.bus(), true);
    static rmui::rp2350::I2cIo io2(i2c0, 4, 5);
    static auto oled = rmui::panels::ssd1306_128x64(io2, io2.bus());
    panel.begin(); oled.begin();
}
#elif defined(PORT_ESP32)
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
#include <rmui/ports/esp32.hpp>
void use(esp_lcd_panel_io_handle_t h) {
    static rmui::esp32::LcdIo io(h, 8, 9, rmui::esp32::LcdIo::Framing::Qspi);
    static auto panel = rmui::panels::co5300_466(io, {rmui::BusKind::Qspi, 75000000}, true);
    panel.begin();
}
#elif defined(PORT_STM32)
struct GPIO_TypeDef; struct SPI_HandleTypeDef; enum GPIO_PinState { GPIO_PIN_RESET, GPIO_PIN_SET }; enum HAL_StatusTypeDef { HAL_OK }; enum HAL_SPI_StateTypeDef { HAL_SPI_STATE_READY };
void HAL_GPIO_WritePin(GPIO_TypeDef*, uint16_t, GPIO_PinState); GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef*, uint16_t);
HAL_StatusTypeDef HAL_SPI_Transmit(SPI_HandleTypeDef*, uint8_t*, uint16_t, uint32_t); HAL_StatusTypeDef HAL_SPI_Transmit_DMA(SPI_HandleTypeDef*, uint8_t*, uint16_t); HAL_SPI_StateTypeDef HAL_SPI_GetState(SPI_HandleTypeDef*);
uint32_t HAL_GetTick(); void HAL_Delay(uint32_t); extern uint32_t SystemCoreClock; void __DSB();
struct DWT_T { volatile uint32_t CTRL, CYCCNT; }; struct CD_T { volatile uint32_t DEMCR; }; extern DWT_T* DWT; extern CD_T* CoreDebug;
constexpr uint32_t CoreDebug_DEMCR_TRCENA_Msk = 1, DWT_CTRL_CYCCNTENA_Msk = 1;
#define __DCACHE_PRESENT 1U
void SCB_CleanDCache_by_Addr(uint32_t*, int32_t);
#include <rmui/ports/stm32.hpp>
void use(SPI_HandleTypeDef* h, GPIO_TypeDef* g) {
    static rmui::stm32::SpiIo io(h, {{g, 1}, {g, 2}, {g, 4}, {g, 8}});
    static auto a = rmui::panels::ili9341_320x240(io, {rmui::BusKind::Spi, 40000000}, true);
    static rmui::stm32::FmcIo<uint16_t> f(0x60000000, 0x60020000, {g, 1}, {g, 2});
    static auto b = rmui::panels::ssd1963_800x480(f, {rmui::BusKind::Parallel16, 20000000}, true);
    a.begin(); b.begin(); rmui::stm32::start_clock(); (void)rmui::stm32::micros();
}
#endif
