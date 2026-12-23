# Tests

`tools/build.py test` übersetzt und startet Unit- und Treibertests, `collide` die Kollisionsprüfung.

| Datei | Prüft |
| --- | --- |
| `tests.cpp` | Zahlen, Signale, Alarme, Normregeln, Bausteine, Ausfallflaggen und die Bilder aller Beispiele |
| `golden.txt` | Prüfsummen der abgenommenen Bilder |
| `drivers.cpp` | Displaytreiber gegen simulierte Controller |
| `collide.cpp` | Rollende Ziffern berühren nichts anderes |
| `ports.cpp` | Ports übersetzen gegen Ersatz-Header |
| `ppm.cpp` | Kein Test: schreibt alle Beispiele als Bild nach `build/img` |
| [`stubs/`](stubs) | Ersatz-Header für die SDKs |

**Bild absichtlich geändert?** `build.py ppm` ausführen, Bild ansehen, dann mit `build/tests.exe --update` übernehmen.
