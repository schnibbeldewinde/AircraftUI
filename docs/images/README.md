# Bildergalerie

Alle Bilder zeichnet die Bibliothek selbst, im Pixelformat des jeweiligen Displays. Der Name darunter ist der Baustein aus [`clusters.hpp`](../../rmui/include/rmui/clusters.hpp).

Neu erzeugen: `python tools/build.py docs`. `emulator.png` ist ein Bildschirmfoto und wird von Hand erneuert.

## Einzelinstrumente der Verkehrsflugzeuge

Der Name über jedem Bild ist der Baustein aus [`clusters_parts.hpp`](../../rmui/include/rmui/clusters_parts.hpp), zum Beispiel `clusters::parts::ecam_epr1`.

![Alle Einzelinstrumente](parts.png)

## Gruppen

| | |
| --- | --- |
| <img src="single.png" width="380" alt="Eine einzelne Anzeige"><br>**Eine einzelne Anzeige**<br>`clusters::single` | <img src="collage.png" width="380" alt="Collage aus Bausteinen"><br>**Collage aus Bausteinen**<br>`clusters::collage` |
| <img src="engine.png" width="380" alt="Triebwerke"><br>**Triebwerke**<br>`clusters::engine` | <img src="dials.png" width="380" alt="Rundinstrumente im Vergleich"><br>**Rundinstrumente im Vergleich**<br>`clusters::dials` |
| <img src="horizon.png" width="380" alt="Künstlicher Horizont, rund"><br>**Künstlicher Horizont, rund**<br>`clusters::horizon` | <img src="hud.png" width="380" alt="Jet-HUD mit Bändern"><br>**Jet-HUD mit Bändern**<br>`clusters::hud` |
| <img src="hud90.png" width="380" alt="Jet-HUD mit Counter-Pointern"><br>**Jet-HUD mit Counter-Pointern**<br>`clusters::hud90` | <img src="warnings.png" width="380" alt="Warntafel"><br>**Warntafel**<br>`clusters::warnings` |
| <img src="mono.png" width="380" alt="Monochrom 128×64, dreifach vergrößert"><br>**Monochrom 128×64, dreifach vergrößert**<br>`clusters::mono` | <img src="gray.png" width="380" alt="Graustufen 256×64, dreifach vergrößert"><br>**Graustufen 256×64, dreifach vergrößert**<br>`clusters::gray` |
| <img src="pfd.png" width="380" alt="PFD"><br>**PFD**<br>`clusters::pfd` | <img src="nav.png" width="380" alt="Navigation, HSI"><br>**Navigation, HSI**<br>`clusters::nav` |
| <img src="hover.png" width="380" alt="Hubschrauber, Schweben"><br>**Hubschrauber, Schweben**<br>`clusters::hover` | <img src="mfd.png" width="380" alt="MFD mit Softkeys"><br>**MFD mit Softkeys**<br>`clusters::mfd` |
| <img src="fuel.png" width="380" alt="Systembild Kraftstoff"><br>**Systembild Kraftstoff**<br>`clusters::fuel` | <img src="map.png" width="380" alt="Taktische Karte"><br>**Taktische Karte**<br>`clusters::map` |
| <img src="radar.png" width="380" alt="Radar und Bedrohung, nicht normiert"><br>**Radar und Bedrohung, nicht normiert**<br>`clusters::radar` | <img src="numbers.png" width="380" alt="Zahlen und Zählwerke"><br>**Zahlen und Zählwerke**<br>`clusters::numbers` |
| <img src="charts.png" width="380" alt="Verläufe und Balken"><br>**Verläufe und Balken**<br>`clusters::charts` | <img src="charts2.png" width="380" alt="Weitere Diagramme"><br>**Weitere Diagramme**<br>`clusters::charts2` |
| <img src="drums.png" width="380" alt="Trommelzählwerke"><br>**Trommelzählwerke**<br>`clusters::drums` | <img src="ecam_fire.png" width="380" alt="ECAM, Triebwerksbrand"><br>**ECAM, Triebwerksbrand**<br>`clusters::ecam_fire` |
| <img src="ecam_ldg.png" width="380" alt="ECAM, Landung"><br>**ECAM, Landung**<br>`clusters::ecam_ldg` | <img src="ecam_ewd.png" width="380" alt="ECAM, breite Anordnung"><br>**ECAM, breite Anordnung**<br>`clusters::ecam_ewd` |
| <img src="ecam_to.png" width="380" alt="ECAM, Start"><br>**ECAM, Start**<br>`clusters::ecam_to` | <img src="elec.png" width="380" alt="Elektrik"><br>**Elektrik**<br>`clusters::elec` |
| <img src="bleed.png" width="380" alt="Zapfluft"><br>**Zapfluft**<br>`clusters::bleed` | <img src="ecam_keys.png" width="380" alt="ECAM-Tastenfeld"><br>**ECAM-Tastenfeld**<br>`clusters::ecam_keys` |
| <img src="pfd_air.png" width="380" alt="PFD, Verkehrsflugzeug"><br>**PFD, Verkehrsflugzeug**<br>`clusters::pfd_air` | <img src="eicas_upper.png" width="380" alt="EICAS oben"><br>**EICAS oben**<br>`clusters::eicas_upper` |
| <img src="eicas_lower.png" width="380" alt="EICAS unten"><br>**EICAS unten**<br>`clusters::eicas_lower` | <img src="fuel_air.png" width="380" alt="Kraftstofftafel"><br>**Kraftstofftafel**<br>`clusters::fuel_air` |
| <img src="standby.png" width="380" alt="Reserveinstrument"><br>**Reserveinstrument**<br>`clusters::standby` | <img src="mvp.png" width="380" alt="Triebwerksmonitor"><br>**Triebwerksmonitor**<br>`clusters::mvp` |
| <img src="piston.png" width="380" alt="Kolbenmotor, rundes Display"><br>**Kolbenmotor, rundes Display**<br>`clusters::piston` | <img src="twin.png" width="300" alt="Zwei Propellertriebwerke, hochkant"><br>**Zwei Propellertriebwerke, hochkant**<br>`clusters::twin` |
| <img src="ga_twin.png" width="300" alt="Privatflugzeug, zwei Propellertriebwerke"><br>**Privatflugzeug, zwei Propellertriebwerke**<br>`clusters::ga_twin` | |
| <img src="b737.png" width="380" alt="EICAS, Zeigerinstrumente"><br>**EICAS, Zeigerinstrumente**<br>`clusters::b737` | <img src="negative.png" width="380" alt="Negativbeispiel mit absichtlichen Normverstößen"><br>**Negativbeispiel mit absichtlichen Normverstößen**<br>`clusters::negative` |
