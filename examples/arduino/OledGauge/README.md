# OledGauge

Eine waagerechte Spannungsskala auf einem SSD1306-OLED (128×64) über I²C. Braucht am wenigsten Speicher.

| Anschluss | UNO R4 |
| --- | --- |
| SDA, SCL | SDA, SCL |
| Spannungsteiler 4:1 | A0 |

Der Teiler bringt 0 bis 20 V auf 0 bis 5 V. **Nie mehr als 5 V an A0 legen.** Bleibt das OLED dunkel, ist die Adresse meist 0x3D: `ino::I2cIo io(Wire, 0x3D);`
