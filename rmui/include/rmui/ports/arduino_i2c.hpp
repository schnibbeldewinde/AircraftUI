// Monochrome displays on the Arduino Wire interface. Not yet run on a board.
#pragma once
#include <Arduino.h>
#include <Wire.h>
#undef min
#undef max
#undef abs
#undef round
#include "../drivers.hpp"

namespace rmui::ino {

class I2cIo final : public Io {
public:
    I2cIo(TwoWire& w, uint8_t address = 0x3C, uint32_t hz = 400000, int rst = -1) : w_(w), hz_(hz), rst_(rst), a_(address) {}
    Bus bus() const { return {BusKind::I2c, hz_}; }
    void reset(bool on) override {
        if (!ready_) { ready_ = true; w_.begin(); w_.setClock(hz_); if (rst_ >= 0) pinMode(rst_, OUTPUT); }
        if (rst_ >= 0) digitalWrite(rst_, on ? LOW : HIGH);
    }
    void delay_ms(uint32_t ms) override { delay(ms); }
    void command(uint8_t c, const uint8_t* a, size_t n) override {   // control byte 0x00: commands follow
        w_.beginTransmission(a_);
        w_.write(uint8_t(0x00)); w_.write(c);
        while (n--) w_.write(*a++);
        w_.endTransmission();
    }
    void pixels(uint8_t, const uint8_t* d, size_t n) override {      // 0x40: data follow; small Wire buffers hold 32 bytes
        while (n) {
            size_t k = n < 31 ? n : 31;
            w_.beginTransmission(a_);
            w_.write(uint8_t(0x40)); w_.write(d, k);
            w_.endTransmission();
            d += k; n -= k;
        }
    }
private:
    TwoWire& w_;
    uint32_t hz_;
    int rst_;
    uint8_t a_;
    bool ready_ = false;
};

}  // namespace rmui::ino
