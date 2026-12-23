> **Hinweis:** Dieses Projekt ist vibe-coded (mit KI-Unterstützung geschrieben) und noch in der Entwicklung.

# AircraftUI (rmui)

C++17-Bibliothek für normgerechte Cockpit-Anzeigen auf kleinen und großen Displays: Rundinstrumente, Bänder, Horizont, HUD, Triebwerks- und Warnanzeigen. Für RP2350, ESP32, STM32 und Arduino, dazu ein Emulator für den Browser.

## Emulator direkt öffnen

**[▶ Emulator starten](https://schnibbeldewinde.github.io/AircraftUI/)** · **[Baukasten öffnen](https://schnibbeldewinde.github.io/AircraftUI/#kit)**

Läuft sofort im Browser, ohne Installation. Das große Bild öffnet den Baukasten, die kleinen öffnen das jeweilige Beispiel, bewegt und einstellbar.

[![Baukasten im Emulator, anklicken zum Öffnen](docs/images/baukasten.png)](https://schnibbeldewinde.github.io/AircraftUI/#kit)

| | | |
| :---: | :---: | :---: |
| <a href="https://schnibbeldewinde.github.io/AircraftUI/#collage"><img src="docs/images/collage.png" width="260" alt="Collage aus Bausteinen"></a><br>[Collage aus Bausteinen](https://schnibbeldewinde.github.io/AircraftUI/#collage) | <a href="https://schnibbeldewinde.github.io/AircraftUI/#hud"><img src="docs/images/hud.png" width="260" alt="Jet-HUD mit Bändern"></a><br>[Jet-HUD mit Bändern](https://schnibbeldewinde.github.io/AircraftUI/#hud) | <a href="https://schnibbeldewinde.github.io/AircraftUI/#warnings"><img src="docs/images/warnings.png" width="260" alt="Warntafel"></a><br>[Warntafel](https://schnibbeldewinde.github.io/AircraftUI/#warnings) |
| <a href="https://schnibbeldewinde.github.io/AircraftUI/#pfd_air"><img src="docs/images/pfd_air.png" width="260" alt="PFD, Verkehrsflugzeug"></a><br>[PFD, Verkehrsflugzeug](https://schnibbeldewinde.github.io/AircraftUI/#pfd_air) | <a href="https://schnibbeldewinde.github.io/AircraftUI/#eicas_upper"><img src="docs/images/eicas_upper.png" width="260" alt="EICAS"></a><br>[EICAS](https://schnibbeldewinde.github.io/AircraftUI/#eicas_upper) | <a href="https://schnibbeldewinde.github.io/AircraftUI/#ecam_ewd"><img src="docs/images/ecam_ewd.png" width="260" alt="ECAM"></a><br>[ECAM](https://schnibbeldewinde.github.io/AircraftUI/#ecam_ewd) |

## So sieht der Code aus

```cpp
display.add(Dial{rpm}.range(0, 100).caution(80).warning(90).named("RPM")).place(10, 10);   // x, y
display.add(EngineDial{egt}.range(0, 1000).warning(850).named("EGT")).place(420, 10, 1.5f); // x, y, Zoom
display.add(clusters::pfd_air, daten).place(0, 240, 0.8f);                                  // ganze Gruppe
```

## Was es kann

- **Designtool:** Im Browser zeichnen und gestalten, fertige Tafeln zerlegen und umbauen, dann als Projekt für dein Board speichern.
- **Bausteine:** Jede Anzeige bekommt Ort und Zoom, der Rest passt sich an. Einzeln auf einem kleinen Display oder viele auf einem großen.
- **Einstellbar:** Auch fertige Triebwerks- und Systemanzeigen bekommen andere Signale, Bereiche, Farben und Texte. Zahlen können rollen.
- **Nach Norm:** Größen, Teilungen, Farben und Alarme folgen MIL-STD-1472H, MIL-STD-411F und weiteren. Alles ist einstellbar, Abweichungen werden gemeldet.
- **Sparsam:** Kein Heap, keine Exceptions, kein RTTI, kein Bildspeicher im Controller nötig. Eine einzelne Anzeige braucht 22 bis 34 KB Flash.
- **Farbe, Graustufen und 1 bit:** 15 fertige Displaymodelle, eigene sind schnell angebunden.

## Schnellstart

| Ich will … | Weg |
| --- | --- |
| es ansehen | [Emulator im Browser öffnen](https://schnibbeldewinde.github.io/AircraftUI/) oder [`dist/emulator.html`](dist) herunterladen |
| eine Anzeige zeichnen und als Projekt speichern | [Baukasten öffnen](https://schnibbeldewinde.github.io/AircraftUI/#kit), [Anleitung](docs/USER_GUIDE.md#der-baukasten) |
| eine Anzeige bauen | [Benutzerhandbuch](docs/USER_GUIDE.md) |
| Arduino benutzen | [Kapitel 3](docs/USER_GUIDE.md#3-erste-anzeige-mit-arduino) |
| RP2350, ESP32 oder STM32 benutzen | [Kapitel 4](docs/USER_GUIDE.md#4-erste-anzeige-mit-rp2350-esp32-stm32) |
| Werte über USB anzeigen | [`SerialGauge`](examples/arduino/SerialGauge) und [Kapitel 5](docs/USER_GUIDE.md#werte-über-eine-serielle-leitung) |
| alle Beispiele sehen | [Bildergalerie](docs/images/README.md) |

## Stand

| | |
| --- | --- |
| Geprüft | Kern auf dem PC (Unit-, Norm- und Bildtests), Treiber gegen simulierte Controller, erzeugter Code des Baukastens gegen den Emulator, gespeicherte Projekte gegen Ersatz-Header, Übersetzung für Cortex-M4F, M33 und M7 |
| **Nicht geprüft** | Echte Boards und Displays. Bildrate und Rechenzeit sind **nicht gemessen** |
| Ports | Nach Dokumentation der Hersteller geschrieben, nur gegen Ersatz-Header übersetzt |
| Offen | Siehe [PLAN.md](PLAN.md#0-stand-der-umsetzung) |

**Nicht zertifiziert und nicht für die Führung echter Luftfahrzeuge gedacht.**

## Aufbau

| Ordner | Inhalt |
| --- | --- |
| [`rmui/`](rmui) | Die Bibliothek: Kern, Treiber, Ports |
| [`examples/`](examples) | Programme für Arduino, RP2350, ESP32 und STM32 |
| [`emulator/`](emulator) | Quellen des Browser-Emulators |
| [`dist/`](dist) | Fertiger Emulator |
| [`docs/`](docs) | Benutzerhandbuch, Referenz und Bilder |
| [`tests/`](tests) | Unit-, Norm-, Bild- und Treibertests |
| [`tools/`](tools) | Bauen, Testen, Bilder erzeugen |
| [`PLAN.md`](PLAN.md) | Entwurf, Normregeln mit Fundstellen, offene Punkte |

## Normen und Designguides

Die Dokumente selbst liegen nicht im Repository. Welche Regel aus welcher Fundstelle stammt, steht im [Plan, Kapitel 2](PLAN.md#2-was-die-normen-wirklich-verlangen).

### Grundlage der Regeln und Darstellungen

Auf diese Dokumente verweisen der Code oder der Plan direkt.

| Dokument | Titel oder Thema | Benutzt für |
| --- | --- | --- |
| MIL-STD-1472H | Human Engineering | Schriftgrößen, Skalen, Zeiger, Blinken, Segmentanzeigen. Wichtigste Quelle |
| MIL-STD-411F | Aircrew Station Alerting Systems | Warnungen, Alarme, Quittierung |
| MIL-STD-1295A | Helicopter Cockpit Electro-Optical Display Symbology | Schwebeanzeige, Kursskala |
| MIL-STD-2525E mit Change 1 | Joint Military Symbology | Symbole der taktischen Karte |
| NATO APP-6(D) | Joint Military Symbology | Symbole der taktischen Karte |
| MIL-STD-3009 | NVIS-Compatible Lighting | Farborte der NVIS-Farben |
| MIL-HDBK-759C | Human Engineering Design Guidelines | Azimutskalen, Rollenzählwerk |
| MIL-HDBK-761A | Human Engineering Guidelines for Management Information Systems | Diagramme |
| MIL-HDBK-87213A | Electronically/Optically Generated Airborne Displays | Verzögerung der Lageanzeige |
| MIL-M-18012B | Markings for Aircrew Station Displays | Schriftproportionen |
| MS33558C | Numerals and Letters, Aircraft Instrument Dial | Schriftform |
| MS33585B | Pointers, Dial, Standard Design of Aircraft Instrument | Zeigerform |
| USAF IFC-TR-91-01 | HUD Symbology Standardization (1990) | HUD: Steigleiter, Fahrt- und Höhenanzeige |
| FAA AC 25-11B | Electronic Flight Displays | Verkehrsflugzeug-Anzeigen, Farben, Datengültigkeit, Bildrate der Fluglage |
| FAA HF-STD-001B | Human Factors Design Standard | Diagramme |
| NUREG-0700 Rev. 3 | Human-System Interface Design Review Guidelines | Balken, Verläufe, Systemschaubilder |
| UK Def Stan 00-25 Part 7 | Visual Displays (1996) | Ziffernfelder |

### Ergänzend gesammelt

Zum Nachschlagen und Vergleichen. Einzelne Regeln der Bibliothek verweisen nicht darauf.

| Bereich | Dokumente |
| --- | --- |
| Militär, USA | MIL-STD-1477C (Symbole für Army-Displays), MIL-STD-2525D, FM 1-02.2 (Military Symbols), JSSG-2010-5 (Aircraft Lighting Handbook) |
| NATO | APP-6(C), AAP-06 (Glossar, 2020) |
| Großbritannien | Def Stan 00-251 Part 1 und Part 3, JSP 912 Part 1 und Part 2 |
| Zivile Luftfahrt | EASA AMC 25-11, DOT/FAA/AM-01/17 (Leitfaden für Multifunktionsdisplays), DGAC-Studie zur HUD-Symbolik (2002) |
| NASA | NASA-STD-3001 Vol. 2 Rev. F (Anhang F), NASA/SP-2010-3407 Rev. 1 (Human Integration Design Handbook), HMD/HUD Design Guide (19980018292), HUDs und Aufmerksamkeit (20040065771) |
| Sonstige | NIST IR 7889 Part 1 (Übersicht über Ergonomienormen) |

**Nur als Zusammenfassung vorhanden**, der Volltext ist kostenpflichtig: ARINC 661, SAE ARP4102/7, SAE ARP5288A, SAE AS8034C, SAE AS8055A.

**Nicht benutzt**, weil nicht frei erhältlich: unter anderem MIL-STD-1787 (Aircraft Display Symbology), JSSG-2010-2 bis -4, NATO APP-6(E), STANAG 3705 und STANAG 3994.

## Bauen und testen

Nur nötig, wenn du an der Bibliothek arbeitest. Unter Windows mit Python 3, im Projektordner:

```
python -m venv .tools/venv
.tools/venv/Scripts/pip install ziglang pillow
.tools/venv/Scripts/python tools/build.py
```

Einzelne Schritte beschreibt [`tools/README.md`](tools/README.md).

## Lizenz

[MIT](LICENSE)
