# Werkzeuge

## build.py

```
python -m venv .tools/venv
.tools/venv/Scripts/pip install ziglang pillow
.tools/venv/Scripts/python tools/build.py [Schritt ...]
```

Ohne Schritt läuft alles außer `docs`. Benutzt und geprüft unter Windows.

| Schritt | Wirkung |
| --- | --- |
| `ppm` | Alle Beispiele als Bild nach `build/img` |
| `test` | Unit-, Norm-, Bild- und Treibertests |
| `collide` | Kollisionsprüfung für rollende Ziffern |
| `wasm` | Emulator nach `dist/emulator.html` |
| `kitcode` | Vergleicht den Code des Baukastens mit dem Emulator. Braucht Node.js, sonst übersprungen |
| `projects` | Übersetzt die von `kitcode` gespeicherten Projekte aller Boards gegen Ersatz-Header |
| `arm` | Übersetzung für Cortex-M33 und M7, Größe, Ports, Board-Projekte |
| `arduino` | Arduino-Bibliothek nach `dist/arduino/rmui`. Läuft mit jedem Python 3 |
| `docs` | Bilder in `docs/images` und `docs/PARTS.md` erneuern |

`projects`, `arm` und die Größenmessung bei `arduino` benutzen den ARM-Compiler aus STM32CubeIDE unter `C:/ST`. Fehlt er, werden sie übersprungen.

## stack.py

Berechnet den größten Stapelbedarf eines Programms für den Cortex-M33 aus den Angaben des Compilers, ohne SDK und Interrupts: `python tools/stack.py examples/boards/rp2350/main.cpp draw`

## sheet.py

Setzt Bilder aus `build/img` zu einer Übersicht zusammen: `python tools/sheet.py uebersicht.png 3 engine dials pfd`
