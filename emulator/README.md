# Emulator

Führt denselben C++-Kern wie das Board im Browser aus. Zum Benutzen genügt [`dist/emulator.html`](../dist), beschrieben im [Handbuch](../docs/USER_GUIDE.md#1-emulator-ausprobieren).

| Ordner | Inhalt |
| --- | --- |
| [`wasm/`](wasm) | C++-Brücke und Display im Speicher |
| [`web/`](web) | Oberfläche |

`tools/build.py wasm` übersetzt den Kern nach WebAssembly und packt alles in eine einzelne HTML-Datei. Die Rechenzeit eines Controllers kennt der Emulator nicht, er zeigt deshalb nur Buszeit und Speicher.
