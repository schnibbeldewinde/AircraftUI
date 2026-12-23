// STM32 with ILI9341 320x240 on SPI1 (DMA) and values over USART2. For projects made with CubeMX.
// Not yet built in a Cube project and not yet run on a board.
#ifndef RMUI_STUBS
#include "main.h"        // from CubeMX, brings the HAL header of your family
#endif
#include "rmui_app.h"
#include <rmui/rmui.hpp>
#include <rmui/ports/stm32.hpp>

#include <rmui/clusters.hpp>
#include <rmui/clusters_link.hpp>

using namespace rmui;

extern SPI_HandleTypeDef hspi1;
extern UART_HandleTypeDef huart2;
extern GPIO_TypeDef* const lcd_port;             // the port with CS, DC, RST, TE: define it in main.c

static clusters::Data data;
static Link<clusters::kLinkSize> link;           // "egt=640 rpm1=88.5"
static uint8_t received;
static DisplayBase* display_ = nullptr;

extern "C" void HAL_UART_RxCpltCallback(UART_HandleTypeDef* h) {
    link.feed(char(received));                   // setting signals is allowed in an interrupt
    HAL_UART_Receive_IT(h, &received, 1);
}

extern "C" void rmui_setup(void) {
    static stm32::SpiIo io(&hspi1, {{lcd_port, 1 << 4}, {lcd_port, 1 << 5}, {lcd_port, 1 << 6}, {lcd_port, 1 << 7}});   // CS, DC, RST, TE
    static auto panel = panels::ili9341_320x240(io, {BusKind::Spi, 40000000}, true);                                      // the clock set in CubeMX
    Options o;
    o.theme = &themes::Airliner;
    o.viewing_mm = 350;
    static Display<320 * 2 * 16, 8192> display(panel, o);
    stm32::start_clock();
    panel.begin();
    display.add(clusters::parts::b737_n1_1, data).fit({0, 0, 160, 130}).rolling();
    display.add(clusters::parts::b737_egt1, data).fit({160, 0, 160, 130}).caution(800).warning(900);
    display.add(clusters::parts::eicas_fuel, data).fit({0, 140, 320, 100});
    display.begin();
    display_ = &display;
    clusters::connect(link, data);
    HAL_UART_Receive_IT(&huart2, &received, 1);
}

extern "C" void rmui_loop(void) { display_->poll(stm32::micros()); }
