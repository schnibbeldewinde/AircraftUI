// Any Arduino core with C++17 (UNO R4, and others). Uses only the official Arduino SPI interface.
// Written for the UNO R4; not yet run on a board.
#pragma once
#include <Arduino.h>
#include <SPI.h>
#undef min
#undef max
#undef abs
#undef round
#include "../drivers.hpp"

namespace rmui::ino {

inline uint32_t micros() { return uint32_t(::micros()); }

// Hardware SPI, mode 0. Nothing is touched before panel.begin(), so all objects may be global.
class SpiIo final : public Io {
public:
    struct Pins { int cs, dc, rst = -1, te = -1; };   // -1 = not connected
    // args_as_command: monochrome controllers (SSD1306 ...) take arguments with D/C low.
    SpiIo(SPIClass& spi, Pins p, uint32_t hz = 24000000, bool args_as_command = false) : spi_(spi), p_(p), hz_(hz), args_cmd_(args_as_command) {}
    Bus bus() const { return {BusKind::Spi, hz_}; }
    void reset(bool on) override {
        if (!ready_) {
            ready_ = true;
            pinMode(p_.cs, OUTPUT); digitalWrite(p_.cs, HIGH);
            pinMode(p_.dc, OUTPUT);
            if (p_.rst >= 0) pinMode(p_.rst, OUTPUT);
            if (p_.te >= 0) pinMode(p_.te, INPUT);
            spi_.begin();
        }
        if (p_.rst >= 0) digitalWrite(p_.rst, on ? LOW : HIGH);
    }
    void delay_ms(uint32_t ms) override { delay(ms); }
    void command(uint8_t c, const uint8_t* a, size_t n) override {
        open(false);
        spi_.transfer(c);
        if (n) { if (!args_cmd_) digitalWrite(p_.dc, HIGH); send(a, n); }
        close();
    }
    void pixels(uint8_t c, const uint8_t* d, size_t n) override {
        open(!c);
        if (c) { spi_.transfer(c); digitalWrite(p_.dc, HIGH); }
        send(d, n);
        close();
    }
    void wait_te() override {
        if (p_.te < 0) return;
        uint32_t t = millis();
        while (digitalRead(p_.te) == HIGH && uint32_t(millis() - t) < 25) {}
        while (digitalRead(p_.te) == LOW && uint32_t(millis() - t) < 25) {}
    }
private:
    void open(bool data) { spi_.beginTransaction(SPISettings(hz_, MSBFIRST, SPI_MODE0)); digitalWrite(p_.dc, data ? HIGH : LOW); digitalWrite(p_.cs, LOW); }
    void close() { digitalWrite(p_.cs, HIGH); spi_.endTransaction(); }
    // The block transfer is several times faster than single bytes, but overwrites its buffer with the received data.
    void send(const uint8_t* d, size_t n) {
        while (n) {
            size_t k = n < sizeof buf_ ? n : sizeof buf_;
            memcpy(buf_, d, k);
            spi_.transfer(buf_, k);
            d += k; n -= k;
        }
    }
    SPIClass& spi_;
    Pins p_;
    uint32_t hz_;
    bool args_cmd_, ready_ = false;
    alignas(4) uint8_t buf_[256];
};

}  // namespace rmui::ino
