"use strict";
// User interface only. Every pixel and every finding comes from the C++ core (WebAssembly).
const $ = (s, r = document) => r.querySelector(s);
const el = (tag, props = {}, ...kids) => {
  const e = document.createElement(tag);
  for (const [k, v] of Object.entries(props)) {
    if (k === "class") e.className = v;
    else if (k.startsWith("on")) e.addEventListener(k.slice(2), v);
    else if (k in e && k !== "list") e[k] = v;
    else e.setAttribute(k, v);
  }
  e.append(...kids.filter(k => k != null));
  return e;
};
let W, mem;
const str = p => { const b = new Uint8Array(W.memory.buffer); let e = p; while (b[e]) e++; return new TextDecoder().decode(b.subarray(p, e)); };
const fmt = (v, d = 0) => v.toLocaleString("de-DE", { minimumFractionDigits: d, maximumFractionDigits: d });

const EX = {
  collage: ["Collage aus Bausteinen", "Fertige Gruppen und einzelne Anzeigen, nur mit Position und Zoom gesetzt"], single: ["Eine einzelne Anzeige", "Kleinstes Programm, auch für Arduino UNO R4"],
  engine: ["Triebwerke", "Vier Rundinstrumente mit Zonen"], dials: ["Rundinstrumente im Vergleich", "Teilkreis, Null in der Mitte, Mehrfachumdrehung, Azimut, Bogen, Counter-Pointer"],
  horizon: ["Künstlicher Horizont, rund", ""], hud: ["Jet-HUD mit Bändern", ""], hud90: ["Jet-HUD 1990, Counter-Pointer", "Nach USAF IFC-TR-91-01"],
  warnings: ["Warntafel", ""], mono: ["Monochrom 128×64", "1 bit, SSD1306-Speicheraufbau"], gray: ["Graustufen 256×64", ""], pfd: ["PFD in Farbe", ""],
  nav: ["Navigation, HSI", ""], hover: ["Hubschrauber, Schweben", "Nach MIL-STD-1295A"], mfd: ["MFD mit Softkeys", "Drei Seiten"], fuel: ["Systembild Kraftstoff", ""],
  map: ["Taktische Karte", "Rahmen nach 2525 / APP-6"], radar: ["Radar und Bedrohung", "Nicht normiert"], numbers: ["Zahlen und Zählwerke", ""], charts: ["Verläufe und Balken", ""], charts2: ["Weitere Diagramme", "Histogramm, Streudiagramm, gestapelt, Profil"],
  drums: ["Trommelzählwerke", "Ziffern rollen zur nächsten Zahl: einrastend und stufenlos"],
  ecam_fire: ["ECAM, Triebwerksbrand", "Warnung mit Handlungsliste"], ecam_ldg: ["ECAM, Landung", "Memo LDG"], ecam_ewd: ["ECAM, breite Anordnung", "TOGA, N2 außen"], ecam_to: ["ECAM, Start", "Memo T.O"],
  elec: ["Elektrik (ELEC AC)", "Seite 2: Zapfluft"], bleed: ["Zapfluft (BLEED)", ""], ecam_keys: ["ECAM-Tastenfeld", "EL/AC und BLEED sind anklickbar"], pfd_air: ["PFD, Verkehrsflugzeug", "Mit Flugkommando, Gleitpfad, Variometer"],
  eicas_upper: ["EICAS oben", "N1, EGT, FF"], eicas_lower: ["EICAS unten", "N2, Öl"], fuel_air: ["Kraftstofftafel", ""], standby: ["Reserveinstrument", "Baro-Tasten sind anklickbar"], mvp: ["Triebwerksmonitor", "Mit Meldefeldern und Uhren"], b737: ["EICAS, Zeiger mit Zahlenfeld", "Triebwerke, Öl, Vibration, Hydraulik"],
  piston: ["Kolbenmotor, rund", "Ladedruck, Drehzahl, sechs Zylinder, Kraftstoff"], twin: ["Zwei Propellertriebwerke, hochkant", "Runde Instrumente mit Zahlenfeld, Skalen für links und rechts"], ga_twin: ["Triebwerksmonitor mit Schattenspur", "Zwei Propellertriebwerke: Metall, Tasten mit Glanz, Spur hinter den Zeigern"],
  ecam: ["Verbund ECAM", "Drei Displays, das Tastenfeld schaltet die Systemseite"], eicas: ["Verbund EICAS", "Fünf Displays"],
  negative: ["Negativbeispiel", "Absichtliche Verstöße"], cockpit: ["Cockpit mit drei Displays", "Synchron, Klick wählt ein Display"],
};
const GROUPS = { ecam: ["elec", "ecam_to", "ecam_keys"], eicas: ["pfd_air", "eicas_upper", "fuel_air", "eicas_lower", "standby"], cockpit: ["nav", "pfd", "warnings"] };
const RULES = {   // keyed by the core's English text
  "Character height below the minimum visual angle for this context": "Schrift kleiner als für diesen Einsatz gefordert",
  "More than three character sizes on one display": "Mehr als drei Schriftgrößen auf einem Display",
  "Larger character size is less than 150 % of the smaller one": "Schriftstufen liegen weniger als Faktor 1,5 auseinander",
  "Scale marks smaller than specified": "Skalenstriche kleiner als gefordert",
  "Gap between major marks too small": "Hauptstriche stehen zu eng",
  "Graduation is not 1, 2 or 5 units or a decimal multiple": "Teilung ist nicht 1, 2 oder 5 (mal Zehnerpotenz)",
  "More than nine minor marks between numbered marks": "Mehr als neun Nebenstriche zwischen bezifferten Strichen",
  "Scale does not start at zero and no reason is given": "Skala beginnt nicht bei null, ohne Begründung",
  "Moving circular scale with fixed pointer shall be avoided": "Drehende Skala mit festem Zeiger soll vermieden werden",
  "Ends of the dial outside 225-300 / 60-135 degrees or not symmetrical": "Skalenenden außerhalb 225–300° und 60–135° oder nicht symmetrisch",
  "Break between the scale ends below 10 degrees": "Lücke zwischen den Skalenenden unter 10°",
  "Digits to be read exactly change more than once per second": "Genau abzulesende Ziffern ändern sich öfter als einmal pro Sekunde",
  "Digits showing a trend must change three to four times per second": "Trendziffern müssen sich drei- bis viermal pro Sekunde ändern",
  "Alerts flash; in the cockpit they are steady": "Alarme blinken; im Cockpit leuchten sie dauerhaft",
  "Flash rate outside 3-5 Hz (fast) or 1-2 Hz (slow)": "Blinkfrequenz außerhalb 3–5 Hz (schnell) oder 1–2 Hz (langsam)",
  "Flash rates less than 2 Hz apart": "Blinkfrequenzen liegen weniger als 2 Hz auseinander",
  "Seven-segment characters are for numbers only": "7-Segment nur für Zahlen",
  "Segment characters below 16 minutes of arc": "Segmentzeichen unter 16 Winkelminuten",
  "Blue emitter on a monochrome display": "Blaue Leuchtfarbe auf monochromem Display",
  "Heading scale shows less than 90 degrees": "Kursband zeigt weniger als 90°",
  "Azimuth dial needs a numeral at least every 30 degrees": "Azimut braucht mindestens alle 30° eine Zahl",
  "More than four climb/dive lines visible": "Mehr als vier Pitch-Linien sichtbar",
  "Zone lies outside the scale": "Zone liegt außerhalb der Skala",
  "Normal range exceeds 10 % of the deviation scale": "Normalbereich größer als 10 % der Abweichungsskala",
  "Pie chart is only for shares of a whole": "Kreisdiagramm nur für Anteile",
  "Bound variable: age of the value cannot be monitored": "Gebundene Variable: Alter des Werts nicht prüfbar",
  "Attitude is updated at less than 15 Hz": "Fluglage wird seltener als 15-mal pro Sekunde erneuert",
  "Measured frame rate below target": "Gemessene Bildrate unter dem Ziel",
  "The bus cannot reach the target frame rate": "Der Bus schafft die Ziel-Bildrate nicht",
  "Content does not fit at the required size": "Inhalt passt in der geforderten Größe nicht",
  "Instruments overlap or leave the display": "Instrumente überlappen oder ragen über den Rand",
  "No standard found for this kind of display": "Für diese Darstellung liegt keine Norm vor",
  "Fixed storage exhausted, element dropped": "Fester Speicher voll, Element entfällt",
  "A setting names a property that this block does not have": "Eine Einstellung nennt eine Eigenschaft, die dieser Baustein nicht hat",
};
const PANELS = [   // name, w, h, mm, mm, format, round, pages, bus, Hz, TE
  ["ST7789 320×240, 2,4″", 320, 240, 48.96, 36.72, 0, 0, 0, 0, 62.5e6, 1], ["ST7789 240×240, 1,3″", 240, 240, 23.4, 23.4, 0, 0, 0, 0, 62.5e6, 1],
  ["GC9A01 240×240 rund, 1,28″", 240, 240, 32.4, 32.4, 0, 1, 0, 0, 62.5e6, 1], ["ILI9341 320×240, 2,8″", 320, 240, 57.6, 43.2, 0, 0, 0, 0, 40e6, 1],
  ["ILI9488 480×320, 3,5″, SPI 18 bit", 480, 320, 73.4, 49, 1, 0, 0, 0, 40e6, 1], ["ILI9488 480×320, 3,5″, parallel 8 bit", 480, 320, 73.4, 49, 0, 0, 0, 2, 20e6, 1],
  ["CO5300 466×466 rund, 1,43″, QSPI", 466, 466, 35.6, 35.6, 0, 1, 0, 1, 75e6, 1], ["SSD1963 800×480, 7″, parallel 16 bit", 800, 480, 154.1, 85.9, 0, 0, 0, 3, 20e6, 1],
  ["SSD1306 128×64, 0,96″, SPI", 128, 64, 21.7, 10.9, 5, 0, 1, 0, 10e6, 0], ["SSD1306 128×64, 0,96″, I²C", 128, 64, 21.7, 10.9, 5, 0, 1, 4, 4e5, 0],
  ["SSD1309 128×64, 2,42″, SPI", 128, 64, 55, 27.5, 5, 0, 1, 0, 10e6, 0], ["SSD1322 256×64, 3,12″, 16 Graustufen", 256, 64, 79.1, 19.3, 3, 0, 0, 0, 10e6, 0],
  ["SSD1327 128×128, 1,5″, 16 Graustufen", 128, 128, 26.9, 26.9, 3, 0, 0, 0, 10e6, 0],
];
const FORMATS = ["RGB565", "RGB666", "RGB332", "16 Graustufen", "4 Graustufen", "1 bit"], BUSES = ["SPI", "QSPI", "Parallel 8 bit", "Parallel 16 bit", "I²C"];
const FORMAT_CPP = ["RGB565", "RGB666", "RGB332", "Gray4", "Gray2", "Mono1"], BUS_CPP = ["Spi", "Qspi", "Parallel8", "Parallel16", "I2c"];
const CONTEXTS = ["Cockpit (24′)", "HUD (28′)", "Hubschrauber (24′)", "Boden (15′)"], CONTEXT_CPP = ["Cockpit", "Hud", "Helicopter", "Ground"];
const THEMES = ["Farb-MFD", "HUD-Grün", "Klassisch", "NVIS-Look A", "NVIS-Look B", "Mono Grün", "Mono Gelb", "Mono Orange", "Mono Rot", "Mono Weiß", "Mono Blau", "Verkehrsflugzeug", "Privatflugzeug"];
const THEME_CPP = ["ColorMfd", "HudGreen", "Classic", "NvisA", "NvisB", "MonoGreen", "MonoYellow", "MonoOrange", "MonoRed", "MonoWhite", "MonoBlue", "Airliner", "GeneralAviation"];
const STATES = ["", "keine Daten", "ungültig", "außer Bereich", "veraltet"];
const FLAG_CPP = [], FLAGS = [];   // switches of the core, filled at the start

// Properties of finished instruments. Names, types and values come from the core (RMUI_PROPS in edit.hpp); here are only the German words.
const PROP_DE = {
  Signal: "Signal", Command: "Sollwert", Pitch: "Längsneigung", Bank: "Querneigung", Slip: "Schieben", Climb: "Flugwegwinkel", Course: "Sollkurs", Deviation: "Ablage", Bearing: "Peilung", Trend: "Trend", Label: "Beschriftung",
  Low: "Skala von", High: "Skala bis", Step: "Teilung", Numerals: "Skalenzahlen", Unit: "Skalenzahlen geteilt durch", Window: "Sichtbarer Bereich", Readout: "Zahlenwert anzeigen", Decimals: "Nachkommastellen", Framed: "Rahmen", NumberX: "Nach rechts, %", NumberY: "Nach unten, %", NumberSize: "Größer, %",
  ValueColor: "Farbe des Werts", Plus: "Pluszeichen", Below: "Gelb unter", Side: "Zahlenwert", Wedge: "Fläche statt Zeiger", Bar: "Balken", Arrow: "Pfeil statt Dreieck", PointerColor: "Farbe des Zeigers", PointerFrom: "Zeiger von, ‰", PointerTo: "Zeiger bis, ‰", RingColor: "Farbe der Skala",
  ZoneFrom: "Von", ZoneTo: "Bis", ZoneColor: "Farbe", LimitAt: "Bei", LimitSignal: "Folgt Signal", LimitColor: "Farbe", LimitMark: "Form", Mirrored: "Striche links", Shaded: "Grauer Hintergrund", Thousands: "Tausendertrennung", Ladder: "Nur Linien (HUD)", Round: "Rund", BankScale: "Querneigungsskala",
  Degrees: "Sichtbare Grad", Lamps: "Lampen", Value: "Wert beim Drücken", Text: "Text", Action: "Handlung", Result: "Text, wenn erledigt", Color: "Farbe", Flag: "Schalter", Size: "Schriftgröße, Faktor", Align: "Ausrichtung", Weight: "Strichstärke", Direction: "Richtung", Upright: "Senkrechte Leitung",
  AngleFrom: "Winkel von", AngleTo: "Winkel bis", CenterX: "Mitte X, ‰", CenterY: "Mitte Y, ‰", Radius: "Radius, ‰", X: "X, ‰", Y: "Y, ‰", W: "Breite, ‰", H: "Höhe, ‰", X2: "Ende X, ‰", Y2: "Ende Y, ‰",
  Items: "Anzahl", Sweep: "Strahl", Places: "Stellen", Target: "Taste schreibt in", Range: "Reichweite", Seconds: "Sekunden", Normal: "Normalwert", Grid: "Gitter", Stacked: "Gestapelt", Histogram: "Histogramm", Segments: "Segmentschrift", Columns: "Spalten", Edge: "Displayrand",
  Alert: "Alarm", Level: "Stufe", Look: "Aussehen", Unlit: "Dunkle Felder zeigen", Filled: "Gefüllt", FillColor: "Füllfarbe", Lined: "Umriss", Dashed: "Gestrichelt", Corner: "Ecken rund, ‰", Closed: "Geschlossen", Smooth: "Geglättet", Head: "Pfeilspitze", Motion: "Wirkung", Shadow: "Schatten hinter dem Zeiger", Finish: "Oberfläche", Angle: "Gedreht, °",
  ShownBy: "Sichtbar nach Signal", ShownBelow: "sichtbar unter",
};
const GROUP_DE = { Gauge: "Anzeige", Strip: "Kurzskala", Tape: "Band", Horizon: "Horizont", Compass: "Kompass", Scale: "Skala", Zone: "Bereich", Limit: "Marke", Frame: "Geometrie", Caption: "Text", Digits: "Ziffernblock", Number: "Zahl", Clock: "Uhr", Line: "Linie", Box: "Rahmen", Area: "Fläche", Tile: "Meldefeld", Arrow: "Pfeil", Valve: "Ventil", List: "Liste", Row: "Zeile", Keys: "Tasten", Key: "Taste", Alerts: "Meldungen", Alert: "Meldung", Shape: "Form", Point: "Punkt", Lamp: "Lampe", Chart: "Diagramm", Map: "Karte", Part: "Teil" };
const ROLES = ["Background", "Primary", "Secondary", "Command", "Normal", "Caution", "Warning", "Advisory", "OnAlert", "Sky", "Ground", "Shade", "Label", "Key"];
const ROLES_DE = ["Hintergrund", "Weiß", "Grau", "Magenta", "Grün", "Gelb", "Rot", "Cyan", "Schwarz auf Meldung", "Himmel", "Boden", "Dunkelgrau", "Beschriftung", "Tastenrand"];
const CHOICES = {   // German words, C++ names
  Numerals: [["keine", "wie entworfen", "passend zur Skala"], null], Side: [["ohne", "darunter", "links", "rechts"], "StripGauge::Value::", ["None", "Below", "Left", "Right"]],
  LimitMark: [["Strich", "Block", "Punkt", "Winkel", "Strich nach innen"], "EngineGauge::Mark::", ["Tick", "Block", "Dot", "Vee", "Inside"]], Align: [["links", "mittig", "rechts"], "HAlign::", ["Left", "Center", "Right"]],
  Direction: [["Oben", "Rechts", "Unten", "Links"], "ArrowSymbol::Dir::", ["Up", "Right", "Down", "Left"]],
  Edge: [["Links", "Rechts", "Oben", "Unten"], "SoftKeys::Edge::", ["Left", "Right", "Top", "Bottom"]], Level: [["Warnung", "Vorsicht", "Hinweis"], "Level::", ["Warning", "Caution", "Advisory"]],
  Look: [["nach Stufe", "Fläche", "Rahmen", "nur Text"], "Look::", ["Level", "Filled", "Framed", "Plain"]],
  Shadow: [["ohne", "dunkler Rand", "Schlagschatten", "Spur: Weg hinter dem Zeiger"], "Shadow::", ["None", "Edge", "Drop", "Trail"]],
  Finish: [["glatt", "gebürstetes Metall", "Taste mit Glanz"], "Finish::", ["Plain", "Metal", "Key"]],
  Motion: [["nur Farbe", "Füllstand nach oben", "Füllstand nach rechts", "dreht sich", "Bogen wächst", "wandert senkrecht", "wandert waagerecht"], "Motion::", ["None", "Up", "Right", "Turn", "Sweep", "MoveY", "MoveX"]],
};
const T = { Signal: 0, Text: 1, Number: 2, Whole: 3, Switch: 4, Color: 5, Flag: 6, Choice: 7, Variable: 8 };
let props = [], groups = [];   // [name, type] and names, from the core
const ROLLS = ["wie in der Kopfleiste", "aus", "rollt und rastet ein", "stufenlos"], ROLL_CPP = ["Inherit", "Off", "Snap", "Smooth"];
const DIGITS = [0, 1, 2, 5, 6, 7, 8, 9, 10, 11, 12, 14, 17, 26, 27, 34, 40, 44, 47, 54];   // kinds with numbers that can roll

