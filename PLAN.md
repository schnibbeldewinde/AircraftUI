# RetroMil UI – Plan für Display-API und Browser-Emulator

Stand: 22.12.2026 · Kern, Treiber und Emulator gebaut, echte Hardware noch nicht getestet · Arbeitstitel der Bibliothek: `rmui`

## 0. Stand der Umsetzung

| Meilenstein | Stand |
| --- | --- |
| M0 Machbarkeit | PC und Browser fertig, Bilder identisch (Prüfsummen). **Board-Messung fehlt** |
| M1 Fundament | fertig |
| M2 Emulator | fertig: `dist/emulator.html` |
| M3 Kernkatalog | fertig, Normtests grün |
| M4 Plattformen | 16 Panel-Varianten gegen simulierte Controller geprüft. Ports für RP2350, ESP32, STM32 geschrieben, **nicht mit echtem SDK gebaut und nicht auf einem Board gelaufen** |
| M5 Restkatalog | fertig bis auf Zielmarken, Visier und die Bildüberlagerung |
| Nachtrag 23.12.2026 | Rollende Zählwerke und Nachbauten von ECAM, EICAS, PFD, Systembildern und Triebwerksmonitor (`rmui/include/rmui/clusters_airliner.hpp`). Von den Systemseiten gibt es ELEC AC und BLEED, die übrigen Tasten des Tastenfelds sind ohne Funktion |
| Bausteine 23.12.2026 | Jede Anzeige und jede fertige Gruppe ist ein Baustein mit Ort und Zoom (`place`, `fit`), Gruppen lassen sich schachteln. Beliebig viele Instrumente je Seite. Arduino-Paket mit Beispielen für den UNO R4, **nicht auf dem Board gelaufen** |
| M6 Baukasten | fertig: 119 Einzelinstrumente und Grafikelemente nach Typ, auch alle der Verkehrsflugzeuge, Ziehen, Rückgängig/Wiederholen, JSON, C++-Export |
| Einstellbarkeit 23.12.2026 | Jedes Instrument nennt seine Eigenschaften (`edit.hpp`). Fertige Gruppen sind über `signal`, `range`, `set` … änderbar, im Baukasten ebenso. Rollende Ziffern je Anzeige: aus, einrastend, stufenlos. Freie Proportionen für Gruppen |
| Designtool 23.12.2026 | Eigene Formen (`draw.hpp`) mit Bewegung nach Signal, Zerlegen von Tafeln, Tastenfeldern, Statuszeilen und Gruppen, Mehrfachauswahl, eigene Signale und Alarme, fertige Projekte als ZIP für vier Boards. **Projekte nur gegen Ersatz-Header übersetzt** |
| Serielle Werte 23.12.2026 | `Link` liest Textzeilen, der Emulator sendet sie über WebSerial. **Nur auf dem PC geprüft, nicht mit einem Board** |
| Board-Projekte 23.12.2026 | RP2350, ESP32-S3, STM32, dazu Arduino `SerialGauge`. Übersetzt gegen Ersatz-Header |
| M7 v1.0 | Anleitung in `docs/USER_GUIDE.md`. API noch nicht eingefroren |

**Noch offen:** Messung auf echter Hardware · RA8875-Treiber · PIO-Parallelbus und QSPI auf dem RP2350 · C-Schnittstelle · Aufnahme/Wiedergabe im Emulator · Smoothing und gruppiertes Setzen von Signalen · Ton-Ereignisse bei Alarmen.

**Abweichungen vom Plan:**

- **Unterschreitet eine Größe die Norm, wird das gemeldet, nicht blockiert.** `begin()` scheitert nur, wenn der Streifenpuffer zu klein ist. Grund: Abstand und Größe sollen einstellbar sein, Standard ist die Norm.
- **zig/clang statt Emscripten, einfaches HTML statt TypeScript/Vite.** Ein Werkzeug baut PC und Browser, der Emulator ist eine einzelne Datei.
- **Gleitkomma statt Festkomma.** Bitgleich auf PC und im Browser durch eigene Winkelfunktionen und `-ffp-contract=off`. Auf ARM noch nicht verglichen.
- **Strichbreite:** Der Hinweis „15′ bei hellen Strichen" in 1472H Fig. 25 passt nicht zu den 9′ Abstand der Nebenstriche in derselben Abbildung. Verwendet werden die Breiten aus der Tabelle (4′ und 3′). Bitte bei Gelegenheit gegenprüfen.

## 1. Ziel und Leitentscheidungen

Eine wiederverwendbare C++-Bibliothek, die normgerechte militärische Anzeigen und Anzeigen-Cluster auf RP2350, ESP32 und STM32 darstellt: mindestens 30 fps, geringe Latenz, Regeln aus den Normen eingebaut und standardmäßig erzwungen. Die Werte kommen aus Variablen im Programm; woher das Programm sie hat, ist nicht Sache der Bibliothek. Dazu ein Browser-Emulator, der **denselben** Code ausführt.

| # | Entscheidung | Grund |
| --- | --- | --- |
| E1 | Kern in C++17, ohne Heap nach dem Start, ohne Exceptions und RTTI | Läuft auf allen drei Familien, Laufzeit bleibt vorhersagbar |
| E2 | Kern kennt keine Hardware. Boards und Displays hängen an schmalen Schnittstellen | Neue Hardware ohne Änderung am Kern |
| E3 | Emulator = derselbe Kern als WebAssembly, keine Nachbildung in JavaScript | Was im Browser stimmt, stimmt pixelgenau auf dem Gerät |
| E4 | Gerendert wird in Streifen, nicht zwingend in ein Vollbild | 480×480 braucht als Vollbild 450 KiB, als 16-Zeilen-Streifen 15 KiB |
| E5 | Werte werden so spät wie möglich übernommen, es gibt keine Warteschlange | Geringste Latenz: immer der neueste Wert |
| E6 | Normregeln sind Code mit Regel-ID und Fundstelle, keine Kommentare | Prüfbar im Emulator und in automatischen Tests |
| E7 | Eigener kleiner Renderer statt LVGL | LVGL ist ein GUI-Toolkit. Wir brauchen rotierende Skalen, Ausstanzmasken, synchrones Blinken und feste Zeitbudgets. Eine LVGL-Brücke bleibt später möglich |
| E8 | Streng nach Norm. Es gibt kein freies „Spiel-Profil". Abweichungen nur einzeln und begründet | Vorgabe |
| E9 | Nur Displays mit eigenem Controller und Bildspeicher, Farbe und monochrom. Kein HDMI, DVI, Roh-RGB oder DSI | Vorgabe. Vereinfacht den Kern: kein Pflicht-Framebuffer |

