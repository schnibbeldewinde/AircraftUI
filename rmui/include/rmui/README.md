# Header

| Header | Inhalt | Selbst einbinden? |
| --- | --- | --- |
| `rmui.hpp` | Alles für Anzeigen und Displays | **ja** |
| `clusters.hpp` | Fertige Gruppen und ihre Daten | bei Bedarf |
| [`ports/`](ports) | Anbindung der Boards | **ja**, genau einen |
| `drivers.hpp` | Displaycontroller und fertige Modelle | kommt mit dem Port |
| `display.hpp` | `Display`, `Page`, `Frame`, `Block`, `DisplayGroup`, `Panel` | |
| `instruments.hpp` | Allgemeiner Katalog der Instrumente | |
| `airliner.hpp` | Instrumente im Stil von ECAM und EICAS | |
| `clusters_airliner.hpp` | Verkehrsflugzeug-Gruppen, Liste aller Gruppen | |
| `alerts.hpp` | Alarme nach MIL-STD-411F | |
| `norms.hpp` | Regeln, Bericht, Optionen, Maße | |
| `canvas.hpp` | Zeichenfläche, Rollen, Themes, Pixelformate | |
| `core.hpp` | Mathematik, Einheiten, Signale | |

Reihenfolge der Abhängigkeiten, von der Basis nach außen: `core` → `canvas` → `norms` → `instruments` → `display` → `drivers` → `ports`.