// Construction kit. `f` lists the editable fields; order must match kit_add() in bridge.cpp.
const KINDS = [
  ["Rundinstrument", "slhtcwrajq", 0, 100], ["Rund, Null in der Mitte", "slhtcwrajq", -2000, 2000, "vs"], ["Rund, Mehrfachumdrehung", "surajq", 0, 1000, "alt"], ["Azimut", "sa", 0, 360, "hdg"], ["Drehende Skala", "sa", 0, 360, "hdg"], ["Bogenskala", "slhtcwrajq", 0, 100],
  ["Senkrechte Skala", "slhtcwrb", 0, 100], ["Waagerechte Skala", "slhtcwrb", 0, 100], ["Band senkrecht", "sfmajq", 0, 100, "ias"], ["Band waagerecht", "sfa", 0, 100, "ias"], ["Kursband", "sfa", 0, 90, "hdg"], ["Counter-Pointer", "suajq", 0, 100, "ias"],
  ["Zahl", "spd", 0, 4], ["7-Segment", "spd", 0, 3], ["Trommelzählwerk", "spdq", 0, 5, "alt"], ["Horizont", "o", 0, 0], ["HUD-Pitch-Leiter", "", 0, 0], ["HSI", "", 0, 0], ["Zeitverlauf", "slhtw", 0, 1000, "egt"],
  ["Alarmliste", "", 0, 0], ["Warntafel", "n", 0, 3], ["Master Warning", "", 0, 0], ["Master Caution", "", 0, 0], ["Schwebeanzeige", "", 0, 0], ["Taktische Karte", "", 0, 0], ["Text", "x", 0, 0],
  ["Triebwerksanzeige", "slhcwrajq", 0, 100], ["Kurzskala", "slhcwr", 0, 100, "oil_p1"], ["Variometer", "", 0, 0], ["Gleitpfadanzeige", "", 0, 0], ["Klappenanzeige", "", 0, 0], ["Kompassbogen", "", 0, 0],
  ["Schiebeanzeige", "", 0, 0], ["Balkendiagramm", "zlhtcwv", 0, 150], ["Kreisdiagramm", "z", 0, 0, "fuel_l"], ["Streudiagramm", "sy", 0, 0], ["Polarprofil", "", 0, 0], ["Radar, B-Bild", "", 0, 0], ["Radar, Rundsicht", "", 0, 0], ["Bedrohungsring", "", 0, 0],
  ["Tabelle", "z", 0, 0, "oil"], ["Meldelampe", "g", 0, 3], ["Softkeys", "k", 0, 0], ["Checkliste", "", 0, 0], ["Kraftstoffschema", "", 0, 0], ["Handlungsliste", "", 0, 0],
  ["Beschriftung", "C", 0, 3], ["Wert mit Einheit", "sCdPR", 0, 2, "egt"], ["Linie", "CWL", 2, 0], ["Rahmen mit Titel", "C", 0, 3], ["Sammelschiene", "C", 0, 2], ["Pfeil", "CA", 0, 0], ["Ventil", "CVF", 0, 2], ["Meldefeld", "CF", 0, 5], ["Uhr", "sC", 0, 2, "utc"], ["Taste mit Lampe", "CK", 0, 0],
  ["Rechteck", "", 0, 0], ["Ellipse", "", 0, 0], ["Bogen, Kreisausschnitt", "", -120, 120], ["Linienzug, Fläche", "", 0, 0], ["Einzelne Meldung", "", 0, 0],
];
const FREE = [48, 49, 50, 56, 57, 58, 59], GRAPHICS = [46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59];   // free proportions; may lie over other instruments
const COLORED = ["twin", "ga_twin"];   // examples with a coloured background: black has to cover it when they are taken apart
const SOLO = e => e.kind === 25 || e.kind >= 46 && e.kind < SINGLES;   // single elements: every setting is a property
// Single airliner instruments, clusters::parts in the core: id, name, how many numbers (engine, side or tank) the id takes.
const PARTS = [
  ["ECAM", [["ecam_epr", "EPR", 2], ["ecam_egt", "EGT", 2], ["ecam_n1_", "N1", 2], ["wide_epr", "EPR, breite Anordnung", 2], ["wide_egt", "EGT, breite Anordnung", 2], ["wide_n1_", "N1, breite Anordnung", 2], ["ecam_n2", "N2 als Zahlen"], ["ecam_ff", "Durchfluss F.F"], ["ecam_fob", "Kraftstoff FOB"], ["ecam_limit", "Schubgrenze CL"], ["fire_actions", "Handlungsliste ENG FIRE"], ["landing_memo", "Memo Landung"], ["takeoff_memo", "Memo Start"], ["ecam_memo", "Memo-Zeilen"]]],
  ["Systemseiten", [["generator", "Generator", 2], ["idg", "IDG-Temperatur", 2], ["pack", "Klimaanlage (Pack)", 2], ["pack_arc", "Kleiner Bogen", 2], ["supply", "Zapfluft, Druck und Temperatur", 2], ["ram_air", "Stauluft RAM AIR"], ["permanent_data", "Statuszeile TAT, SAT, Uhr, GW, CG"], ["ecam_keys", "ECAM-Tastenfeld"]]],
  ["PFD, Reserve", [["pfd_speed", "Fahrtband"], ["pfd_attitude", "Horizont mit Flugkommando"], ["pfd_altitude", "Höhenband"], ["pfd_baro", "Luftdruck"], ["standby_speed", "Reserve: Fahrt"], ["standby_attitude", "Reserve: Horizont"], ["standby_altitude", "Reserve: Höhe"], ["baro_keys", "Baro-Tasten"]]],
  ["EICAS", [["eicas_n1_", "N1 mit Fläche", 2], ["eicas_egt", "EGT mit Fläche", 2], ["eicas_n2_", "N2 mit Fläche", 2], ["eicas_oil_p", "Öldruck", 2], ["eicas_oil_t", "Öltemperatur", 2], ["eicas_ff", "Durchfluss", 2], ["eicas_oil_q", "Ölmenge", 2], ["eicas_fuel", "Kraftstoffmenge"], ["eicas_tat", "Außentemperatur TAT"], ["tank", "Tankanzeige", 6], ["fuel_box", "Kraftstoff: Summe, Verbrauch, Fluss", 3]]],
  ["Triebwerksmonitor", [["mvp_ng", "NG"], ["mvp_itt", "ITT"], ["mvp_np", "Propeller NP"], ["mvp_trq", "Drehmoment TRQ"], ["strip_fuel_p", "Kraftstoffdruck"], ["strip_oil_p", "Öldruck"], ["strip_oil_t", "Öltemperatur"], ["strip_fuel", "Kraftstoff", 2], ["strip_flow", "Kraftstofffluss"], ["mvp_tiles", "Meldefelder"], ["mvp_clocks", "Uhren"], ["mvp_power", "Volt, Ampere, OAT"], ["mvp_boom", "BOOM P, G-Meter"]]],
  ["Zeiger mit Zahl", [["b737_n1_", "N1 mit Sollwert", 2], ["b737_egt", "EGT", 2], ["b737_n2_", "N2", 2], ["b737_ff", "Durchfluss", 2], ["b737_oil_p", "Öldruck", 2], ["b737_oil_t", "Öltemperatur", 2], ["b737_vib", "Vibration", 2], ["b737_hyd", "Hydraulik", 2], ["b737_fuel", "Kraftstoffmenge"]]],
  ["Kolbenmotor", [["piston_man", "Ladedruck MAN"], ["piston_rpm", "Drehzahl RPM"], ["piston_power", "Leistung in Prozent"], ["piston_cylinders", "Zylinder: CHT, EGT, TIT"], ["flat_oil_p", "Öldruck, liegend"], ["flat_oil_t", "Öltemperatur, liegend"], ["flat_fuel_p", "Kraftstoffdruck, liegend"], ["flat_fuel_f", "Kraftstofffluss, liegend"], ["piston_tanks", "Zwei Tanks"]]],
  ["Doppeltriebwerk", [["twin_itt", "ITT", 2], ["twin_trq", "Drehmoment TRQ", 2], ["twin_prop", "Propellerdrehzahl", 2], ["twin_ng", "NG", 2], ["pair_flow", "Durchfluss, links und rechts"], ["pair_oil_p", "Öldruck, links und rechts"], ["pair_oil_t", "Öltemperatur, links und rechts"], ["twin_sync", "Propellergleichlauf"]]],
];
const PRIVATE = [   // the same for the section "Privatflugzeuge", all elements of the example ga_twin
  ["Rundinstrumente", [["ga_itt", "ITT", 2], ["ga_trq", "Drehmoment TRQ", 2], ["ga_prop", "Propellerdrehzahl", 2], ["ga_ng", "NG", 2], ["ga_sync", "Propellergleichlauf"]]],
  ["Liegende Skalen", [["ga_flow", "Durchfluss, links und rechts"], ["ga_oil_p", "Öldruck, links und rechts"], ["ga_oil_t", "Öltemperatur, links und rechts"]]],
  ["Felder, Tasten", [["ga_sat", "SAT"], ["ga_oat", "OAT"], ["ga_shp", "Wellenleistung SHP", 2], ["ga_pwr", "Leistung in Prozent", 2], ["ga_power", "Generatoren und Bus"], ["ga_used", "Kraftstoff verbraucht"], ["ga_left", "Kraftstoff übrig"], ["ga_range", "Reichweite"], ["ga_ign", "Meldung IGN"], ["ga_beta", "Meldung BETA"], ["ga_start", "Meldung START"], ["ga_timer", "Startzeit"], ["ga_menu", "Taste Menu"], ["ga_metal", "Hintergrund aus Metall"]]],
];
const SINGLES = KINDS.length;   // from here on blocks of the core, known by their id in KINDS[..][5]
for (const [, list] of [...PARTS, ...PRIVATE]) for (const [id, name, n] of list) KINDS.push([name, n ? "N" : "", 0, 0, null, id, n || 0]);
const GROUPS_AT = KINDS.length;   // from here on: whole clusters, only for layouts saved earlier
const TYPES = [["Rund", [0, 1, 2, 5, 3, 4, 11]], ["Skalen, Bänder", [6, 7, 27, 8, 9, 10]], ["Zahlen", [12, 13, 14, 40]], ["Fluglage", [15, 16, 32, 28, 23]], ["Navigation", [17, 31, 29]],
  ["Triebwerk", [26, 30, 44]], ["Alarme, Listen", [19, 20, 60, 21, 22, 41, 45, 43]], ["Diagramme", [18, 33, 34, 35, 36]], ["Karte, Radar", [24, 37, 38, 39]], ["Text, Tasten", [25, 42, 55]], ["Zeichnen", [56, 57, 58, 59, 46, 47, 48, 51, 49, 50]]];
const AIR_AT = TYPES.length;   // types of the section "Verkehrsflugzeug"
const typeOf = ([t, list]) => [t, list.map(p => KINDS.findIndex(k => k[5] === p[0]))];
TYPES.push(["Grafikelemente", GRAPHICS], ...PARTS.map(typeOf));
const PRIVATE_AT = TYPES.length;   // types of the section "Privatflugzeuge"
TYPES.push(...PRIVATE.map(typeOf));
const START = {   // values of a new instrument that differ from the usual ones
  25: { label: "NAV" }, 33: { aux: "rpm2", more: ["torque"] }, 34: { aux: "fuel_r" }, 35: { aux: "egt" }, 40: { aux: "egt", more: ["volts"] }, 41: { label: "PUMP L" }, 42: { label: "FUEL,ENG,CHECK" }, 43: { label: "BEFORE LANDING" },
  46: { label: "EGT" }, 47: { label: "EGT", caution: 4 }, 49: { label: "FUEL QTY-KG" }, 50: { label: "AC 1" }, 53: { label: "LOW OIL,PRESSURE" }, 55: { label: "EL/AC" },
  56: { props: [["Corner", 0, 250]] }, 58: { props: [["Size", 0, 3]] }, 59: { pts: [30, 950, 250, 300, 500, 700, 750, 60, 970, 500] },
};
const state = { mode: "examples", tab: "display", ex: "engine", slots: ["engine"], sel: 0, scenario: "flight", paused: false, t: 0, zoom: "fit", view: "", off: new Set(), manual: {}, page: 0, kit: null, kitSel: -1, more: [], type: 0, pend: null };
const rest = {};   // signals the demo does not move, with their first value
let sigIds = [], exIds = [], screens = [], last = 0, due = [], clock = 0;

// ---- start ---------------------------------------------------------------------
async function start() {   // the core and the names it brings along
  const bin = Uint8Array.from(atob(WASM_B64), c => c.charCodeAt(0));
  const wasi = new Proxy({}, { get: () => () => 0 });
  const m = await WebAssembly.instantiate(bin, { wasi_snapshot_preview1: wasi, env: wasi });
  W = m.instance.exports;
  W._initialize?.();
  W.init();
  for (let i = 0; i < W.signal_count(); i++) { sigIds.push(str(W.signal_text(i, 0))); BUILT.push({ name: umlaut(str(W.signal_text(i, 1))), unit: str(W.signal_text(i, 2)), lo: W.signal_limit(i, 0), hi: W.signal_limit(i, 1) }); }
  for (let i = 0; i < W.example_count(); i++) exIds.push(str(W.example_id(i)));
  for (let i = 0; i < W.flag_count(); i++) { FLAG_CPP.push(str(W.flag_text(i, 0))); FLAGS.push(umlaut(str(W.flag_text(i, 1)))); FLAG_BUILT.push(W.flag_get(i)); }
  props = Array.from({ length: W.prop_count() }, (_, i) => [str(W.prop_name(i)), W.prop_type(i)]); groups = Array.from({ length: W.group_count() }, (_, i) => str(W.group_name(i)));
  sigIds.forEach((id, i) => { if (!W.signal_state(i, 0)) rest[id] = W.signal_value(i, 0); });
  for (let i = 0; i < W.int_count(); i++) { INTS.push(str(W.int_text(i, 0))); INT_NAMES.push(str(W.int_text(i, 1))); }
  Object.assign(own, { sig: W.own_first(), flag: W.own_first_flag(), num: W.own_first_int() });
  alertsAsBuilt = alertsNow();
  exIds.forEach(id => KINDS.push([EX[id]?.[0] || id, "B", 0, 0, null, id]));   // whole clusters are blocks as well
  slot(4); WIRED.forEach(k => { W.kit_clear(); addItem(newItem(k), 255); FIXED[k] = readProps(255).filter(q => [T.Signal, T.Flag, T.Variable].includes(q.type)).map(q => [q.name, q.n, (q.type === T.Signal ? sigIds : q.type === T.Flag ? FLAG_CPP : INTS)[q.v]]); });
  W.kit_clear(); slot(0);
}
async function boot() {
  await start();
  for (const id of ["negative", "collage", "single"]) exIds.splice(exIds.indexOf(id), 1);
  exIds.unshift("single", "collage");
  exIds.splice(exIds.indexOf("ecam_fire"), 0, "cockpit", "negative", "ecam", "eicas");
  W.alert_set(3, 1); W.alert_set(7, 1);
  loadKit();
  bindHeader();
  const h = location.hash.slice(1);
  loadExample(exIds.includes(h) ? h : "engine");
  if (h === "kit") $("#mode [data-mode=kit]").click();   // direct link to the construction kit
  requestAnimationFrame(frame);
}
const slot = i => { W.select_slot(i); return W; };

const applyRoll = () => { state.slots.forEach((_, i) => { slot(i); W.options_set(11, +!!state.roll); W.options_set(12, +(state.mode === "kit" && !state.kit.opaque)); }); slot(state.sel); };
function loadExample(id) {
  state.ex = id; state.sel = 0; state.page = 0;
  state.slots = GROUPS[id] || [id];
  applyOwn();
  state.slots.forEach((e, i) => { slot(i).example_load(exIndex(e), 0); if (id === "cockpit") { W.options_set(2, 450); W.options_set(1, 0); } });
  applyRoll();
  history.replaceState(null, "", "#" + id);
  buildScreens(); renderLeft(); renderPanel();
}
const exIndex = id => { for (let i = 0; i < W.example_count(); i++) if (str(W.example_id(i)) === id) return i; return 0; };

