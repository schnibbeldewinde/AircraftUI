# Umsetzung

| Datei | Inhalt |
| --- | --- |
| `core.cpp` | Signale lesen, Alter und Gültigkeit, Zahlen in Text |
| `canvas.cpp` | Geglättetes Zeichnen in Streifen, Schrift, Themes, Pixelformate |
| `norms.cpp` | Tabelle aller Regeln mit Fundstelle, Größen, Skalenteilung |
| `display.cpp` | Platzieren, Prüfen, Bildablauf, Senden geänderter Streifen |
| `scales.cpp` | Rundinstrumente, Skalen, Bänder, Zahlen, Trommeln, Diagramme |
| `flight.cpp` | Horizont, Pitch-Leiter, HSI, Schwebeanzeige |
| `status.cpp` | Alarme, Text, Tabellen, Tasten |
| `pictures.cpp` | Systembild, Karte, Sensoransichten |
| `airliner.cpp` | Triebwerksanzeigen, `Sketch`, Handlungslisten, Klappen |

Regeln beim Ändern: kein Heap, keine Exceptions, kein RTTI. Winkelfunktionen nur aus `core.hpp`, damit alle Plattformen dieselben Pixel berechnen. Farben nur als `Role`.
