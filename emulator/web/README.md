# Oberfläche

| Datei | Inhalt |
| --- | --- |
| `index.html` | Gerüst mit Platzhaltern, die `tools/build.py` füllt |
| `style.css` | Gestaltung |
| `app.js` | Bedienung, Baukasten, Code-Export, Senden an ein Board |

Die Eigenschaften der Instrumente kommen aus dem Kern (`edit()`). `app.js` enthält nur die deutschen Wörter dazu: `PROP_DE`, `GROUP_DE`, `CHOICES`. `tools/build.py kitcode` prüft, dass der erzeugte Code dasselbe Bild zeichnet.

Kein Framework, keine Abhängigkeiten. `index.html` läuft nicht direkt, erst `tools/build.py wasm` erzeugt die fertige Seite in [`dist/`](../../dist).