function buildScreens() {
  const box = $("#screens");
  box.replaceChildren();
  screens = state.slots.map((_, i) => {
    slot(i);
    const w = W.panel_get(0), h = W.panel_get(1);
    const cv = el("canvas", { width: w, height: h, "aria-label": "Display " + (i + 1) });
    const d = el("div", { class: "screen" + (W.panel_get(5) ? " round" : "") + (state.slots.length > 1 && i === state.sel ? " sel" : ""), onpointerdown: ev => { if (state.mode === "kit") { kitDown(ev); if (state.tool || ev.target.tagName !== "CANVAS") return; } else { const r = d.getBoundingClientRect(), k = screens[i].k; slot(i).touch(Math.floor((ev.clientX - r.left) / k), Math.floor((ev.clientY - r.top) / k)); state.page = slot(state.sel).page_now(); } if (state.slots.length > 1 && state.sel !== i) { state.sel = i; buildScreens(); renderPanel(); } } }, cv);
    box.append(d);
    return { cv, ctx: cv.getContext("2d"), d, w, h, mm: W.panel_get(2) };
  });
  due = screens.map(() => 0);
  fitScreens();
  if (state.mode === "kit") { kitOverlay(); screens[0].d.addEventListener("wheel", kitWheel, { passive: false }); }
}
function fitScreens() {
  const box = $("#screens"), n = screens.length, cols = n > 4 ? 3 : Math.min(n, 2), rows = Math.ceil(n / cols);
  const bw = Math.max(200, box.clientWidth - 40 - (cols - 1) * 30) / cols, bh = Math.max(200, box.clientHeight - 40 - (rows - 1) * 30) / rows;
  for (const s of screens) {
    let k = state.zoom === "fit" ? Math.min(bw / s.w, bh / s.h) : state.zoom === "mm" ? s.mm * 96 / 25.4 / s.w : +state.zoom / (window.devicePixelRatio || 1);
    if (state.zoom === "fit" && k > 1) k = state.mode === "kit" ? Math.floor(k * 2) / 2 : Math.floor(k);   // the kit needs room for the mouse
    s.k = k;
    s.d.style.width = s.w * k + "px"; s.d.style.height = s.h * k + "px";
    s.d.classList.toggle("smooth", k < 1 || k % 1 === .5);
  }
}

// ---- frame loop ------------------------------------------------------------------
function frame(now) {
  requestAnimationFrame(frame);
  const dt = Math.min(100, now - (last || now)); last = now;
  if (!state.paused) state.t += dt / 1000;
  clock += dt;
  feed();
  let drawn = false;
  screens.forEach((s, i) => {
    slot(i);
    // The display runs no faster than its bus allows, as on the real device.
    const fps = Math.min(W.options_get(5), W.stat(0));
    if (now < due[i]) return;
    due[i] = Math.max(due[i] + 1000 / fps, now - 1000 / fps);
    W.render(clock);
    const px = new Uint8ClampedArray(W.memory.buffer, W.framebuffer(), s.w * s.h * 4);
    s.ctx.putImageData(new ImageData(px, s.w, s.h), 0, 0);
    drawn = true;
  });
  slot(state.sel);
  if (drawn) refreshLive(now);
  boardSend(now);
}
function feed() {
  const sc = state.scenario;
  if (sc !== "frozen" || state.wasT === undefined) { if (sc !== "manual" && !(sc === "frozen")) W.demo(state.t); if (sc !== "manual" && sc !== "frozen") moveOwn(state.t); }
  if (sc === "manual") for (const [id, v] of Object.entries(state.manual)) W.signal_set(sigIds.indexOf(id), v);
  if (sc === "fire") W.signal_set(sigIds.indexOf("oil"), Math.max(0.4, 5 - state.t % 20 * 0.6));
  if (sc === "failure") for (const id of ["pitch", "roll", "oil"]) W.signal_invalidate(sigIds.indexOf(id));
  for (const id of state.off) W.signal_invalidate(sigIds.indexOf(id));
}
function setScenario(v) {
  if (state.scenario === "manual" && v !== "manual") for (const [id, x] of Object.entries(rest)) W.signal_set(sigIds.indexOf(id), x);
  state.scenario = v;
  if (v === "manual") sigIds.forEach((id, i) => { state.manual[id] = clampN(W.signal_value(i, clock), W.signal_limit(i, 0), W.signal_limit(i, 1)); });
  alertById(0, v === "fire"); alertById(2, v === "fire");
  if (state.tab === "data") renderPanel();
}
const clampN = (v, a, b) => Math.min(b, Math.max(a, v));
// Elements may be larger than the display and lie partly outside; a rest of 10 pixels always stays inside to hold on to.
const BIG = 8;   // times the display
const reach = (v, l, full) => clampN(v, Math.min(10, l) - l, full - Math.min(10, l));
const settle = e => { const s = screens[0]; e.x = reach(e.x, e.w, s.w); e.y = reach(e.y, e.h, s.h); };
const within = (v, l, full) => clampN(v, Math.min(0, full - l), Math.max(0, full - l));   // a new element: inside, or covering the display

let liveAt = 0, reportKey = "";
function refreshLive(now) {
  if (now - liveAt < 200) return;
  liveAt = now;
  const full = W.stat(6), bps = W.stat(7), sent = W.stat(1), target = W.options_get(5), max = W.stat(0), rows = W.stat(5), w = W.panel_get(0), f = W.panel_get(4);
  const strip = w * rows * (f === 1 ? 3 : f < 3 ? 2 : 1), ram = 2 * strip + W.stat(4);   // with the strip for transparent black
  $("#hw").replaceChildren(
    stat("Bus schafft höchstens", fmt(max) + " fps", max >= target ? "ok" : "bad"), stat("Vollbild", fmt(full * 8 / bps * 1000, 1) + " ms"),
    stat("Letztes Bild", fmt(sent * 8 / bps * 1000, 1) + " ms, " + W.stat(3) + " von " + W.stat(2) + " Streifen"), stat("Speicher der Anzeige", fmt(ram / 1024, 1) + " KiB"),
    stat("Rechenzeit auf dem Board", "nicht gemessen"));
  const n = W.finding_count(), bad = Array.from({ length: n }, (_, i) => i).filter(i => W.finding(i, 4) === 0 && !W.finding(i, 5)).length;
  $("#badge").textContent = n ? n : ""; $("#badge").className = bad ? "shall" : "should";
  if (state.tab === "norm") { const k = findingsKey(); if (k !== reportKey) renderPanel(); }
  if (state.tab === "data") refreshData();
}
const stat = (k, v, c = "") => el("span", {}, k + " ", el("b", { class: c }, v));
const findingsKey = () => Array.from({ length: W.finding_count() }, (_, i) => [0, 1, 2].map(k => W.finding(i, k).toFixed(1)).join()).join("|") + state.sel;

// ---- left column --------------------------------------------------------------------
function renderLeft() {
  const nav = $("#left");
  if (state.mode === "examples") {
    const list = a => a.map(id => el("button", { "aria-current": String(id === state.ex), title: EX[id]?.[1] || "", onclick: () => loadExample(id) }, EX[id]?.[0] || id)), cut = exIds.indexOf("ecam"), small = ["ga_twin", "twin", "piston"];
    nav.replaceChildren(el("h2", {}, "Beispiele"), ...list(exIds.slice(0, cut)), el("h2", {}, "Verkehrsflugzeug"), ...list(exIds.slice(cut).filter(id => !small.includes(id))), el("h2", {}, "Privatflugzeuge"), ...list(small));
  } else {
    const kind = i => el("button", { "data-kind": i, title: "Ins Display ziehen, oder anklicken und dann ins Display klicken", onpointerdown: ev => { viaTouch = ev.pointerType === "touch"; if (ev.button || viaTouch) return; toggleArm(i); drag = !!state.pend; }, onclick: ev => { if (!ev.detail) placeFree(i); else if (viaTouch) toggleArm(i); } }, thumbs[i], KINDS[i][0]);
    const types = (from, to) => el("div", { class: "types" }, ...TYPES.slice(from, to).map((t, k) => el("button", { "aria-pressed": String(!q && k + from === state.type), onclick: () => { disarm(); state.type = k + from; state.find = ""; renderLeft(); } }, t[0])));
    const q = (state.find || "").trim().toLowerCase(), all = TYPES.flatMap(t => t[1]);
    const list = q ? all.filter(i => (KINDS[i][0] + " " + (KINDS[i][5] || "") + " " + TYPES.find(t => t[1].includes(i))[0]).toLowerCase().includes(q)) : TYPES[state.type][1];
    nav.replaceChildren(el("div", { class: "pick" }, el("input", { type: "search", id: "find", placeholder: "Instrument suchen", "aria-label": "Instrument suchen", value: state.find || "", oninput: e => { state.find = e.target.value; disarm(); renderLeft(); const f = $("#find"); f.focus(); f.setSelectionRange(f.value.length, f.value.length); } }), el("h2", {}, "Typ"), types(0, AIR_AT), el("h2", {}, "Verkehrsflugzeug"), types(AIR_AT, PRIVATE_AT), el("h2", {}, "Privatflugzeuge"), types(PRIVATE_AT),
      state.type >= AIR_AT && W.options_get(1) !== (state.type < PRIVATE_AT ? AIRLINER : SMALL) ? el("button", { id: "airtheme", title: "Stellt unter Display das Theme um", onclick: () => { if (state.type < PRIVATE_AT) opt(1, AIRLINER); else smallLook(); renderLeft(); renderPanel(); } }, "Farben wie im Original einstellen") : "",
      el("h2", {}, q ? `Gefunden (${list.length})` : "Instrument"), el("div", { class: "kinds" }, ...list.map(kind))), el("h2", { id: "placedhead" }), el("div", { class: "placed", id: "placed", title: "Oben liegt vorn" }));
    kitUi();
  }
}

// ---- right column ----------------------------------------------------------------------
function renderPanel() {
  const p = $("#panel");
  document.querySelectorAll("#tabs button").forEach(b => b.setAttribute("aria-pressed", String(b.dataset.tab === state.tab)));
  slot(state.sel);
  const at = document.activeElement?.dataset?.k, top = p.scrollTop;
  p.replaceChildren(...({ display: displayTab, data: dataTab, norm: normTab, code: codeTab })[state.tab]());
  p.scrollTop = top;
  if (at) p.querySelector(`[data-k="${at}"]`)?.focus({ preventScroll: true });
  if (state.tab === "data") findSignals();
  screens.forEach(s => s.d.querySelectorAll(".mark").forEach(m => m.remove()));
}
const row = (name, ctl) => el("label", { class: "row" }, el("span", {}, name), ctl);
const select = (opts, v, on) => { const s = el("select", { onchange: e => on(+e.target.value) }, ...opts.map((o, i) => el("option", { value: i }, o))); s.value = v; return s; };
const number = (v, on, o = {}) => el("input", { type: "number", value: +(+v).toFixed(3), onchange: e => { const n = parseFloat(e.target.value); if (Number.isFinite(n)) on(n); }, ...o });
const slider = (v, a, b, step, show, on) => { const o = el("output", {}, show(v)); return el("span", { class: "pair" }, el("input", { type: "range", min: a, max: b, step, value: v, style: "flex:1", oninput: e => { o.textContent = show(+e.target.value); on(+e.target.value); } }), o); };

function setPanel(v) { slot(state.sel); W.panel_set(...v); rebuildCurrent(); buildScreens(); renderPanel(); saveKit(); }
function rebuildCurrent() { if (state.mode === "kit") applyKit(); else { W.example_load(exIndex(state.slots[state.sel]), 1); W.show_page(state.page); } }
const panelNow = () => Array.from({ length: 10 }, (_, i) => W.panel_get(i));
const opt = (k, v) => { slot(state.sel); W.options_set(k, v); saveKit(); };

function displayTab() {
  const v = panelNow(), o = Array.from({ length: 11 }, (_, i) => W.options_get(i));
  const known = PANELS.findIndex(p => p.slice(1).every((x, i) => Math.abs(x - v[i]) < 0.01));
  const change = (i, x) => { const n = panelNow(); n[i] = x; if (i === 4) n[6] = x === 5 && n[0] <= 256 ? 1 : 0; setPanel(n); };
  const out = [el("h2", {}, "Hardware"),
    row("Vorlage", (() => { const s = el("select", { onchange: e => { if (e.target.value !== "") setPanel(PANELS[+e.target.value].slice(1)); } }, el("option", { value: "" }, "Eigenes Display"), ...PANELS.map((p, i) => el("option", { value: i }, p[0]))); s.value = known < 0 ? "" : known; return s; })()),
    row("Pixel", el("span", { class: "pair" }, number(v[0], x => change(0, x), { min: 16, max: 1024, "aria-label": "Breite in Pixeln" }), "×", number(v[1], x => change(1, x), { min: 16, max: 1024, "aria-label": "Höhe in Pixeln" }))),
    row("Aktive Fläche, mm", el("span", { class: "pair" }, number(v[2], x => change(2, x), { step: 0.1, "aria-label": "Breite in mm" }), "×", number(v[3], x => change(3, x), { step: 0.1, "aria-label": "Höhe in mm" }))),
    row("Pixelformat", select(FORMATS, v[4], x => change(4, x))), row("Bus", select(BUSES, v[7], x => change(7, x))), row("Takt, MHz", number(v[8] / 1e6, x => change(8, x * 1e6), { step: 0.1, min: 0.1 })),
    el("label", { class: "check" }, el("input", { type: "checkbox", checked: !!v[5], onchange: e => change(5, +e.target.checked) }), "Rundes Display"),
    el("h2", {}, "Darstellung"),
    state.mode === "kit" ? el("label", { class: "check", title: "Der schwarze Hintergrund eines Elements verdeckt nichts Helleres, das dahinter liegt" }, el("input", { type: "checkbox", checked: !state.kit.opaque, onchange: e => { if (e.target.checked) delete state.kit.opaque; else state.kit.opaque = true; kitChanged(true, true); } }), "Schwarz ist durchsichtig") : "",
    row("Einsatz", select(CONTEXTS, o[0], x => opt(0, x))), row("Theme", select(THEMES, o[1], x => opt(1, x))),
    row("Abstand", slider(o[2], 150, 1500, 10, x => fmt(x / 10) + " cm", x => opt(2, x))),
    row("Schriftgröße", slider(o[3], 0.3, 2, 0.05, x => fmt(x * 100) + " %", x => opt(3, x))),
    row("Skalenstriche", slider(o[4], 0.3, 2, 0.05, x => fmt(x * 100) + " %", x => opt(4, x))),
    el("p", { class: "hint" }, "100 % ist das Normmaß für Abstand und Einsatz. Kleiner geht, wird aber unter „Norm“ gemeldet."),
    row("Ziel-Bildrate", slider(o[5], 10, 60, 5, x => fmt(x) + " fps", x => opt(5, x))),
    row("Genaue Ziffern", slider(o[6], 0.5, 10, 0.5, x => fmt(x, 1) + " Hz", x => opt(6, x))), row("Trendziffern", slider(o[7], 1, 10, 0.5, x => fmt(x, 1) + " Hz", x => opt(7, x))),
    el("label", { class: "check" }, el("input", { type: "checkbox", checked: !!o[8], onchange: e => opt(8, +e.target.checked) }), "Alarme blinken"),
    row("Blinken schnell", slider(o[9], 1, 8, 0.25, x => fmt(x, 2) + " Hz", x => opt(9, x))), row("Blinken langsam", slider(o[10], 0.5, 4, 0.25, x => fmt(x, 2) + " Hz", x => opt(10, x)))];
  if (state.mode === "examples") {
    const pages = [0, 1, 2, 3, 4, 5].filter(i => W.page_size(i) > 0);
    if (pages.length > 1) out.unshift(el("h2", {}, "Seite"), el("div", { class: "seg", style: "margin-bottom:12px" }, ...pages.map(i => el("button", { "aria-pressed": String(i === state.page), onclick: () => { state.page = i; W.show_page(i); renderPanel(); } }, String(i + 1)))));
    if (state.slots[state.sel] !== "collage") out.unshift(el("div", { class: "btns" }, el("button", { title: "Öffnet dieses Display im Baukasten, in seine Instrumente zerlegt", onclick: editExample }, "Im Baukasten bearbeiten")));
  } else out.unshift(...kitTab());
  return out;
}

