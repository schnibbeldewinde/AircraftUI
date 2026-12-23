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

Die Nummern sind GPIO-Nummern, nicht die Stiftnummern am Board. Alle liegen im Bereich des RP2350A (GPIO 0 bis 29). SDA und SCL brauchen Pull-up-Widerstände, OLED-Module haben sie meist schon.

Ohne TE-Anschluss: `.te = 21` weglassen und bei `st7789_320x240` `false` übergeben.

```
export PICO_SDK_PATH=/pfad/zum/pico-sdk
cmake -B build
cmake --build build
```

Vorgabe ist `pico2`, also der RP2350A. Danach das Board mit gedrückter BOOTSEL-Taste anstecken und `build/rmui_demo.uf2` darauf kopieren.

## Was du wissen solltest

- **Takt:** Mit den üblichen 150 MHz Systemtakt schafft SPI statt 62,5 nur 37,5 MHz, ein Vollbild dauert dann 33 statt 20 ms. `tune_spi_clock()` stellt deshalb 125 MHz ein.
- **Stapel:** Das Zeichnen braucht mindestens 3,5 KB. `run_on_core1()` gibt Kern 1 dafür 16 KB, das SDK allein nur 2 KB.
- **Flash:** Wer im Betrieb in den Flash schreibt, muss Kern 1 solange anhalten (`flash_safe_execute`).

## Erste Inbetriebnahme

1. `kSpiHz` in `main.cpp` auf `30'000'000` setzen und bauen.
2. Seriellen Monitor öffnen. Alle zwei Sekunden muss eine Zeile `frame … us` kommen.
3. Bild bleibt dunkel: Versorgung und Beleuchtung prüfen, dann D/C, RST und CS. Falsche Farben oder Lage: Hinweise am Anfang von [`drivers.hpp`](../../../rmui/include/rmui/drivers.hpp).
4. Läuft es, `kSpiHz` wieder auf `62'500'000` erhöhen.

Über USB-Seriell kommen SPI-Takt, Normbericht und alle 2 Sekunden die Zeiten je Bild. **Noch nicht mit dem echten SDK gebaut und nicht auf einem Board gelaufen.**
