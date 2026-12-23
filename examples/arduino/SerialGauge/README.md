# SerialGauge

Triebwerksanzeige und Meldefeld auf einem ST7789 (320×240). Die Werte kommen als Text über USB.

| Display | UNO R4 |
| --- | --- |
| SCL / SCK | 13 |
| SDA / MOSI | 11 |
| CS | 10 |
| DC | 9 |
| RST | 8 |

Im seriellen Monitor 115200 Baud und Zeilenende „Neue Zeile“ wählen und zum Beispiel `egt=640 gear=1` senden. Kommt eine Sekunde lang nichts, zeigt die Anzeige ihre Ausfallflagge.

Der Emulator kann seine Werte auch direkt schicken: Reiter **Daten**, Abschnitt **Echtes Board**.

Der UNO R4 arbeitet mit 5 V: Displaymodul mit Pegelwandler verwenden.