function dataTab() {
  const manual = state.scenario === "manual";
  return [...ownTab(), el("p", { class: "hint" }, manual ? "Werte mit den Reglern setzen. Das Häkchen schaltet ein Signal gültig oder ungültig." : "Die Werte laufen aus dem Szenario. Sobald du einen Regler bewegst, wechselt es auf „Manuell“."),
    el("h2", {}, inKit() ? "Werte" : "Signale"),
    el("input", { type: "search", id: "sigfind", placeholder: "Signal suchen", "aria-label": "Signal suchen", value: state.sigFind || "", oninput: e => { state.sigFind = e.target.value; findSignals(); } }),
    ...sigIds.map((id, i) => {
      if (!sigShown(i)) return "";
      const a = W.signal_limit(i, 0), b = W.signal_limit(i, 1), v = manual ? state.manual[id] : W.signal_value(i, clock), name = sigLabel(i);
      return el("div", { class: "sig", "data-sig": id }, el("span", {}, name),
        el("input", { type: "range", min: a, max: b, step: (b - a) / 200, value: v, "aria-label": name, oninput: e => { if (state.scenario !== "manual") { setScenarioUi("manual", false); } state.manual[id] = +e.target.value; } }),
        el("output", {}, ""), el("input", { type: "checkbox", checked: !state.off.has(id), title: "Signal gültig", "aria-label": name + " gültig", onchange: e => { e.target.checked ? state.off.delete(id) : state.off.add(id); if (e.target.checked && id in rest) W.signal_set(i, state.manual[id] ?? rest[id]); } }));
    }),
    el("h2", {}, "Alarme"),
    ...Array.from({ length: W.alert_count() }, (_, i) => el("label", { class: "check" }, el("input", { type: "checkbox", checked: !!W.alert_active(i), onchange: e => W.alert_set(i, +e.target.checked) }), str(W.alert_name(i)), el("span", { class: ["shall", "should", "project"][W.alert_level(i)] }, ["Warnung", "Vorsicht", "Hinweis"][W.alert_level(i)]))),
    el("h2", {}, "Schalter"),
    ...FLAGS.map((_, i) => FLAG_CPP[i] === "yes" || FLAG_CPP[i] === "no" || !flagShown(i) ? "" : el("label", { class: "check" }, el("input", { type: "checkbox", checked: !!W.flag_get(i), onchange: e => W.flag_set(i, +e.target.checked) }), flagLabel(i))), ...boardTab()];
}
const umlaut = s => s.replace(/oe/g, "ö").replace(/ae/g, "ä").replace(/Oe/g, "Ö").replace(/luegel/g, "lügel").replace(/Aussen/g, "Außen");
function findSignals() { const q = (state.sigFind || "").toLowerCase(); document.querySelectorAll("[data-sig]").forEach(r => { r.hidden = !!q && !(r.dataset.sig + " " + r.firstChild.textContent).toLowerCase().includes(q); }); }
function setScenarioUi(v, rebuild = true) { $("#scenario").value = v; const t = state.tab; if (!rebuild) state.tab = ""; setScenario(v); state.tab = t; }
function refreshData() {
  document.querySelectorAll("[data-sig]").forEach(r => {
    const i = sigIds.indexOf(r.dataset.sig), st = W.signal_state(i, clock), v = W.signal_value(i, clock), b = W.signal_limit(i, 1);
    const out = r.querySelector("output"), inp = r.querySelector("input[type=range]");
    out.textContent = st && st !== 4 ? "–" : fmt(v, b <= 40 ? 1 : 0);
    r.classList.toggle("off", !!st); r.title = STATES[st];
    if (state.scenario !== "manual" && document.activeElement !== inp) inp.value = v;
  });
}

function normTab() {
  reportKey = findingsKey();
  const n = W.finding_count(), s = screens[state.sel];
  if (!n) return [el("p", {}, "Keine Abweichung gefunden."), el("p", { class: "hint" }, "Geprüft werden Größen, Skalen, Raten, Blinken, Platz und Bus. Helligkeit und Kontrast des echten Displays muss man messen.")];
  const items = Array.from({ length: n }, (_, i) => ({ rule: W.finding(i, 0), inst: W.finding(i, 1), m: W.finding(i, 2), l: W.finding(i, 3), sev: W.finding(i, 4), waived: W.finding(i, 5) })).sort((a, b) => a.waived - b.waived || a.sev - b.sev);
  const mark = (f, on) => {
    s.d.querySelectorAll(".mark").forEach(m => m.remove());
    if (!on || f.inst < 0) return;
    slot(state.sel);
    const r = [0, 1, 2, 3].map(k => W.instrument_rect(f.inst, k) * s.k);
    s.d.append(el("div", { class: "mark", style: `left:${r[0]}px;top:${r[1]}px;width:${r[2]}px;height:${r[3]}px` }));
  };
  return [el("p", { class: "hint" }, "Zeige auf eine Meldung, um das Instrument zu markieren."), ...items.map(f => {
    const en = str(W.rule_text(f.rule, 2)), cls = ["shall", "should", "project"][f.sev];
    if (f.waived) return el("div", { class: "find", tabIndex: 0, onmouseenter: () => mark(f, 1), onmouseleave: () => mark(f, 0), onfocus: () => mark(f, 1), onblur: () => mark(f, 0) }, el("span", { class: "id" }, str(W.rule_text(f.rule, 0))), "begründet", el("div", {}, RULES[en] || en), el("p", {}, (f.inst >= 0 ? `Instrument ${f.inst + 1}. ` : "") + str(W.rule_text(f.rule, 1))));
    const vals = f.m || f.l ? `Ist ${fmt(f.m, 1)}, Grenze ${fmt(f.l, 1)}. ` : "";
    return el("div", { class: "find", tabIndex: 0, onmouseenter: () => mark(f, 1), onmouseleave: () => mark(f, 0), onfocus: () => mark(f, 1), onblur: () => mark(f, 0) },
      el("span", { class: "id " + cls }, str(W.rule_text(f.rule, 0))), el("span", { class: cls }, ["Pflicht", "Empfehlung", "Technik"][f.sev]), el("div", {}, RULES[en] || en), el("p", {}, vals + (f.inst >= 0 ? `Instrument ${f.inst + 1}. ` : "") + str(W.rule_text(f.rule, 1))));
  })];
}

// ---- code ---------------------------------------------------------------------------------
function setupCode() {
  const v = panelNow(), o = Array.from({ length: 11 }, (_, i) => W.options_get(i)), f = x => { const s = String(+x.toFixed(2)); return s.includes(".") ? s + "f" : s; };
  const def = [0, 0, 600, 1, 1, 30, 1, 4, 0, 3.75, 1.25], names = ["context", "theme", "viewing_mm", "text_scale", "mark_scale", "target_fps", "digit_hz", "gross_hz", "flash_alerts", "flash_fast_hz", "flash_slow_hz"];
  const lines = names.map((n, i) => i === 0 ? `    o.context = Context::${CONTEXT_CPP[o[0]]};` : i === 1 ? `    o.theme = &themes::${THEME_CPP[o[1]]};` : Math.abs(o[i] - def[i]) < 1e-3 ? null : `    o.${n} = ${i === 8 ? "true" : f(o[i])};`).filter(Boolean);
  if (state.roll) lines.push("    o.rolling_digits = true;");
  if (W.options_get(12)) lines.push("    o.clear_black = true;   // Schwarz ist durchsichtig");
  return `PanelDesc panel_desc() {\n    PanelDesc p;\n    p.w = ${v[0]}; p.h = ${v[1]};\n    p.mm_w = ${f(v[2])}; p.mm_h = ${f(v[3])};\n    p.format = PixelFormat::${FORMAT_CPP[v[4]]};\n` +
    (v[5] ? "    p.round = true;\n" : "") + (v[6] ? "    p.page_layout = true;\n" : "") + `    p.bus = {BusKind::${BUS_CPP[v[7]]}, ${Math.round(v[8])}};\n    p.te = ${v[9] ? "true" : "false"};\n    return p;\n}\n\nOptions options() {\n    Options o;\n${lines.join("\n")}\n    return o;\n}`;
}
function codeTab() {
  const body = state.mode === "kit" ? kitCode() : SNIPPETS[state.slots[state.sel]] || "";
  const all = `#include <rmui/rmui.hpp>\n#include <rmui/clusters.hpp>\nusing namespace rmui;\nusing clusters::Data;\n\n${setupCode()}\n\n${body}\n`;
  return [...(state.mode === "kit" ? projectTab() : [el("p", { class: "hint" }, "Für ein fertiges Projekt das Beispiel unter „Display“ im Baukasten öffnen.")]), el("h2", {}, "Nur die Anzeige"), el("p", { class: "hint" }, "Dieser Code läuft unverändert auf dem Board. „v“ enthält deine Signale."),
    el("div", { class: "btns" }, el("button", { onclick: e => copy(all, e.target) }, "Kopieren"), el("button", { onclick: () => download("cluster.hpp", all) }, "Als Datei speichern"), el("button", { onclick: savePng }, "Bild speichern")),
    el("pre", {}, body), el("h2", {}, "Display und Optionen"), el("pre", {}, setupCode())];
}
async function copy(t, b) { const old = b.textContent; try { await navigator.clipboard.writeText(t); b.textContent = "Kopiert"; } catch { b.textContent = "Kopieren nicht erlaubt"; } setTimeout(() => b.textContent = old, 1500); }
function download(name, t) { const a = el("a", { href: URL.createObjectURL(new Blob([t])), download: name }); a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 1000); }
const savePng = () => { const a = el("a", { href: screens[state.sel].cv.toDataURL("image/png"), download: (state.mode === "kit" ? "baukasten" : state.ex) + ".png" }); a.click(); };

// ---- construction kit -------------------------------------------------------------------------
const kitDefault = () => ({ panel: PANELS[7].slice(1), options: [0, 0, 400, 1, 1, 30, 1, 4, 0, 3.75, 1.25], items: [
  { kind: 0, x: 10, y: 10, w: 380, h: 380, s: "rpm1", aux: "", lo: 0, hi: 100, step: 0, caution: 80, warning: 90, text: 1, opts: 1, label: "RPM" },
  { kind: 8, x: 420, y: 10, w: 150, h: 380, s: "ias", aux: "ias_cmd", lo: 0, hi: 100, step: 0, caution: null, warning: null, text: 1, opts: 0, label: "" },
  { kind: 19, x: 10, y: 400, w: 560, h: 70, s: "ias", aux: "", lo: 0, hi: 0, step: 0, caution: null, warning: null, text: 1, opts: 0, label: "" }] });
function loadKit() { try { state.kit = JSON.parse(localStorage.getItem("rmui-kit")); } catch { } if (!validKit(state.kit)) state.kit = kitDefault(); }
// Every saved change is one step of the history. Changes of the same field in quick succession (sliders, typing,
// arrow keys) count as one, unless `step` is set.
const hist = { now: null, undo: [], redo: [], tag: "", at: 0 };
const readBack = () => { state.kit.panel = panelNow(); state.kit.options = Array.from({ length: 11 }, (_, i) => W.options_get(i)); return JSON.stringify(state.kit); };
function saveKit(step) {
  if (state.mode !== "kit") return;
  const now = readBack();
  if (now !== hist.now) {
    const tag = step === true ? "" : changeTag(JSON.parse(hist.now), state.kit), t = performance.now();
    if (!(tag && tag === hist.tag && t - hist.at < 700)) hist.undo.push(hist.now);
    if (hist.undo.length > 200) hist.undo.shift();
    hist.now = now; hist.redo = []; hist.tag = tag; hist.at = t;
    if (hist.undo.at(-1) === now) { hist.undo.pop(); hist.tag = ""; }   // back where it started
    storeKit();
  }
  kitUi();
}
const storeKit = () => { try { localStorage.setItem("rmui-kit", hist.now); } catch { } };
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
function changeTag(a, b) {
  const props = (x, y) => { const text = q => JSON.stringify(q), p = (x || []).map(text), q = (y || []).map(text); return [...new Set([...p.filter(t => !q.includes(t)), ...q.filter(t => !p.includes(t))].map(t => JSON.parse(t).slice(0, 2).join("")))].join(); };
  if (a.items.length !== b.items.length) return "";
  return ["panel", "options", "opaque", "signals", "flags", "ints", "alerts"].filter(k => !same(a[k], b[k])).join() + "|" + b.items.map((e, i) => same(e, a.items[i]) ? "" : i + Object.keys(e).filter(k => !same(e[k], a.items[i][k])).map(k => k === "props" ? k + ":" + props(a.items[i].props, e.props) : k).join()).join("");
}
function travel(from, to) {
  if (state.mode !== "kit" || !from.length) return;
  disarm(); setTool("");
  const old = state.kit.items;
  to.push(hist.now); hist.now = from.pop(); hist.tag = "";
  state.kit = JSON.parse(hist.now);
  const n = state.kit.items, i = n.findIndex((e, k) => !same(e, old[k]));
  pickOnly(i >= 0 && n.length >= old.length ? i : n.length === old.length ? state.kitSel : -1);   // show what came back
  showKit(); storeKit();
}
const undo = () => travel(hist.undo, hist.redo), redo = () => travel(hist.redo, hist.undo);
const validProp = q => {
  if (!Array.isArray(q) || q.length !== 3 || !Number.isInteger(q[1]) || q[1] < 0) return false;
  const t = props.find(x => x[0] === q[0])?.[1], v = q[2];
  return t === T.Signal ? sigIds.includes(v) : t === T.Flag ? FLAG_CPP.includes(v) : t === T.Variable ? INTS.includes(v) : t === T.Text ? typeof v === "string" : t !== undefined && typeof v === "number" && Number.isFinite(v);
};
const isNum = x => typeof x === "number" && Number.isFinite(x);
function validItem(e) {
  if (e?.block) e.kind = KINDS.findIndex(q => q[5] === e.block);   // the list of clusters may grow
  const maybe = (v, f) => v === undefined || f(v);
  return !!e && !!KINDS[e.kind] && maybe(e.side, v => Number.isInteger(v) && v >= (KINDS[e.kind][6] ? 1 : 0) && v <= (KINDS[e.kind][6] || 0)) && [e.x, e.y, e.w, e.h, e.lo, e.hi, e.step, e.text, e.opts].every(isNum) && sigIds.includes(e.s) && (e.aux === "" || sigIds.includes(e.aux)) && typeof e.label === "string" &&
    maybe(e.roll, v => Number.isInteger(v) && v >= 0 && v <= 3) && maybe(e.props, v => Array.isArray(v) && v.length <= 400 && v.every(validProp)) && maybe(e.more, v => Array.isArray(v) && v.length <= 2 && v.every(x => x === "" || sigIds.includes(x))) &&
    maybe(e.only, v => Number.isInteger(v) && v >= 0 && e.kind >= SINGLES) && maybe(e.z, v => isNum(v) && v > 0) && maybe(e.group, Number.isInteger) && maybe(e.name, v => typeof v === "string") &&
    (e.kind === 59 ? Array.isArray(e.pts) && e.pts.length >= 4 && e.pts.length <= 128 && e.pts.length % 2 === 0 && e.pts.every(v => Number.isInteger(v) && Math.abs(v) < 32000) : e.pts === undefined);
}
const validKit = k => !!k && Array.isArray(k.panel) && k.panel.length === 10 && k.panel.every(isNum) && Array.isArray(k.options) && k.options.length === 11 && k.options.every(isNum) && Array.isArray(k.items) && k.items.length <= FULL && k.items.every(validItem) && validOwn(k);
function openKit() {
  state.slots = ["kit"]; state.sel = 0;
  if (!thumbs.length) makeThumbs();
  showKit(); renderLeft();
  hist.now ??= readBack();
}
function showKit() {
  slot(0); W.panel_set(...state.kit.panel); state.kit.options.forEach((v, i) => W.options_set(i, v));
  applyRoll(); applyOwn();
  applyKit(); buildScreens(); renderPanel(); kitUi(); toolUi();
}
const partId = e => KINDS[e.kind][5] + (e.side || "");
const partNo = {};
function coreKind(e, i) {
  if (e.kind < SINGLES) return e.kind;
  if (e.kind >= GROUPS_AT) return 100 + e.kind - GROUPS_AT;
  const id = partId(e);
  if (!(id in partNo)) { new Uint8Array(W.memory.buffer).set([...new TextEncoder().encode(id), 0], W.kit_text(i)); partNo[id] = W.part_index(i); }
  return 200 + partNo[id];
}
function addItem(e, i) {
  if (e.hide) return;
  const kind = coreKind(e, i), p = W.kit_text(i), b = new TextEncoder().encode(e.label.replace(/[^\x20-\x7e]/g, "").slice(0, 60));
  new Uint8Array(W.memory.buffer).set([...b, 0], p);
  const n = x => x == null || x === "" ? 1e20 : x;
  (e.more || []).forEach(m => W.kit_more(sigIds.indexOf(m)));
  if (e.only !== undefined) W.kit_only(e.only);
  if (e.z) W.kit_shape(...shapeOf(e), e.z);
  if (e.pts) new Int16Array(W.memory.buffer, W.kit_path(e.pts.length / 2), e.pts.length).set(e.pts);
  W.kit_add(kind, i, e.x, e.y, e.w, e.h, sigIds.indexOf(e.s), e.aux ? sigIds.indexOf(e.aux) : -1, e.lo, e.hi, e.step, n(e.caution), n(e.warning), e.text, e.opts);
  if (e.roll) W.kit_roll(i, e.roll);
  for (const [name, k, v] of sorted(e.props)) {
    const p = props.findIndex(q => q[0] === name), t = props[p]?.[1];
    if (t === T.Signal) W.kit_signal(i, p, k, sigIds.indexOf(v));
    else if (t === T.Flag) W.kit_flag(i, p, k, FLAG_CPP.indexOf(v));
    else if (t === T.Variable) W.kit_variable(i, p, k, INTS.indexOf(v));
    else if (t === T.Text) { new Uint8Array(W.memory.buffer).set([...new TextEncoder().encode(asText(v)), 0], W.kit_scratch()); W.kit_string(i, p, k); }
    else if (t !== undefined) W.kit_number(i, p, k, v);
  }
}
const asText = v => String(v).replaceAll("|", "\n").replace(/[^\x20-\x7e\n]/g, "").slice(0, 60);
const sorted = list => [...(list || [])].sort((a, b) => props.findIndex(q => q[0] === a[0]) - props.findIndex(q => q[0] === b[0]) || a[1] - b[1]);   // scale before sections
function setProp(e, name, n, v) {   // undefined = as designed
  changeKept(e, () => putProp(e, name, n, v));
  if (name === "Items" && e.props) {   // settings of rows that are gone
    const now = readProps(state.kit.items.indexOf(e));
    e.props = e.props.filter(q => now.some(x => x.name === q[0] && x.n === q[1])); if (!e.props.length) delete e.props;
  }
  kitChanged(true);
}
function applyKit() {
  slot(0); W.kit_clear(); W.options_set(12, +!state.kit.opaque);
  state.kit.items.forEach(addItem);
  if (inKit()) ensureVars();
  if (state.pend?.on) addItem(state.pend.e, state.kit.items.length);
  if (state.draft) addItem(state.draft, state.kit.items.length);
}
const newItem = kind => { const k = KINDS[kind]; return { kind, x: 0, y: 0, w: W.panel_get(0), h: W.panel_get(1), s: k[4] || "rpm1", aux: "", lo: k[2], hi: k[3], step: 0, caution: null, warning: null, text: 1, opts: (FREE.includes(kind) ? 0 : 256) | +(k[1].includes("r")), label: "", ...(k[5] ? { block: k[5], side: k[6] ? 1 : 0 } : {}), ...structuredClone(START[kind] || {}) }; };

