# rmui

Die Bibliothek. Nur dieser Ordner kommt in ein eigenes Projekt.

| Teil | Inhalt |
| --- | --- |
| [`include/`](include) | Öffentliche Header |
| [`src/`](src) | Umsetzung, 9 Dateien |
| `CMakeLists.txt` | Für CMake, Pico SDK (`add_subdirectory`) und ESP-IDF (als Komponente) |

Voraussetzung ist C++17. Der Kern braucht keine Hardware und keine fremden Bibliotheken. `-ffp-contract=off` sorgt dafür, dass alle Plattformen gleich rechnen.

Anleitung: [Benutzerhandbuch](../docs/USER_GUIDE.md).
