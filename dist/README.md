# Fertige Ergebnisse

| Datei | Inhalt |
| --- | --- |
| `emulator.html` | Der Emulator als einzelne Datei. [Online öffnen](https://schnibbeldewinde.github.io/AircraftUI/) oder herunterladen und im Browser öffnen |
| `arduino/rmui` | Arduino-Bibliothek. Nicht im Repository, entsteht mit `python tools/build.py arduino` |

Nichts von Hand ändern, `tools/build.py` überschreibt alles. Nach Änderungen an Kern oder Oberfläche `emulator.html` neu bauen und mit einchecken. Nach dem Push auf `main` veröffentlicht [`pages.yml`](../.github/workflows/pages.yml) die Datei als Webseite.