**Abgrenzung:** Die Bibliothek setzt die in 2.1 gelisteten, per Software prüfbaren Regeln um. Helligkeit, Kontrast, Blickwinkel und Infrarot hängen vom Display ab und müssen gemessen werden. Das Ergebnis ist nicht zertifiziert und nicht für echte Luftfahrzeuge oder sicherheitskritische Anwendungen gedacht.

## 2. Was die Normen wirklich verlangen

Direkt in den Dokumenten nachgelesen ([Liste](README.md#normen-und-designguides), nicht im Repository). **Mehrere Werte der ersten Recherche (nicht im Repository) weichen davon ab.**

### 2.1 Regeln, die in die API eingehen

| ID | Regel | Quelle |
| --- | --- | --- |
| `FLASH-01` | Höchstens 2 Blinkfrequenzen, Abstand mindestens 2 Hz | 1472H 5.17.27.3 |
| `FLASH-02` | Schnell 3–5 Hz, langsam 1–2 Hz | 411F 4.1.3.5 |
| `FLASH-03` | Gleiche Frequenz blinkt synchron; An-Zeit ≥ Aus-Zeit, bevorzugt 50 % | 1472H 5.17.27.2/.4 |
| `FLASH-04` | Text, der gelesen werden muss, blinkt nicht. Stattdessen Rahmen oder Hintergrund | 1472H 5.17.27.5 |
| `FLASH-05` | Blinken muss quittierbar sein | 1472H 5.17.27.6 |
| `ALERT-01` | Warnungen im Cockpit leuchten grundsätzlich **dauerhaft**. Blinken möglichst vermeiden | 411F 5.1.3.4, 4.1.3.5 |
| `ALERT-02` | Master-Signal bleibt bis Quittierung oder Behebung an. Danach bleibt die Einzelmeldung stehen, das Master-Signal ist wieder scharf | 411F 4.1.3.8, 5.1.3.5 |
| `ALERT-03` | Ton endet spätestens nach 10 s | 411F 4.1.3.8 |
| `ALERT-04` | Warntext dunkel auf rotem Grund. Im NVIS-Modus umgekehrt: leuchtender Text auf dunklem Grund | 411F 5.1.3.2 |
| `TEXT-01` | Zeichenhöhe mindestens 10′ (soll 15′), im Flug vom Schleudersitz aus 24′, im HUD 28′, Warntexte 20′ | 1472H 5.17.18.2/.3, 5.2.2.15.9.1; 411F 5.1.3.2 |
| `TEXT-02` | Strichstärke 1/12 bis 1/6 der Zeichenhöhe | 1472H 5.17.18.4 |
| `TEXT-03` | Keine führenden Nullen bei Zahlenwerten | 1472H 5.17.18.10.6 |
| `CODE-01` | Höchstens 2 Helligkeitsstufen, Verhältnis mindestens 2:1 | 1472H 5.17.26.2 |
| `CODE-02` | Höchstens 3 Größenstufen, die größere mindestens 150 % der kleineren | 1472H 5.17.28 |
| `CODE-03` | Wird Inversdarstellung zum Alarmieren genutzt, ist sie nur dafür reserviert | 1472H 5.17.26.3 |
| `RATE-01` | Genau abzulesende Ziffern höchstens 1× pro Sekunde ändern, Trend- und Grobwerte 3–4× pro Sekunde | 1472H 5.17.22.1.1 |
| `RATE-02` | Lagedaten mindestens 15 Hz, Bewegung ohne Ruckeln | AC 25-11B 5.9 |
| `LAT-01` | Fluglage: höchstens rund 100 ms von der Messung bis zur Anzeige | 87213A 3.1; AC 25-11B 5.9 |
| `DATA-01` | Gültigkeit, Alter und Wertebereich prüfen. Fehlerflagge an der Stelle der betroffenen Anzeige | AC 25-11B 4, 6.2.1.7 |
| `HUD-01` | Steigen durchgezogen, Sinken gestrichelt. Sinklinien um den halben Winkel geneigt. Minuszeichen vor negativen Zahlen | USAF IFC-TR-91-01, Anh. A 7.1 |
| `HUD-02` | Steiglinien verjüngen sich 4:1, Aussparung um das Flugwegsymbol, höchstens 4 Linien gleichzeitig | ebd. 7.1, 7.2 |
| `HUD-03` | Runde Geschwindigkeitsanzeige: 10 Punkte = 100 kt, Ziffern in der Mitte | ebd. 1.1 |
| `SCALE-01` | Fest stehende Skala mit bewegtem Zeiger bevorzugen. Bewegte runde Skala mit festem Zeiger vermeiden, nur wenn nötig (z. B. Kompassrose) | 1472H 5.2.4.1.2, 5.1.2.3.7/.8 |
| `SCALE-02` | Teilung in Schritten von 1, 2 oder 5 (mal Zehnerpotenz). Höchstens 3 Strichgrößen, höchstens 9 Nebenstriche (ohne Mittelstrich höchstens 4) | 1472H 5.2.4.6 |
| `SCALE-03` | Strichlänge 27′/20′/12′ (Haupt/Mittel/Neben). Breite bei hellen Strichen auf dunklem Grund 15′. Abstand der Hauptstriche 86′, der Nebenstriche 9′ | 1472H Fig. 25 |
| `SCALE-04` | Skala beginnt bei null, außer es ist begründet. Ziffern stehen aufrecht, auch bei drehender Skala in Software | 1472H 5.2.4.7 |
| `DIAL-01` | Nur positive Werte unter 360°: Anfang zwischen 225° und 300°, Ende zwischen 60° und 135°, symmetrisch | 1472H 5.2.4.10.3 |
| `DIAL-02` | Volle Umdrehung oder mehr: Null oben. Plus/Minus: Null bei 12 oder 9 Uhr | 1472H 5.2.4.10.4/.5 |
| `DIAL-03` | Lücke zwischen Skalenenden mindestens 10°, außer bei Mehrfachumdrehung | 1472H 5.2.4.10.6 |
| `PTR-01` | Zeiger reicht bis an die kürzesten Striche, verdeckt weder Striche noch Ziffern. Spitze 40° Gesamtwinkel, so breit wie der Nebenstrich | 1472H 5.2.4.8 |
| `PTR-02` | Höchstens 2 Zeiger auf einer Achse. Ein Dreizeiger-Höhenmesser ist damit unzulässig | 1472H 5.2.4.8.10.1 |
| `PTR-03` | Zeiger rechts von senkrechten, unter waagerechten Skalen; Ziffern auf der Gegenseite | 1472H 5.2.4.8.5/.6 |
| `GROUP-01` | Gruppen so ausrichten, dass alle Zeiger im Normalbetrieb auf 9 Uhr (Reihe) oder 12 Uhr (Spalte) stehen | 1472H 5.2.4.8.10.2 |
| `ZONE-01` | Bereiche farbig oder gemustert. Reicht Farbe nicht (Dunkelheit, Monochrom), dann über die Form | 1472H 5.2.4.9 |
| `TAPE-01` | Bänder: größere Werte oben bzw. rechts | 1472H 5.1.2.3.6/.9 |
| `SEG-01` | 7-Segment nur für Zahlen, sonst 14/16 Segmente. Zeichen mindestens 16′, nur Großbuchstaben. Punktmatrix mindestens 5×7, besser 7×9 | 1472H 5.2.2.20 |
| `MONO-01` | Leuchtfarbe monochromer Matrix- und Segmentanzeigen: Grün, Gelb, Orange, Rot in dieser Reihenfolge. Blau vermeiden | 1472H 5.2.2.20.8 |
| `BAR-01` | Abweichungsbalken: Null in der Mitte, Normalbereich höchstens 10 % der Gesamtspanne | NUREG-0700 1.2.4-6/-7 |
| `NVIS-01` | Farborte: Green A (.088/.543), Green B (.131/.623), Yellow (.274/.622), Red (.450/.550), White (.190/.490) | 3009 Tab. II |

### 2.2 Notwendige Korrekturen an der ersten Recherche

| Dort steht | Richtig ist |
| --- | --- |
| Warnung blinkt mit 3–4 Hz | Norm: im Cockpit Dauerlicht. Blinken nur als dokumentierte Ausnahme |
| Warnung 3,0 Hz und Caution 1,5 Hz zulässig | Nur 1,5 Hz Abstand, gefordert sind 2 Hz. **Wir nehmen 3,75 Hz und 1,25 Hz**, beides geht bei 30 und 60 fps glatt auf |
| Ziffern mit 2–5 Hz aktualisieren | 1 Hz zum genauen Ablesen, 3–4 Hz für Trends |
| Kritische Werte 15–20′ | Im Flug vom Schleudersitz 24′, im HUD 28′ |
| Vier Schriftgrößen (10 bis 24 px) | Höchstens drei Stufen mit je mindestens Faktor 1,5 |
| Invers für Warnung **und** aktiven Modus | Entweder oder. Bei uns: invers = Alarm, Rahmen = aktiver Modus |
| `#00E065` = NVIS Green A, `#74E62E` = Green B | Beide liegen **außerhalb** der Toleranz. Green A und B sind mit sRGB nach meiner Rechnung gar nicht erreichbar, nur annäherbar. Gelb, Rot und Weiß passen |
| NVIS-Rot allgemein für Warnungen | Nur bei Klasse B. In Klasse A ist auch die Warnung gelb |

Echte NVIS-Tauglichkeit hängt zudem von der Infrarotstrahlung des Displays ab. Das kann Software nicht leisten; wir bilden nur das Aussehen nach.

### 2.3 Strenge, Einsatzkontext und Ausnahmen

**Streng ist der Normalfall.** Was eine Norm mit „shall" fordert, ist ein Fehler, wenn es verletzt wird. „Should" ergibt eine Warnung. Geprüft wird möglichst früh:

1. **Beim Übersetzen:** falsche Einheit, dritter Zeiger, unzulässige Skalenteilung bei festen Werten.
2. **Beim Start:** Schriftgröße, Strichabstände, Zahl der Größen- und Blinkstufen, Bildrate. `report()` nennt jede Abweichung im Klartext.
3. **Im Betrieb:** Alter und Gültigkeit der Werte, Bildrate.

**Der Einsatzkontext bestimmt die Grenzwerte**, weil die Normen je nach Einsatz Verschiedenes fordern:

| Kontext | Zeichenhöhe | Besonderheit |
| --- | --- | --- |
| `Cockpit` (Standard) | 24′ | Alarme nach 411F, Dauerlicht |
| `Hud` | 28′ | USAF-Bericht 1990, AC 25-11B Anhang F |
| `Helicopter` | 24′ | Symbole nach 1295A |
| `Ground` | mindestens 10′, soll 15′ | 1472H allgemein, Lagedarstellung nach 2525 |

**Rangfolge bei Widersprüchen:** Spezialnorm des Kontexts, dann 1472H, dann 759C, zuletzt ergänzende Leitfäden (AC 25-11B, HF-STD-001B, NUREG-0700, Def Stan 00-25). NUREG-0700 und AC 25-11B sind zivil; sie füllen nur Lücken.

**Ausnahmen** gibt es nur einzeln und mit Begründung. Sie erscheinen im Prüfbericht:

```cpp
display.waive(Rule::DIAL_01, "Nachbau eines vorhandenen Instruments");
```

## 3. Hardware

### 3.1 Zielplattformen

| Plattform | Stärken | Grenzen | Empfohlener Einsatz |
| --- | --- | --- | --- |
| **RP2350** | 520 KB SRAM, 2 Kerne, PIO für SPI, QSPI und parallele Busse | Kein Grafikbeschleuniger, externes RAM relativ langsam | 1–4 Displays bis 480×480 |
| **ESP32-S3** | SPI, QSPI, i80 (8/16 bit) | Große Puffer nur im langsameren PSRAM, daher Streifen im internen RAM | 320×240 bis 480×480 |
| **STM32** (F4, H7, U5) | SPI, QSPI/OSPI, FMC/FSMC für parallele Displays, teils DMA2D | Große Unterschiede je Modell | Große Displays bis 800×480 am parallelen Bus |

Ältere und kleinere Modelle (ESP32 classic, C3) funktionieren mit kleinen Displays, sind aber keine Referenz.

### 3.2 Was der Bus hergibt

Vollbild ohne Teilaktualisierung, Farbe mit 16 bit, 90 % Bus-Effizienz (gerechnet, nicht gemessen):

| Display und Bus | Übertragung | max. fps | 30 fps? |
| --- | --- | --- | --- |
| 240×240, SPI 62,5 MHz | 16 ms | 61 | ja |
| 320×240, SPI 62,5 MHz | 22 ms | 46 | ja |
| 480×320, SPI 62,5 MHz | 44 ms | 23 | **nur mit Teilaktualisierung** |
| 480×320 mit 18 bit (z. B. ILI9488 über SPI) | 66 ms | 15 | **nein, meiden** |
| 480×320, 8-bit-Parallel 20 MHz | 17 ms | 59 | ja |
| 466×466 rund, QSPI 75 MHz | 13 ms | 78 | ja |
| 800×480, 16-bit-Parallel 20 MHz | 21 ms | 47 | ja |
| 128×64 monochrom, I²C 400 kHz | 26 ms | 39 | knapp |
| 128×64 monochrom, SPI 10 MHz | 1 ms | > 1000 | ja |
| 256×64 mit 16 Graustufen, SPI 10 MHz | 7 ms | 137 | ja |

**30 fps ist also zuerst eine Frage des Displays.** Die API berechnet das beim Start und meldet, wenn eine Kombination das Ziel nicht erreichen kann.

### 3.3 Unterstützte Displays

Voraussetzung: Controller mit eigenem Bildspeicher. Die Bibliothek beschreibt ein Display über Eigenschaften, nicht über eine feste Modell-Liste:

| Eigenschaft | Unterstützt |
| --- | --- |
| **Bus** | SPI (3/4-Draht), Dual/Quad-SPI, 8080 und 6800 parallel mit 8/16 bit, I²C |
| **Pixelformat** | RGB565, RGB666, RGB332, 4/2 bit Graustufen, 1 bit |
| **Speicheraufbau** | zeilenweise oder in 8-Pixel-Seiten (typisch für OLED) |
| **Form** | rechteckig oder rund, Drehung in 90°-Schritten, Versatz im Bildspeicher |
| **Sync** | TE-Leitung, sonst Zeitraster (dann sind Bildrisse möglich) |

**Mitgelieferte Treiber, geplant:** ST7789, ST7796, ILI9341, ILI9488, GC9A01, CO5300 (Farbe); SSD1306, SH1106, SSD1309, ST7565 (1 bit); SSD1322, SSD1327 (Graustufen); SSD1963, RA8875 (groß, parallel).

**Eigenes Display anbinden:** Initialisierungsfolge, Fensterbefehl und Pixelformat angeben. Für die vielen Controller mit gemeinsamem Befehlssatz (MIPI DCS) reicht meist die Initialisierungsfolge:

```cpp
constexpr PanelDesc my_panel{
    .size = {320, 480}, .active_area_mm = {49.0f, 73.4f},
    .format = PixelFormat::RGB565, .protocol = Protocol::MipiDcs,
    .init = my_init_sequence, .sync = Sync::TE,
};
```

Die **aktive Fläche in mm** ist Pflicht. Ohne sie lassen sich Winkelminuten und damit fast alle Größenregeln nicht prüfen.

E-Paper hat zwar einen Controller, erreicht aber keine 30 fps und ist nicht vorgesehen.

### 3.4 Monochrom ist ein eigener Entwurf

- **1 bit kennt keine Kantenglättung.** Dafür gibt es pixelgenaue Schriften und eigene Linienregeln, kein Umrechnen des Farbbilds.
- **Farbe fällt als Kodierung weg.** Warnung, Vorsicht und Hinweis unterscheiden sich dann durch Text, Rahmen, Inversfläche und Form, Skalenzonen durch Form (`ZONE-01`).
- **Zwei Helligkeitsstufen** gibt es nur mit Graustufen. Bei 1 bit ersetzt die Linienart sie.
- Warnmeldungen erscheinen auch hier dauerhaft, nicht blinkend.

### 3.5 Was streng nach Norm auf kleine Displays passt

Rechnung für ein rundes 1,28″-Display (240×240) bei 50 cm Abstand: Es ist nur 224′ groß. Hauptstriche werden 29 px lang, Zeichen mit 24′ 26 px hoch. Bei 86′ Strichabstand passen auf einen 270°-Bogen **etwa 5 Hauptstriche**, mit Platz für die Ziffern eher weniger. Dicht beschriftete Rundinstrumente im Stil alter Cockpits brauchen ein größeres Display oder einen kürzeren Abstand. Die Bibliothek wählt die Teilung passend zum Platz und meldet, wenn es keine zulässige gibt.

## 4. Architektur

```
 Anwendung        beliebige Variablen im Programm
      │  set(Wert)                       
 ─────▼──────────────────────────────────────────────  API
 Signale          Wert + Einheit + Zeit + Gültigkeit
 Alarme           Warning / Caution / Advisory, Quittierung
 Seiten           NAV · A/A · A/G, Declutter-Stufen
      │
 Instrumente      Skala · Leiter · Band · Rundinstrument · Liste · Karte
      │           lesen nur Signale, erzeugen Zeichenbefehle
 Normschicht      Kontext, Regelprüfung, Themes, Winkel→Pixel
      │
 Renderer         Zeichenliste → Streifen → Pixel (geglättet)
 ─────┼──────────────────────────────────────────────  Portierungsgrenze
 Panel-Treiber    Farbe · Graustufen · 1 bit (siehe 3.3)
 Bus              SPI · QSPI · 8080/6800 parallel · I²C
 Plattform        RP2350 · ESP32 · STM32 · WebAssembly · PC
```

Abhängigkeiten zeigen nur nach unten. Eine neue Plattform implementiert Bus, Uhr und Sync, mehr nicht.

### 4.1 Verzeichnisse

```
rmui/
  core/         Signale, Alarme, Szene, Uhr, Mathe
  render/       Zeichenliste, Rasterizer, Streifen, Pixelformate, Fonts
  norms/        Regeln mit ID und Quelle, Kontexte, Themes
  instruments/  einzelne Anzeigen
  clusters/     fertige Zusammenstellungen
  drivers/      panel/ und bus/
  ports/        rp2350/ esp32/ stm32/ wasm/ host/
  capi/         C-Schnittstelle (für WASM, C, Rust, MicroPython)
  tools/        Font-Konverter, Layout → C++
emulator/       Web-Oberfläche (TypeScript, Vite)
examples/       laufen unverändert auf Gerät und im Browser
tests/          Unit-, Bild- und Normtests
```

## 5. Die API

Entwurf, Namen noch änderbar.

### 5.1 Einfachster Fall

```cpp
#include <rmui/rmui.hpp>
#include <rmui/ports/rp2350.hpp>

rmui::Signal<rmui::Knots> ias;
rmui::Signal<rmui::Feet>  alt;

int main() {
    auto panel = rmui::rp2350::st7789({.spi = 0, .sck = 18, .mosi = 19,
                                       .cs = 17, .dc = 20, .te = 21,
                                       .size = {320, 240},
                                       .active_area_mm = {48.8f, 36.6f}});

    rmui::Display<rmui::Pages<1>> hud{panel, {
        .theme      = rmui::themes::HudGreen,
        .context    = rmui::Context::Hud,      // legt die Normgrenzen fest
        .viewing_mm = 600,
        .target_fps = 60,
    }};

    hud.page(0).add(rmui::SpeedTape{ias}.at(rmui::Anchor::Left));
    hud.page(0).add(rmui::AltitudeTape{alt}.at(rmui::Anchor::Right));

    for (;;) {
        ias.set(my_speed);       // jederzeit, auch aus dem zweiten Kern
        alt.set(my_altitude);
        hud.poll();              // blockiert nicht
    }
}
```

### 5.2 Signale

Werte kommen aus normalen Variablen. Dafür gibt es zwei Wege:

```cpp
ias.set(my_speed);                       // empfohlen: Zeitstempel und Gültigkeit inklusive
auto oil = rmui::bind<Bar>(my_oil);      // Variable direkt anbinden, wird je Frame gelesen
auto oil = rmui::bind<Bar>(my_oil, my_oil_valid);   // mit Gültigkeits-Variable
```

Eine nackte Variable sagt nicht, ob sie noch aktualisiert wird. Bei `bind` sind deshalb nur Wertebereich, NaN und die Gültigkeits-Variable prüfbar, das Alter nicht. `DATA-01` ist dann nur teilweise erfüllt, der Prüfbericht weist darauf hin.

```cpp
Signal<Degrees> pitch{{
    .range   = {-90, 90},
    .max_age = 200ms,              // danach "veraltet"
    .smooth  = Smoothing::None,    // Glättung kostet Latenz, daher nie automatisch
}};

pitch.set(12.5f);                  // Zeitstempel: jetzt
pitch.set(12.5f, sample_time_us);  // Zeitstempel der Messung, für ehrliche Latenzwerte
pitch.invalidate();                // Sensor ausgefallen → Flagge statt 0
```

- Einheiten sind Typen. `Knots` an einen Höhenmesser zu hängen, ist ein Compilerfehler.
- Schreiben ist aus Interrupts und dem zweiten Kern sicher.
- Zusammengehörige Werte (Pitch, Roll, Kurs) lassen sich als Gruppe setzen, damit nie halb alte Lagen erscheinen.

### 5.3 Cluster und Seiten

```cpp
auto& nav = display.page("NAV");
nav.grid(3, 2);
nav.cell(0, 0).add(AttitudeIndicator{pitch, roll});
nav.cell(1, 0).add(HorizontalSituation{heading, course, deviation});
nav.cell(2, 0).add(Dial{rpm}.scale(0, 110).redline(103).readout());
nav.cell(0, 1).span(3, 1).add(AlertList{alerts});

display.show("NAV");
display.declutter(Level::Combat);
```

Dieselbe Seite lässt sich als JSON beschreiben. Der Emulator bearbeitet dieses JSON, ein Werkzeug erzeugt daraus C++-Code. Das Gerät muss also kein JSON lesen.

### 5.4 Alarme

```cpp
alerts.define(ENG_FIRE, Severity::Warning, "ENG FIRE", Sound::Voice);
alerts.raise(ENG_FIRE);
alerts.acknowledge();     // Master aus, Meldung bleibt
alerts.clear(ENG_FIRE);
```

Sortierung, Farbe und Master-Logik folgen aus Schweregrad und Kontext. Ton wird als Ereignis gemeldet, die Ausgabe übernimmt die Anwendung.

### 5.5 Eigene Instrumente

```cpp
struct FuelBar : Instrument<FuelBar> {
    Signal<Percent>& fuel;
    void draw(Canvas& c, const Frame& f) const {
        auto v = f.read(fuel);
        if (!v.valid()) return c.failure_flag(bounds());
        c.rect(bounds(), Role::Secondary);
        c.fill(bounds().from_bottom(v.fraction()), Role::Primary);
    }
};
```

Gezeichnet wird mit **Rollen** (`Primary`, `Caution`, …) statt Farbwerten, Größen dürfen in Winkelminuten angegeben werden. Dadurch funktionieren Themes, Monochrom-Modus und Normprüfung auch mit eigenen Instrumenten.

### 5.6 Mehrere Displays

```cpp
DisplayGroup cockpit{left, center, right};   // gemeinsame Uhr: synchrones Blinken
cockpit.poll();                              // verteilt Busse und Kerne
```

Displays am selben Bus teilen sich die Bandbreite. Die Startprüfung rechnet das mit ein.

### 5.7 Fehler und Messwerte

- `display.begin()` liefert ein Ergebnis mit Klartext, zum Beispiel: *„480×320 über SPI 62,5 MHz: maximal 23 fps, Ziel 30"*.
- `display.stats()` liefert fps, Render- und Buszeit, Latenz (Mittel, Maximum), verpasste Frames, Speicherbedarf.
- Kein stiller Abbruch: Überläufe in fest reservierten Puffern werden gezählt und gemeldet.

## 6. Latenz und Bildrate

### 6.1 Ablauf eines Frames

```
TE/VSYNC ─► Werte übernehmen ─► Zeichenliste ─► Streifen 0 rendern ─► senden (DMA)
                                                 Streifen 1 rendern ─► senden …
```

Rendern und Senden überlappen sich, der zweite Kern übernimmt wo vorhanden das Rendern.

### 6.2 Zielwerte

| Größe | Muss | Ziel |
| --- | --- | --- |
| Bildrate (volle Bewegung) | ≥ 30 fps | 60 fps |
| 99 % der Frames | im Zeitbudget | – |
| `set()` bis Ende der Übertragung bei 30 fps | ≤ 70 ms (Maximum) | ≤ 50 ms (Mittel) |
| dasselbe bei 60 fps | – | ≤ 35 ms (Maximum) |
| Speicher ohne Framebuffer | ≤ 64 KiB | ≤ 40 KiB |

Rechnung für 30 fps: im ungünstigsten Fall 33 ms Warten auf den nächsten Frame plus 33 ms Rendern und Senden = 66 ms. Mit der Reaktionszeit des Panels bleiben wir unter den 100 ms aus `LAT-01`, sofern der Sensorweg kurz ist.

### 6.3 Maßnahmen

- Nur geänderte Bereiche senden. **Achtung:** Ein rollender Horizont ändert fast alles. Die Zusage gilt deshalb für Vollbild-Bewegung, nicht für den Glücksfall.
- Statische Teile (Skalenringe, Beschriftung) einmal vorbereiten.
- Festkomma in den innersten Schleifen, geglättete Linien und Bögen mit eigenem Rasterizer.
- Schriften als vorberechnete Bitmaps je Größe, rotierte Ziffern als Vektoren.
- DMA2D, PPA und NeoChrom erst als spätere Option. Der reine Software-Weg bleibt Referenz für die Bildtests.
- Bei Überlast erst Nebensächliches seltener zeichnen, Fluglage und Warnungen zuletzt.

## 7. Instrumente und Themes

### 7.1 Baukasten statt Einzelklassen

Fast alle Messanzeigen der Normen sind Kombinationen aus wenigen Merkmalen. Die API bildet genau diese ab:

| Merkmal | Möglichkeiten |
| --- | --- |
| **Skalenform** | Vollkreis · Teilkreis · Bogen · senkrecht · waagerecht |
| **Bewegung** | Zeiger bewegt (bevorzugt) · Skala bewegt · Skala im Fenster |
| **Wertebereich** | nur positiv · Plus/Minus um null · Mehrfachumdrehung · umlaufend (Kurs) |
| **Anzeigemittel** | Zeiger · Außenmarke · gefüllter Balken · Zeiger mit Zahl in der Mitte (Counter-Pointer) |
| **Teilung** | Schritte 1/2/5, zwei oder drei Strichgrößen, Punkte, linear (nichtlinear nur begründet) |
| **Zonen** | Farbe · Muster · Form · Grenzstrich |
| **Zusätze** | Zahlenwert · Sollwertmarke · Trendpfeil · Min/Max-Merker · Ausfallflagge |

```cpp
Dial{oil}.scale(0, 10).zone(0, 2, Zone::Danger).zone(3, 7, Zone::Normal);  // Teilkreis
Dial{vspeed}.scale(-20, 20).zero(Clock::Nine);                             // Plus/Minus
Dial{alt}.revolution(1000).second_pointer(10000);                          // Mehrfachumdrehung
CounterPointer{ias}.revolution(100).command(target);                       // HUD, 10 Punkte
ArcScale{flaps}.scale(0, 40);
LinearScale{temp}.vertical().scale(0, 120);
Tape{ias}.window(80).trend(accel).bug(vref);
```

Für `Dial` berechnet die Bibliothek Start- und Endwinkel, Teilung, Strichmaße, Zeigerlänge und Ziffernlage selbst nach `DIAL-*`, `SCALE-*` und `PTR-*`.

### 7.2 Vollständiger Katalog

**A. Skalen und Rundinstrumente**

| Darstellung | Beispiel | Quelle |
| --- | --- | --- |
| Teilkreis, nur positiv | Drehzahl, Öldruck | 1472H 5.2.4.10.3 |
| Vollkreis, Mehrfachumdrehung, 1 oder 2 Zeiger | Höhenmesser, Uhr | 1472H 5.2.4.10.4, 759C Fig. 5 |
| Kreis mit Null in der Mitte (9 oder 12 Uhr) | Variometer, Trimmung | 1472H 5.2.4.10.5 |
| Azimut, Nord oben, beziffert mindestens alle 30° | Peilung | 759C Fig. 5 |
| Bogenskala, auch mit Null in der Mitte und gespiegelt | Klappen, Abweichung | 1472H Fig. 29 |
| Senkrechte und waagerechte Skala | Temperatur, Tank | 1472H 5.2.4.8.5, Fig. 29 |
| Drehende Skala, ganz oder im Fenster (nur wenn nötig) | Kompassrose | 1472H 5.1.2.3.8, Fig. 26 |
| Band senkrecht oder waagerecht | Fahrt, Höhe, Kurs | 1472H 5.1.2.3.9, AC 25-11B A.4 |
| Counter-Pointer, 10 Punkte mit Zahl in der Mitte | HUD-Fahrt und -Höhe | USAF 1.1, 4.1 |
| Gruppe mit ausgerichteten Zeigern | Triebwerke | 1472H 5.2.4.8.10.2 |

**B. Zahlen und Text**

| Darstellung | Quelle |
| --- | --- |
| Ziffernfeld mit festen Stellen, springend | 1472H 5.17.22, Def Stan 00-25-7 9.1 |
| Rollenzählwerk (Trommel) | 759C 5.2.6.2, AC 25-11B 5.7.2 |
| 7-, 14-, 16-Segment und Punktmatrix | 1472H 5.2.2.20 |
| Tabelle, Liste, Checkliste | 1472H 5.17.20 |

**C. Balken und Verläufe**

| Darstellung | Quelle |
| --- | --- |
| Balken, einzeln, gruppiert, gestapelt | NUREG-0700 1.2.4 |
| Abweichungsbalken | NUREG-0700 1.2.4-6 |
| Thermometer-Balken mit Skalenlinien | 1295A 4.1.12.2 |
| Zeitverlauf, Kurven mit Grenzwert, gefüllte Bänder | 1472H 5.17.21.2, NUREG-0700 1.2.5 |
| Histogramm, Streudiagramm, Kreisdiagramm (nur für Anteile) | 761A 5.3.8, HF-STD-001B 5.6.3.3 |
| Profilform (mehrere Werte als eine Figur) | NUREG-0700 1.2.5-16, 1.2.10 |

**D. Lage, Navigation und HUD**

| Darstellung | Quelle |
| --- | --- |
| Künstlicher Horizont, Querneigungsskala, Seitengleiten | 1472H 5.2.4.5, USAF 3.0, 1295A 4.1.13 |
| Pitch-Leiter, Flugwegsymbol, Fahrt-/Anstellwinkelband | USAF 7.1, 19.0 |
| Kompassrose, HSI, Peilzeiger, Kursablage | USAF 5.0, 13.0; AC 25-11B |
| Schwebeanzeige: Geschwindigkeitsvektor, Beschleunigungsmarke, Positionsmarke, Steigrate, Drehmoment | 1295A 4.1.4 bis 4.1.10 |
| Zielmarken, Visier, Entfernung | 1295A 4.1.15, 4.1.16 |

**E. Zustand und Alarm**

| Darstellung | Quelle |
| --- | --- |
| Leuchtfeld mit Text, normal und invers | 1472H 5.2.3.2 |
| Einfache Meldeleuchte (Farbcode Tab. XV) | 1472H 5.2.3.3 |
| Master Warning/Caution, Warntafel, Alarmliste | 411F |
| Betriebsarten- und Ausfallflaggen | AC 25-11B |

**F. Bild und Lage**

| Darstellung | Quelle |
| --- | --- |
| Systemschaubild (Mimic) mit Ventilen, Leitungen, Tanks | NUREG-0700 1.2.8, AC 25-11B 5.7.4 |
| Taktische Karte mit Symbolen, Maßstab, Gitter | 2525E, APP-6D, 1472H 5.17.21/.22 |
| Radar (B-Scope, PPI), Bedrohungsanzeige, Bildüberlagerung | **Keine Bauvorschrift in unserem Bestand gefunden.** Allgemeine Regeln gelten, Gestaltung wird als „nicht normiert" gekennzeichnet |

**Vollständigkeit:** Der Katalog umfasst die Darstellungsarten, die ich in den oben genannten Dokumenten gefunden habe. Noch offen: MIL-STD-1787 liegt nicht vor. Die Abbildungen in 1472H (Fig. 25 bis 29), 759C, MS33558 und MS33585 müssen vor dem Bau der Geometrie als Bild ausgewertet werden, der Text allein reicht nicht.

**Bewusst nicht enthalten**, weil unzulässig: drei oder mehr Zeiger auf einer Achse, 7-Segment für Buchstaben, gegen den Uhrzeigersinn steigende Skalen.

### 7.3 Themes und Schriften

**Themes:** HUD-Grün, Farb-MFD, klassisches Rundinstrument, NVIS-Look A und B, monochrom Grün/Gelb/Orange/Rot. Themes ändern Farben und Linien, nie die Normgeometrie.

**Schriften:** Eine eigene Vektorschrift nach den Proportionen aus MS33558 und MIL-M-18012B, dazu Pixelschriften für 1 bit (5×7 als Minimum, 7×9 bevorzugt). Vor Aufnahme fremder Schriften und Symbole prüfen wir die Lizenz im Original. Das gilt auch für `milsymbol` und die Esri-Daten.

**Kleine Displays:** 24′ bei 60 cm Abstand sind 4,2 mm, bei 200 ppi also 33 px. Auf 320×240 passen mit halbem Zeilenabstand dann nur rund 5 Zeilen. Eine Seite fürs kleine Display ist deshalb ein eigener Entwurf, keine verkleinerte große.

## 8. Browser-Emulator

### 8.1 Funktionen

| Bereich | Inhalt |
| --- | --- |
| **Vorschau** | Mehrere Displays gleichzeitig, rund oder eckig, Originalgröße oder Lupe, Rotation |
| **Hardware-Wahl** | MCU, Bus, Takt, Panel (Farbe, Graustufen, 1 bit) → erreichbare fps, Speicher, Engpass |
| **Katalog** | Jede Darstellung aus 7.2 einzeln, alle Merkmale umschaltbar, Unzulässiges mit Begründung gesperrt |
| **Signale** | Regler, Kurven, Aufnahme und Wiedergabe |
| **Szenarien** | Start, Kurvenkampf, Landung, Triebwerksbrand, Sensorausfall |
| **Fehler einspielen** | Wert veraltet, ungültig, springt, Bus zu langsam, Frames fallen aus |
| **Normprüfung** | Liste der Verstöße mit Regel-ID, Quelle und Markierung im Bild |
| **Sichtprüfung** | Monochrom, Farbfehlsichtigkeit, Blendlicht, Betrachtungsabstand |
| **Baukasten** | Cluster per Ziehen anordnen, als JSON und C++ exportieren |
| **Vergleich** | Zwei Themes, Kontexte oder Displays nebeneinander |
| **Echte Hardware** (nach v1.0) | Signale per WebSerial an ein Board schicken, Messwerte zurücklesen |

### 8.2 Was er nicht kann

Der Browser kennt die Rechenzeit eines Mikrocontrollers nicht. Buszeit und Speicher berechnet er exakt genug, Renderzeiten stammen aus **Messungen auf echten Boards**. Solange eine Messung fehlt, zeigt er „nicht gemessen" statt einer erfundenen Zahl.

### 8.3 Fertige Beispiele

1. Triebwerks-Cluster aus Rundinstrumenten mit ausgerichteten Zeigern
2. Rundinstrumente im Vergleich: Teilkreis, Plus/Minus, Mehrfachumdrehung, Azimut
3. Künstlicher Horizont, rund, 240×240
4. Jet-HUD mit Bändern
5. Jet-HUD nach USAF-Vorschlag 1990 mit Counter-Pointern
6. Warntafel mit Master Caution
7. Monochrom 128×64 (1 bit): Rundinstrument, Balken, Alarm
8. Graustufen 256×64: Bogenskala und Zahlenwerte
9. PFD in Farbe
10. Hubschrauber-Schwebeanzeige
11. MFD mit Softkeys und drei Seiten
12. Systemschaubild Kraftstoff
13. Taktische Karte mit Freund/Feind-Symbolen
14. Radar B-Scope („nicht normiert")
15. Drei-Display-Cockpit, synchron
16. **Negativbeispiel** mit absichtlichen Normverstößen, zeigt die Prüfung

1–8 und 16 mit M3, der Rest mit M5.

### 8.4 Technik

Emscripten für den Kern, TypeScript und Vite für die Oberfläche, Ausgabe auf Canvas. Ergebnis sind statische Dateien, die lokal oder auf jedem Webspace laufen.

## 9. Qualität

- **Bildtests:** Jedes Beispiel wird auf dem PC gerendert und mit Referenzbildern verglichen.
- **Gleichheit:** PC, WASM und jedes Board berechnen Prüfsummen derselben Szenen. Abweichung = Fehler. Deshalb Festkomma im Rasterizer.
- **Normtests:** Alle Beispiele müssen fehlerfrei sein, das Negativbeispiel muss genau die erwarteten Verstöße melden.
- **Katalogtest:** Jede Darstellung aus 7.2 wird in jedem Pixelformat und mehreren Größen gerendert, dazu alle zulässigen Kombinationen der Merkmale geprüft.
- **Leistung:** Feste Benchmark-Szenen je Referenzboard, Verschlechterung über 10 % fällt auf.
- **Echte Latenz:** Fotodiode am Display und GPIO-Signal bei `set()`, gemessen mit dem Oszilloskop.
- **Robustheit:** Ungültige Zahlen (NaN), Wertesprünge, 359°→0°, Überlauf der Uhr.

## 10. Meilensteine

| | Inhalt | Fertig, wenn |
| --- | --- | --- |
| **M0 Machbarkeit** | Rasterizer-Kern, Pitch-Leiter und Rundinstrument in voller Bewegung auf PC, im Browser und **einem** echten Board; dazu 1-bit-Ausgabe | ≥ 30 fps gemessen, Bilder identisch. Sonst Plan anpassen |
| **M1 Fundament** | Signale, Uhr, Szene, Streifen, Schriften, Normschicht; Abbildungen der Normen auswerten | Beispiel aus 5.1 läuft überall |
| **M2 Emulator v1** | Vorschau, Regler, Hardware-Rechner, Fehler einspielen | Beispiele 2 und 3 bedienbar |
| **M3 Kernkatalog** | Katalog A, B und E, Balken, Horizont, Pitch-Leiter, Normprüfung | Beispiele 1–8 und 16, Normtests grün |
| **M4 Alle Plattformen** | RP2350, ESP32, STM32, alle Busse, mehrere Displays | Gleiche Prüfsummen, Leistungsziele je Referenzboard |
| **M5 Restkatalog** | Katalog C, D und F vollständig | Alle Beispiele, Katalogtest grün |
| **M6 Baukasten** | Anordnen, JSON, C++-Export | Im Browser gebauter Cluster läuft auf dem Board |
| **M7 v1.0** | API einfrieren, Anleitung, Portierungs-Leitfaden | Fremdes Display anhand der Anleitung angebunden |

M0 kommt bewusst zuerst: Es prüft die riskanteste Annahme, bevor Oberfläche und Instrumente entstehen.

## 11. Risiken

| Risiko | Gegenmaßnahme |
| --- | --- |
| Software-Rendering zu langsam bei großen Flächen | M0 misst zuerst; Auflösung je Plattform begrenzen, Beschleuniger |
| Sehr viele Display-Controller | Beschreibung über Eigenschaften, gemeinsamer Treiber für MIPI DCS, einzelne Tests nur mit vorhandener Hardware |
| STM32-Vielfalt | Ein Referenzboard, Rest über Portierungs-Leitfaden |
| Strenge Größen passen nicht auf kleine Displays | Teilung automatisch wählen, früh und verständlich melden, Emulator zeigt es vor dem Kauf |
| API wird zu groß | Erst einfrieren, wenn drei Plattformen und eigene Instrumente funktionieren |
| MIL-STD-1787 fehlt | USAF-Bericht 1990, 1295A und AC 25-11B als belegte Ersatzquellen |

## 12. Entscheidungen

**Geklärt (22.12.2026):** beliebige Displays mit Controller, Farbe und monochrom, kein HDMI · Daten aus Programmvariablen · streng nach Norm · vollständiger Katalog der Darstellungen.

**Ebenfalls geklärt:** Standard Cockpit und 60 cm, Abstand und Größe einstellbar · Testhardware RP2350 mit 320×240 (ST7789, SPI, TE) und 128×64-OLED · vorerst privat, Open Source später möglich. Lizenz: MIT (23.12.2026).