const AIRLINER = 11, SMALL = 12;   // indexes in THEMES
const isSmall = kind => PRIVATE.some(([, list]) => list.some(p => p[0] === KINDS[kind][5]));
// The look of a small aircraft: its colours, and black covers, because the dials lie on a metal background.
function smallLook() { state.kit.opaque = true; W.options_set(12, 0); opt(1, SMALL); }
// Pictures for the list, drawn by the core in a slot that the kit does not use.
const thumbs = [];
function makeThumbs() {
  const w = 208, h = 144;
  slot(4); W.panel_set(w, h, 60, 60 * h / w, 0, 0, 0, 0, 62.5e6, 1); W.options_set(11, 0);
  for (let kind = 0; kind < GROUPS_AT; kind++) {
    const e = newItem(kind);
    W.options_set(1, kind < 46 ? 0 : isSmall(kind) ? SMALL : AIRLINER);
    Object.assign(e, { x: 4, y: 4, w: w - 8, h: h - 8, opts: e.opts | 256 });
    W.kit_clear(); addItem(e, 255);
    for (let n = kind === 18 || kind === 35 ? 60 : 1; n--;) { W.demo(state.t - n * .5); W.render(clock += 500); }   // curves need a history
    const cv = el("canvas", { width: w, height: h, "aria-hidden": "true" });
    cv.getContext("2d").putImageData(new ImageData(new Uint8ClampedArray(W.memory.buffer, W.framebuffer(), w * h * 4), w, h), 0, 0);
    thumbs.push(cv);
  }
  W.kit_clear(); slot(0);
}

