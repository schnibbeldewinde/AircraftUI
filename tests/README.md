# Tests

`tools/build.py test` übersetzt und startet Unit- und Treibertests, `collide` die Kollisionsprüfung.

| Datei | Prüft |
| --- | --- |
| `tests.cpp` | Zahlen, Signale, Alarme, Normregeln, Bausteine, Ausfallflaggen und die Bilder aller Beispiele |
| `golden.txt` | Prüfsummen der abgenommenen Bilder |
| `drivers.cpp` | Displaytreiber gegen simulierte Controller |
| `collide.cpp` | Rollende Ziffern berühren nichts anderes, auch bei wachsenden Rahmen mit verschiedenen Bereichen und Schriftgrößen |
| `kitcode.js` | Der Code des Baukastens zeichnet dasselbe Bild wie der Emulator, zerlegte Anzeigen sehen aus wie das Original, und `Link` versteht dessen Werte. Schreibt Projekte nach `build/projects`. Braucht Node.js, `tools/build.py kitcode` |
| `ports.cpp` | Ports übersetzen gegen Ersatz-Header |
| `partsdoc.cpp` | Kein Test: schreibt [`docs/PARTS.md`](../docs/PARTS.md) |
| `ppm.cpp` | Kein Test: schreibt alle Beispiele als Bild nach `build/img` |
| [`stubs/`](stubs) | Ersatz-Header für die SDKs |

**Bild absichtlich geändert?** `build.py ppm` ausführen, Bild ansehen, dann mit `build/tests.exe --update` übernehmen.
