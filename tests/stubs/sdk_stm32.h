// Hand-written excerpt of the Cube HAL for a compile check without the SDK. Not complete, not a replacement.
#pragma once
#define RMUI_STUBS
#include <cstddef>
#include <cstdint>
struct GPIO_TypeDef; struct SPI_HandleTypeDef; enum GPIO_PinState { GPIO_PIN_RESET, GPIO_PIN_SET }; enum HAL_StatusTypeDef { HAL_OK }; enum HAL_SPI_StateTypeDef { HAL_SPI_STATE_READY };
void HAL_GPIO_WritePin(GPIO_TypeDef*, uint16_t, GPIO_PinState); GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef*, uint16_t);
HAL_StatusTypeDef HAL_SPI_Transmit(SPI_HandleTypeDef*, uint8_t*, uint16_t, uint32_t); HAL_StatusTypeDef HAL_SPI_Transmit_DMA(SPI_HandleTypeDef*, uint8_t*, uint16_t); HAL_SPI_StateTypeDef HAL_SPI_GetState(SPI_HandleTypeDef*);
uint32_t HAL_GetTick(); void HAL_Delay(uint32_t); extern uint32_t SystemCoreClock; void __DSB();
struct DWT_T { volatile uint32_t CTRL, CYCCNT; }; struct CD_T { volatile uint32_t DEMCR; }; extern DWT_T* DWT; extern CD_T* CoreDebug;
constexpr uint32_t CoreDebug_DEMCR_TRCENA_Msk = 1, DWT_CTRL_CYCCNTENA_Msk = 1;
#define __DCACHE_PRESENT 1U
void SCB_CleanDCache_by_Addr(uint32_t*, int32_t);
struct UART_HandleTypeDef { int unused; }; HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef*, uint8_t*, uint16_t);
extern "C" void HAL_UART_RxCpltCallback(UART_HandleTypeDef*);