// Placing: the new instrument hangs on the pointer, drawn by the core, until it is put down.
let drag = false, viaTouch = false;
const FULL = 200;
function arm(kind) {
  if (state.kit.items.length >= FULL) { $("#kithint").textContent = `Mehr als ${FULL} Instrumente sind nicht möglich.`; return; }
  slot(0);
  if (!state.kit.items.length && isSmall(kind) && W.options_get(1) !== SMALL) { smallLook(); renderPanel(); }   // an empty design takes the look of its first instrument
  const e = newItem(kind), i = state.kit.items.length, s = screens[0];
  setTool(""); selectKit(-1);
  state.pend = { e, on: true }; applyKit();
  const n = natural(i), z = Math.min(1, s.w / n[0], s.h / n[1]);
  e.w = Math.round(n[0] * z); e.h = Math.round(n[1] * z);
  state.pend.on = false; applyKit(); decorate(); kitUi();
}
function toggleArm(kind) { const again = state.pend?.e.kind === kind; disarm(); if (!again) arm(kind); }
function disarm() { drag = false; if (!state.pend) return; const on = state.pend.on; state.pend = null; if (on) applyKit(); decorate(); kitUi(); }
function movePend(ev) {
  const p = state.pend, s = screens[0], r = s.d.getBoundingClientRect(), x = (ev.clientX - r.left) / s.k, y = (ev.clientY - r.top) / s.k, was = p.on;
  p.on = x >= 0 && y >= 0 && x < s.w && y < s.h;
  if (!p.on) { if (was) { applyKit(); decorate(); } return; }
  p.e.x = within(Math.round(x - p.e.w / 2), p.e.w, s.w); p.e.y = within(Math.round(y - p.e.h / 2), p.e.h, s.h);
  const g = ev.altKey ? [] : snap(p.e, []);
  applyKit(); decorate(g);
}
function putDown(more) {
  const e = state.pend.e;
  state.pend = null; drag = false;
  state.kit.items.push(e);
  if (more) { kitChanged(false, true); arm(e.kind); return; }
  pickOnly(state.kit.items.length - 1); state.tab = "display";
  kitChanged(true, true); focusBox();
}
function placeFree(kind) {   // keyboard: first free place, smaller if necessary
  disarm(); arm(kind);
  if (!state.pend) return;
  const e = state.pend.e, s = screens[0], w = e.w, h = e.h;
  const blocked = r => state.kit.items.some(o => r.x < o.x + o.w && o.x < r.x + r.w && r.y < o.y + o.h && o.y < r.y + r.h);
  search: for (const k of [1, .75, .55, .4]) {
    const a = Math.round(w * k), b = Math.round(h * k);
    for (let y = 0; y + b <= s.h; y += 8) for (let x = 0; x + a <= s.w; x += 8) if (!blocked({ x, y, w: a, h: b })) { Object.assign(e, { x, y, w: a, h: b }); break search; }
  }
  putDown();
}
function kitDown(ev) {
  if (ev.button) return;
  if (state.tool) toolDown(ev);
  else if (state.pend) { ev.preventDefault(); movePend(ev); if (state.pend.on) putDown(ev.shiftKey); }
  else if (ev.target.tagName === "CANVAS") bandDown(ev);
}
function kitWheel(ev) {
  const p = state.pend, step = ev.deltaY < 0 ? 1.08 : 1 / 1.08;
  if (!p) { if (ev.ctrlKey && chosen().some(e => !e.lock)) { ev.preventDefault(); zoomSel(step, ev); } return; }
  if (!p.on) return;
  ev.preventDefault();
  const n = natural(state.kit.items.length), z = clampN(p.e.w / n[0] * step, 12 / Math.min(...n), maxZoom(n));
  p.e.w = Math.round(n[0] * z); p.e.h = Math.round(n[1] * z);
  movePend(ev);
}
function zoomSel(step, ev) {   // the chosen elements, around the pointer
  const s = screens[0], r = s.d.getBoundingClientRect(), x = (ev.clientX - r.left) / s.k, y = (ev.clientY - r.top) / s.k;
  for (const e of chosen()) if (!e.lock) {
    const i = state.kit.items.indexOf(e), w = e.w, h = e.h;
    if (scaled(e)) setZoom(e, i, zoomOf(e, i) * step); else { const k = clampN(step, 8 / Math.min(w, h), BIG * Math.min(s.w / w, s.h / h)); e.w = Math.round(w * k); e.h = Math.round(h * k); }
    e.x = Math.round(x + (e.x - x) * e.w / w); e.y = Math.round(y + (e.y - y) * e.h / h);
    settle(e);
  }
  kitChanged(true);
}
const loose = e => GRAPHICS.includes(e.kind) || e.only !== undefined || !!e.hide;
const hits = (e, own) => !loose(e) && state.kit.items.some(o => o !== own && !loose(o) && e.x < o.x + o.w && o.x < e.x + e.w && e.y < o.y + o.h && o.y < e.y + e.h);
// Pulls b to edges and centre lines of the display and of all elements but those in `skip`, or to the grid; returns the lines to show.
function snap(b, skip) {
  const s = screens[0], out = [];
  for (const [p, l, full] of [["x", "w", s.w], ["y", "h", s.h]]) {
    if (state.grid) { b[p] = reach(toGrid(b[p]), b[l], full); continue; }
    let best = null;
    for (const line of [0, full / 2, full, ...state.kit.items.filter(o => !skip.includes(o) && !o.hide).flatMap(o => [o[p], o[p] + o[l] / 2, o[p] + o[l]])])
      for (const part of [0, .5, 1]) { const d = line - b[p] - b[l] * part; if (Math.abs(d) <= 6 / s.k && (!best || Math.abs(d) < Math.abs(best[0]))) best = [d, line]; }
    if (!best) continue;
    const at = Math.round(b[p] + best[0]);
    b[p] = at; out.push([p, best[1]]);
  }
  return out;
}
function decorate(guides = []) {   // frame of the new instrument, guide lines, grid, points of a path, red frames where instruments overlap
  const s = screens[0], p = state.pend, px = v => v * s.k + "px";
  s.d.querySelectorAll(".ghost,.guide,.grid").forEach(x => x.remove());
  $("#screens").classList.toggle("placing", !!p);
  if (state.grid) { const g = el("div", { class: "grid" }); g.style.backgroundSize = `${px(state.grid)} ${px(state.grid)}`; s.d.append(g); }
  if (p?.on) { const b = el("div", { class: "box ghost" + (hits(p.e) ? " over" : "") }); Object.assign(b.style, { left: px(p.e.x), top: px(p.e.y), width: px(p.e.w), height: px(p.e.h) }); s.d.append(b); }
  for (const [a, v] of guides) { const g = el("div", { class: "guide" }); Object.assign(g.style, a === "x" ? { left: px(v), top: 0, width: "1px", height: "100%" } : { top: px(v), left: 0, height: "1px", width: "100%" }); s.d.append(g); }
  const now = sels();
  s.d.querySelectorAll(".box:not(.ghost)").forEach(b => { const i = +b.dataset.i, e = state.kit.items[i]; if (!e) return; b.classList.toggle("over", hits(e, e)); b.style.zIndex = now.includes(i) ? 500 : state.kit.items.filter(o => o.w * o.h > e.w * e.h).length + 1; });
  pointHandles();
}
const focusBox = () => screens[0].d.querySelector(".box.lead")?.focus({ preventScroll: true });
// Toolbar, list of the placed instruments, chosen instrument on the left.
const NAMELESS = [8, 9, 10, 15, 16, 17, 19, 20, 21, 22, 23, 24, 28, 29, 30, 31, 32, 36, 37, 38, 39, 40, 44, 45];   // a label would change nothing in the picture
const nameOf = e => { const k = KINDS[e.kind], a = e.kind === 60 && !e.label && alertsNow().find(a => a.id === e.hi); return e.name || a && `${a.text} (${k[0]})` || SOLO(e) && e.label && `${e.label.replaceAll("|", " ")} (${k[0]})` || k[0] + (e.side ? " " + e.side : "") + (e.label ? ": " + e.label : /[sz]/.test(k[1]) ? ": " + sigLabel(sigIds.indexOf(e.s)) : ""); };
function kitUi() {
  const kit = state.mode === "kit", n = state.kit?.items || [], p = state.pend, s = kit ? sels() : [];
  $("#kitbar").hidden = !kit; $("main").classList.toggle("kit", kit);
  if (!kit) return;
  $("#undo").disabled = !hist.undo.length; $("#redo").disabled = !hist.redo.length;
  $("#dup").disabled = $("#del").disabled = $("#copy").disabled = !s.length; $("#paste").disabled = !state.clip; $("#clear").disabled = !n.length;
  $("#split").disabled = !s.some(splittable);
  $("#kithint").textContent = p ? "Ins Display klicken zum Ablegen. Mausrad: Größe. Umschalt: mehrere. Esc: abbrechen." : TOOL_HINT[state.tool] || (s.length > 1 ? "Ziehen verschiebt alle gewählten Elemente. Umschalt und Klick nimmt eines dazu oder heraus." : "Links ein Instrument ins Display ziehen oder oben ein Werkzeug wählen und zeichnen. Leere Fläche ziehen: mehrere wählen.");
  document.querySelectorAll("[data-kind]").forEach(b => b.setAttribute("aria-pressed", String(+b.dataset.kind === p?.e.kind)));
  const box = $("#placed"); if (!box) return;
  $("#placedhead").textContent = `Im Display (${n.length})`;
  const flip = (e, k) => { if (e[k]) delete e[k]; else e[k] = true; kitChanged(true, true); };
  box.replaceChildren(...n.map((e, i) => { const t = nameOf(e); return [el("button", { class: e.hide ? "hid" : "", "aria-current": String(s.includes(i)), title: t, onclick: ev => { selectKit(i, ev.shiftKey || ev.ctrlKey); if (!ev.shiftKey && !ev.ctrlKey) focusBox(); } }, t),
    el("button", { class: "ic", "aria-pressed": String(!!e.hide), title: e.hide ? "Wieder zeigen" : "Ausblenden (auch im Code)", "aria-label": t + " ausblenden", onclick: () => flip(e, "hide") }, e.hide ? "○" : "●"),
    el("button", { class: "ic", "aria-pressed": String(!!e.lock), title: e.lock ? "Sperre lösen" : "Gegen Verschieben sperren", "aria-label": t + " sperren", onclick: () => flip(e, "lock") }, e.lock ? "🔒" : "🔓"),
    el("button", { class: "rm", title: "Entfernen", "aria-label": t + " entfernen", onclick: () => removeKit(i) }, "✕")]; }).reverse().flat());
}
function kitKeys(ev) {
  if (state.mode !== "kit") return;
  const t = ev.target, typing = t.matches?.("input[type=text],input[type=number],input[type=search],select"), ctrl = ev.ctrlKey || ev.metaKey, k = ev.key.toLowerCase();
  if (ev.key === "Escape" && (state.pend || state.tool)) { disarm(); setTool(""); return; }
  if (typing) return;   // fields keep their own undo
  const does = f => { ev.preventDefault(); f(); };
  if (state.poly && (ev.key === "Enter" || ev.key === "Backspace")) { does(() => { if (ev.key === "Enter") finishPoly(true); else { state.poly.pop(); draftPath(state.poly); applyKit(); } }); return; }
  if (ev.key === "Escape") setSel([]);
  else if (ctrl) { const act = { z: ev.shiftKey ? redo : undo, y: redo, d: duplicate, c: () => { copySel(); kitUi(); }, x: () => copySel(true), v: pasteClip, a: () => setSel(state.kit.items.flatMap((e, i) => e.lock || e.hide ? [] : [i])), g: () => sels().length > (ev.shiftKey ? 0 : 1) && groupSel(!ev.shiftKey) }[k]; if (act && !((k === "c" || k === "x") && String(getSelection()))) does(act); }
  else if (ev.key === "Delete" || ev.key === "Backspace") { if (state.kitSel >= 0) does(() => removeSel()); }
  else if (!ev.altKey && !ev.repeat) { const tool = TOOLS.find(q => q[2].toLowerCase() === k); if (tool) does(() => setTool(tool[0])); }
}
// Size of item i at zoom 1 (the size of the norm), and the zoom it has now.
const natural = i => [Math.max(1, W.kit_natural(i, 0)), Math.max(1, W.kit_natural(i, 1))];
const zoomOf = (e, i) => { const n = natural(i); return e.w === Math.round(n[0]) && e.h === Math.round(n[1]) ? 1 : Math.min(e.w / n[0], e.h / n[1]); };
const maxZoom = n => Math.min(20, BIG * Math.min(screens[0].w / n[0], screens[0].h / n[1]));   // 20: limit of place()
function setZoom(e, i, z) { const n = natural(i); z = clampN(z, 8 / Math.min(...n), maxZoom(n)); e.w = Math.round(n[0] * z); e.h = Math.round(n[1] * z); }
const scaled = e => e.z ? false : e.kind >= SINGLES ? !(e.opts & 4096) : !!(e.opts & 256);
function kitChanged(rebuild, step) { applyKit(); saveKit(step); kitOverlay(); if (rebuild) renderPanel(); }
function kitOverlay() {
  const s = screens[0];
  s.d.querySelectorAll(".box").forEach(b => b.remove());
  state.kit.items.forEach((e, i) => {
    if (e.hide) return;
    const corners = scaled(e) ? ["se"] : ["nw", "ne", "sw", "se"], name = nameOf(e);
    const b = el("div", { class: "box" + (e.lock ? " lock" : ""), "data-i": i, tabIndex: 0, title: name, "aria-label": name }, ...(e.lock ? [] : corners.map(c => el("i", { class: c }))),
      el("button", { class: "x", tabIndex: -1, title: "Entfernen (Entf)", "aria-label": "Entfernen", onpointerdown: ev => ev.stopPropagation(), onclick: () => removeSel() }, "✕"));
    b.place = () => {   // of a large element only the part around the display, so that its corners stay in reach
      const span = (a, l, full) => { const u = Math.max(a * s.k, -6), v = Math.min((a + l) * s.k, full * s.k + 6); return [u + "px", Math.max(1, v - u) + "px"]; };
      [b.style.left, b.style.width] = span(e.x, e.w, s.w); [b.style.top, b.style.height] = span(e.y, e.h, s.h);
    };
    b.place();
    b.addEventListener("pointerdown", ev => {
      ev.preventDefault();
      if (ev.button || state.tool) return;
      const add = ev.shiftKey || ev.ctrlKey, was = sels().includes(i);
      if (add) { selectKit(i, true); return; }
      if (!was) selectKit(i); else if (i !== state.kitSel) setSel(sels(), i);
      b.focus({ preventScroll: true });
      const corner = ev.target.tagName === "I" ? ev.target.className : "", x0 = ev.clientX, y0 = ev.clientY, o = { ...e }, list = chosen().filter(q => !q.lock), from = list.map(q => [q.x, q.y]), frame = list.length ? hull(list) : null;
      let moved = false;
      b.setPointerCapture(ev.pointerId);
      const move = m => {
        const dx = Math.round((m.clientX - x0) / s.k), dy = Math.round((m.clientY - y0) / s.k);
        if (!moved && Math.hypot(m.clientX - x0, m.clientY - y0) < 3) return;
        moved = true;
        let g = [];
        if (corner && scaled(e)) setZoom(e, i, Math.max((o.w + dx) / natural(i)[0], (o.h + dy) / natural(i)[1]));
        else if (corner) {
          for (const [p, l, d, full, back] of [["x", "w", dx, s.w, corner.includes("w")], ["y", "h", dy, s.h, corner.includes("n")]]) {
            const end = o[p] + o[l];
            if (back) { e[p] = clampN(m.altKey ? o[p] + d : toGrid(o[p] + d), end - BIG * full, end - 8); e[l] = end - e[p]; } else e[l] = clampN((m.altKey ? end + d : toGrid(end + d)) - o[p], 8, BIG * full);
          }
          if (m.shiftKey) { const z = Math.max(e.w / o.w, e.h / o.h), w = Math.round(o.w * z), h = Math.round(o.h * z), x = corner.includes("w") ? o.x + o.w - w : o.x, y = corner.includes("n") ? o.y + o.h - h : o.y; if (w <= BIG * s.w && h <= BIG * s.h) Object.assign(e, { x, y, w, h }); }
        } else if (frame) {
          const f = { ...frame, x: reach(frame.x + dx, frame.w, s.w), y: reach(frame.y + dy, frame.h, s.h) };
          if (m.shiftKey) { if (Math.abs(dx) > Math.abs(dy)) f.y = frame.y; else f.x = frame.x; }
          if (!m.altKey) g = snap(f, list);
          list.forEach((q, k) => { q.x = from[k][0] + f.x - frame.x; q.y = from[k][1] + f.y - frame.y; });
        }
        if (corner) settle(e);
        s.d.querySelectorAll(".box:not(.ghost)").forEach(q => q.place());
        applyKit(); decorate(g);
      };
      const up = () => {
        b.removeEventListener("pointermove", move); b.removeEventListener("pointerup", up); b.removeEventListener("pointercancel", up); decorate();
        if (moved) { saveKit(true); renderPanel(); } else if (was && !e.group && sels().length > 1) selectKit(i);   // a click on one of many chooses it alone
      };
      b.addEventListener("pointermove", move);
      b.addEventListener("pointerup", up); b.addEventListener("pointercancel", up);
    });
    b.addEventListener("dblclick", () => { if (e.group) setSel([i], i); else if (e.kind === 46 || e.kind === 25 || e.label && SOLO(e)) { const f = $("#panel").querySelector("input[data-k=Text0]"); f?.focus(); f?.select(); } });
    b.addEventListener("keydown", ev => {
      const d = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1] }[ev.key], q = ev.altKey ? 10 : 1, list = chosen().filter(o => !o.lock);
      if (!d || !list.length) return;
      ev.preventDefault();
      if (ev.shiftKey) for (const o of list) { const j = state.kit.items.indexOf(o); if (scaled(o)) setZoom(o, j, zoomOf(o, j) + (d[0] + d[1]) * q * .02); else { o.w = clampN(o.w + d[0] * q, 8, BIG * s.w); o.h = clampN(o.h + d[1] * q, 8, BIG * s.h); } settle(o); }
      else { const f = hull(list), dx = reach(f.x + d[0] * q, f.w, s.w) - f.x, dy = reach(f.y + d[1] * q, f.h, s.h) - f.y; for (const o of list) { o.x += dx; o.y += dy; } }
      s.d.querySelectorAll(".box:not(.ghost)").forEach(o => o.place()); applyKit(); decorate(); saveKit();
    });
    b.addEventListener("focus", () => { if (!sels().includes(i)) selectKit(i); });
    s.d.append(b);
  });
  markBoxes(); decorate();
}
// Layouts kept in this browser under a name.
const SHELF = "rmui-layouts";
const readShelf = () => { try { const s = JSON.parse(localStorage.getItem(SHELF)); return s && typeof s === "object" && !Array.isArray(s) ? s : {}; } catch { return {}; } };
function shelf() {
  const all = readShelf(), names = Object.keys(all).sort(), name = el("input", { type: "text", maxLength: 40, placeholder: "Name des Layouts", "aria-label": "Name des Layouts", value: state.layout || "" });
  const keep = s => { try { localStorage.setItem(SHELF, JSON.stringify(s)); return true; } catch { $("#kitmsg").textContent = "Der Browser lässt das Speichern nicht zu."; return false; } };
  const pick = el("select", { "aria-label": "Gemerkte Layouts", onchange: x => { const k = all[x.target.value]; if (!k) return; if (!validKit(k)) { $("#kitmsg").textContent = "Dieses Layout passt nicht mehr zum Emulator."; return; } state.layout = x.target.value; state.kit = JSON.parse(JSON.stringify(k)); pickOnly(-1); disarm(); showKit(); saveKit(true); } }, el("option", { value: "" }, names.length ? "Layout öffnen …" : "noch keine gemerkt"), ...names.map(n => el("option", { value: n }, n)));
  return [el("span", { class: "pair shelf" }, name, el("button", { title: "Im Browser unter diesem Namen speichern", onclick: () => { const n = name.value.trim(); if (!n) { name.focus(); return; } state.layout = n; if (keep({ ...all, [n]: JSON.parse(readBack()) })) renderPanel(); } }, "Merken")),
    el("span", { class: "pair shelf" }, pick, el("button", { disabled: !(state.layout in all), title: "Das geöffnete Layout aus der Liste nehmen", onclick: () => { delete all[state.layout]; state.layout = ""; if (keep(all)) renderPanel(); } }, "Löschen"))];
}
function kitTab() {
  const i = state.kitSel, e = state.kit.items[i];
  const io = el("div", { class: "btns" },
    el("button", { onclick: () => download("cluster.json", JSON.stringify(state.kit, null, 1)) }, "JSON speichern"),
    el("button", { onclick: () => { const f = el("input", { type: "file", accept: ".json", onchange: async () => { let k = null; try { k = JSON.parse(await f.files[0].text()); } catch { } if (validKit(k)) { state.kit = k; pickOnly(-1); disarm(); showKit(); saveKit(true); } else $("#kitmsg").textContent = "Die Datei ist kein gültiges Layout."; } }); f.click(); } }, "JSON öffnen"));
  io.append(...shelf());
  const msg = el("p", { class: "hint", id: "kitmsg" }, e ? "" : "Ein Element im Display anklicken, um es einzustellen. Pfeiltasten verschieben genau, mit Umschalt ändern sie die Größe. Ein eigener Rahmen um mehrere wählt sie zusammen.");
  if (!e) return [el("h2", {}, "Baukasten"), msg, io];
  if (sels().length > 1) return multiTab(io);
  const k = KINDS[e.kind], f = k[1], set = (n, v) => { changeKept(e, () => { e[n] = v; }); kitChanged(false); }, bit = (n, b) => el("label", { class: "check" }, el("input", { type: "checkbox", checked: !!(e.opts & b), onchange: x => set("opts", x.target.checked ? e.opts | b : e.opts & ~b) }), n);
  const via = (list, on) => x => { const u = take(list, x.target.value); if (u === undefined) { renderPanel(); $("#kitmsg").textContent = "Mehr Variablen sind nicht möglich."; return; } on(u); renderPanel(); };
  const sigSel = (v, on, none) => { const s = el("select", { onchange: via("signals", on) }, none ? el("option", { value: "" }, "keiner") : null, ...varOptions("signals")); s.value = v; return s; };
  const maybe = n => el("input", { type: "number", value: e[n] ?? "", placeholder: "keine", onchange: x => set(n, x.target.value === "" ? null : parseFloat(x.target.value)) });
  const out = [el("h2", {}, k[0] + (e.only !== undefined && !k[0].includes(":") ? ", Teil " + (e.only + 1) : "")), row("Name", el("input", { type: "text", maxLength: 40, value: e.name || "", placeholder: nameOf({ ...e, name: "" }), title: "Erscheint in der Liste und als Kommentar im Code", onchange: x => { const t = x.target.value.trim(); if (t) e.name = t; else delete e.name; kitChanged(true); } }))];
  if (splittable(i)) out.push(el("div", { class: "btns" }, el("button", { class: "main", title: "Jedes Teil wird ein eigenes Element, das du frei platzieren und ändern kannst", onclick: () => explode([i]) }, "In Einzelteile zerlegen")));
  if (e.hide) return [...out, el("p", { class: "hint" }, "Ausgeblendet: Das Element fehlt im Display und im Code. In der Liste links blendest du es wieder ein."), msg, io];
  if (f.includes("s") && !SOLO(e)) out.push(row("Signal", sigSel(e.s, v => set("s", v))));
  const spot = () => { settle(e); kitChanged(false); };
  out.push(row("X", number(e.x, v => { e.x = Math.round(v); spot(); })), row("Y", number(e.y, v => { e.y = Math.round(v); spot(); })));
  if (scaled(e)) out.push(row("Zoom", number(+zoomOf(e, i).toFixed(2), v => { setZoom(e, i, v); spot(); }, { min: 0.05, step: 0.05 })), el("p", { class: "hint" }, "1 = Größe nach Norm. Schrift, Striche und Linien wachsen mit. Größer als das Display geht auch: Strg und Mausrad über dem Element."));
  else out.push(row("Breite", number(e.w, v => { e.w = clampN(Math.round(v), 8, BIG * screens[0].w); spot(); })), row("Höhe", number(e.h, v => { e.h = clampN(Math.round(v), 8, BIG * screens[0].h); spot(); })));
  if (e.z) out.push(row("Maßstab", number(e.z, v => { if (v > 0) { e.z = r3(clampN(v, .05, 20)); kitChanged(true); } }, { min: .05, step: .05, title: "Maß für Schrift und Strichstärken; 1 = Größe nach Norm" })));
  else out.push(el("label", { class: "check" }, el("input", { type: "checkbox", checked: scaled(e), onchange: x => { e.opts = e.kind >= SINGLES ? (x.target.checked ? e.opts & ~4096 : e.opts | 4096) : x.target.checked ? e.opts | 256 : e.opts & ~256; if (x.target.checked) setZoom(e, i, zoomOf(e, i)); kitChanged(true); } }), "Als Ganzes skalieren"));
  const order = orderButtons();
  if (f.includes("N")) out.push(row(k[6] === 6 ? "Tank" : k[6] === 3 ? "Wert" : "Triebwerk, Seite", select(k[6] === 3 ? ["Summe", "Verbrauch", "Fluss"] : Array.from({ length: k[6] }, (_, n) => String(n + 1)), e.side - 1, v => { set("side", v + 1); renderPanel(); })));
  const rolling = row("Rollende Ziffern", select(ROLLS, e.roll || 0, v => { if (v) e.roll = v; else delete e.roll; kitChanged(true); }));
  if (e.kind >= SINGLES) {
    const list = readProps(i);
    if (list.some(q => ["Digits", "Number", "Clock", "Gauge", "Strip", "Tape"].includes(q.g) || q.g === "Row" && q.name === "Decimals")) out.push(rolling);
    out.push(row("Schriftgröße", slider(e.text, 0.3, 3, 0.05, x => fmt(x * 100) + " %", v => set("text", v))), ...propTab(e, list), order, msg, io);
    return out;
  }
  if (SOLO(e)) {
    const shape = SHAPES.includes(e.kind), all = readProps(i).filter(q => q.g !== "Point" && !(e.kind === 60 && ["Items", "Columns"].includes(q.name)) && (shape || !INNER.includes(q.name) && q.name !== "Size"));
    if (e.kind === 48) out.push(row("Richtung", select(["Waagerecht", "Senkrecht", "Fallend", "Steigend"], e.step, v => set("step", v))));
    if (e.kind === 52) out.push(row("Leitung", select(["Waagerecht", "Senkrecht"], e.step, v => set("step", v))));
    if (e.kind === 59) out.push(el("p", { class: "hint" }, `${e.pts.length / 2} Punkte. Im Display lassen sie sich ziehen; die kleinen Punkte dazwischen fügen neue ein, ein Doppelklick entfernt einen.`));
    if (e.kind === 47 || e.kind === 54) out.push(rolling);
    if (!shape) out.push(row("Schriftgröße", slider(e.text, 0.3, 3, 0.05, x => fmt(x * 100) + " %", v => set("text", v))));
    out.push(...propTab(e, all), order, msg, io);
    return out;
  }
  if (f.includes("k")) out.push(row("Tasten", el("input", { type: "text", maxLength: 60, value: e.label, title: "Mit Komma trennen", oninput: x => set("label", x.target.value) })), bit("Untereinander", 2048)); else if (!NAMELESS.includes(e.kind)) out.push(row("Beschriftung", el("input", { type: "text", maxLength: 60, value: e.label, oninput: x => set("label", x.target.value) })));
  if (f.includes("l")) out.push(row("Skala von", number(e.lo, v => set("lo", v))), row("Skala bis", number(e.hi, v => set("hi", v))));
  if (f.includes("t")) out.push(row("Teilung", el("input", { type: "number", min: 0, value: e.step || "", placeholder: "nach Norm", onchange: x => set("step", Math.max(0, parseFloat(x.target.value) || 0)) })));
  if (f.includes("c")) out.push(row("Vorsicht ab", maybe("caution")));
  if (f.includes("w")) out.push(row("Warnung ab", maybe("warning")));
  if (f.includes("u")) out.push(row("Je Umdrehung", number(e.hi, v => set("hi", v), { min: 1 })));
  if (f.includes("f")) out.push(row("Sichtbarer Bereich", number(e.hi, v => set("hi", v), { min: 1 })));
  if (f.includes("p")) out.push(row("Stellen", number(e.hi, v => set("hi", v), { min: 1, max: 7 })));
  if (f.includes("d")) out.push(row("Nachkommastellen", number(e.step, v => set("step", v), { min: 0, max: 3 })));
  if (f.includes("n") && e.kind !== 20) out.push(row("Spalten", number(e.hi, v => set("hi", v), { min: 1, max: 6 })));   // the warning panel lists it below
  if (f.includes("a")) out.push(row("Sollwert", sigSel(e.aux, v => set("aux", v), true)));
  if (f.includes("r")) out.push(bit("Zahlenwert anzeigen", 1));
  if (f.includes("j")) out.push(bit("Als Trommelzählwerk", 64));
  if (f.includes("q")) out.push(bit("Letzte Trommel stufenlos", 128));
  if (f.includes("b")) out.push(bit("Balken statt Zeiger", 4));
  if (f.includes("m")) out.push(bit("Striche links", 8));
  if (f.includes("o")) out.push(bit("Rund", 16));
  if (f.includes("y")) out.push(row("Y-Achse", sigSel(e.aux, v => set("aux", v))));
  if (f.includes("z")) {
    const more = (n, v) => { const q = [e.more?.[0] || "", e.more?.[1] || ""]; q[n] = v; set("more", q); };
    out.push(row("Signal 1", sigSel(e.s, v => set("s", v))), row("Signal 2", sigSel(e.aux, v => set("aux", v), true)), row("Signal 3", sigSel(e.more?.[0] || "", v => more(0, v), true)), row("Signal 4", sigSel(e.more?.[1] || "", v => more(1, v), true)));
  }
  if (f.includes("v")) out.push(bit("Gestapelt", 512), bit("Histogramm", 1024));
  if (f.includes("g")) out.push(row("Schalter", (() => { const s = el("select", { onchange: via("flags", u => set("hi", FLAG_CPP.indexOf(u))) }, ...varOptions("flags")); s.value = FLAG_CPP[e.hi]; return s; })()), row("Farbe", select(["Normal", "Vorsicht", "Warnung"], e.step, v => set("step", v))));
  if (e.kind === 1) out.push(bit("Null oben statt links", 2));
  if (DIGITS.includes(e.kind)) out.push(rolling);
  out.push(row("Schriftgröße", slider(e.text, 0.3, 3, 0.05, x => fmt(x * 100) + " %", v => set("text", v))));
  const covered = COVERED[f.includes("s") ? "s" : f.includes("z") ? "z" : e.kind === 15 || e.kind === 16 ? "o" : ""] || [];
  out.push(...propTab(e, readProps(i).filter(q => !covered.includes(q.name) || q.g === "Digits" && (q.name === "Decimals" || !f.includes("r")))), order, msg, io);
  return out;
}
// Properties that the fields above already set.
const ZONES = ["ZoneFrom", "ZoneTo", "ZoneColor"];
const COVERED = { s: ["Signal", "Command", "Label", "Low", "High", "Step", "Readout", "Decimals", "Bar", "Mirrored", "Window", "Side", ...ZONES], z: ["Signal"], o: ["Round", "Ladder"] };
const SHIFTS = ["NumberX", "NumberY", "NumberSize"];   // percent, -100 to 100
const readProps = i => Array.from({ length: W.kit_props(i) }, (_, k) => { const [p, n, g, no, v, inst, nth] = [0, 1, 2, 3, 4, 5, 6].map(x => W.kit_prop(k, x)); return { inst, nth, name: props[p][0], type: props[p][1], n, g: groups[g], no, v, t: props[p][1] === T.Text ? str(W.kit_prop_text(k)).replaceAll("\n", "|") : "" }; });
const varSelect = (list, v, on, none, key) => { const s = el("select", { "data-k": key, onchange: x => { const u = take(list, x.target.value); if (u) on(u); else renderPanel(); } }, none ? el("option", { value: "" }, "keins") : null, ...varOptions(list)); s.value = v; return s; };
// One section per scale, coloured range, text ... Changed fields carry a button that takes the change back.
function propTab(e, list) {
  if (!list.length) return [];
  const sets = [], used = {}, open = state.open ??= new Set();
  for (const q of list) { if (sets.at(-1)?.no !== q.no) sets.push({ no: q.no, g: q.g, list: [] }); sets.at(-1).list.push(q); }
  const own = q => (e.props || []).some(p => p[0] === q.name && p[1] === q.n);
  // Slider and number for the same property. While dragging only the picture follows; the panel is rebuilt afterwards, or the slider would vanish under the pointer.
  const percent = (q, title, back) => {
    const key = q.name + q.n, limit = v => clampN(Math.round(v * 10) / 10, -100, 100), live = v => { changeKept(e, () => putProp(e, q.name, q.n, v)); kitChanged(false); };
    const box = el("input", { type: "number", min: -100, max: 100, step: 1, "data-k": key, "aria-label": title, value: +q.v.toFixed(1), onchange: x => { const v = parseFloat(x.target.value); if (Number.isFinite(v)) setProp(e, q.name, q.n, limit(v)); } });
    const bar = el("input", { type: "range", min: -100, max: 100, step: 1, "data-k": key + "r", "aria-label": title, value: q.v, oninput: x => { box.value = x.target.value; live(+x.target.value); }, onchange: x => setProp(e, q.name, q.n, +x.target.value) });
    return el("div", { class: "percent" }, el("div", { class: "row" }, el("span", {}, title), el("span", { class: "pair" }, box, back)), bar);
  };
  const field = (q, title) => {
    const key = q.name + q.n, on = v => setProp(e, q.name, q.n, v), num = (step, o = {}) => el("input", { type: "number", step, "data-k": key, value: +q.v.toFixed(3), onchange: x => { const v = parseFloat(x.target.value); if (Number.isFinite(v)) on(v); }, ...o });
    const pick = (names, v) => { const s = el("select", { "data-k": key, onchange: x => on(+x.target.value) }, ...names.map((t, j) => el("option", { value: j }, t))); s.value = v; return s; };
    const named = (list, v) => { const s = el("select", { "data-k": key, onchange: x => on(isNaN(x.target.value) ? x.target.value : +x.target.value) }, ...list.map(([a, t]) => el("option", { value: a }, t))); s.value = v; return s; };
    const c = q.type === T.Signal ? varSelect("signals", sigIds[q.v] ?? "", on, q.v < 0, key) : q.type === T.Text ? el("input", { type: "text", maxLength: 60, "data-k": key, value: q.t, title: "| beginnt eine zweite Zeile, wo das vorgesehen ist. ~ am Anfang: Groß- und Kleinschreibung wie eingegeben, sonst Großbuchstaben", onchange: x => on(x.target.value) })
      : q.type === T.Switch ? el("input", { type: "checkbox", "data-k": key, checked: q.v > 0, onchange: x => on(+x.target.checked) }) : q.type === T.Color ? pick(ROLES_DE.map((t, j) => j ? t : q.g === "Zone" || q.g === "Limit" ? "keine" : ["Alert", "Lamp"].includes(q.g) ? "nach Stufe" : q.g === "Key" || e.kind === 55 ? "ohne" : t), q.v)
      : q.type === T.Flag ? varSelect("flags", FLAG_CPP[q.v] ?? "", on, q.v < 0, key) : q.type === T.Variable ? varSelect("ints", INTS[q.v] ?? "", on, q.v < 0, key) : q.name === "Alert" ? named(alertsNow().map(a => [a.id, a.text]), q.v) : q.type === T.Choice ? pick(CHOICES[q.name][0], q.v) : num(q.type === T.Whole ? 1 : "any", q.name === "Decimals" ? { min: 0, max: 3 } : q.name === "Items" ? { min: 1 } : {});
    const back = own(q) ? el("button", { class: "back", title: "Wie im Original", "aria-label": title + " zurücksetzen", onclick: ev => { ev.preventDefault(); on(undefined); } }, "↺") : null;
    if (SHIFTS.includes(q.name)) return percent(q, title, back);
    return row(title, el("span", { class: "pair" }, c, back));
  };
  const out = [el("h2", {}, "Eigenschaften")], spare = {};
  let first = true;
  for (const s of sets) {
    const zone = s.g === "Zone" || s.g === "Limit", color = zone && s.list.find(q => q.type === T.Color), empty = zone && color.v === 0 && !s.list.some(own);
    if (empty) { const tag = s.g + list.findLast(q => q.no < s.no && q.g !== "Zone" && q.g !== "Limit")?.no; if (spare[tag]) continue; spare[tag] = true; }   // only one free section or mark per scale
    used[s.g] = (used[s.g] || 0) + 1;
    const many = sets.filter(q => q.g === s.g).length > 1, seen = {}, sig = s.list.find(q => q.type === T.Signal && q.v >= 0), word = s.list.find(q => q.type === T.Text && q.t);
    const hint = empty ? "hinzufügen" : zone ? `${fmt(s.list[0].v, s.list[0].v % 1 ? 1 : 0)}, ${ROLES_DE[color.v]}` : s.g === "Digits" ? (s.list.some(own) ? "geändert" : "Ort, Größe, Rahmen") : word ? word.t : sig ? sigLabel(sig.v) : "";
    const fields = s.list.map((q, k) => {
      const same = s.list.filter(x => x.name === q.name).length > 1, nth = seen[q.name] = (seen[q.name] || 0) + 1;
      const own_word = s.g === "Gauge" ? { Arrow: "Dreieck statt Linie", Filled: "Schwarze Scheibe mit Rand", Weight: "Farbband, ‰ des Radius (− innen)" }[q.name]
        : s.g === "Frame" && q.name === "PointerTo" ? "Zeiger bis, ‰ (Dreieck: 0 = bis zum Farbband)" : s.g === "Strip" && q.name === "Weight" ? "Liniendicke, %"
        : s.g === "Chart" && KINDS[e.kind][5] === "piston_cylinders" ? { Items: "Zylinder", Low1: "Zylinderkopf von", High1: "Zylinderkopf bis", Low2: "Abgas von", High2: "Abgas bis", LimitAt1: "Grenze Zylinderkopf", Text1: "Name Zylinderkopf", Text2: "Name Abgas", Text3: "Name Turbine" }[q.name + nth] || (q.name === "Items" ? "Zylinder" : undefined) : undefined;
      const title = own_word ? own_word : e.kind === 23 && q.name === "Signal" ? ["Fahrt längs", "Fahrt quer", "Beschleunigung längs", "Beschleunigung quer", "Position längs", "Position quer"][nth - 1] : q.name === "Size" && SHAPES.includes(e.kind) ? "Strichstärke" : s.g === "List" ? { Label1: "Titel", Label2: "Wort links", Color1: "Farbe des Titels", Color2: "Farbe offener Schritte" }[q.name + nth] || PROP_DE[q.name] : s.g === "Number" && e.kind === 47 ? { Text1: "Name", Text2: "Einheit", Color1: "Farbe des Namens", Color2: "Farbe der Zahl", Color3: "Farbe der Einheit", Color4: "Farbe des Rahmens" }[q.name + nth] || PROP_DE[q.name] : (PROP_DE[q.name] || q.name) + (same ? " " + nth : "");
      return field(q, title);
    });
    const key = e.kind + s.g + s.no, lead = SOLO(e) ? !zone && !(SHAPES.includes(e.kind) && s.g === "Scale") : first && !["Caption", "Number", "Line", "Box", "Area", "Tile", "Arrow", "Valve", "Row"].includes(s.g);
    first = false;
    if (lead) { out.push(...fields); continue; }
    out.push(el("details", { class: "prop" + (s.list.some(own) ? " own" : ""), open: open.has(key), ontoggle: ev => ev.target.open ? open.add(key) : open.delete(key) }, el("summary", {}, (SHAPES.includes(e.kind) && s.g === "Scale" ? "Folgt einem Signal" : GROUP_DE[s.g]) + (many && !empty ? " " + used[s.g] : ""), hint ? el("span", {}, hint) : null), ...fields));
  }
  if (e.props) out.push(el("div", { class: "btns" }, el("button", { onclick: () => { delete e.props; kitChanged(true, true); } }, "Alle Eigenschaften wie im Original")));
  return out;
}
// The changed properties in the words of the library; blocks have short forms for the most common ones.
function propCode(e, block, only) {
  const f = x => { const s = String(+(+x).toFixed(3)); return s.includes(".") ? s + "f" : s; };
  const list = sorted(only || e.props), out = e.roll ? [e.roll === 3 ? ".rolling()" : `.rolling(Roll::${ROLL_CPP[e.roll]})`] : [];
  for (const [name, n, v] of list) {
    const t = props.find(q => q[0] === name)[1], at = n ? ", " + n : "", c = CHOICES[name];
    const code = t === T.Signal || t === T.Flag ? "v." + v : t === T.Variable ? "&v." + v : t === T.Text ? JSON.stringify(asText(v)) : t === T.Switch ? String(v > 0) : t === T.Color ? "Role::" + ROLES[v] : t === T.Choice && c[1] ? c[1] + c[2][v] : f(v);
    out.push(block && name === "Signal" ? `.signal(${code}${at})` : block && name === "Label" ? `.named(${code}${at})` : block && name === "Decimals" ? `.decimals(${code}${at})` : `.set(Prop::${name}, ${code}${at})`);
  }
  return out.map((t, i) => i && i % 5 === 0 ? "\n        " + t : t).join("");
}
// Instruments that come fully wired. FIXED holds their inputs as [property, number, place in the core], read from the core at the start.
const WIRED = [15, 16, 17, 23, 24, 28, 29, 30, 31, 32, 36, 37, 38, 42, 43, 44, 45, 55], FIXED = {}, TYPED = [15, 16, 17, 23, 24, 28, 29, 30, 31, 32, 37, 38];   // the last ones ask for certain units
const UNIT_CPP = { "": "Scalar", KT: "Knots", FT: "Feet", FPM: "FeetPerMinute", DEG: "Degrees", "%": "Percent", BAR: "Bar", C: "Celsius", V: "Volts" };
const unitType = unit => UNIT_CPP[unit] || "Unit_" + unit.replace(/[^A-Za-z0-9]/g, c => c === "/" ? "_per_" : c === "^" ? "deg_" : "_x" + c.charCodeAt(0).toString(16));   // a unit of the user becomes a type of its own
const unitOf = u => { const q = entry("signals", u); return q ? q.unit || "" : BUILT[sigIds.indexOf(u)].unit; };
const PLACE = /"(?:[^"\\]|\\.)*"|\/\/.*|\bv\.([a-z]\w*(?:\[\d+\])?)/g;   // a value in the code; texts and comments match without a name
function wire(text, e) {   // puts the variables chosen by the user directly into the constructor; also returns what is left to set
  const rows = {}, seen = {}, count = {};
  let left = e.props || [];
  for (const q of FIXED[e.kind]) (rows[q[2]] ??= []).push(q);
  for (const [, u] of text.matchAll(PLACE)) if (u) count[u] = (count[u] || 0) + 1;
  const out = text.replace(PLACE, (m, u) => {
    if (!u || !rows[u]) return m;
    const [name, n] = rows[u][seen[u] = (seen[u] ?? -1) + 1] || [], own = count[u] === rows[u].length && left.find(p => p[0] === name && p[1] === n);
    if (own) left = left.filter(p => p !== own);
    const to = own ? own[2] : u, want = sigIds.includes(u) && unitType(BUILT[sigIds.indexOf(u)].unit);
    return TYPED.includes(e.kind) && want && unitType(unitOf(to)) !== want ? `as<${want}>(v.${to})` : "v." + to;
  });
  return [out, left];
}
// What a design declares besides its variables. The targets are examples.
const EXTRA = {
  tracks: `    Track tracks[6] = {   // Beispiele: hier deine eigenen Ziele eintragen
        {3200, 4100, 210, 180, Affiliation::Hostile, Domain::Air, "H1", true}, {-2800, 5200, 100, 0, Affiliation::Hostile, Domain::Land, "H2", true},
        {-4200, -1500, 45, 60, Affiliation::Friend, Domain::Air, "F1", true}, {1500, -4200, 0, 0, Affiliation::Friend, Domain::Land, "F2", true},
        {5200, -800, 270, 40, Affiliation::Neutral, Domain::Sea, "N1", true}, {-900, 2100, 150, 90, Affiliation::Unknown, Domain::Air, "U1", true},
    };`,
  contacts: "    Contact contacts[4] = {{-22, 28000, true}, {8, 16000, true}, {35, 33000, true}, {-140, 21000, true}};   // Beispiele",
  flap_text: '    const char* flap_text = "0";   // Stellung der Klappen als Text', yes: "    const bool yes = true;", no: "    const bool no = false;", alerts: "    Alerts alerts;",
};
const kitCode = () => kitPlan().code;
// The code and what it uses: `signals`, `flags`, `ints` list places of the core. While the lines are put together they contain places;
// the names of the variables come in at the end. Ready-made blocks read from clusters::Data, so a design with blocks inherits from it
// and gives the same values other names where the user changed them. Every other design declares only its own variables.
function kitPlan() {
  const f = x => { const s = String(+(+x).toFixed(3)); return s.includes(".") ? s + "f" : s; }, q = s => JSON.stringify(s.replace(/[^\x20-\x7e\n]/g, ""));
  const out = [];
  for (const e of state.kit.items) {
    if (e.hide) continue;
    if (e.name) out.push(`    // ${e.name.replace(/[^\x20-\x7e\u00a0-\u024f]|\\/g, "")}`);
    const spot = `.place(${e.x}, ${e.y}, ${f(zoomOf(e, state.kit.items.indexOf(e)))})`, block = `clusters::${e.kind < GROUPS_AT ? "parts::" + partId(e) : e.block}`;
    if (e.kind >= SINGLES) { out.push(`    d.add(${e.only !== undefined ? `only(${block}, ${e.only})` : block}, v)${scaled(e) ? spot : `.at({${e.x}, ${e.y}, ${e.w}, ${e.h}})`}${e.text !== 1 ? `.text(${f(e.text)})` : ""}${propCode(e, true)};`); continue; }
    const at = e.z ? `.shape(${shapeOf(e).map(f).join(", ")}).place(${e.x}, ${e.y}, ${f(e.z)})` : scaled(e) ? spot : `.at({${e.x}, ${e.y}, ${e.w}, ${e.h}})`, sig = `v.${e.s}`, sc = `.scale(${f(e.lo)}, ${f(e.hi)}${e.step ? ", " + f(e.step) : ""})`, o = e.opts;
    if (SHAPES.includes(e.kind)) { const [c, left] = shapeCode(e, f); out.push(`    d.add(${c}${at}${propCode(e, false, left)});`); continue; }
    const tail = (e.text !== 1 ? `.text(${f(e.text)})` : "") + (e.label && e.kind !== 25 && e.kind !== 42 && !SOLO(e) ? `.named(${q(e.label)})` : "");
    const c = e.caution, w = e.warning, ok = x => x != null && x > e.lo && x < e.hi;
    const zone = (ok(c) ? `.zone(${f(c)}, ${f(w != null && w > c ? Math.min(w, e.hi) : e.hi)}, Role::Caution)` : "") + (ok(w) ? `.zone(${f(w)}, ${f(e.hi)}, Role::Warning)` : "");
    const ro = o & 1 ? ".readout()" : "", bug = e.aux ? `.bug(v.${e.aux})` : "", num = `.places(${Math.round(e.hi)})${e.step ? `.decimals(${Math.round(e.step)})` : ""}`;
    const dig = Math.min(7, String(Math.trunc(Math.max(Math.abs(e.lo), Math.abs(e.hi)))).length), dr = (n, x = "") => `.drum(Drum{${n}}${o & 128 ? ".smooth()" : ""}${x})`, dd = n => o & 64 ? dr(n) : "", feet = str(W.signal_text(sigIds.indexOf(e.s), 2)) === "FT";
    const top = id => W.signal_limit(sigIds.indexOf(id), 1), lim = id => `${f(W.signal_limit(sigIds.indexOf(id), 0))}, ${f(top(id))}`;
    const multi = m => [e.s, e.aux, ...(e.more || [])].filter(Boolean).map(id => `.${m}(${q(tableName(entry("signals", id)?.id ?? id))}, v.${id}${m === "row" && top(id) <= 40 ? ", 1" : ""})`).join("");
    const col = `Role::${ROLES[roleIndex(e)]}`, on = e.lo > 0 ? `v.${FLAG_CPP[e.lo - 1]}` : "v.yes", two = q(e.label.replaceAll(",", "\n"));
    const s = [() => `Dial{${sig}}${at}${sc}${zone}${ro}${dd(dig)}${bug}`, () => `Dial{${sig}}${at}${sc}.zero(Clock::${o & 2 ? "Twelve" : "Nine"})${zone}${ro}${dd(dig)}${bug}`, () => `Dial{${sig}}${at}.revolution(${f(e.hi)}).second_pointer(${f(e.hi * 10)})${ro}${dd(5)}${bug}`, () => `Dial{${sig}}${at}.azimuth()${bug}`, () => `Dial{${sig}}${at}.moving_card()${bug}`, () => `ArcScale{${sig}}${at}${sc}${zone}${ro}${dd(dig)}${bug}`,
      () => `LinearScale{${sig}}${at}${sc}${o & 4 ? ".bar()" : ""}${zone}${ro}`, () => `LinearScale{${sig}}${at}.horizontal()${sc}${o & 4 ? ".bar()" : ""}${zone}${ro}`, () => `Tape{${sig}}${at}.window(${f(e.hi)})${o & 8 ? ".mirrored()" : ""}${o & 64 ? dr(feet ? 5 : 3, ".glass()") : ""}${bug}`, () => `Tape{${sig}}${at}.horizontal().window(${f(e.hi)})${bug}`, () => `Tape{${sig}}${at}.heading().window(${f(Math.max(30, e.hi))})${bug}`,
      () => `CounterPointer{${sig}}${at}.revolution(${f(e.hi)})${e.hi >= 1000 ? ".thousands()" : ""}${o & 64 ? dr(e.hi >= 1000 ? 5 : 3, ".glass()") : ""}${e.aux ? `.command(v.${e.aux})` : ""}`, () => `Readout{${sig}}${at}${num}`, () => `Readout{${sig}}${at}${num}.style(Digit::Segment7)`, () => `Readout{${sig}}${at}${o & 128 ? `.drum(Drum{${Math.round(e.hi)}, ${Math.round(e.step)}}.smooth())` : num + ".style(Digit::Drum)"}`,
      () => `Attitude{v.pitch, v.roll}${at}.slip(v.slip)${o & 16 ? ".round()" : ""}`, () => `Attitude{v.pitch, v.roll}${at}.ladder().flight_path(v.fpa)`, () => `Hsi{v.hdg}${at}.course(v.course, v.dev).bearing(v.bearing)`, () => `TrendGraph{${sig}}${at}${sc}.seconds(30)${ok(w) ? `.limit(${f(w)})` : ""}`, () => `AlertList{v.alerts}${at}`, () => `AlertPanel{v.alerts}${at}.columns(${Math.round(e.hi)})`,
      () => `MasterLight{v.alerts, Level::Warning}${at}`, () => `MasterLight{v.alerts, Level::Caution}${at}`, () => `HoverDisplay{v.vx, v.vy}${at}.acceleration(v.ax, v.ay).position(v.px, v.py)`, () => `TacticalMap{v.tracks, 6}${at}.range(6000).heading_up(v.hdg)`, null,
      () => `EngineDial{${sig}}${at}${sc.replace(".scale", ".range").replace(/(\([^,]*,[^,)]*).*\)$/, "$1)")}${o & 1 ? "" : ".readout(0, 0, 0, 0, 0)"}${o & 64 ? dr(dig, ".bare()") : ""}${zone}${bug}`,
      () => `StripGauge{${sig}}${at}.scale(${f(e.lo)}, ${f(e.hi)})${o & 1 ? ".readout(StripGauge::Value::Below)" : ""}${zone}`, () => `VerticalSpeed{v.vs}${at}`, () => `DeviationScale{v.glide}${at}`, () => `FlapIndicator{v.slats, v.flaps, v.flap_text}${at}`, () => `CompassArc{v.hdg}${at}.bug(v.course)`,
      () => `SlipIndicator{v.slip}${at}`, () => `BarChart{}${multi("bar")}${at}${sc}${o & 512 ? ".stacked()" : ""}${o & 1024 ? ".histogram()" : ""}${zone}`, () => `PieChart{}${multi("part")}${at}`,
      () => `ScatterPlot{${sig}, v.${e.aux || e.s}}${at}.scale_x(${lim(e.s)}).scale_y(${lim(e.aux || e.s)})`, () => `PolarProfile{}.axis("RPM", v.rpm1, 86).axis("TRQ", v.torque, 74).axis("EGT", v.egt, 640).axis("OIL", v.oil, 5.1f).axis("VOLT", v.volts, 28)${at}`,
      () => `SensorScope{Scope::B, v.contacts, 4}${at}.range(40000).sweep(v.sweep)`, () => `SensorScope{Scope::Ppi, v.contacts, 4}${at}.range(40000).sweep(v.sweep)`, () => `SensorScope{Scope::ThreatRing, v.contacts, 4}${at}.range(40000)`,
      () => `Table{}${multi("row")}${at}`, () => `IndicatorLight{v.${FLAG_CPP[e.hi]}, Role::${["Normal", "Caution", "Warning"][e.step]}}${at}`,
      () => `SoftKeys{SoftKeys::Edge::${o & 2048 ? "Left" : "Top"}}${e.label.split(",").filter(Boolean).map(t => `.key(${q(t)})`).join("")}.active(v.softkey)${at}`,
      () => `Checklist{}.item("FUEL PUMPS", v.pump_l).item("CROSSFEED", v.valve_x).item("GEAR DOWN", v.gear).item("ARMAMENT", v.armed)${at}`,
      () => `Mimic{}.pipe(210, 420, 210, 860, v.valve_l).pipe(790, 420, 790, 860, v.valve_r).pipe(210, 560, 790, 560, v.valve_x)\n        .tank("LEFT", 60, 60, 300, 360, v.fuel_l, 1000).tank("RIGHT", 640, 60, 300, 360, v.fuel_r, 1000)\n        .valve("V1", 210, 690, true, v.valve_l).valve("V2", 790, 690, true, v.valve_r).valve("X", 500, 560, false, v.valve_x)\n        .pump("P1", 210, 880, v.pump_l).pump("P2", 790, 880, v.pump_r)${at}`,
      () => `ActionList{}.title("ENG 1 FIRE", Role::Warning).step("THR LEVER 1", "IDLE", v.step[0]).step("ENG MASTER 1", "OFF", v.step[1]).step("FIRE P/B 1", "PUSH", v.step[2])${at}`,
      () => `Caption{${q(e.label)}, ${col}}${at}`, () => `ValueField{${q(e.label)}, ${sig}, ${Math.round(e.caution)}, ${Math.round(e.step)}, ${col}${o & 32 ? ", true" : ""}}${at}`,
      () => `LineSymbol{LineSymbol::Run::${["Horizontal", "Vertical", "Falling", "Rising"][e.step]}, ${col}, ${Math.round(e.lo)}}${at}`, () => `FrameSymbol{${e.label ? q(e.label) : "nullptr"}, ${col}}${at}`, () => `BusBar{${q(e.label)}, ${col}}${at}`,
      () => `ArrowSymbol{ArrowSymbol::Dir::${["Up", "Right", "Down", "Left"][e.step]}, ${col}}${at}`, () => `ValveSymbol{${e.step > 0}, ${on}, ${col}}${at}`, () => `TileSymbol{${two}, ${col}, ${on}}${at}`, () => `ClockField{${sig}, ${col}}${at}`,
      () => `KeySymbol{${two}, v.sys_page, ${Math.round(e.step)}${roleIndex(e) ? ", " + col : ""}}${at}`, null, null, null, null, () => `AlertField{v.alerts, ${Math.round(e.hi)}${e.label ? ", " + q(e.label) : ""}}${at}`][e.kind];
    if (e.kind === 25) out.push(`    static const char* text${out.length} = ${q(e.label)};\n    d.add(TextField{text${out.length}}${at}${o & 32 ? ".framed()" : ""}${tail}${propCode(e, false)});`);
    else { const [text, left] = FIXED[e.kind] ? wire(s(), e) : [s(), e.props]; out.push(`    d.add(${text}${tail}${propCode(e, false, left)});`); }
  }
  if (!out.some(t => /\bv\b/.test(t.replace(/\/\/.*/, "")))) out.unshift("    (void)v;");
  const used = { signals: new Set(), flags: new Set(), ints: new Set() }, extra = new Set(), blocks = state.kit.items.some(e => e.kind >= SINGLES && !e.hide);
  const listOf = u => CONSTANT.includes(u) ? undefined : Object.keys(LISTS).find(l => LISTS[l].at.includes(u)), named = (l, u) => entry(l, u)?.id ?? u.replace(/\W/g, "");
  const code = out.join("\n").replace(PLACE, (m, u) => { if (!u) return m; const l = listOf(u); if (l) used[l].add(u); else extra.add(u); return "v." + (l ? named(l, u) : u); });
  state.kit.items.forEach((e, i) => { if (e.kind >= SINGLES && !e.hide) for (const [l, u] of inputs(i)) if (!CONSTANT.includes(u)) used[l].add(u); });
  const units = new Map(), members = [];
  for (const l in used) {
    used[l] = LISTS[l].at.filter(u => used[l].has(u));   // in the order of the core
    for (const u of used[l]) {
      const j = LISTS[l].at.indexOf(u), id = named(l, u), q = entry(l, u), inherited = blocks && j < own[LISTS[l].first], unit = l === "signals" ? unitOf(u) : "", kind = unitType(unit), was = l === "signals" ? unitType(BUILT[j].unit) : kind;
      const type = l === "signals" ? `Signal<${kind}>` : l === "flags" ? "bool" : "int", from = `clusters::Data::${u}`;
      if (kind.startsWith("Unit_")) units.set(kind, unit);
      if (inherited) { if (id !== u || kind !== was) members.push(`    ${type}& ${id} = ${kind === was ? from : `as<${kind}>(${from})`};`); continue; }
      const note = [q?.name, q && l === "signals" ? `${+q.lo.toFixed(3)} ... ${+q.hi.toFixed(3)}` : ""].filter(Boolean).join(", ");
      members.push(`    ${type} ${id}${l === "signals" ? "" : l === "ints" ? " = 0" : j < own.flag && FLAG_BUILT[j] ? " = true" : " = false"};${note ? "   // " + note : ""}`);
    }
  }
  if (!blocks) for (const x of extra) members.push(EXTRA[x]);
  const type = blocks && !members.length ? "clusters::Data" : "Design", alerts = !blocks && !extra.has("alerts") ? [] : mine("alerts").length ? mine("alerts") : blocks ? [] : alertsAsBuilt;
  return { ...used, blocks, type, alerts: alerts.length ? "design_alerts" : blocks ? "clusters::define_alerts" : null, code:
    [...units].map(([t, unit]) => `struct ${t} { static constexpr const char* name = ${JSON.stringify(unit)}; };   // Einheit\n`).join("") +
    (type === "Design" ? `struct Design${blocks ? " : clusters::Data" : ""} {   // ${blocks ? "deine Namen; die fertigen Baugruppen lesen aus clusters::Data" : "alle Werte, die dieses Design zeigt"}\n${members.join("\n")}\n};\n` : "") +
    (alerts.length ? `void design_alerts(Alerts& a) {   // einmal am Anfang aufrufen; melden mit a.raise(id), beenden mit a.clear(id)\n${alerts.map(a => `    a.define(${a.id}, Level::${CHOICES.Level[2][a.level]}, ${q(a.text)});`).join("\n")}\n}\n` : "") +
    `void cluster(Frame& d, ${type}& v) {   // aufrufen mit cluster(display.whole(), data)\n${code}\n}` };
}

