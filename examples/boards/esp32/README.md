# ESP32-S3 mit ST7789

Vier Triebwerksanzeigen auf einem ST7789 (320×240) über SPI, eine davon mit geändertem Messbereich. Ein Task zeichnet auf Kern 1, die Werte sind simuliert.

| ST7789 | GPIO |
| --- | --- |
| SCK | 12 |
| MOSI | 11 |
| CS | 10 |
| DC | 9 |
| RST | 8 |
| TE | 7 |

```
idf.py set-target esp32s3
idf.py build flash monitor
```

Andere Pins und ESP32-Typen: die Konstanten oben in `main/main.cpp` ändern. Ohne TE-Anschluss `kTe = -1` setzen und bei `st7789_320x240` `false` übergeben. Hat der ESP32 nur einen Kern (C3, C6), im letzten Parameter von `xTaskCreatePinnedToCore` 0 statt 1.

**Noch nicht mit ESP-IDF gebaut und nicht auf einem Board gelaufen.** Geprüft ist nur das Übersetzen gegen Ersatz-Header.
