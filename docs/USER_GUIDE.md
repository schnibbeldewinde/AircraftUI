# Benutzerhandbuch

Dieses Handbuch führt vom ersten Blick in den Emulator bis zur eigenen Anzeige auf einem Board. Du brauchst Grundkenntnisse in C++ oder Arduino, aber kein Vorwissen über Luftfahrt oder Normen.

> **Stand:** Bibliothek und Emulator sind auf dem PC getestet. Auf einem echten Board oder Display ist noch nichts gelaufen, Bildraten sind nicht gemessen. rmui ist nicht zertifiziert und nicht für die Führung echter Luftfahrzeuge gedacht.

## Inhalt

1. [Emulator ausprobieren](#1-emulator-ausprobieren)
2. [So ist rmui aufgebaut](#2-so-ist-rmui-aufgebaut)
3. [Erste Anzeige mit Arduino](#3-erste-anzeige-mit-arduino)
4. [Erste Anzeige mit RP2350, ESP32, STM32](#4-erste-anzeige-mit-rp2350-esp32-stm32)
5. [Werte übergeben: Signale](#5-werte-übergeben-signale)
6. [Anzeigen platzieren](#6-anzeigen-platzieren)
7. [Messbereich, Farben, Beschriftung](#7-messbereich-farben-beschriftung)
8. [Katalog der Instrumente](#8-katalog-der-instrumente)
9. [Fertige Gruppen](#9-fertige-gruppen)
10. [Eigene Gruppen](#10-eigene-gruppen)
11. [Seiten, Tasten und Touch](#11-seiten-tasten-und-touch)
12. [Alarme](#12-alarme)
13. [Rollende Ziffern](#13-rollende-ziffern)
14. [Größe, Abstand, Farben: Optionen](#14-größe-abstand-farben-optionen)
15. [Der Normbericht](#15-der-normbericht)
16. [Displays: Liste, Auswahl, eigene anbinden](#16-displays-liste-auswahl-eigene-anbinden)
17. [Mehrere Displays](#17-mehrere-displays)
18. [Speicher und Bildrate](#18-speicher-und-bildrate)
19. [Eigenes Instrument schreiben](#19-eigenes-instrument-schreiben)
20. [Fehlersuche](#20-fehlersuche)
21. [Begriffe](#21-begriffe)

---

## 1. Emulator ausprobieren

[Online öffnen](https://schnibbeldewinde.github.io/AircraftUI/) oder `dist/emulator.html` herunterladen und im Browser öffnen. Es ist eine einzelne Datei ohne Installation und ohne Internet. Sie führt denselben C++-Code aus wie das Board, übersetzt nach WebAssembly.

![Emulator](images/emulator.png)

| Bereich | Was du dort tust |
| --- | --- |
| Links | Beispiel wählen, im Baukasten Typ und Instrument wählen, darunter die Liste der platzierten Instrumente |
| Mitte | Das Display. Tasten im Bild sind anklickbar. Darunter: was der Bus schafft und wie viel Speicher nötig ist |
| Rechts, **Display** | Displaymodell, Bus, Abstand, Schriftgröße, Theme |
| Rechts, **Daten** | Werte mit Reglern setzen, Signale suchen und ausfallen lassen, Alarme auslösen, Werte an ein echtes Board senden |
| Rechts, **Norm** | Abweichungen von den Normen. Zeigst du auf eine Meldung, wird das Instrument markiert |
| Rechts, **Code** | Fertiges Projekt für dein Board, oder nur der C++-Code zum Kopieren |

In der Kopfzeile:

- **Szenario:** Flugdemo, manuell, Triebwerksbrand, Sensorausfall, eingefrorene Daten.
- **Rollende Ziffern:** siehe [Kapitel 13](#13-rollende-ziffern).
- **Zoom → Originalgröße:** ungefähr die wirkliche Größe des Displays. Sie stimmt nur, wenn dein Monitor etwa 96 Pixel je Zoll zeigt.
- **Sicht:** Graustufen, Farbfehlsichtigkeit, Blendlicht.

### Der Baukasten

Im Baukasten zeichnest und gestaltest du eine Anzeige und bekommst ein fertiges Projekt für dein Board.

![Baukasten](images/baukasten.png)

1. Oben auf **Baukasten** wechseln. Oder unter **Beispiele** ein Beispiel wählen und rechts auf **Im Baukasten bearbeiten** klicken.
2. Rechts unter **Vorlage** dein Display wählen.
3. Links den **Typ** wählen, zum Beispiel „Fluglage“, oder oben einen Namen suchen. Unter **Verkehrsflugzeug** stehen die Instrumente von ECAM, EICAS, PFD und Triebwerksmonitor. Unter **Privatflugzeuge** stehen alle Elemente des Beispiels „Triebwerksmonitor mit Schattenspur“ einzeln, auch der Metall-Hintergrund. Der Knopf **Farben wie im Original einstellen** wählt dazu das passende Theme; ist das Display noch leer, geschieht das bei Privatflugzeugen von selbst.
4. Das Instrument ins Display ziehen. Oder anklicken und dann ins Display klicken. Vor dem Ablegen ändert das Mausrad die Größe, Umschalt + Klick legt mehrere ab, Esc bricht ab.
5. Mit der Maus verschieben, an den Ecken die Größe ändern. Kanten und Mitten rasten an anderen Elementen und am Displayrand ein, mit gedrückter Alt-Taste nicht. Unter **Raster** stellst du ein festes Raster ein. Ein roter Rahmen zeigt, dass sich Instrumente überlappen.
6. Rechts einstellen: Variable, Messbereich, Farben, Beschriftung und mehr.
7. Unter **Code** das Board wählen und auf **Projekt speichern** klicken.

#### Selbst zeichnen

Über dem Display stehen die Werkzeuge. **Linie**, **Füllung** und **Stärke** gelten für neue Formen und für die gewählten.

| Werkzeug | Taste | Bedienung |
| --- | --- | --- |
| Auswahl | V | Anklicken. Auf leerer Fläche ziehen wählt mehrere |
| Rechteck, Ellipse, Bogen | R, E, B | Aufziehen |
| Linie | L | Ziehen |
| Linienzug | P | Punkte anklicken. Klick auf den ersten Punkt schließt die Fläche, Eingabetaste oder Doppelklick beendet, Rücktaste nimmt einen Punkt zurück |
| Freihand | F | Zeichnen |
| Text, Zahl | T, Z | Ins Display klicken, rechts beschriften |

Punkte eines Linienzugs lassen sich danach ziehen. Die kleinen Punkte dazwischen fügen neue ein, ein Doppelklick entfernt einen.

**Formen bewegen.** Im Abschnitt **Folgt einem Signal** wählst du ein Signal, den Bereich und die Wirkung: füllt sich nach oben oder rechts, dreht sich, verschiebt sich, Bogen wächst. Mit **Bereich** wechselt die Farbe, sobald der Wert darin liegt. So entstehen eigene Balken, Zeiger und Füllstände.

#### Zerlegen

**In Einzelteile zerlegen** löst ein Instrument auf. Danach ist jedes Teil ein eigenes Element, das du verschieben, ändern und löschen kannst. Das geht mit Warntafel, Tastenfeldern, Statuszeile, Meldefeldern, Systemseiten und ganzen Gruppen. Rundanzeigen und Skalen bleiben ein Stück, ihre Teile änderst du unter **Eigenschaften**. **Rückgängig** setzt alles wieder zusammen.

#### Eigenschaften

Rechts steht für jede Skala, jeden farbigen Bereich, jede Zahl und jeden Text ein Abschnitt zum Aufklappen.

- Geänderte Abschnitte sind fett. **↺** stellt einen einzelnen Wert wieder her, **Alle Eigenschaften wie im Original** alle.
- Der Abschnitt **Bereich – hinzufügen** ergänzt einen farbigen Bereich, sobald du ihm eine Farbe gibst. **Keine** entfernt ihn. Mit **Marke** geht es genauso.
- **Anzahl** bestimmt bei Tafeln, Tastenfeldern und Listen, wie viele Felder es gibt.
- In Texten beginnt `|` eine zweite Zeile, `^` druckt das Gradzeichen.
- **Rollende Ziffern** gilt nur für dieses Instrument: wie in der Kopfleiste, aus, rollt und rastet ein, oder stufenlos.
- Elemente dürfen **größer als das Display** sein und über den Rand ragen, zum Beispiel um nur einen Ausschnitt einer Skala zu zeigen. Vergrößern: mit **Strg und Mausrad** über dem gewählten Element, an der Ecke oder im Feld **Zoom**. Höchstens 8-mal so groß wie das Display. Der Normbericht weist auf abgeschnittene Teile hin.
- **Schwarz ist durchsichtig** (unter **Darstellung**, ab Werk an): Der schwarze Hintergrund eines Elements verdeckt nichts Helleres dahinter, auch wenn das Element weiter vorn liegt. Das gilt auch für den Ziffernblock der Rundinstrumente: Skala und Zeiger laufen durch ihn hindurch. Nur bei Bändern deckt das Zahlenfenster die eigene Skala weiter ab, sonst liefen deren Zahlen ständig durch die Anzeige. Schwarze Schrift auf farbigen Feldern bleibt schwarz.
- Ohne Haken bei **Als Ganzes skalieren** lassen sich Breite und Höhe frei ziehen. Schrift wird dabei nicht verzerrt, Rundanzeigen bleiben rund.
- **Ziffernblock** gibt es bei allen Rundinstrumenten: **Nach rechts** und **Nach unten** verschieben die Zahl, **Größer** ändert ihre Größe, jeweils von −100 bis +100 %. 0 ist der vorgesehene Platz. Mehr dazu unter [Ziffern verschieben](#ziffern-verschieben-größe-und-rahmen-ändern).
- **Rahmen** schaltet den Rahmen um eine Zahl an oder ab, bei jedem Instrument mit Ziffernblock.
- Rahmen um Zahlen wachsen mit der Zahl. Reicht der Platz nicht, wird die Schrift kleiner.

#### Variablen, Schalter und Alarme

Es gibt keine fest vorgegebenen Variablen. Jedes Design hat seine eigene Liste, sie steht unter **Daten**.

- **Name, Einheit und Bereich** sind frei, zum Beispiel `ladedruck`, `BAR`, -1 bis 2. Der Name gilt auch im erzeugten Code.
- **Anlegen** kannst du eine Variable unter **Daten** oder direkt bei einem Element: in der Auswahl **Signal** ganz oben auf **Neue Variable …**.
- **Beispiele** gibt es für KFZ (Ladedruck, Batteriespannung, Öltemperatur, Öldruck, Drehzahl und mehr) und Luftfahrt. Sie sind nur Vorlagen: Du kannst sie umbenennen, ändern und löschen.
- Ein neues Instrument bringt ein passendes Beispiel mit, damit es gleich etwas zeigt. Wählst du eine andere Variable, verschwindet das Beispiel wieder.
- Eine Variable, die ein Element noch benutzt, lässt sich nicht löschen.
- Auch fertig verdrahtete Instrumente wie Horizont und HSI nehmen deine Variablen: unter **Eigenschaften** wählen.
- Bis dein Programm Werte liefert, laufen alle Variablen im Emulator in ihrem Bereich hin und her. Mit dem Szenario **Manuell** stellst du sie selbst.

Der erzeugte Code enthält genau die Variablen, die das Design benutzt:

```cpp
struct Unit_deg_C { static constexpr const char* name = "^C"; };   // Einheit
struct Design {
    Signal<Bar> ladedruck;         // -1 ... 2
    Signal<Unit_deg_C> oil_temp;   // Öltemperatur, 0 ... 150
};
```

Nur die fertigen Baugruppen aus **Verkehrsflugzeug** lesen intern aus `clusters::Data`. Benutzt ein Design sie, erbt `Design` davon, und deine Namen stehen für dieselben Werte.

Möglich sind je Design 64 neu angelegte Variablen, 32 Schalter, 8 Tastenziele und 24 Alarme. Ein Tastenziel ist die Variable, in die eine Taste ihren Wert schreibt.

#### Fertiges Projekt

**Projekt speichern** erzeugt eine ZIP-Datei mit allem, was zum Bauen nötig ist:

| Datei | Inhalt |
| --- | --- |
| Hauptprogramm | Startet Display und Bus. In `read_values()` trägst du deine Messwerte ein |
| `design.hpp` | Die Anzeige, dein Datentyp `Design` und die Displaydaten |
| `design.json` | Dasselbe Design zum Weiterbearbeiten: **JSON öffnen** |
| `README.md` | Anschlussplan und Bauanleitung für dein Board |
| `rmui` | Die Bibliothek |

Bis du eigene Werte einträgst, bewegen sich alle Anzeigen von selbst. Änderst du später nur das Aussehen, ersetzt du nur `design.hpp`. Zur Auswahl stehen Arduino UNO R4, RP2350, ESP32-S3 und STM32, je nachdem, was zum Bus des Displays passt.

**Noch nicht auf echter Hardware erprobt.** Geprüft ist, dass die Projekte für alle Kombinationen aus Displayvorlage und Board gegen Ersatz-Header übersetzen. Bei STM32 kommen Takt und Pins aus CubeMX.

Für ein vorhandenes Programm genügt der Code unter **Nur die Anzeige**.

#### Tasten

| Taste | Wirkung |
| --- | --- |
| Pfeiltasten | 1 Pixel verschieben, mit Alt 10 Pixel |
| Umschalt + Pfeiltasten | Größe ändern |
| Umschalt + Klick | Element zur Auswahl nehmen oder herausnehmen |
| Entf | Auswahl entfernen, ebenso das ✕ am Rahmen und in der Liste |
| Strg + Z | Rückgängig, bis zu 200 Schritte |
| Strg + Y oder Strg + Umschalt + Z | Wiederholen |
| Strg + C, X, V, D | Kopieren, Ausschneiden, Einfügen, Duplizieren |
| Strg + A | Alles wählen |
| Strg + G, mit Umschalt | Gruppieren, Gruppe lösen |
| Eingabetaste auf einem Instrument der Liste | Auf den nächsten freien Platz setzen |

Sind mehrere Elemente gewählt, kannst du sie rechts ausrichten, verteilen, gleich groß machen und gruppieren. In der Liste links blendet **●** ein Element aus, das Schloss schützt es vor Verschieben. Ausgeblendete Elemente fehlen auch im Code.

Der Browser merkt sich das Layout. **Merken** legt es zusätzlich unter einem Namen ab, **JSON speichern** und **JSON öffnen** sichern es als Datei. Rückgängig gilt auch für Display und Darstellung, aber nur bis die Seite neu geladen wird. Bis zu 200 Elemente sind möglich.

Der erzeugte Code zeichnet dasselbe Bild wie die Vorschau. Das prüfen die Tests für jedes Instrument Pixel für Pixel, ausgenommen veränderte Einstellungen von Verlaufskurve und X-Y-Diagramm.

---

## 2. So ist rmui aufgebaut

Vier Teile genügen für jedes Programm:

```
 deine Variablen ──set()──►  Signal ──►  Instrument ──►  Display ──►  Panel ──►  Glas
                             Wert,       zeichnet        ordnet an,    Treiber
                             Alter       den Wert        prüft Norm    + Board
```

| Teil | Aufgabe | Beispiel |
| --- | --- | --- |
| **Signal** | Hält einen Wert, sein Alter und seine Gültigkeit | `Signal<Knots> ias;` |
| **Instrument** | Zeigt ein Signal an | `Dial{ias}.range(0, 500)` |
| **Display** | Enthält die Instrumente, zeichnet zur richtigen Zeit | `display.add(...)`, `display.poll(...)` |
| **Panel** und **Io** | Sprechen mit Displaycontroller und Board | `panels::st7789_320x240(io, ...)` |

Drei Dinge solltest du wissen:

- **Es wird kein Speicher zur Laufzeit angefordert.** Alles liegt im `Display`-Objekt. Dessen Größe legst du selbst fest ([Kapitel 18](#18-speicher-und-bildrate)).
- **Instrumente merken sich nur Verweise** auf Signale, Texte, Schalter und Alarme. Diese müssen so lange leben wie das Display. Lege sie global oder als `static` an.
- **Gezeichnet wird in Streifen.** Nur Streifen, die sich geändert haben, gehen über den Bus.

---

## 3. Erste Anzeige mit Arduino

Der Arduino-Kern deines Boards muss C++17 unterstützen. Geschrieben ist der Port für den **UNO R4**. Der ältere UNO R3 geht nicht, er hat nur 2 KB RAM.

### Bibliothek installieren

Die Arduino-Bibliothek entsteht aus dem Projekt. Dafür reicht ein normales Python 3, ohne weitere Pakete:

```
python tools/build.py arduino
```

Danach den Ordner `dist/arduino/rmui` in den `libraries`-Ordner der Arduino-IDE kopieren (unter Windows meist `Dokumente\Arduino\libraries`) und die IDE neu starten. Unter **Datei → Beispiele → rmui** stehen dann `OneGauge`, `OledGauge` und `Collage`.

### Anschließen

Rundes Display mit GC9A01, 240×240, am UNO R4:

| Display | UNO R4 |
| --- | --- |
| SCL / SCK | 13 |
| SDA / MOSI | 11 |
| CS | 10 |
| DC | 9 |
| RST | 8 |
| Potentiometer, Mittelabgriff | A0 |

**Achtung, Spannung:** Der UNO R4 arbeitet mit 5 V, viele Displays vertragen nur 3,3 V. Nimm ein Modul mit Pegelwandler oder ergänze einen.

### Programm

```cpp
#include <rmui.h>
using namespace rmui;

Signal<Percent> rpm;                                    // der Wert

ino::SpiIo io(SPI, {10, 9, 8});                         // CS, DC, RST
auto panel = panels::gc9a01_240(io, io.bus(), false);   // false: keine TE-Leitung
Display<240 * 2 * 8, 1024, 1> display(panel);           // 8 Zeilen Puffer, 1 KB für Instrumente

void setup() {
    Options o;
    o.viewing_mm = 250;                                 // Abstand Auge zum Display
    display.options(o);
    panel.begin();
    display.add(Dial{rpm}.range(0, 100).caution(80).warning(90).readout().named("RPM"));
    display.begin();
}

void loop() {
    rpm.set(float(analogRead(A0)) * 100 / 1023);
    display.poll(ino::micros());                        // zeichnet, wenn ein Bild fällig ist
}
```

![Eine einzelne Anzeige](images/single.png)

Verwende in `loop()` kein langes `delay()`, sonst ruckelt die Anzeige.

Für kleine I²C-OLEDs kommt `#include <rmui_i2c.h>` und `ino::I2cIo io(Wire);` dazu, siehe Beispiel `OledGauge`. Die fertigen Gruppen liegen in `rmui_clusters.h`; die großen brauchen mehr Speicher, als ein UNO R4 hat.

---

## 4. Erste Anzeige mit RP2350, ESP32, STM32

Der Ablauf ist immer gleich: Io-Objekt anlegen, Panel anlegen, Display anlegen, `begin()`, dann `poll()` in der Hauptschleife. Nur das Io-Objekt unterscheidet sich.

### RP2350 und RP2040 (Pico SDK)

Am schnellsten geht es mit dem [Baukasten](#der-baukasten): Anzeige gestalten, Board „RP2350“ wählen, Projekt speichern. Von Hand sieht das kleinste Programm so aus. Kern 1 zeichnet, Kern 0 bleibt frei für deine Sensoren:

```cpp
#include "pico/stdlib.h"
#include <rmui/rmui.hpp>
#include <rmui/ports/rp2350.hpp>
using namespace rmui;

static Signal<Knots> ias{{0, 800, 200}};     // erlaubt 0 bis 800, nach 200 ms ohne set() veraltet

static void draw() {                         // läuft auf Kern 1
    static rp2350::SpiIo io(spi0, {18, 19, 17, 20, 22, 21});    // SCK, MOSI, CS, DC, RST, TE
    static auto panel = panels::st7789_320x240(io, io.bus(), true);
    static Display<320 * 2 * 16> display(panel);

    panel.begin();
    display.add(Dial{ias}.range(0, 500).readout().named("KT"));
    display.begin();
    for (;;) display.poll(rp2350::micros());
}

int main() {
    rp2350::tune_spi_clock(62500000);        // zuerst: macht den schnellen SPI-Takt möglich
    stdio_init_all();
    rp2350::run_on_core1(draw);              // startet Kern 1 mit genug Stapel
    for (;;) {
        ias.set(250);                        // hier dein Messwert
        sleep_ms(10);
    }
}
```

In deiner `CMakeLists.txt`:

```cmake
set(PICO_BOARD pico2)                        # RP2350A, vor pico_sdk_import.cmake. Ohne Angabe baut das SDK für den RP2040
add_subdirectory(pfad/zu/rmui rmui)          # der Ordner rmui aus diesem Projekt
target_link_libraries(mein_programm rmui pico_stdlib pico_multicore hardware_spi hardware_i2c hardware_dma hardware_clocks)
```

- **Immer mit `run_on_core1()` zeichnen.** Das Zeichnen braucht 3,5 bis 8 KB Stapel. Kern 0 und `multicore_launch_core1()` haben nur 2 KB, das Programm würde abstürzen.
- **Alles zum Display gehört auf einen Kern:** `SpiIo`, Panel, `Display`. Der andere ruft nur `set()` und die Alarme auf.
- **Zeiten messen:** `display.clock(rp2350::micros)` und dann auf Kern 0 `rp2350::print_times(display)`.

Ein vollständiges Projekt mit zwei Displays und Hinweisen zur ersten Inbetriebnahme steht in [`examples/boards/rp2350`](../examples/boards/rp2350).

### ESP32 (ESP-IDF 5.x)

Den Ordner `rmui` als Komponente einbinden, zum Beispiel unter `components/rmui`. Den Bus legt ESP-IDF an, rmui bekommt das fertige Handle:

```cpp
#include <rmui/rmui.hpp>
#include <rmui/ports/esp32.hpp>
using namespace rmui;

static Signal<Knots> ias;

void anzeige(esp_lcd_panel_io_handle_t handle) {    // aus esp_lcd_new_panel_io_spi()
    static esp32::LcdIo io(handle, 8, 9);           // RST, TE
    static auto panel = panels::st7789_320x240(io, {BusKind::Spi, 40000000}, true);
    static Display<320 * 2 * 16> display(panel);
    panel.begin();
    display.add(Dial{ias}.range(0, 500));
    display.begin();
    for (;;) {
        display.poll(esp32::micros());
        vTaskDelay(1);                              // andere Aufgaben laufen lassen
    }
}
```

Für QSPI-Displays wie CO5300 kommt `esp32::LcdIo::Framing::Qspi` als vierter Parameter dazu. Bei SSD1306 und ähnlichen muss in der IDF-Konfiguration `dc_low_on_param` gesetzt sein. Ganzes Projekt: [`examples/boards/esp32`](../examples/boards/esp32).

### STM32 (Cube HAL)

SPI (8 bit, Modus 0) und den Sende-DMA in CubeMX einrichten. Vor dem Port den HAL-Header deiner Familie einbinden:

```cpp
// #include "stm32h7xx_hal.h"
#include <rmui/rmui.hpp>
#include <rmui/ports/stm32.hpp>
using namespace rmui;

static Signal<Knots> ias;

void anzeige(SPI_HandleTypeDef* spi, GPIO_TypeDef* port) {
    static stm32::SpiIo io(spi, {{port, 1 << 4}, {port, 1 << 5}, {port, 1 << 6}, {port, 1 << 7}});   // CS, DC, RST, TE
    static auto panel = panels::ili9341_320x240(io, {BusKind::Spi, 40000000}, true);
    static Display<320 * 2 * 16> display(panel);
    stm32::start_clock();                           // einmal vor micros()
    panel.begin();
    display.add(Dial{ias}.range(0, 500));
    display.begin();
    for (;;) display.poll(stm32::micros());
}
```

Displays am parallelen 8080-Bus benutzen `stm32::FmcIo<uint16_t>`. Dateien zum Einbauen in ein CubeMX-Projekt: [`examples/boards/stm32`](../examples/boards/stm32).

### Übersetzen ohne CMake

Alle Dateien aus `rmui/src` mitübersetzen und `rmui/include` als Suchpfad angeben. Nötig ist C++17. Mit `-ffp-contract=off` rechnen alle Plattformen gleich.

---

## 5. Werte übergeben: Signale

Ein `Signal` ist der Briefkasten zwischen deinem Programm und der Anzeige. Es gilt immer der neueste Wert.

```cpp
Signal<Knots> fahrt;                         // Standard: nach 1000 ms ohne set() veraltet
Signal<Feet>  hoehe{{-2000, 60000, 200}};    // kleinster Wert, größter Wert, Höchstalter in ms
Signal<Volts> spannung{{0, 40, 0}};          // Höchstalter 0: Alter wird nicht überwacht

void messen() {
    fahrt.set(245);
    hoehe.set(12500);
    spannung.invalidate();                   // Sensor ausgefallen
}
```

`set()` darf aus einem Interrupt oder vom zweiten Kern kommen. Je Signal darf es nur **einen** Schreiber geben.

### Was bei Fehlern passiert

Die Anzeige zeigt nie still einen falschen Wert. Statt des Werts erscheint eine Ausfallflagge, wenn

- noch nie ein Wert kam,
- der Wert zu alt ist,
- er außerhalb des erlaubten Bereichs liegt oder keine Zahl ist (NaN),
- du `invalidate()` aufgerufen hast.

**Häufige Falle:** Setzt du einen festen Wert nur einmal, ist er nach einer Sekunde veraltet. Rufe `set()` regelmäßig auf oder setze das Höchstalter auf 0.

### Einheiten

| Typ | Text | | Typ | Text |
| --- | --- | --- | --- | --- |
| `Knots` | KT | | `Bar` | BAR |
| `Feet` | FT | | `Celsius` | C |
| `FeetPerMinute` | FPM | | `Volts` | V |
| `Degrees` | DEG | | `Percent` | % |
| `Scalar` | keiner | | | |

Einheiten schützen vor Verwechslung: Ein `AltitudeTape` nimmt nur `Signal<Feet>` an, sonst meldet der Compiler einen Fehler. rmui rechnet nichts um. Eine eigene Einheit ist eine Zeile:

```cpp
struct Bpm { static constexpr const char* name = "BPM"; };
Signal<Bpm> puls;
```

Verlangt ein Instrument eine bestimmte Einheit und dein Signal hat eine andere, gibst du es mit `as<…>` ausdrücklich frei. Der Zahlenwert bleibt dabei unverändert:

```cpp
struct Grad { static constexpr const char* name = "^"; };
Signal<Grad> winkel;
display.add(Attitude{as<Degrees>(winkel), roll});
```

### Vorhandene Variable anbinden

```cpp
float oeldruck = 0;
bool oeldruck_ok = false;
auto oel = bind<Bar>(oeldruck, oeldruck_ok, {0, 10});   // wird bei jedem Bild gelesen
```

Bei gebundenen Variablen kann rmui das Alter nicht prüfen und meldet das als `DATA-01`. Mit `set()` hast du diese Prüfung.

### Werte über eine serielle Leitung

Kommen die Werte von einem anderen Gerät, nimmt `Link` sie als Textzeile entgegen:

```
egt=640 gear=1
```

```cpp
Signal<Celsius> egt;
bool fahrwerk = false;
Link<2> leitung;                                            // höchstens 2 Namen

void leitung_einrichten() { leitung.add("egt", egt).add("gear", fahrwerk); }
void zeichen_empfangen(char c) { leitung.feed(c); }         // jedes empfangene Zeichen
```

| Schreibweise | Bedeutung |
| --- | --- |
| `name=wert` | Wert setzen. Mehrere Paare trennt ein Leerzeichen |
| `name=-` | Wert ist ungültig, die Ausfallflagge erscheint |
| `*5F` am Zeilenende | Optionale Prüfsumme: XOR aller Zeichen davor, zwei Hexziffern. Bei einem Fehler wird die ganze Zeile verworfen |

Eine Zeile endet mit einem Zeilenumbruch und hat weniger als 192 Zeichen. `lines()`, `errors()` und `unknown()` zählen mit und helfen bei der Fehlersuche. Der Header `rmui/link.hpp` kommt nicht mit `rmui.hpp`, binde ihn selbst ein.

Benutzt du die Beispieldaten `clusters::Data`, verbindet eine Zeile alle Signale:

```cpp
#include <rmui/clusters_link.hpp>
clusters::Data daten;
Link<clusters::kLinkSize> alle;
void verbinden() { clusters::connect(alle, daten); }        // Namen wie in Data: egt, rpm1, alt ...
```

**Vom Emulator zum Board:** Im Reiter **Daten** unter **Echtes Board** die Baudrate wählen, verbinden und den Anschluss aussuchen. Der Emulator schickt fünfmal je Sekunde alle Werte. So prüfst du dein Display ohne Sensoren. Das können Chrome und Edge. Der Arduino-Sketch [`SerialGauge`](../examples/arduino/SerialGauge) ist dafür vorbereitet.

---

## 6. Anzeigen platzieren

Jede Anzeige und jede Gruppe ist ein Baustein. Du gibst Ort und Größe an, alles andere passt sich an.

```cpp
void aufbau() {
    display.add(Dial{rpm}.range(0, 100)).place(10, 10);                // links oben, Normgröße
    display.add(EngineDial{egt}.range(0, 1000)).place(420, 10, 1.5f);  // anderthalbfach
    display.add(Tape{ias}).fit({600, 10, 150, 400});                   // so groß wie in die Fläche passt
}
```

| Angabe | Wirkung | Wann |
| --- | --- | --- |
| nichts | Füllt das Display | Ein Display, eine Anzeige |
| `.place(x, y, zoom)` | Linke obere Ecke in Pixeln. Zoom 1 = Normgröße | Collage aus vielen Anzeigen |
| `.fit({x, y, b, h})` | So groß wie möglich in der Fläche, Seitenverhältnis bleibt | Raster, unterschiedliche Displays |
| `.at({x, y, b, h})` | Nimmt genau diese Fläche, Schrift behält die Normgröße | Freie Proportionen |

**`fit` oder `at`?** Mit `fit` und `place` wächst alles mit, auch Schrift und Striche. Mit `at` bekommt das Instrument mehr Platz bei gleicher Schrift, also eine feinere Teilung.

**Zoom 1** hängt vom Abstand ab: Steht das Display doppelt so weit weg, wird alles doppelt so groß. Bei Zoom unter 1 ist die Schrift meist kleiner als die Norm verlangt. Gezeichnet wird trotzdem, der [Normbericht](#15-der-normbericht) meldet es.

**Anderes Seitenverhältnis:** `.shape(b, h)` ändert die natürliche Form für `place` und `fit`, gemessen in Schrifthöhen bei 24 Winkelminuten.

```cpp
void breite_skala() {
    display.add(LinearScale{egt}.horizontal().range(0, 1000).shape(40, 7)).place(0, 300);
}
```

### Raster

`Rect::cell(spalten, zeilen, spalte, zeile)` teilt eine Fläche auf, optional über mehrere Zellen:

```cpp
void raster() {
    Rect a = display.area().inset(6);                                    // 6 Pixel Rand
    display.add(Dial{rpm}.range(0, 100)).fit(a.cell(3, 2, 0, 0));
    display.add(Dial{egt}.range(0, 1000)).fit(a.cell(3, 2, 1, 0));
    display.add(Tape{ias}).fit(a.cell(3, 2, 2, 0, 1, 2));                // zwei Zeilen hoch
}
```

---

## 7. Messbereich, Farben, Beschriftung

Diese Wörter gelten für die Instrumente mit Skala:

```cpp
void bereiche() {
    display.add(Dial{oel}
        .range(0, 10)            // Teilung und Zahlen ergeben sich von selbst
        .warning_below(2)        // rot vom Skalenanfang bis 2
        .caution_below(3)        // gelb bis 3, endet dort, wo Rot beginnt
        .warning(9)              // rot ab 9 bis zum Skalenende
        .readout()               // Zahlenwert dazu
        .named("OIL"));
}
```

| Wort | Bedeutung | Gilt für |
| --- | --- | --- |
| `range(von, bis)` | Messbereich, optional mit Teilung als drittem Wert | alle mit Skala außer `Tape`, `CounterPointer` |
| `caution(ab)`, `warning(ab)` | Gelb oder rot bis zum Skalenende | `Dial`, `LinearScale`, `Tape`, `BarChart`, `EngineGauge`, `EngineDial`, `RoundGauge`, `StripGauge`, `FlatGauge` |
| `caution_below(bis)`, `warning_below(bis)` | dasselbe vom Skalenanfang | wie oben |
| `zone(von, bis, Role::Normal)` | Beliebiger farbiger Abschnitt, höchstens 6 je Instrument | wie oben |
| `named("RPM")` | Beschriftung | alle |
| `text(1.5f)` | Schrift relativ zur Normgröße | alle |

Beim `Tape` wandert das Band, es hat keinen festen Bereich. Dort legt `window(100)` fest, wie viel gleichzeitig sichtbar ist, und `limits(von, bis)` begrenzt die Beschriftung.

**Farben** heißen in rmui Rollen, weil ein Theme sie austauschen kann: `Primary`, `Secondary`, `Command` (Sollwert), `Normal`, `Caution`, `Warning`, `Advisory`, `Shade` und weitere. Auf einfarbigen Displays werden Zonen über ihre Form unterschieden.

**Zeichensatz:** Großbuchstaben, Ziffern und die üblichen Sonderzeichen. `^` druckt das Gradzeichen.

---

## 8. Katalog der Instrumente

Alle Signalnamen in den Beispielen stehen für deine eigenen Signale.

### Skalen

![Rundinstrumente](images/dials.png)

| Instrument | Zeigt | Wichtige Zusätze |
| --- | --- | --- |
| `Dial{v}` | Rundinstrument, Teilkreis | `readout()`, `redline(w)`, `bug(soll)`, `second(v2)`, `min_max()`, `ends(von°, bis°)` |
| … mit `range(-10, 10)` | Null auf 9 Uhr | `zero(Clock::Twelve)` legt sie nach oben |
| … mit `revolution(1000)` | Mehrfachumdrehung, Höhenmesser | `second_pointer(10000)`, `drum(…)` |
| … mit `azimuth()` | Vollkreis 0–360°, Nord oben | |
| … mit `moving_card()` | Drehende Skala | weicht von der Norm ab und wird gemeldet |
| `ArcScale{v}` | Bogenskala | wie `Dial` |
| `LinearScale{v}` | Gerade Skala mit Zeiger | `horizontal()`, `bar()`, `readout(stellen)` |
| `Tape{v}` | Laufendes Band | `window(b)`, `mirrored()`, `bug(soll)`, `trend(je_s)`, `shaded()` |
| `SpeedTape`, `AltitudeTape`, `HeadingTape` | Fertige Bänder für Fahrt, Höhe, Kurs | wie `Tape` |
| `CounterPointer{v}` | Zehn Punkte, Zeiger, Zahl in der Mitte | `revolution(100)`, `command(soll)` |
| `EngineDial{v, stellen}` | Triebwerksinstrument, fertig eingestellt | `range`, `caution`, `warning` |
| `EngineGauge{v}` | Dasselbe, frei einstellbar | `arc`, `numerals`, `limit`, `bug`, `wedge()`, `readout(…)` |
| `RoundGauge{v, stellen}` | Schwarze Scheibe mit Dreieck am Innenrand, Farbband und Zahlenfeld unten | `named("ITT\n^C")` steht in der Mitte, `limit(wert, rolle, EngineGauge::Mark::Inside)` |
| `FlatGauge{v}` | Flache liegende Skala, Wert und Einheit rechts | `second(v2)` für zwei Triebwerke mit den Marken L und R, `limit`, `unit(text)`, `thick(250)` für eine dickere Linie (Prozent) |
| `StripGauge{v}` | Kurze Skala ohne Zahlen | `readout(StripGauge::Value::Below)`, `limit`, `arrow(rolle)` |
| `VerticalSpeed{v}` | Variometer neben dem Höhenband | |

```cpp
void skalen() {
    display.add(Dial{alt}.revolution(1000).second_pointer(10000).readout().named("ALT")).place(0, 0);
    display.add(SpeedTape{ias}.window(100).bug(ias_soll)).place(300, 0);
    display.add(LinearScale{egt}.horizontal().bar().range(0, 1000).warning(850).readout()).place(0, 300);
}
```

### Ziffern verschieben, Größe und Rahmen ändern

Bei allen Rundinstrumenten lässt sich der Ziffernblock verschieben und skalieren, zum Beispiel damit er besser in ein rundes Display passt:

```cpp
void rund() {
    display.add(EngineDial{egt}.range(0, 1000).named("EGT").digits(-26, -8, 50).framed(false)).at({0, 0, 240, 240});
    display.add(Dial{rpm}.readout().digits(0, -20)).at({240, 0, 240, 240});       // nur nach oben
    display.add(Hsi{hdg}.set(Prop::NumberSize, 30)).at({0, 240, 240, 240});       // dasselbe als Eigenschaft
}
```

Das Aussehen von `RoundGauge` lässt sich auch bei `EngineGauge` einzeln einschalten: `arrow()` zeichnet das Dreieck statt der Linie, `band(-80)` das Farbband innen an der Skala (Breite in Promille des Radius, positiv: von außen gemessen), `face()` die schwarze Scheibe für farbige Hintergründe. `arrow(rolle, 960)` lässt die Spitze in das Farbband ragen (Promille des Radius, 0 = bis zum Band), `corner(300)` rundet das Zahlenfeld.

**Schatten hinter dem Zeiger.** Ohne Angabe gibt es keinen. Er hebt den Zeiger ab, wo er über Farbbändern oder Strichen liegt:

| Wort | Wirkung |
| --- | --- |
| `shadow()` | Dunkler Rand rundherum |
| `shadow(Shadow::Drop)` | Schlagschatten nach rechts unten |
| `shadow(Shadow::Trail)` | Dunkler Rand und eine Spur in der Farbe des Zeigers: Sie zeigt den Weg vom Skalenanfang bis zum Zeiger und verblasst nach hinten |
| `shadow(Shadow::None)` | Kein Schatten |

Das gibt es bei `Dial`, `ArcScale`, `LinearScale`, `EngineGauge`, `EngineDial`, `RoundGauge`, `FlatGauge` und `StripGauge`. In fertigen Gruppen heißt die Eigenschaft `Prop::Shadow`, im Baukasten **Schatten hinter dem Zeiger**. Rand und Schlagschatten sind schwarz: Auf schwarzem Grund siehst du sie nur dort, wo sie etwas verdecken. Die Spur leuchtet und ist auch auf Schwarz zu sehen. Auf einfarbigen Displays ohne Graustufen ist sie ein lockeres Punktmuster, zusammen mit `wedge()` und bei Skalen mit Balken entfällt sie. Die graue Fläche vom Skalenanfang bis zum Zeiger ist etwas anderes, sie heißt `wedge()` oder `Prop::Wedge`.

**Oberflächen.** Gefüllte Rechtecke können wie gebürstetes Metall oder wie eine Taste mit Glanz am oberen Rand aussehen. Auf einfarbigen Displays bleiben sie schlicht.

```cpp
void oberflaechen() {
    display.add(Shape::rect().fill(Role::Shade).no_line().finish(Finish::Metal)).at({0, 0, 480, 320});
    display.add(KeyPanel{taste}.lamps(false).rounded(15).finish(Finish::Key).key("~Menu", 0, 0, 1000, 1000, 0)).at({20, 20, 90, 60});
}
```

**Kleinbuchstaben.** Die Normen verlangen Großbuchstaben, darum schreibt die Bibliothek alles groß. Mit `~` am Anfang bleibt ein Text so, wie du ihn eingibst: `"~Fuel Used"`.

`digits(rechts, unten, größer)`, jeweils −100 bis +100, ohne Aufruf bleibt alles am vorgesehenen Platz:

| Wert | Bedeutung |
| --- | --- |
| `rechts`, `unten` | Prozent der Breite und Höhe des Instruments, negativ = links, oben |
| `größer` | 0 = vorgesehene Größe, 100 = doppelt, −50 = halb, −100 = ausgeblendet |

- Der Block bleibt immer ganz im Instrument. Am Rand hält er an, und passt er nicht, wird er kleiner.
- Hinter verschobenen Ziffern ist die Skala verdeckt, mit `Options::clear_black` (im Baukasten **Schwarz ist durchsichtig**) bleiben Skala und Zeiger sichtbar. Die Beschriftung weicht aus.
- Unter der Mindestgröße der Norm oder bei kaum unterscheidbaren Schriftgrößen erscheint ein Hinweis im Normbericht.
- Das gilt für `Dial`, `ArcScale`, `CounterPointer`, `Hsi`, `EngineGauge` und `EngineDial`, mit springenden und rollenden Ziffern und mit Trommeln.

`framed(false)` nimmt den Rahmen weg, `framed()` zeichnet ihn. Das geht bei jedem Ziffernblock, auch bei Bändern, Skalen, `Readout`, `ValueField` und einem `Drum`, dort mit `outline(false)`. In fertigen Gruppen heißt die Eigenschaft `Prop::Framed`.

### Zahlen und Text

![Zahlen](images/numbers.png)

| Instrument | Zeigt | Wichtige Zusätze |
| --- | --- | --- |
| `Readout{v}` | Eine Zahl mit Einheit | `places(4)`, `decimals(1)`, `thousands()`, `framed()`, `style(Digit::Segment7)`, `drum(…)` |
| `Table{}` | Name, Wert, Einheit | `.row("ALT", alt)`, höchstens 8 Zeilen |
| `Checklist{}` | Punkte zum Abhaken | `.item("SEAT BELTS", schalter)`, höchstens 10 |
| `TextField{text}` | Eine Zeile Text | `framed()` für den aktiven Modus, `segment14()`, `align(…)` |

`TextField` merkt sich die **Variable**, nicht den Text. Änderst du sie, ändert sich die Anzeige:

```cpp
const char* modus = "NAV";
void text() {
    display.add(TextField{modus}.framed()).place(0, 0);
    display.add(Table{}.row("ALT", alt).row("IAS", ias)).place(0, 60);
}
```

### Diagramme

![Diagramme](images/charts.png)

| Instrument | Zeigt | Wichtige Zusätze |
| --- | --- | --- |
| `CylinderBars{}` | Zylinderkopf- und Abgastemperatur, höchstens 8 Zylinder | `.cylinder(cht1, egt1)`, `head(von, bis, grenze)`, `gas(von, bis)`, `single(tit)` |
| `BarChart{}` | Balken, höchstens 6 | `.bar("L", v)`, `stacked()`, `histogram()`, `deviation(normal)` |
| `TrendGraph{v}` | Verlauf über die Zeit | `seconds(60)`, `limit(w)`, `filled()` |
| `ScatterPlot{x, y}` | Zwei Größen gegeneinander | `scale_x`, `scale_y`, `every(sekunden)` |
| `PieChart{}` | Anteile, höchstens 5 | `.part("LEFT", v)` |
| `PolarProfile{}` | Mehrere Werte als eine Figur | `.axis("EGT", v, normalwert)` |

### Fluglage und Navigation

![HUD](images/hud.png)

| Instrument | Zeigt | Wichtige Zusätze |
| --- | --- | --- |
| `Attitude{nick, roll}` | Künstlicher Horizont | `round()`, `slip(v)`, `director(nick, roll)` |
| … mit `ladder()` | Pitch-Leiter für ein HUD | `flight_path(winkel)`, `bank_scale(false)` |
| `Hsi{kurs}` | Kompassrose mit Kursablage | `course(soll, ablage)`, `bearing(v)`, `bug(v)` |
| `CompassArc{kurs}` | Oberer Teil der Kompassrose | `bug(v)` |
| `DeviationScale{punkte}` | Landekurs oder Gleitpfad, −2 bis 2 Punkte | |
| `HoverDisplay{vor, rechts}` | Schwebeanzeige für Hubschrauber | `acceleration`, `position`, `full_scale` |
| `SlipIndicator{v}` | Seitengleiten, −1 bis 1 | |

### Zustand und Bedienung

![Warntafel](images/warnings.png)

| Instrument | Zeigt |
| --- | --- |
| `AlertList{alarme}` | Aktive Alarme, dringendste zuerst |
| `AlertPanel{alarme}` | Feste Felder für alle Alarme, `columns(3)` |
| `MasterLight{alarme, Level::Warning}` | Master Warning, mit `Level::Caution` Master Caution |
| `IndicatorLight{schalter, Role::Normal}` | Leuchte mit Beschriftung |
| `SoftKeys{SoftKeys::Edge::Bottom}` | Beschriftung für Tasten am Rand, `.key("NAV")`, `.active(index)` |
| `KeyPanel{ziel}` | Tasten im Bild, bedienbar per Touch |
| `FlapIndicator{vorfluegel, klappen, text}` | Klappenstellung |
| `ActionList{}` | Handlungsschritte, die sich beim Erledigen ändern |

### Bilder und Lage

![Systembild](images/fuel.png)

| Instrument | Zeigt |
| --- | --- |
| `Mimic{}` | Schaubild aus Tanks, Leitungen, Ventilen, Pumpen |
| `Sketch{}` | Freie Ebene für Text, Zahlen, Linien, Rahmen, Symbole. Darf über anderen Instrumenten liegen |
| `SketchOf<8>{}` | Dasselbe für höchstens 8 Elemente, spart Speicher. `Symbol` ist `SketchOf<4>` |
| `TacticalMap{ziele, anzahl}` | Lagekarte mit Symbolrahmen nach MIL-STD-2525 |
| `SensorScope{Scope::B, kontakte, anzahl}` | Radaransichten. Nicht normiert, wird so gemeldet |

Orte in `Mimic`, `Sketch` und `KeyPanel` sind **Promille** der eigenen Fläche: 0 ist links oder oben, 1000 rechts oder unten. So bleibt das Bild in jeder Größe gleich.

```cpp
bool ventil = true, pumpe = true;
void kraftstoff() {
    display.add(Mimic{}
        .tank("LEFT", 100, 50, 300, 350, tank_l, 1000)      // x, y, Breite, Höhe, Signal, voll bei 1000
        .pipe(250, 400, 250, 900, ventil)                   // von x, y nach x, y
        .valve("V1", 250, 600, true, ventil)                // true: senkrechte Leitung
        .pump("P1", 250, 850, pumpe));
}
```

Einzelne Grafikelemente gibt es fertig:

| Element | Zeigt |
| --- | --- |
| `Caption{"EGT", Role::Advisory}` | Beschriftung in einer Farbe |
| `ValueField{"EGT", signal, 4, 0, Role::Normal, true}` | Name, Wert und Einheit. 4 Stellen, 0 Nachkommastellen, mit Rahmen |
| `LineSymbol{LineSymbol::Run::Horizontal}` | Linie |
| `FrameSymbol{"FUEL"}` | Rahmen, der Titel unterbricht die Kante |
| `BusBar{"AC 1"}` | Grauer Balken mit Namen, wie auf Elektrikseiten |
| `ArrowSymbol{ArrowSymbol::Dir::Up}` | Pfeil |
| `ValveSymbol{true, offen}` | Ventil in senkrechter Leitung |
| `TileSymbol{"LOW OIL\nPRESSURE", Role::Caution, aktiv}` | Meldefeld, sichtbar solange `aktiv` wahr ist |
| `ClockField{sekunden}` | Uhrzeit |
| `KeySymbol{"ENG", ziel, 3}` | Taste mit Lampe, schreibt 3 nach `ziel` |
| `AlertField{alarme, id}` | Ein einzelnes Feld einer Warntafel |

### Eigene Formen

Rechtecke, Ellipsen, Bögen und Linienzüge aus [`draw.hpp`](../rmui/include/rmui/draw.hpp). Jede Form kann einem Signal folgen.

```cpp
Signal<Scalar> tiefe;
bool luke = false;
void formen() {
    display.add(Shape::rect(200).fill(Role::Shade).line(Role::Primary, 2)).at({10, 10, 120, 60});   // Ecken 200 ‰ rund
    display.add(Shape::rect().fill(Role::Advisory).follow(tiefe, 0, 300, Motion::Up)                 // Füllstand
        .zone(200, 300, Role::Warning)).at({140, 10, 30, 160});
    display.add(PathOf{500, 0, 560, 500, 440, 500}.closed().fill(Role::Primary).no_line()            // Zeiger
        .follow(tiefe, 0, 300, Motion::Turn, -120, 120)).at({200, 10, 160, 160});
    display.add(Shape::oval().fill(Role::Caution).when(luke)).at({10, 90, 30, 30});                  // nur sichtbar, wenn offen
}
```

| Wort | Wirkung |
| --- | --- |
| `Shape::rect(rundung)`, `Shape::oval()`, `Shape::arc(von, bis)` | Form. Winkel im Uhrzeigersinn, 0 ist oben |
| `PathOf{x, y, x, y, …}` | Linienzug, Punkte in Promille der Fläche. Dazu `closed()`, `smooth()`, `arrow()` |
| `fill(farbe)`, `line(farbe, stärke)`, `no_line()`, `dashed()` | Füllung und Umriss |
| `turned(grad)`, `pivot(x, y)` | Drehung und Drehpunkt in Promille |
| `follow(signal, von, bis, bewegung, winkel_von, winkel_bis)` | `Motion::Up`, `Right`, `Turn`, `Sweep`, `MoveY`, `MoveX` oder `None` (nur Farbe) |
| `size(breite, höhe)` | Größe des beweglichen Teils in Promille, für `MoveX` und `MoveY` |
| `zone(von, bis, farbe)` | Farbe, solange der Wert darin liegt. Bis zu 3 |
| `when(schalter)` | Nur sichtbar, solange der Schalter wahr ist |

Eigene Formen haben keine Norm. Ob sie lesbar und eindeutig sind, musst du selbst beurteilen.

Die vollständige Liste aller Methoden steht in den Headern [`instruments.hpp`](../rmui/include/rmui/instruments.hpp) und [`airliner.hpp`](../rmui/include/rmui/airliner.hpp).

---

## 9. Fertige Gruppen

`#include <rmui/clusters.hpp>` bringt 36 fertige Zusammenstellungen mit. Sie lassen sich platzieren wie ein einzelnes Instrument:

```cpp
clusters::Data daten;                                   // Signale, Schalter und Alarme aller Gruppen

void cockpit() {
    clusters::define_alerts(daten.alerts);
    display.add(clusters::pfd_air, daten).place(0, 0);
    display.add(clusters::eicas_upper, daten).place(400, 0, 0.8f);
}
void werte() {
    daten.ias.set(245);
    daten.pitch.set(3.5f);
}
```

![Collage](images/collage.png)

| Name | Inhalt | | Name | Inhalt |
| --- | --- | --- | --- | --- |
| `single` | Eine Anzeige | | `numbers` | Zahlen und Zählwerke |
| `collage` | Gruppen und Anzeigen gemischt | | `drums` | Trommelzählwerke |
| `engine` | Vier Triebwerksinstrumente | | `charts`, `charts2` | Diagramme |
| `dials` | Rundinstrumente im Vergleich | | `ecam_ewd`, `ecam_to`, `ecam_ldg`, `ecam_fire` | Triebwerks- und Warnanzeige |
| `horizon` | Runder Horizont | | `elec`, `bleed` | Systemseiten Elektrik, Zapfluft |
| `hud`, `hud90` | Jet-HUD | | `ecam_keys` | Tastenfeld |
| `pfd`, `pfd_air` | Fluganzeige | | `eicas_upper`, `eicas_lower`, `b737` | Triebwerksanzeigen |
| `nav` | Kompassrose und Werte | | `fuel_air` | Kraftstofftafel |
| `hover` | Schweben | | `standby` | Reserveinstrument |
| `mfd` | Drei Seiten mit Softkeys | | `mvp` | Triebwerksmonitor |
| `fuel` | Systembild Kraftstoff | | `mono`, `gray` | Kleine einfarbige Displays |
| `map`, `radar` | Lage und Sensoren | | `warnings` | Warntafel |
| `piston` | Kolbenmotor auf rundem Display | | `twin` | Zwei Propellertriebwerke, hochkant |
| `ga_twin` | Privatflugzeug: dieselben Triebwerke mit Metall, Tasten mit Glanz und Schattenspur | | `negative` | Absichtliche Normverstöße |

Alle Bilder: [`docs/images`](images/README.md). Nur die benutzten Gruppen landen im Programm, den Rest entfernt der Linker.

### Einzelne Instrumente der Verkehrsflugzeuge

Jedes Instrument der Verkehrsflugzeug-Gruppen gibt es auch allein, 146 Stück im Namensraum `clusters::parts`:

```cpp
void triebwerk_1() {
    display.add(clusters::parts::ecam_epr1, daten).place(0, 0);
    display.add(clusters::parts::b737_n1_1, daten).place(200, 0, 1.2f);
    display.add(clusters::parts::tank4, daten).place(400, 0);
}
```

Die Ziffer am Ende ist Triebwerk, Seite oder Tank. Alle mit Bild und Namen: [`docs/images`](images/README.md#einzelinstrumente-der-verkehrsflugzeuge). Die Namen mit `ga_` gehören zum Privatflugzeug und sind für `themes::GeneralAviation` gemacht. Für andere Signale nimmst du die Funktionen in `clusters::build::gauge`, zum Beispiel `clusters::build::gauge::ecam_egt(mein_signal)`.

Dieselbe Gruppe läuft auf jedem Display. Einsatz, Abstand und Schriftmaß bringt sie mit, Theme und Bildrate kommen vom Display.

### Fertige Gruppen verändern

Jede fertige Gruppe und jedes Einzelinstrument lässt sich nach dem Einfügen umstellen:

```cpp
void angepasst() {
    display.add(clusters::parts::ecam_egt1, daten).place(0, 0)
        .signal(mein_egt)                                   // anderes Signal
        .range(0, 1200)                                     // Zahlen und Teilung passen sich an
        .caution(900).warning(1000)
        .named("TGT")
        .rolling(Roll::Snap);
    display.add(clusters::parts::pack1, daten).place(200, 0)
        .set(Prop::Text, "COLD", 2)                         // dritter Text
        .set(Prop::Color, Role::Advisory, 0);
}
```

| Wort | Wirkung |
| --- | --- |
| `signal(s, n)` | Zeigt ein anderes Signal |
| `range(von, bis, teilung, n)` | Messbereich. Teilung 0 lässt sie, wie sie ist |
| `caution(ab, n)`, `warning(ab, n)` | Verschiebt den gelben oder roten Bereich mit seiner Marke, oder legt ihn an |
| `named(text, n)`, `decimals(stellen, n)` | Beschriftung, Nachkommastellen |
| `text(1.2f)` | Größe aller Schriften der Gruppe |
| `rolling(…)` | [Rollende Ziffern](#13-rollende-ziffern) |
| `set(Prop::Name, wert, n)` | Jede andere Eigenschaft |

**Nur ein Teil einer Gruppe:** `only(gruppe, n)` nimmt das n-te Instrument heraus.

```cpp
void teil() { display.add(only(clusters::mvp, 0), daten).place(10, 10); }
```

`n` sagt, welche von mehreren gemeint ist. Gezählt wird ab 0 in der Reihenfolge, in der gezeichnet wird, je Eigenschaft für sich. Ohne Angabe gilt 0.

**Welche Eigenschaften gibt es?** Alle Nummern und Werte der 146 Einzelinstrumente stehen in der [Referenz](PARTS.md). Einfacher ist der Baukasten: dort einstellen und den Code übernehmen.

- Texte, Signale und Schalter müssen erhalten bleiben, wie überall in rmui. Bei `Prop::Flag` übergibst du eine Variable vom Typ `bool`, deren Zustand angezeigt wird.
- Gibt es die Eigenschaft nicht, bleibt alles unverändert und der Normbericht nennt `SET-01`.
- `set` funktioniert auch bei einzelnen Instrumenten: `display.add(Dial{rpm}).place(0, 0).set(Prop::High, 120)`.

---

## 10. Eigene Gruppen

Eine Gruppe ist eine Funktion, die Instrumente platziert, plus das Display, für das sie entworfen wurde.

```cpp
struct Triebwerk { Signal<Percent> n1, n2; Signal<Celsius> egt; };

void zeichne_triebwerk(Frame& f, Triebwerk& t) {
    Rect a = f.area();                                                   // Entwurfsfläche, hier 600 x 200
    f.add(Dial{t.n1}.range(0, 100).warning(95).named("N1")).fit(a.cell(3, 1, 0, 0));
    f.add(Dial{t.n2}.range(0, 100).warning(95).named("N2")).fit(a.cell(3, 1, 1, 0));
    f.add(Dial{t.egt}.range(0, 1000).warning(850).named("EGT")).fit(a.cell(3, 1, 2, 0));
}
const Block<Triebwerk> triebwerk{
    "triebwerk", zeichne_triebwerk,
    {600, 200, 115, 38},                                                 // Entwurf: Pixel und Millimeter
    {Context::Cockpit, &themes::ColorMfd, 300}};                         // Einsatz, Theme, Abstand in mm

Triebwerk links, rechts;                                                 // je ein Datensatz
void zwei_triebwerke() {
    display.add(triebwerk, links).place(0, 0);
    display.add(triebwerk, rechts).place(0, 240, 0.7f);
}
```

- Die Funktion rechnet immer in **ihren eigenen** Pixeln. Das Umrechnen auf Ort und Zoom übernimmt rmui.
- Der Abstand im Entwurf muss zur Fläche passen: Ist er zu groß, werden die Instrumente kleiner als die Norm erlaubt.
- Gruppen dürfen Gruppen enthalten: `f.add(triebwerk, t).place(…)`.
- `f.waive(…)` begründet eine Normabweichung nur für diese Gruppe.
- `f.page(1).add(…)` und `f.follow(variable)` geben einer Gruppe eigene Seiten.

---

## 11. Seiten, Tasten und Touch

Ein Display hat bis zu 6 Seiten. Sichtbar ist immer eine:

```cpp
void seiten() {
    display.page(0).add(Dial{rpm}.range(0, 100));
    display.page(1).add(Dial{egt}.range(0, 1000));
    display.show(1);
}
```

Statt `show()` kann eine Variable die Seite bestimmen. Das passt zu Tasten im Bild:

```cpp
int seite = 0;
void tastenfeld() {
    display.follow(seite);
    for (int i = 0; i < 2; ++i)                             // Tasten auf beiden Seiten
        display.page(i).add(KeyPanel{seite}
            .key("ENG", 0, 0, 480, 1000, 0)                 // x, y, Breite, Höhe in Promille, Wert
            .key("TEMP", 520, 0, 480, 1000, 1)).at({0, 400, 300, 80});
}
void beruehrt(int x, int y) { display.touch(x, y); }        // Pixel vom Touch-Controller
```

Einen Treiber für Touch-Controller enthält rmui nicht. Rufe `touch()` aus derselben Aufgabe auf, die auch zeichnet. Echte Taster setzen einfach die Variable.

---

## 12. Alarme

`Alerts` verwaltet Meldungen nach MIL-STD-411F mit drei Stufen: `Warning` (sofort handeln, rot), `Caution` (bald handeln, gelb), `Advisory` (Hinweis).

```cpp
Alerts alarme;
enum { FEUER, TANK };

void alarme_einrichten() {
    alarme.define(FEUER, Level::Warning, "ENG FIRE");       // Text muss erhalten bleiben
    alarme.define(TANK, Level::Caution, "FUEL LOW");
    display.add(MasterLight{alarme, Level::Warning}).place(0, 0);
    display.add(AlertList{alarme}).place(0, 80);
}
void alarme_pruefen(float temperatur, float liter) {
    alarme.set(FEUER, temperatur > 900);                    // auslösen oder aufheben
    alarme.set(TANK, liter < 50);
}
void taste_quittieren() { alarme.acknowledge(); }           // Master geht aus, Meldung bleibt
```

- Höchstens 24 Alarme. Neuere stehen innerhalb ihrer Stufe oben.
- Kommt ein Alarm nach dem Aufheben wieder, leuchtet der Master erneut.
- Alarme leuchten **dauerhaft**, so verlangt es die Norm im Cockpit. `Options::flash_alerts` lässt sie blinken und wird gemeldet.
- Einen Ton gibt rmui nicht aus. `alarme.master(Level::Warning)` sagt dir, wann einer nötig ist.

---

## 13. Rollende Ziffern

![Trommelzählwerke](images/drums.png)

**Für alle Zahlen eines Displays:**

```cpp
void rollen() {
    Options o;
    o.rolling_digits = true;                 // die letzte Ziffer läuft stufenlos, die anderen drehen beim Übertrag
    display.options(o);
}
```

**Für ein Instrument oder eine Gruppe:** `rolling()` geht bei jeder Anzeige mit Zahlen, auch bei den fertigen aus den Verkehrsflugzeugen:

```cpp
void rollen_einzeln() {
    display.add(clusters::parts::ecam_n1_1, daten).place(0, 0).rolling();             // stufenlos
    display.add(clusters::parts::ecam_egt1, daten).place(200, 0).rolling(Roll::Snap); // rollt weiter und rastet ein
    display.add(Readout{ias}).place(400, 0).rolling(Roll::Off);                       // springt, auch wenn das Display rollt
}
```

| Angabe | Wirkung |
| --- | --- |
| `Roll::Smooth` | Die letzte Ziffer läuft stufenlos mit. Standard von `rolling()` |
| `Roll::Snap` | Geänderte Ziffern rollen in 0,2 s weiter und ruhen dann, höchstens 2-mal pro Sekunde |
| `Roll::Off` | Ziffern springen |
| `Roll::Inherit` | Wie die umgebende Gruppe oder das Display |

Es gilt immer die innerste Angabe. Das Aussehen ändert sich nicht: Zahlen ohne Rahmen bekommen auch beim Rollen keinen.

**Als Trommelzählwerk mit eigenem Fenster** (`Dial`, senkrechtes `Tape`, `CounterPointer`, `Readout`, `EngineGauge`):

```cpp
void zaehlwerke() {
    display.add(Dial{alt}.revolution(1000).drum(Drum{5}.step(20).smooth())).place(0, 0);   // letzte Rolle 00, 20, 40
    display.add(Readout{ias}.drum(Drum{3}.size(1.5f))).place(0, 300);                       // rastet ein
    display.add(AltitudeTape{alt}.drum(Drum{5}.step(20).smooth().glass())).place(400, 0);  // ein gemeinsames Fenster
}
```

| Zusatz | Wirkung |
| --- | --- |
| `Drum{stellen, nachkomma}` | Anzahl der Rollen |
| ohne Zusatz | Rollt in 0,2 s zur nächsten Zahl und ruht dann, höchstens 2-mal pro Sekunde |
| `smooth()` | Folgt dem Wert stufenlos |
| `step(20)` | Letzte Rolle zählt 00, 20, 40 … |
| `glass()` | Ein Fenster statt einzelner Trommeln |
| `size(1.5f)` | Größe relativ zur Schrift |

Stufenlos laufende Ziffern sind nach Norm schlechter genau abzulesen. Betroffene Anzeigen erscheinen deshalb im Normbericht.

---

## 14. Größe, Abstand, Farben: Optionen

Ohne Angaben gelten die Normwerte für ein Cockpit bei 60 cm Abstand. **Stelle als Erstes den Abstand richtig ein**, er bestimmt alle Größen.

```cpp
void optionen() {
    Options o;
    o.context = Context::Cockpit;
    o.viewing_mm = 450;                      // Auge zum Display
    o.theme = &themes::Classic;
    o.target_fps = 30;
    display.options(o);                      // geht jederzeit, auch im Betrieb
}
```

| Feld | Standard | Bedeutung |
| --- | --- | --- |
| `context` | `Cockpit` | Einsatz, bestimmt die Schriftgröße, siehe unten |
| `viewing_mm` | 600 | Abstand Auge zum Display |
| `text_scale` | 1 | Schrift relativ zur Norm |
| `mark_scale` | 1 | Skalenstriche relativ zur Norm |
| `theme` | `ColorMfd` | Farben |
| `target_fps` | 30 | Bildrate, die `poll()` anstrebt |
| `digit_hz` | 1 | Wie oft genau abzulesende Zahlen wechseln |
| `gross_hz` | 4 | Wie oft Zahlen neben Zeiger oder Band wechseln |
| `rolling_digits` | aus | [Kapitel 13](#13-rollende-ziffern) |
| `flash_alerts` | aus | Alarme blinken |
| `clear_black` | aus | Schwarz ist durchsichtig: Was hinter einem Instrument oder Block liegt, scheint durch dessen Hintergrund. Der Baukasten schaltet es ein. Braucht nur bei Überlappung zusätzlichen Platz für einen Streifen im zweiten Wert von `Display<…>`, bei 320 Pixeln Breite und 16 Zeilen 10 KB. Reicht er nicht, deckt Schwarz ab, und der Normbericht meldet es |
| `flash_fast_hz`, `flash_slow_hz` | 3,75 und 1,25 | Blinkfrequenzen |

| Einsatz | Schrifthöhe | Für |
| --- | --- | --- |
| `Context::Cockpit` | 24′ | Anzeigen im Flug |
| `Context::Hud` | 28′ | Head-up-Display |
| `Context::Helicopter` | 24′ | Hubschrauber |
| `Context::Ground` | 15′, mindestens 10′ | Schreibtisch, Werkstatt, Fahrzeug. **Passt am meisten auf kleine Displays** |

′ steht für Winkelminuten: 24′ sind bei 60 cm 4,2 mm, bei 25 cm 1,7 mm.

**Themes:** `ColorMfd`, `Airliner`, `GeneralAviation`, `Classic`, `HudGreen`, `NvisA`, `NvisB`, `MonoGreen`, `MonoYellow`, `MonoOrange`, `MonoRed`, `MonoWhite`, `MonoBlue`. Die NVIS-Themes bilden nur das Aussehen nach und machen kein Display nachtsichttauglich. `MonoBlue` wird gemeldet, weil die Norm Blau auf einfarbigen Displays ausschließt.

---

## 15. Der Normbericht

`begin()` prüft jede Anzeige gegen die Normen. Abweichungen werden gezeichnet **und** gemeldet, nicht verhindert.

```cpp
void bericht() {
    const Report& r = display.report();
    for (int i = 0; i < r.size(); ++i) {
        const RuleInfo& regel = info(r[i].rule);
        printf("%s: %s (ist %.1f, Grenze %.1f, %s)%s\n", regel.id, regel.text,
               double(r[i].measured), double(r[i].limit), regel.source, r[i].waived ? " begruendet" : "");
    }
    printf("%d Verstoesse gegen Muss-Regeln\n", r.violations());
}
```

Geprüft wird die sichtbare Seite. Im Emulator steht dasselbe unter **Norm**, auf Deutsch.

Eine bewusste Abweichung begründest du. Sie bleibt im Bericht, zählt aber nicht mehr als Verstoß. Je Display sind 10 Begründungen möglich:

```cpp
void begruenden() { display.waive(Rule::DialSweep, "Nachbau eines vorhandenen Instruments"); }
```

Häufige Meldungen:

| Regel | Bedeutung | Abhilfe |
| --- | --- | --- |
| `TEXT-01` | Schrift zu klein für diesen Abstand | Zoom oder `text_scale` erhöhen, Abstand prüfen, `Context::Ground` |
| `SCALE-03` | Skalenstriche zu klein oder zu eng | Instrument größer, gröbere Teilung |
| `SCALE-04` | Skala beginnt nicht bei null | `origin_justified()`, wenn es Absicht ist |
| `CODE-02` | Zu viele oder zu ähnliche Schriftgrößen | Gleiche Zooms verwenden |
| `FIT-01` | Inhalt passt nicht hinein | Mehr Platz geben |
| `FIT-02` | Instrumente überlappen oder ragen hinaus | Positionen prüfen |
| `PERF-02` | Der Bus schafft die Ziel-Bildrate nicht | Schnellerer Bus oder kleineres Ziel |
| `MEM-01` | Speicher voll, **Instrumente fehlen** | Zweites Maß von `Display` erhöhen |
| `DATA-01` | Alter einer gebundenen Variable unbekannt | `set()` statt `bind()` |
| `INFO-01` | Für diese Darstellung liegt keine Norm vor | Nur ein Hinweis |

Alle Regeln mit Fundstelle stehen in [`norms.cpp`](../rmui/src/norms.cpp), die Herleitung im [Plan, Kapitel 2](../PLAN.md#2-was-die-normen-wirklich-verlangen).

---

## 16. Displays: Liste, Auswahl, eigene anbinden

Voraussetzung ist ein Displaycontroller mit eigenem Bildspeicher. HDMI, DSI und E-Paper werden nicht unterstützt.

| Funktion in `panels::` | Auflösung | Farbe |
| --- | --- | --- |
| `st7789_320x240`, `st7789_240x240` | 320×240, 240×240 | 16 bit |
| `ili9341_320x240` | 320×240 | 16 bit |
| `st7796_480x320` | 480×320 | 16 bit |
| `ili9488_480x320` | 480×320 | über SPI 18 bit, sonst 16 bit |
| `gc9a01_240` | 240×240 rund | 16 bit |
| `co5300_466` | 466×466 rund | 16 bit |
| `ssd1963_800x480` | 800×480 | 16 bit |
| `ssd1306_128x64`, `ssd1306_128x32` | 128×64, 128×32 | 1 bit |
| `ssd1309_128x64`, `sh1106_128x64`, `st7565_128x64` | 128×64 | 1 bit |
| `ssd1322_256x64` | 256×64 | 16 Graustufen |
| `ssd1327_128x128` | 128×128 | 16 Graustufen |

Die Treiber sind gegen simulierte Controller geprüft, nicht gegen echte Module.

**Vor dem Kauf** im Emulator Displaymodell und Bus wählen. Unter dem Bild steht, wie viele Bilder pro Sekunde der Bus höchstens schafft. Ein Anhalt für volle Bilder: 320×240 über SPI mit 62,5 MHz schafft rechnerisch 46, 480×320 über SPI nur 23.

**TE-Leitung:** Führt das Modul sie heraus, schließe sie an. Dann entstehen keine Risse im Bild.

### OLED-Controller über SPI

SSD1306, SSD1309, SH1106, ST7565 und SSD1327 erwarten auch Parameter als Befehl:

| Port | Einstellung |
| --- | --- |
| Arduino | vierter Parameter von `ino::SpiIo` auf `true` |
| RP2350 | `io.args_as_command = true;` |
| STM32 | dritter Parameter von `stm32::SpiIo` auf `true` |
| ESP32 | `dc_low_on_param` in der IDF-Konfiguration |

### Anderes Display, bekannter Befehlssatz

Die meisten Farbcontroller verstehen dieselben Befehle (0x2A, 0x2B, 0x2C). Dann reichen Maße und Initialisierungsfolge:

```cpp
// Befehl, Anzahl Parameter, Parameter ...; init::kDelay, ms; init::kEnd
const uint8_t mein_start[] = {0x01, 0, init::kDelay, 150, 0x11, 0, init::kDelay, 120, 0x29, 0, init::kEnd};

MipiPanel mein_display(Io& io) {
    PanelDesc d = panels::describe(320, 172, 34.0f, 18.3f, {BusKind::Spi, 40000000}, false);   // Pixel, mm, Bus, TE
    return {io, d, mein_start, 0x60, 0, 34};    // Drehung und Farbfolge (madctl), Versatz x und y
}
```

Die **aktive Fläche in Millimetern** muss stimmen. Aus ihr folgen alle Größen.

### Ganz anderer Controller oder anderes Board

- **Controller:** von `Panel` ableiten und `desc()` und `write(y, zeilen, daten, bytes)` schreiben, bei DMA zusätzlich `wait()`.
- **Board:** von `Io` ableiten und `reset`, `delay_ms`, `command`, `pixels` schreiben, bei DMA zusätzlich `wait()`. Vorlage: [`ports/arduino.hpp`](../rmui/include/rmui/ports/arduino.hpp).

---

## 17. Mehrere Displays

```cpp
void drei_displays(DisplayBase& a, DisplayBase& b, DisplayBase& c) {
    DisplayGroup cockpit{a, b, c};
    cockpit.begin();
    for (;;) cockpit.poll(mikrosekunden());         // gemeinsame Zeit, also gleichzeitiges Blinken
}
```

Dieselben Signale dürfen auf mehreren Displays erscheinen. Hängen Displays am selben Bus, teilen sie sich dessen Bandbreite.

---

## 18. Speicher und Bildrate

### Die drei Maße von `Display`

```
Display<Streifenpuffer, Instrumentenspeicher, Anzahl der Puffer>
```

| Maß | Standard | Wahl |
| --- | --- | --- |
| Streifenpuffer in Bytes | 10240 | Breite × Bytes je Pixel × Zeilen. Bytes je Pixel: 2 bei Farbe, 3 bei 18 bit, 1 bei Graustufen und 1 bit |
| Instrumentenspeicher in Bytes | 8192 | Summe aller Instrumente |
| Anzahl der Puffer | 2 | 2 bei DMA (zeichnen, während gesendet wird). 1 spart RAM und ist ohne DMA gleich schnell |

Mehr Zeilen je Streifen bedeuten mehr RAM und weniger Aufwand. 8 bis 16 Zeilen sind ein guter Anfang. SSD1306-artige Displays brauchen mindestens 8 Zeilen.

Ist der Streifenpuffer zu klein, liefert `begin()` `false`. Ist der Instrumentenspeicher zu klein, fehlen Instrumente und der Bericht nennt `MEM-01`. Den Bedarf liest du nach `begin()` ab: `display.stats().arena_used`.

Richtwerte je Instrument, auf dem PC gemessen (auf 32-bit-Controllern etwas weniger):

| Instrument | Bytes | | Instrument | Bytes |
| --- | --- | --- | --- | --- |
| `Readout` | 230 | | `Table` | 650 |
| `Attitude`, `Hsi` | 250 | | `AlertPanel` | 720 |
| `LinearScale`, `StripGauge` | 320 | | `TrendGraph` | 790 |
| `Tape` | 400 | | `TacticalMap` | 1100 |
| `Dial` | 420 | | `Mimic` | 1420 |
| `EngineDial` | 490 | | `Sketch` | 7200 |
| `Symbol` und die Grafikelemente | 490 | | `SketchOf<12>` | 1190 |

Dazu kommen je 48 Bytes für Bausteine mit `place`, `fit` oder ohne Ortsangabe und 270 Bytes je Gruppe. Die Verkehrsflugzeug-Gruppen brauchen 7 bis 22 KB.

### UNO R4

| Beispiel | Flash (256 KB) | RAM (32 KB) |
| --- | --- | --- |
| `OneGauge`, 240×240 | 29 KB | 7,7 KB |
| `OledGauge`, 128×64 | 22 KB | 4,7 KB |
| `SerialGauge`, 320×240, Werte über USB | 34 KB | 10,7 KB |
| `Collage`, 320×240, vier Anzeigen | 42 KB | 11 KB |

Für den Prozessor des UNO R4 übersetzt, ohne Arduino-Kern und ohne Stack (geschätzt 2 KB).

### Bildrate messen

```cpp
void messen_einrichten() { display.clock(mikrosekunden); }     // Funktion, die Mikrosekunden liefert
void messwerte() {
    const Stats& s = display.stats();
    printf("Bild %u us, davon Warten auf den Bus %u us, verpasst %u, gesendet %u Bytes\n",
           unsigned(s.frame_us), unsigned(s.wait_us), unsigned(s.missed), unsigned(s.bytes));
}
```

- **Viel Warten:** Der Bus bremst. Höherer Takt, QSPI oder parallel.
- **Wenig Warten:** Das Rechnen bremst. Mit Optimierung übersetzen, weniger bewegte Fläche.
- **`missed` steigt:** `poll()` wird zu selten aufgerufen, oder das Bild dauert länger als `target_fps` erlaubt.

---

## 19. Eigenes Instrument schreiben

Meist genügt eine Gruppe oder ein `Sketch`. Für wirklich Neues leitest du von `Base` ab:

```cpp
class Fuellstand : public Base<Fuellstand> {
public:
    explicit Fuellstand(Signal<Percent>& v) { in_.s = &v; }
    Vec natural() const override { return {4, 12}; }                    // Breite und Höhe in Schrifthöhen
    void layout(const Style& s, Report& r) override {                   // bei Start und Änderung
        in_.check(r);
        if (float(bounds.w) < 2 * text_px(s)) r.add(Rule::DoesNotFit, float(bounds.w), 2 * text_px(s));
    }
    void latch(uint32_t now, const Style&) override { in_.latch(now); } // einmal je Bild: Wert übernehmen
    void draw(Canvas& c, const Style& s) const override {               // je Streifen: nur zeichnen
        if (!in_.ok()) { draw_failure(c, s, bounds, in_.v.state, text_px(s)); return; }
        int h = iround(float(bounds.h) * clamp(in_.value() / 100, 0.0f, 1.0f));
        c.fill({bounds.x, bounds.bottom() - h, bounds.w, h}, in_.value() < 20 ? Role::Caution : Role::Normal);
        c.frame(bounds, 2, Role::Primary);
    }
private:
    Input in_;
};
void benutzen() { display.add(Fuellstand{fuellung}).place(20, 20); }
```

- Farben immer als `Role`, nie als Farbwert. Dann funktionieren Themes und einfarbige Displays.
- `draw` läuft mehrmals je Bild und darf nichts verändern.
- Ungültige Werte immer mit `draw_failure` zeigen.
- Das Instrument wird kopiert. Es darf keinen Speicher anfordern und keinen Destruktor brauchen.

---

## 20. Fehlersuche

| Beobachtung | Wahrscheinliche Ursache |
| --- | --- |
| Display bleibt schwarz | `panel.begin()` fehlt, CS, DC oder RST vertauscht, falscher Controller, Hintergrundbeleuchtung nicht angeschlossen. Mit niedrigem Takt (10 MHz) testen |
| `begin()` liefert `false` | Streifenpuffer zu klein |
| Bild bleibt stehen | `poll()` wird nicht regelmäßig aufgerufen, oder die Zeit ist nicht in **Mikro**sekunden |
| Ausfallflagge statt Wert | Kein `set()`, zu selten `set()` oder Wert außerhalb der Grenzen des Signals |
| Einzelne Instrumente fehlen | `MEM-01` im Bericht: Instrumentenspeicher vergrößern |
| Eine Einstellung wirkt nicht | `SET-01` im Bericht: Die Gruppe hat diese Eigenschaft nicht, oder die Nummer ist zu groß. [Referenz](PARTS.md) |
| Werte über die serielle Leitung kommen nicht an | `errors()` steigt: Baudrate oder Schreibweise prüfen. `unknown()` steigt: Name nicht angemeldet. Beide bleiben 0: Zeilenende fehlt |
| Alles viel zu groß | `viewing_mm` passt nicht. Standard sind 60 cm |
| Alles viel zu klein oder zu groß trotz Abstand | Aktive Fläche in mm falsch |
| Farben vertauscht, Bild gedreht oder gespiegelt | `madctl`, vierter Parameter von `MipiPanel` |
| Bild verschoben | Versatz x und y, fünfter und sechster Parameter von `MipiPanel` |
| Farben negativ | Befehl 0x21 oder 0x20 in der Initialisierungsfolge |
| OLED zeigt Unsinn über SPI | [Parameter als Befehl](#oled-controller-über-spi) einstellen |
| OLED über I²C bleibt dunkel | Adresse 0x3D statt 0x3C |
| SH1106 um 2 Pixel verschoben | SSD1306-Treiber benutzt, `sh1106_128x64` nehmen |
| Riss im Bild bei Bewegung | TE-Leitung anschließen |
| Text ist Unsinn oder Programm stürzt ab | Signal, Text oder Schalter war eine lokale Variable und existiert nicht mehr |
| Zahlen springen nur einmal pro Sekunde | Absicht nach Norm. `digit_hz` erhöhen oder rollende Ziffern einschalten |

Hilft das nicht: Lade denselben Code im Emulator als Baukasten nach. Stimmt das Bild dort, liegt es an Anschluss, Takt oder Initialisierung.

---

## 21. Begriffe

| Begriff | Bedeutung |
| --- | --- |
| **Winkelminute (′)** | Größe, wie das Auge sie sieht. 60′ sind 1 Grad. Macht Größen unabhängig vom Abstand |
| **HUD** | Head-up-Display, Anzeige im Blickfeld |
| **PFD** | Primary Flight Display: Lage, Fahrt, Höhe, Kurs |
| **MFD** | Multifunktionsdisplay mit umschaltbaren Seiten |
| **HSI** | Kompassrose mit Kursablage |
| **ECAM, EICAS** | Triebwerks- und Warnanzeigen in Verkehrsflugzeugen |
| **Bug** | Marke für einen Sollwert auf der Skala |
| **Flight Director** | Kommandobalken, die eine Lage vorgeben |
| **N1, N2, EGT, FF** | Drehzahlen, Abgastemperatur, Kraftstofffluss eines Triebwerks |
| **NVIS** | Nachtsichtgeräte und passende Beleuchtung |
| **TE** | Tearing Effect: Leitung, die den passenden Moment zum Senden meldet |
| **D/C** | Leitung, die Befehle von Daten unterscheidet |
| **Streifen** | Einige Bildzeilen, die zusammen gezeichnet und gesendet werden |
| **Waiver** | Begründete Abweichung von einer Regel |
