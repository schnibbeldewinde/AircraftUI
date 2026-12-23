> **Hinweis:** Dieses Projekt ist vibe-coded (mit KI-Unterstützung geschrieben) und noch in der Entwicklung.

# AircraftUI (rmui)

C++17-Bibliothek für normgerechte Cockpit-Anzeigen auf kleinen und großen Displays: Rundinstrumente, Bänder, Horizont, HUD, Triebwerks- und Warnanzeigen. Für RP2350, ESP32, STM32 und Arduino, dazu ein Emulator für den Browser.

![Collage aus Bausteinen](docs/images/collage.png)

```cpp
display.add(Dial{rpm}.range(0, 100).caution(80).warning(90).named("RPM")).place(10, 10);   // x, y
display.add(EngineDial{egt}.range(0, 1000).warning(850).named("EGT")).place(420, 10, 1.5f); // x, y, Zoom
display.add(clusters::pfd_air, daten).place(0, 240, 0.8f);                                  // ganze Gruppe
```

- **Designtool:** Im Browser zeichnen und gestalten, fertige Tafeln zerlegen und umbauen, dann als Projekt für dein Board speichern.
- **Bausteine:** Jede Anzeige bekommt Ort und Zoom, der Rest passt sich an. Einzeln auf einem kleinen Display oder viele auf einem großen.
- **Einstellbar:** Auch fertige Triebwerks- und Systemanzeigen bekommen andere Signale, Bereiche, Farben und Texte. Zahlen können rollen.
- **Nach Norm:** Größen, Teilungen, Farben und Alarme folgen MIL-STD-1472H, MIL-STD-411F und weiteren. Alles ist einstellbar, Abweichungen werden gemeldet.
- **Sparsam:** Kein Heap, keine Exceptions, kein RTTI, kein Bildspeicher im Controller nötig. Eine einzelne Anzeige braucht 22 bis 34 KB Flash.
- **Farbe, Graustufen und 1 bit:** 15 fertige Displaymodelle, eigene sind schnell angebunden.

## Schnellstart

| Ich will … | Weg |
| --- | --- |
| es ansehen | [`dist/emulator.html`](dist) herunterladen und im Browser öffnen |
| eine Anzeige zeichnen und als Projekt speichern | [Der Baukasten](docs/USER_GUIDE.md#der-baukasten) |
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
| [`Research/`](Research) | Verzeichnis der benutzten Normen, ohne die PDFs |
| [`PLAN.md`](PLAN.md) | Entwurf, Normregeln mit Fundstellen, offene Punkte |
| [`Research.md`](Research.md) | Recherche zu Normen und Gestaltung. Mehrere Werte darin sind [im Plan korrigiert](PLAN.md#22-notwendige-korrekturen-an-researchmd) |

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
