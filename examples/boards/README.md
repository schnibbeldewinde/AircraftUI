# Board-Projekte

| Ordner | Board | Displays |
| --- | --- | --- |
| [`rp2350/`](rp2350) | Raspberry Pi Pico 2 | ST7789 über SPI und SSD1306 über I²C |
| [`esp32/`](esp32) | ESP32-S3 mit ESP-IDF 5.x | ST7789 über SPI |
| [`stm32/`](stm32) | STM32 mit CubeMX, Dateien zum Einbauen | ILI9341 über SPI mit DMA |

Alle drei sind nur gegen Ersatz-Header übersetzt (`tools/build.py arm`), **nicht mit dem echten SDK gebaut und nicht auf einem Board gelaufen**. Die Bedienung erklärt das [Handbuch](../../docs/USER_GUIDE.md#4-erste-anzeige-mit-rp2350-esp32-stm32).
