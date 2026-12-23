# WebAssembly-Brücke

| Datei | Inhalt |
| --- | --- |
| `bridge.cpp` | C-Schnittstelle zwischen Kern und Browser. Enthält keine Zeichenlogik |
| `virtual_panel.hpp` | Ein Display im Speicher. Es liest dieselben Bytes wie ein echter Controller und dient auch den Tests |

Ein neues Instrument im Baukasten braucht einen Eintrag in `kit_add()`, an derselben Stelle in `KINDS` und im Code-Export `kitCode()` in [`web/app.js`](../web/app.js), dazu einen Platz in `TYPES`. Neue Eigenschaften brauchen hier nichts: Die Brücke listet auf, was `edit()` nennt. Neue Gruppen erscheinen von selbst unter den Beispielen; Titel kommen aus `EX` in `app.js`.
