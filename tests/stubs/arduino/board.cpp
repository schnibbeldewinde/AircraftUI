// Empty board: lets the examples link, so that the memory they need can be measured.
#include "SPI.h"
#include "Wire.h"
volatile uint32_t port;
void pinMode(int p, int m) { port = uint32_t(p + m); } void digitalWrite(int p, int v) { port = uint32_t(p + v); }
int digitalRead(int) { return int(port); } int analogRead(int) { return int(port); }
unsigned long micros() { return port; } unsigned long millis() { return port; } void delay(unsigned long) {}
void SerialT::begin(unsigned long) {} void SerialT::println(const char*) {} int SerialT::available() { return int(port); } int SerialT::read() { return int(port); }
void SPIClass::begin() {} void SPIClass::beginTransaction(SPISettings) {} void SPIClass::endTransaction() {}
uint8_t SPIClass::transfer(uint8_t b) { port = b; return 0; }
void SPIClass::transfer(void* p, size_t n) { for (size_t i = 0; i < n; ++i) port = static_cast<uint8_t*>(p)[i]; }
void TwoWire::begin() {} void TwoWire::setClock(uint32_t) {} void TwoWire::beginTransmission(uint8_t) {}
size_t TwoWire::write(uint8_t b) { port = b; return 1; } size_t TwoWire::write(const uint8_t* p, size_t n) { while (n--) port = *p++; return 1; } uint8_t TwoWire::endTransmission() { return 0; }
SerialT Serial; SPIClass SPI; TwoWire Wire;
int main() { setup(); for (;;) loop(); }