// ---- values to a real board ----------------------------------------------------------------------
// Sends the signals of the emulator as text lines (rmui/link.hpp) over a serial port that the user picks.
const board = { port: null, out: null, at: 0, busy: false, sent: 0, baud: 115200 };
const linkLine = body => { let x = 0; for (const c of body) x ^= c.charCodeAt(0); return `${body}*${x.toString(16).toUpperCase().padStart(2, "0")}\n`; };
const codeName = (list, u) => entry(list, u)?.id ?? u;
function linkText() {   // all values, in lines of at most 180 characters
  const lines = []; let body = "";
  const add = t => { if (body.length + t.length > 175) { lines.push(linkLine(body)); body = ""; } body += (body ? " " : "") + t; };
  sigIds.forEach((id, i) => { if (!sigShown(i)) return; const st = W.signal_state(i, clock), v = W.signal_value(i, clock), top = W.signal_limit(i, 1); add(`${codeName("signals", id)}=${st ? "-" : +v.toFixed(top <= 40 ? 3 : top <= 400 ? 2 : 0)}`); });
  FLAG_CPP.forEach((id, i) => { if (inKit() ? flagShown(i) : i < 7) add(`${codeName("flags", id)}=${W.flag_get(i)}`); });
  lines.push(linkLine(body));
  return lines.join("");
}
async function boardToggle() {
  const note = t => { board.note = t; if (state.tab === "data") renderPanel(); };
  if (board.port) { const { port, out } = board; board.port = board.out = null; try { out.releaseLock(); await port.close(); } catch { } note("Getrennt."); return; }
  try {
    const port = await navigator.serial.requestPort();
    await port.open({ baudRate: board.baud });
    board.port = port; board.out = port.writable.getWriter(); board.sent = 0;
    port.addEventListener("disconnect", () => { board.port = board.out = null; note("Das Board wurde abgezogen."); });
    note("");
  } catch (e) { note(e.name === "NotFoundError" ? "Kein Anschluss gewählt." : "Verbindung nicht möglich: " + e.message); }
}
async function boardSend(now) {
  if (!board.out || board.busy || now - board.at < 200) return;
  board.at = now; board.busy = true;
  try { await board.out.write(new TextEncoder().encode(linkText())); board.sent++; } catch (e) { board.port = board.out = null; board.note = "Übertragung abgebrochen: " + e.message; }
  board.busy = false;
  const o = $("#sent"); if (o) o.textContent = fmt(board.sent);
}
const boardTab = () => [el("h2", {}, "Echtes Board"), ...(navigator.serial ? [
  row("Baudrate", (() => { const s = el("select", { disabled: !!board.port, onchange: e => { board.baud = +e.target.value; } }, ...[115200, 230400, 460800, 921600].map(b => el("option", { value: b }, String(b)))); s.value = board.baud; return s; })()),
  el("div", { class: "btns" }, el("button", { "aria-pressed": String(!!board.port), onclick: boardToggle }, board.port ? "Trennen" : "Verbinden und Werte senden")),
  el("p", { class: "hint" }, board.port ? "Sendet fünfmal je Sekunde alle Werte. Gesendet: " : board.note || "Überträgt die Werte des Emulators über USB an ein Board mit rmui::Link.", board.port ? el("b", { id: "sent" }, fmt(board.sent)) : null)]
  : [el("p", { class: "hint" }, "Dieser Browser kann keine seriellen Anschlüsse öffnen. Mit Chrome oder Edge geht es.")])];

