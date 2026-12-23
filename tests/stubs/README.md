# Ersatz-Header

Damit lassen sich die Ports ohne SDK übersetzen. Das findet Fehler im eigenen Code, aber keine Unterschiede zum echten SDK.

| Ordner | Ersetzt |
| --- | --- |
| [`arduino/`](arduino) | Arduino-Kern, SPI, Wire |
| [`driver/`](driver), [`freertos/`](freertos), `esp_*.h` | ESP-IDF |
| [`hardware/`](hardware), [`pico/`](pico) | Pico SDK |

Außer bei Arduino sind die Dateien leer, die Deklarationen stehen in [`../ports.cpp`](../ports.cpp).
