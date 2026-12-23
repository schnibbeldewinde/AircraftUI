// Hand-written excerpt of the Pico SDK for a compile check without the SDK. Not complete, not a replacement.
#pragma once
#include <cstddef>
#include <cstdint>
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
uint i2c_init(i2c_inst_t*, uint); int i2c_write_timeout_us(i2c_inst_t*, uint8_t, const uint8_t*, size_t, bool, uint);
enum clock_handle_t { clk_sys, clk_peri }; constexpr uint32_t CLOCKS_CLK_PERI_CTRL_AUXSRC_VALUE_CLK_SYS = 0;
uint32_t clock_get_hz(clock_handle_t); bool clock_configure(clock_handle_t, uint32_t, uint32_t, uint32_t, uint32_t); bool set_sys_clock_khz(uint32_t, bool);
void sleep_ms(uint32_t); uint32_t time_us_32(); void tight_loop_contents();
int stdio_init_all(); int getchar_timeout_us(uint32_t); void multicore_launch_core1_with_stack(void (*)(), uint32_t*, size_t); bool stdio_usb_connected(); constexpr int PICO_ERROR_TIMEOUT = -1;