// ---- header --------------------------------------------------------------------------------------
function bindHeader() {
  $("#mode").addEventListener("click", e => { const m = e.target.dataset.mode; if (!m || m === state.mode) return; if (state.mode === "kit") { disarm(); setTool(""); } state.mode = m; kitUi(); document.querySelectorAll("#mode button").forEach(b => b.setAttribute("aria-pressed", String(b.dataset.mode === m))); m === "kit" ? openKit() : loadExample(state.ex); });
  $("#tabs").addEventListener("click", e => { const t = e.target.closest("button")?.dataset.tab; if (t) { state.tab = t; renderPanel(); } });
  $("#scenario").addEventListener("change", e => setScenario(e.target.value));
  $("#pause").addEventListener("click", e => { state.paused = !state.paused; e.target.setAttribute("aria-pressed", String(state.paused)); });
  $("#roll").addEventListener("click", e => { state.roll = !state.roll; e.target.setAttribute("aria-pressed", String(state.roll)); applyRoll(); renderPanel(); });
  $("#ack").addEventListener("click", () => W.alert_ack());
  $("#zoom").addEventListener("change", e => { state.zoom = e.target.value; buildScreens(); });
  $("#view").addEventListener("change", e => { $("#screens").className = e.target.value; });
  $("#undo").addEventListener("click", undo); $("#redo").addEventListener("click", redo); $("#dup").addEventListener("click", duplicate);
  $("#copy").addEventListener("click", () => { copySel(); kitUi(); }); $("#paste").addEventListener("click", pasteClip); $("#split").addEventListener("click", () => explode(sels()));
  $("#del").addEventListener("click", () => removeSel());
  $("#clear").addEventListener("click", () => { disarm(); state.kit.items = []; pickOnly(-1); kitChanged(true, true); });
  document.addEventListener("keydown", kitKeys);
  document.addEventListener("pointermove", ev => { if (state.pend) movePend(ev); else if (state.tool) toolMove(ev); });
  $("#screens").addEventListener("dblclick", () => finishPoly(true));
  document.addEventListener("pointerup", ev => { if (state.stroke) toolUp(); if (drag && state.pend) { movePend(ev); if (state.pend.on) putDown(ev.shiftKey); } drag = false; });
  $("#screens").addEventListener("contextmenu", ev => { if (state.pend || state.tool) { ev.preventDefault(); disarm(); setTool(""); } });
  new ResizeObserver(() => { fitScreens(); if (state.mode === "kit") kitOverlay(); }).observe($("#screens"));
}
