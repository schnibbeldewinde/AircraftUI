# Ports

Ein Port verbindet die Bibliothek mit einem Board: Pins, SPI oder I²C, Pausen, Zeit.

| Datei | Plattform | Klassen | Zeit für `poll()` |
| --- | --- | --- | --- |
| `rp2350.hpp` | RP2350, RP2040 mit Pico SDK | `SpiIo` (DMA), `I2cIo` | `rp2350::micros()` |
| `esp32.hpp` | ESP32-Familie mit ESP-IDF 5.x | `LcdIo` für SPI, QSPI, i80, I²C | `esp32::micros()` |
| `stm32.hpp` | STM32 mit Cube HAL | `SpiIo` (DMA), `FmcIo` (8080 parallel) | `stm32::micros()` nach `start_clock()` |
| `arduino.hpp` | Arduino-Kerne mit C++17 | `ino::SpiIo` | `ino::micros()` |
| `arduino_i2c.hpp` | dazu I²C | `ino::I2cIo` | |

**Kein Port ist bisher auf einem Board gelaufen oder mit dem echten SDK gebaut.** Geprüft ist die Übersetzung gegen Ersatz-Header.

Neues Board: von `Io` in [`drivers.hpp`](../drivers.hpp) ableiten. `arduino.hpp` ist die einfachste Vorlage.
