#pragma once
#include "Arduino.h"
#define SPI_MODE0 0
namespace arduino {
struct SPISettings { SPISettings(uint32_t, int, int) {} };
class SPIClass { public: void begin(); void beginTransaction(SPISettings); void endTransaction(); uint8_t transfer(uint8_t); void transfer(void*, size_t); };
}
using namespace arduino;
extern SPIClass SPI;
