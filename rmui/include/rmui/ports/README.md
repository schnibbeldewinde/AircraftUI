# Ports

Ein Port verbindet die Bibliothek mit einem Board: Pins, SPI oder I²C, Pausen, Zeit.

| Datei | Plattform | Klassen | Zeit für `poll()` |
| --- | --- | --- | --- |
| `rp2350.hpp` | RP2350, RP2040 mit Pico SDK | `SpiIo` (DMA), `I2cIo` | `rp2350::micros()` |
| `esp32.hpp` | ESP32-Familie mit ESP-IDF 5.x | `LcdIo` für SPI, QSPI, i80, I²C | `esp32::micros()` |
| `stm32.hpp` | STM32 mit Cube HAL | `SpiIo` (DMA), `FmcIo` (8080 parallel) | `stm32::micros()` nach `start_clock()` |
| `arduino.hpp` | Arduino-Kerne mit C++17 | `ino::SpiIo` | `ino::micros()` |
| `arduino_i2c.hpp` | dazu I²C | `ino::I2cIo` | |

`rp2350.hpp` bringt außerdem `tune_spi_clock()`, `run_on_core1()`, `print_times()` und `print_report()` mit. Seine SDK-Aufrufe sind mit dem Quelltext des Pico SDK verglichen.

**Stapel:** Das Zeichnen braucht 3,5 bis 8 KB. Beim RP2350 sorgt `run_on_core1()` dafür. Beim ESP32 der Aufgabe 16 KB geben, beim STM32 `_Min_Stack_Size` auf `0x4000` setzen. Beim Arduino UNO R4 ist der verfügbare Stapel nicht geprüft.

**Kein Port ist bisher auf einem Board gelaufen oder mit dem echten SDK gebaut.** Geprüft ist die Übersetzung gegen Ersatz-Header.

Neues Board: von `Io` in [`drivers.hpp`](../drivers.hpp) ableiten. `arduino.hpp` ist die einfachste Vorlage.
