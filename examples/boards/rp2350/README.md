# RP2350 mit zwei Displays

N1, EGT und künstlicher Horizont auf einem ST7789 (320×240), Drehzahl und Alarme auf einem SSD1306 (128×64). Kern 1 zeichnet, Kern 0 liefert die Werte.

Die Werte sind simuliert, bis welche über USB kommen, zum Beispiel `egt=640 rpm1=88.5` oder direkt vom [Emulator](../../../docs/USER_GUIDE.md#werte-über-eine-serielle-leitung).

| ST7789 | GPIO | | SSD1306 | GPIO |
| --- | --- | --- | --- | --- |
| SCK | 18 | | SDA | 4 |
| MOSI | 19 | | SCL | 5 |
| CS | 17 | | | |
| DC | 20 | | | |
| RST | 22 | | | |
| TE | 21 | | | |

Ohne TE-Anschluss: `.te = 21` weglassen und bei `st7789_320x240` `false` übergeben.

```
export PICO_SDK_PATH=/pfad/zum/pico-sdk
cmake -B build -DPICO_BOARD=pico2
cmake --build build
```

Über USB-Seriell kommen der Normbericht und alle 2 Sekunden die Zeiten je Bild. **Noch nicht mit dem echten SDK gebaut und nicht auf einem Board gelaufen.**
