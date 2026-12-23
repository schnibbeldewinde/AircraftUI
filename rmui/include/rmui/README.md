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
| `clusters_parts.hpp` | Dieselben Instrumente einzeln, kommt mit `clusters.hpp` | |
| `clusters_link.hpp` | Alle Signale von `clusters::Data` an einer seriellen Leitung | bei Bedarf |
| `link.hpp` | Werte als Text empfangen: `egt=640` | bei Bedarf |
| `edit.hpp` | Namen aller einstellbaren Eigenschaften (`Prop`), `Roll` | |
| `alerts.hpp` | Alarme nach MIL-STD-411F | |
| `norms.hpp` | Regeln, Bericht, Optionen, Maße | |
| `canvas.hpp` | Zeichenfläche, Rollen, Themes, Pixelformate | |
| `core.hpp` | Mathematik, Einheiten, Signale | |

Reihenfolge der Abhängigkeiten, von der Basis nach außen: `core` → `canvas` → `edit` → `norms` → `instruments` → `display` → `drivers` → `ports`.
