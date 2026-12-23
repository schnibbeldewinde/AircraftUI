# Oberfläche

| Datei | Inhalt |
| --- | --- |
| `index.html` | Gerüst mit Platzhaltern, die `tools/build.py` füllt |
| `style.css` | Gestaltung |
| `app.js` | Bedienung, Baukasten, Code-Export, Senden an ein Board |
| `design.js` | Designtool: Zeichnen, Mehrfachauswahl, Gruppieren, Zerlegen, eigene Signale und Alarme |
| `project.js` | Fertige Projekte je Board als ZIP. Startet am Ende die Seite |

Die Eigenschaften der Instrumente kommen aus dem Kern (`edit()`). `app.js` enthält nur die deutschen Wörter dazu: `PROP_DE`, `GROUP_DE`, `CHOICES`. `tools/build.py kitcode` prüft, dass der erzeugte Code dasselbe Bild zeichnet.

`tools/build.py` hängt die drei Skripte in dieser Reihenfolge aneinander und legt die Bibliothek gepackt in `LIB_B64` ab, damit gespeicherte Projekte vollständig sind. Eine neue Instrumentart braucht einen Eintrag in `KINDS` (`app.js`) an derselben Stelle wie in `kit_add()` (`bridge.cpp`).

Kein Framework, keine Abhängigkeiten. `index.html` läuft nicht direkt, erst `tools/build.py wasm` erzeugt die fertige Seite in [`dist/`](../../dist).
