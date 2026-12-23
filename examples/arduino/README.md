# Arduino-Beispiele

| Sketch | Display | Flash | RAM |
| --- | --- | --- | --- |
| [`OneGauge`](OneGauge) | GC9A01, 240×240 rund, SPI | 29 KB | 7,7 KB |
| [`OledGauge`](OledGauge) | SSD1306, 128×64, I²C | 22 KB | 4,7 KB |
| [`SerialGauge`](SerialGauge) | ST7789, 320×240, Werte über USB | 34 KB | 10,7 KB |
| [`Collage`](Collage) | ST7789, 320×240, vier Anzeigen | 42 KB | 11 KB |

Übersetzt für den Prozessor des UNO R4 (256 KB Flash, 32 KB RAM), ohne Arduino-Kern und Stack. **Noch nicht auf einem Board gelaufen, Bildrate nicht gemessen.**

Die Sketche brauchen die Bibliothek `rmui`. So entsteht sie: `python tools/build.py arduino` ausführen und `dist/arduino/rmui` in den `libraries`-Ordner der Arduino-IDE kopieren. Mehr dazu im [Handbuch](../../docs/USER_GUIDE.md#3-erste-anzeige-mit-arduino).
