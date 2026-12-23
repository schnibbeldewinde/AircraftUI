# STM32 mit ILI9341

Triebwerksanzeigen auf einem ILI9341 (320×240) über SPI mit DMA. Die Werte kommen als Text über USART2, zum Beispiel vom Emulator oder aus einem Terminal: `rpm1=88.5 egt=640`.

## In CubeMX einstellen

| Teil | Einstellung |
| --- | --- |
| SPI1 | Nur senden, 8 bit, Modus 0, MSB zuerst, DMA für TX, Interrupts von SPI und DMA an |
| USART2 | 115200 Baud, 8N1, Interrupt an |
| GPIO 4, 5, 6 eines Ports | Ausgang: CS, DC, RST |
| GPIO 7 desselben Ports | Eingang: TE |

## Einbauen

1. `rmui_app.cpp` und `rmui_app.h` in das Projekt kopieren, dazu alle Dateien aus [`rmui/src`](../../../rmui/src). `rmui/include` als Suchpfad angeben.
2. C++17 oder neuer einstellen.
3. In `main.c` den Port nennen und die beiden Funktionen aufrufen:

```c
#include "rmui_app.h"
GPIO_TypeDef* const lcd_port = GPIOA;   /* außerhalb von main() */

rmui_setup();                           /* nach allen MX_..._Init() */
while (1) rmui_loop();
```

**Noch nicht in einem Cube-Projekt gebaut und nicht auf einem Board gelaufen.** Geprüft ist nur das Übersetzen gegen Ersatz-Header.

**Stapel:** Im Linker-Skript `_Min_Stack_Size` auf `0x4000` setzen. Das Zeichnen braucht 4 bis 8 KB, CubeMX gibt nur 1 KB vor.
