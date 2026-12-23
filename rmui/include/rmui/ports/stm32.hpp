// STM32 with the Cube HAL: SPI with DMA and 8080 parallel through FMC/FSMC.
// Include your family header first, e.g. #include "stm32h7xx_hal.h".
// Drawing needs 4 to 8 KB of stack: set _Min_Stack_Size in the linker script to 0x4000. The default of CubeMX, 0x400, overflows.
// Written against the HAL documentation; not yet compiled with a Cube project and not yet run on a board.
#pragma once
#include "../drivers.hpp"

namespace rmui::stm32 {

// Call once before using micros(): starts the cycle counter.
inline void start_clock() { CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk; DWT->CYCCNT = 0; DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk; }
inline uint32_t micros() {   // must be called at least once per counter overflow (about 7 s at 600 MHz)
    static uint32_t last = 0, us = 0, rest = 0;
    uint32_t now = DWT->CYCCNT, per = SystemCoreClock / 1000000;
    rest += now - last; last = now;
    us += rest / per; rest %= per;
    return us;
}

struct Pin { GPIO_TypeDef* port = nullptr; uint16_t pin = 0; void set(bool v) const { if (port) HAL_GPIO_WritePin(port, pin, v ? GPIO_PIN_SET : GPIO_PIN_RESET); } bool get() const { return port && HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_SET; } };

// Start of the next TE pulse, at most 25 ms.
inline void wait_edge(const Pin& te) {
    if (!te.port) return;
    uint32_t t = HAL_GetTick();
    while (te.get() && HAL_GetTick() - t < 25) {}
    while (!te.get() && HAL_GetTick() - t < 25) {}
}

// Configure SPI (8 bit, mode 0) and its TX DMA in CubeMX.
class SpiIo final : public Io {
public:
    struct Pins { Pin cs, dc, rst, te; };
    SpiIo(SPI_HandleTypeDef* h, Pins p, bool args_as_command = false) : h_(h), p_(p), args_cmd_(args_as_command) { p_.cs.set(true); }
    void reset(bool on) override { p_.rst.set(!on); }
    void delay_ms(uint32_t ms) override { HAL_Delay(ms); }
    void command(uint8_t c, const uint8_t* a, size_t n) override {
        wait();
        p_.dc.set(false); p_.cs.set(false);
        HAL_SPI_Transmit(h_, &c, 1, 100);
        if (n) { p_.dc.set(!args_cmd_); HAL_SPI_Transmit(h_, const_cast<uint8_t*>(a), uint16_t(n), 100); }
        p_.cs.set(true);
    }
    void pixels(uint8_t c, const uint8_t* d, size_t n) override {
        wait();
        p_.cs.set(false);
        if (c) { p_.dc.set(false); HAL_SPI_Transmit(h_, &c, 1, 100); }
        p_.dc.set(true);
#if defined(__DCACHE_PRESENT) && (__DCACHE_PRESENT == 1U)
        uint32_t a = uint32_t(d) & ~31u;                             // DMA reads RAM, not the cache
        SCB_CleanDCache_by_Addr(reinterpret_cast<uint32_t*>(a), int32_t(uint32_t(d) + n - a));
#endif
        for (; n > 65534; d += 65534, n -= 65534) HAL_SPI_Transmit(h_, const_cast<uint8_t*>(d), 65534, 1000);   // the HAL counts in 16 bits: only the last piece goes by DMA
        busy_ = HAL_SPI_Transmit_DMA(h_, const_cast<uint8_t*>(d), uint16_t(n)) == HAL_OK;
        if (!busy_) p_.cs.set(true);
    }
    void wait() override {
        if (!busy_) return;
        uint32_t t = HAL_GetTick();
        while (HAL_SPI_GetState(h_) != HAL_SPI_STATE_READY && HAL_GetTick() - t < 200) {}
        p_.cs.set(true);
        busy_ = false;
    }
    void wait_te() override { wait_edge(p_.te); }
private:
    SPI_HandleTypeDef* h_;
    Pins p_;
    bool args_cmd_, busy_ = false;
};

// 8080 bus on FMC/FSMC: the address line tied to D/C separates `cmd` and `data`.
template <class Word>   // uint8_t or uint16_t
class FmcIo final : public Io {
public:
    FmcIo(uint32_t cmd_address, uint32_t data_address, Pin rst, Pin te) : c_(reinterpret_cast<volatile Word*>(cmd_address)), d_(reinterpret_cast<volatile Word*>(data_address)), rst_(rst), te_(te) {}
    void reset(bool on) override { rst_.set(!on); }
    void delay_ms(uint32_t ms) override { HAL_Delay(ms); }
    void command(uint8_t c, const uint8_t* a, size_t n) override { *c_ = c; __DSB(); while (n--) *d_ = *a++; __DSB(); }
    void pixels(uint8_t c, const uint8_t* p, size_t n) override {
        if (c) { *c_ = c; __DSB(); }
        if (sizeof(Word) == 1) while (n--) *d_ = *p++;
        else for (size_t i = 0; i + 1 < n; i += 2) *d_ = Word(p[i] << 8 | p[i + 1]);
        __DSB();
    }
    void wait_te() override { wait_edge(te_); }
private:
    volatile Word *c_, *d_;
    Pin rst_, te_;
};

}  // namespace rmui::stm32
