# Ersatz-Header

Damit lassen sich die Ports ohne SDK übersetzen. Das findet Fehler im eigenen Code, aber keine Unterschiede zum echten SDK.

| Ordner | Ersetzt |
| --- | --- |
| [`arduino/`](arduino) | Arduino-Kern, SPI, Wire |
| [`driver/`](driver), [`freertos/`](freertos), `esp_*.h` | ESP-IDF |
| [`hardware/`](hardware), [`pico/`](pico) | Pico SDK |

Außer bei Arduino sind diese Dateien leer. Die Deklarationen stehen von Hand geschrieben in `sdk_rp2350.h`, `sdk_esp32.h` und `sdk_stm32.h`.
