# WebAssembly-Brücke

| Datei | Inhalt |
| --- | --- |
| `bridge.cpp` | C-Schnittstelle zwischen Kern und Browser. Enthält keine Zeichenlogik |
| `virtual_panel.hpp` | Ein Display im Speicher. Es liest dieselben Bytes wie ein echter Controller und dient auch den Tests |

Ein neues Instrument im Baukasten braucht einen Eintrag in `kit_add()` und an derselben Stelle in `KINDS` in [`web/app.js`](../web/app.js). Neue Gruppen erscheinen von selbst; Titel kommen aus `EX` in `app.js`.
