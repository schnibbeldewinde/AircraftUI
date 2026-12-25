# Eigenschaften der Einzelinstrumente

Erzeugt mit `python tools/build.py docs`, nicht von Hand ändern.

Jede Eigenschaft lässt sich mit `.set(Prop::Name, Wert, Nummer)` ändern, erklärt im [Handbuch](USER_GUIDE.md#fertige-gruppen-verändern). Die Nummer steht hinter dem Komma, ohne Angabe ist sie 0. Dahinter steht der Wert ab Werk.

```cpp
display.add(clusters::parts::ecam_egt1, daten).set(Prop::High, 1200).set(Prop::ZoneFrom, 900, 0);
```

Nicht aufgeführt sind freie Plätze für Bereiche und Marken sowie Orte und Winkel (`X`, `Y`, `Radius`, `AngleFrom` …). Die siehst du im Baukasten des Emulators. Bilder: [Galerie](images/README.md#einzelinstrumente-der-verkehrsflugzeuge).

⏎ steht für `\n`.

## ecam_epr1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` epr1 · `Label` „“ · `Low` 1 · `High` 1.7 · `Step` 0.1 · `Numerals` 1 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Normal · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 3 · `Framed` 1 · `ValueColor` Normal · `Corner` 0 |
| Limit | `LimitAt` 1.6 · `LimitColor` Caution · `LimitMark` 0 |

## ecam_epr2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` epr2 · `Label` „“ · `Low` 1 · `High` 1.7 · `Step` 0.1 · `Numerals` 1 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Normal · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 3 · `Framed` 1 · `ValueColor` Normal · `Corner` 0 |
| Limit | `LimitAt` 1.6 · `LimitColor` Caution · `LimitMark` 0 |

## ecam_egt1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` egt · `Label` „“ · `Low` 0 · `High` 1000 · `Step` 200 · `Numerals` 1 · `Unit` 100 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Normal · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Normal · `Corner` 0 |
| Limit | `LimitAt` 850 · `LimitColor` Caution · `LimitMark` 0 |
| Zone | `ZoneFrom` 850 · `ZoneTo` 1000 · `ZoneColor` Warning |

## ecam_egt2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` egt2 · `Label` „“ · `Low` 0 · `High` 1000 · `Step` 200 · `Numerals` 1 · `Unit` 100 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Normal · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Normal · `Corner` 0 |
| Limit | `LimitAt` 850 · `LimitColor` Caution · `LimitMark` 0 |
| Zone | `ZoneFrom` 850 · `ZoneTo` 1000 · `ZoneColor` Warning |

## ecam_n1_1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` rpm1 · `Label` „“ · `Low` 20 · `High` 110 · `Step` 10 · `Numerals` 1 · `Unit` 10 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Normal · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |
| Zone | `ZoneFrom` 102 · `ZoneTo` 110 · `ZoneColor` Warning |

## ecam_n1_2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` rpm2 · `Label` „“ · `Low` 20 · `High` 110 · `Step` 10 · `Numerals` 1 · `Unit` 10 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Normal · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |
| Zone | `ZoneFrom` 102 · `ZoneTo` 110 · `ZoneColor` Warning |

## wide_epr1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` epr1 · `Label` „“ · `Low` 1 · `High` 1.7 · `Step` 0.1 · `Numerals` 1 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Normal · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 3 · `Framed` 1 · `ValueColor` Normal · `Corner` 0 |
| Limit | `LimitAt` 1.45 · `LimitColor` Caution · `LimitMark` 1 |
| Limit | `LimitAt, 1` 0 · `LimitSignal, 1` epr_cmd · `LimitColor, 1` Advisory · `LimitMark, 1` 2 |

## wide_epr2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` epr2 · `Label` „“ · `Low` 1 · `High` 1.7 · `Step` 0.1 · `Numerals` 1 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Normal · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 3 · `Framed` 1 · `ValueColor` Normal · `Corner` 0 |
| Limit | `LimitAt` 1.45 · `LimitColor` Caution · `LimitMark` 1 |
| Limit | `LimitAt, 1` 0 · `LimitSignal, 1` epr_cmd · `LimitColor, 1` Advisory · `LimitMark, 1` 2 |

## wide_egt1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` egt · `Label` „“ · `Low` 0 · `High` 1000 · `Step` 500 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Normal · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Normal · `Corner` 0 |
| Limit | `LimitAt` 850 · `LimitColor` Caution · `LimitMark` 1 |
| Zone | `ZoneFrom` 850 · `ZoneTo` 1000 · `ZoneColor` Warning |

## wide_egt2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` egt2 · `Label` „“ · `Low` 0 · `High` 1000 · `Step` 500 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Normal · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Normal · `Corner` 0 |
| Limit | `LimitAt` 850 · `LimitColor` Caution · `LimitMark` 1 |
| Zone | `ZoneFrom` 850 · `ZoneTo` 1000 · `ZoneColor` Warning |

## wide_n1_1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` rpm1 · `Label` „“ · `Low` 20 · `High` 110 · `Step` 20 · `Numerals` 1 · `Unit` 10 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Normal · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |
| Zone | `ZoneFrom` 102 · `ZoneTo` 110 · `ZoneColor` Warning |

## wide_n1_2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` rpm2 · `Label` „“ · `Low` 20 · `High` 110 · `Step` 20 · `Numerals` 1 · `Unit` 10 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Normal · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |
| Zone | `ZoneFrom` 102 · `ZoneTo` 110 · `ZoneColor` Warning |

## ecam_n2

| Teil | Eigenschaften |
| --- | --- |
| Caption | `Text` „N2“ · `Color` Primary · `Align` 1 · `Size` 1 · `ShownBelow` 0 |
| Caption | `Text, 1` „%“ · `Color, 1` Advisory · `Align, 1` 1 · `Size, 1` 1 · `ShownBelow, 1` 0 |
| Number | `Signal` n2_1 · `Decimals` 1 · `Plus` 0 · `Below` 0 · `Color, 2` Normal · `Align, 2` 2 · `Size, 2` 1 |
| Number | `Signal, 1` n2_2 · `Decimals, 1` 1 · `Plus, 1` 0 · `Below, 1` 0 · `Color, 3` Normal · `Align, 3` 2 · `Size, 3` 1 |
| Line | `Weight` 2 · `Color, 4` Secondary · `ShownBelow, 2` 0 |
| Line | `Weight, 1` 2 · `Color, 5` Secondary · `ShownBelow, 3` 0 |

## ecam_ff

| Teil | Eigenschaften |
| --- | --- |
| Caption | `Text` „F.F“ · `Color` Primary · `Align` 1 · `Size` 1 · `ShownBelow` 0 |
| Caption | `Text, 1` „KG/H“ · `Color, 1` Advisory · `Align, 1` 1 · `Size, 1` 1 · `ShownBelow, 1` 0 |
| Number | `Signal` ff1 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 2` Normal · `Align, 2` 2 · `Size, 2` 1 |
| Number | `Signal, 1` ff2 · `Decimals, 1` 0 · `Plus, 1` 0 · `Below, 1` 0 · `Color, 3` Normal · `Align, 3` 2 · `Size, 3` 1 |

## ecam_fob

| Teil | Eigenschaften |
| --- | --- |
| Caption | `Text` „FOB:“ · `Color` Primary · `Align` 0 · `Size` 1 · `ShownBelow` 0 |
| Number | `Signal` fob · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 1` Normal · `Align, 1` 2 · `Size, 1` 1 |
| Caption | `Text, 1` „KG“ · `Color, 2` Advisory · `Align, 2` 1 · `Size, 2` 1 · `ShownBelow, 1` 0 |

## ecam_limit

| Teil | Eigenschaften |
| --- | --- |
| Caption | `Text` „CL“ · `Color` Advisory · `Align` 1 · `Size` 1 · `ShownBelow` 0 |
| Line | `Weight` 1 · `Color, 1` Advisory · `ShownBelow, 1` 0 |
| Number | `Signal` epr_lim · `Decimals` 3 · `Plus` 0 · `Below` 0 · `Color, 2` Normal · `Align, 1` 2 · `Size, 1` 1 |

## fire_actions

| Teil | Eigenschaften |
| --- | --- |
| List | `Label` „ENG 1 FIRE“ · `Label, 1` „“ · `Color` Warning · `Color, 1` Advisory · `Items` 5 |
| Row | `Text` „-THR LEVER 1“ · `Action` „IDLE“ · `Result` „“ · `Flag` Schalter |
| Row | `Text, 1` „-ENG MASTER 1“ · `Action, 1` „OFF“ · `Result, 1` „“ · `Flag, 1` Schalter |
| Row | `Text, 2` „-ENG 1 FIRE P/B“ · `Action, 2` „PUSH“ · `Result, 2` „“ · `Flag, 2` Schalter |
| Row | `Text, 3` „-AGENT 1“ · `Action, 3` „DISCH“ · `Result, 3` „“ · `Flag, 3` Schalter |
| Row | `Text, 4` „-ATC“ · `Action, 4` „NOTIFY“ · `Result, 4` „“ · `Flag, 4` Schalter |

## landing_memo

| Teil | Eigenschaften |
| --- | --- |
| List | `Label` „“ · `Label, 1` „LDG“ · `Color` Warning · `Color, 1` Advisory · `Items` 5 |
| Row | `Text` „LDG GEAR“ · `Action` „DN“ · `Result` „LDG GEAR DN“ · `Flag` gear |
| Row | `Text, 1` „SIGNS“ · `Action, 1` „ON“ · `Result, 1` „SIGNS ON“ · `Flag, 1` Schalter |
| Row | `Text, 2` „CABIN“ · `Action, 2` „CHECK“ · `Result, 2` „CABIN READY“ · `Flag, 2` Schalter |
| Row | `Text, 3` „SPLRS“ · `Action, 3` „ARM“ · `Result, 3` „SPLRS ARM“ · `Flag, 3` armed |
| Row | `Text, 4` „FLAPS“ · `Action, 4` „FULL“ · `Result, 4` „FLAPS FULL“ · `Flag, 4` Schalter |

## takeoff_memo

| Teil | Eigenschaften |
| --- | --- |
| List | `Label` „“ · `Label, 1` „T.O“ · `Color` Warning · `Color, 1` Normal · `Items` 6 |
| Row | `Text` „AUTO BRK“ · `Action` „MAX“ · `Result` „“ · `Flag` Schalter |
| Row | `Text, 1` „SIGNS“ · `Action, 1` „ON“ · `Result, 1` „SIGNS ON“ · `Flag, 1` Schalter |
| Row | `Text, 2` „CABIN“ · `Action, 2` „CHECK“ · `Result, 2` „CABIN READY“ · `Flag, 2` Schalter |
| Row | `Text, 3` „SPLRS“ · `Action, 3` „ARM“ · `Result, 3` „SPLRS ARM“ · `Flag, 3` armed |
| Row | `Text, 4` „FLAPS“ · `Action, 4` „T.O“ · `Result, 4` „“ · `Flag, 4` Schalter |
| Row | `Text, 5` „T.O CONFIG“ · `Action, 5` „TEST“ · `Result, 5` „“ · `Flag, 5` Schalter |

## ecam_memo

| Teil | Eigenschaften |
| --- | --- |
| Caption | `Text` „GND SPLRS ARMED“ · `Color` Normal · `Align` 0 · `Size` 1 · `ShownBelow` 0 |
| Caption | `Text, 1` „SEAT BELTS“ · `Color, 1` Normal · `Align, 1` 0 · `Size, 1` 1 · `ShownBelow, 1` 0 |
| Caption | `Text, 2` „NO SMOKING“ · `Color, 2` Normal · `Align, 2` 0 · `Size, 2` 1 · `ShownBelow, 2` 0 |

## generator1

| Teil | Eigenschaften |
| --- | --- |
| Box | `Text` „“ · `Framed` 1 · `Color` Primary · `ShownBelow` 0 · `Corner` 0 |
| Caption | `Text, 1` „GEN 1“ · `Color, 1` Primary · `Align` 1 · `Size` 1 · `ShownBelow, 1` 0 |
| Number | `Signal` load1 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 2` Normal · `Align, 1` 2 · `Size, 1` 1 |
| Caption | `Text, 2` „%“ · `Color, 3` Advisory · `Align, 2` 0 · `Size, 2` 1 · `ShownBelow, 2` 0 |
| Number | `Signal, 1` gen_v1 · `Decimals, 1` 0 · `Plus, 1` 0 · `Below, 1` 0 · `Color, 4` Normal · `Align, 3` 2 · `Size, 3` 1 |
| Caption | `Text, 3` „V“ · `Color, 5` Advisory · `Align, 4` 0 · `Size, 4` 1 · `ShownBelow, 3` 0 |
| Number | `Signal, 2` gen_hz1 · `Decimals, 2` 0 · `Plus, 2` 0 · `Below, 2` 0 · `Color, 6` Normal · `Align, 5` 2 · `Size, 5` 1 |
| Caption | `Text, 4` „HZ“ · `Color, 7` Advisory · `Align, 6` 0 · `Size, 6` 1 · `ShownBelow, 4` 0 |

## generator2

| Teil | Eigenschaften |
| --- | --- |
| Box | `Text` „“ · `Framed` 1 · `Color` Primary · `ShownBelow` 0 · `Corner` 0 |
| Caption | `Text, 1` „GEN 2“ · `Color, 1` Primary · `Align` 1 · `Size` 1 · `ShownBelow, 1` 0 |
| Number | `Signal` load2 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 2` Normal · `Align, 1` 2 · `Size, 1` 1 |
| Caption | `Text, 2` „%“ · `Color, 3` Advisory · `Align, 2` 0 · `Size, 2` 1 · `ShownBelow, 2` 0 |
| Number | `Signal, 1` gen_v2 · `Decimals, 1` 0 · `Plus, 1` 0 · `Below, 1` 0 · `Color, 4` Normal · `Align, 3` 2 · `Size, 3` 1 |
| Caption | `Text, 3` „V“ · `Color, 5` Advisory · `Align, 4` 0 · `Size, 4` 1 · `ShownBelow, 3` 0 |
| Number | `Signal, 2` gen_hz2 · `Decimals, 2` 0 · `Plus, 2` 0 · `Below, 2` 0 · `Color, 6` Normal · `Align, 5` 2 · `Size, 5` 1 |
| Caption | `Text, 4` „HZ“ · `Color, 7` Advisory · `Align, 6` 0 · `Size, 6` 1 · `ShownBelow, 4` 0 |

## idg1

| Teil | Eigenschaften |
| --- | --- |
| Caption | `Text` „IDG 1“ · `Color` Primary · `Align` 1 · `Size` 1 · `ShownBelow` 0 |
| Number | `Signal` idg1 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 1` Normal · `Align, 1` 2 · `Size, 1` 1 |
| Caption | `Text, 1` „^C“ · `Color, 2` Advisory · `Align, 2` 0 · `Size, 2` 1 · `ShownBelow, 1` 0 |

## idg2

| Teil | Eigenschaften |
| --- | --- |
| Caption | `Text` „IDG 2“ · `Color` Primary · `Align` 1 · `Size` 1 · `ShownBelow` 0 |
| Number | `Signal` idg2 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 1` Normal · `Align, 1` 2 · `Size, 1` 1 |
| Caption | `Text, 1` „^C“ · `Color, 2` Advisory · `Align, 2` 0 · `Size, 2` 1 · `ShownBelow, 1` 0 |

## pack1

| Teil | Eigenschaften |
| --- | --- |
| Line | `Weight` 1 · `Color` Primary · `ShownBelow` 0 |
| Line | `Weight, 1` 1 · `Color, 1` Primary · `ShownBelow, 1` 0 |
| Line | `Weight, 2` 1 · `Color, 2` Primary · `ShownBelow, 2` 0 |
| Line | `Weight, 3` 1 · `Color, 3` Primary · `ShownBelow, 3` 0 |
| Number | `Signal` pack_out1 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 4` Normal · `Align` 2 · `Size` 1 |
| Caption | `Text` „^C“ · `Color, 5` Advisory · `Align, 1` 1 · `Size, 1` 1 · `ShownBelow, 4` 0 |
| Number | `Signal, 1` pack_in1 · `Decimals, 1` 0 · `Plus, 1` 0 · `Below, 1` 0 · `Color, 6` Normal · `Align, 2` 2 · `Size, 2` 1 |
| Caption | `Text, 1` „^C“ · `Color, 7` Advisory · `Align, 3` 1 · `Size, 3` 1 · `ShownBelow, 5` 0 |
| Caption | `Text, 2` „C“ · `Color, 8` Primary · `Align, 4` 1 · `Size, 4` 1 · `ShownBelow, 6` 0 |
| Caption | `Text, 3` „H“ · `Color, 9` Primary · `Align, 5` 1 · `Size, 5` 1 · `ShownBelow, 7` 0 |
| Caption | `Text, 4` „LO“ · `Color, 10` Primary · `Align, 6` 1 · `Size, 6` 1 · `ShownBelow, 8` 0 |
| Caption | `Text, 5` „HI“ · `Color, 11` Primary · `Align, 7` 1 · `Size, 7` 1 · `ShownBelow, 9` 0 |
| Gauge | `Signal, 2` pack_mix1 · `Label` „“ · `Low` 0 · `High` 100 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Normal · `RingColor` Primary · `Weight, 4` 0 |
| Digits | `Readout` 1 · `Decimals, 2` 0 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |
| Gauge | `Signal, 3` pack_flow1 · `Label, 1` „“ · `Low, 1` 0 · `High, 1` 100 · `Step, 1` 0 · `Numerals, 1` 0 · `Unit, 1` 1 · `Wedge, 1` 0 · `Arrow, 1` 0 · `Filled, 1` 0 · `PointerColor, 1` Normal · `RingColor, 1` Primary · `Weight, 5` 0 |
| Digits | `Readout, 1` 1 · `Decimals, 3` 0 · `Framed, 1` 0 · `ValueColor, 1` Normal · `Corner, 1` 0 |

## pack2

| Teil | Eigenschaften |
| --- | --- |
| Line | `Weight` 1 · `Color` Primary · `ShownBelow` 0 |
| Line | `Weight, 1` 1 · `Color, 1` Primary · `ShownBelow, 1` 0 |
| Line | `Weight, 2` 1 · `Color, 2` Primary · `ShownBelow, 2` 0 |
| Line | `Weight, 3` 1 · `Color, 3` Primary · `ShownBelow, 3` 0 |
| Number | `Signal` pack_out2 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 4` Normal · `Align` 2 · `Size` 1 |
| Caption | `Text` „^C“ · `Color, 5` Advisory · `Align, 1` 1 · `Size, 1` 1 · `ShownBelow, 4` 0 |
| Number | `Signal, 1` pack_in2 · `Decimals, 1` 0 · `Plus, 1` 0 · `Below, 1` 0 · `Color, 6` Normal · `Align, 2` 2 · `Size, 2` 1 |
| Caption | `Text, 1` „^C“ · `Color, 7` Advisory · `Align, 3` 1 · `Size, 3` 1 · `ShownBelow, 5` 0 |
| Caption | `Text, 2` „C“ · `Color, 8` Primary · `Align, 4` 1 · `Size, 4` 1 · `ShownBelow, 6` 0 |
| Caption | `Text, 3` „H“ · `Color, 9` Primary · `Align, 5` 1 · `Size, 5` 1 · `ShownBelow, 7` 0 |
| Caption | `Text, 4` „LO“ · `Color, 10` Primary · `Align, 6` 1 · `Size, 6` 1 · `ShownBelow, 8` 0 |
| Caption | `Text, 5` „HI“ · `Color, 11` Primary · `Align, 7` 1 · `Size, 7` 1 · `ShownBelow, 9` 0 |
| Gauge | `Signal, 2` pack_mix2 · `Label` „“ · `Low` 0 · `High` 100 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Normal · `RingColor` Primary · `Weight, 4` 0 |
| Digits | `Readout` 1 · `Decimals, 2` 0 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |
| Gauge | `Signal, 3` pack_flow2 · `Label, 1` „“ · `Low, 1` 0 · `High, 1` 100 · `Step, 1` 0 · `Numerals, 1` 0 · `Unit, 1` 1 · `Wedge, 1` 0 · `Arrow, 1` 0 · `Filled, 1` 0 · `PointerColor, 1` Normal · `RingColor, 1` Primary · `Weight, 5` 0 |
| Digits | `Readout, 1` 1 · `Decimals, 3` 0 · `Framed, 1` 0 · `ValueColor, 1` Normal · `Corner, 1` 0 |

## pack_arc1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` pack_mix1 · `Label` „“ · `Low` 0 · `High` 100 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Normal · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |

## pack_arc2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` pack_mix2 · `Label` „“ · `Low` 0 · `High` 100 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Normal · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |

## supply1

| Teil | Eigenschaften |
| --- | --- |
| Box | `Text` „“ · `Framed` 1 · `Color` Primary · `ShownBelow` 0 · `Corner` 0 |
| Number | `Signal` bleed_p1 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 1` Normal · `Align` 2 · `Size` 1 |
| Number | `Signal, 1` bleed_t1 · `Decimals, 1` 0 · `Plus, 1` 0 · `Below, 1` 0 · `Color, 2` Normal · `Align, 1` 2 · `Size, 1` 1 |
| Caption | `Text, 1` „PSI“ · `Color, 3` Advisory · `Align, 2` 1 · `Size, 2` 1 · `ShownBelow, 1` 0 |
| Caption | `Text, 2` „^C“ · `Color, 4` Advisory · `Align, 3` 1 · `Size, 3` 1 · `ShownBelow, 2` 0 |

## supply2

| Teil | Eigenschaften |
| --- | --- |
| Box | `Text` „“ · `Framed` 1 · `Color` Primary · `ShownBelow` 0 · `Corner` 0 |
| Number | `Signal` bleed_p2 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 1` Normal · `Align` 2 · `Size` 1 |
| Number | `Signal, 1` bleed_t2 · `Decimals, 1` 0 · `Plus, 1` 0 · `Below, 1` 0 · `Color, 2` Normal · `Align, 1` 2 · `Size, 1` 1 |
| Caption | `Text, 1` „PSI“ · `Color, 3` Advisory · `Align, 2` 1 · `Size, 2` 1 · `ShownBelow, 1` 0 |
| Caption | `Text, 2` „^C“ · `Color, 4` Advisory · `Align, 3` 1 · `Size, 3` 1 · `ShownBelow, 2` 0 |

## ram_air

| Teil | Eigenschaften |
| --- | --- |
| Line | `Weight` 2 · `Color` Normal · `ShownBelow` 0 |
| Arrow | `Direction` 0 · `Color, 1` Normal · `ShownBelow, 1` 0 |
| Arrow | `Direction, 1` 0 · `Color, 2` Normal · `ShownBelow, 2` 0 |
| Arrow | `Direction, 2` 0 · `Color, 3` Normal · `ShownBelow, 3` 0 |
| Arrow | `Direction, 3` 0 · `Color, 4` Normal · `ShownBelow, 4` 0 |
| Valve | `Upright` 0 · `Color, 5` Normal · `Flag, 5` Schalter |
| Line | `Weight, 1` 2 · `Color, 6` Normal · `ShownBelow, 5` 0 |
| Caption | `Text` „RAM“ · `Color, 7` Primary · `Align` 1 · `Size` 1 · `ShownBelow, 6` 0 |
| Caption | `Text, 1` „AIR“ · `Color, 8` Primary · `Align, 1` 1 · `Size, 1` 1 · `ShownBelow, 7` 0 |

## permanent_data

| Teil | Eigenschaften |
| --- | --- |
| Line | `Weight` 1 · `Color` Primary · `ShownBelow` 0 |
| Line | `Weight, 1` 1 · `Color, 1` Primary · `ShownBelow, 1` 0 |
| Line | `Weight, 2` 1 · `Color, 2` Primary · `ShownBelow, 2` 0 |
| Caption | `Text` „TAT“ · `Color, 3` Primary · `Align` 0 · `Size` 1 · `ShownBelow, 3` 0 |
| Number | `Signal` tat · `Decimals` 0 · `Plus` 1 · `Below` 0 · `Color, 4` Normal · `Align, 1` 2 · `Size, 1` 1 |
| Caption | `Text, 1` „^C“ · `Color, 5` Advisory · `Align, 2` 1 · `Size, 2` 1 · `ShownBelow, 4` 0 |
| Caption | `Text, 2` „SAT“ · `Color, 6` Primary · `Align, 3` 0 · `Size, 3` 1 · `ShownBelow, 5` 0 |
| Number | `Signal, 1` sat · `Decimals, 1` 0 · `Plus, 1` 1 · `Below, 1` 0 · `Color, 7` Normal · `Align, 4` 2 · `Size, 4` 1 |
| Caption | `Text, 3` „^C“ · `Color, 8` Advisory · `Align, 5` 1 · `Size, 5` 1 · `ShownBelow, 6` 0 |
| Clock | `Signal, 2` utc · `Color, 9` Normal |
| Caption | `Text, 4` „GW“ · `Color, 10` Primary · `Align, 6` 0 · `Size, 6` 1 · `ShownBelow, 7` 0 |
| Number | `Signal, 3` gw · `Decimals, 2` 0 · `Plus, 2` 0 · `Below, 2` 0 · `Color, 11` Normal · `Align, 7` 2 · `Size, 7` 1 |
| Caption | `Text, 5` „KG“ · `Color, 12` Advisory · `Align, 8` 1 · `Size, 8` 1 · `ShownBelow, 8` 0 |
| Caption | `Text, 6` „CG“ · `Color, 13` Primary · `Align, 9` 0 · `Size, 9` 1 · `ShownBelow, 9` 0 |
| Number | `Signal, 4` cg · `Decimals, 3` 1 · `Plus, 3` 0 · `Below, 3` 0 · `Color, 14` Normal · `Align, 10` 2 · `Size, 10` 1 |
| Caption | `Text, 7` „%“ · `Color, 15` Advisory · `Align, 11` 1 · `Size, 11` 1 · `ShownBelow, 10` 0 |

## ecam_keys

| Teil | Eigenschaften |
| --- | --- |
| Keys | `Items` 20 · `Lamps` 1 · `Corner` 0 |
| Key | `Text` „T.O⏎CONFIG“ · `Value` -1 · `Color` Background |
| Key | `Text, 1` „EMER⏎CANC“ · `Value, 1` -1 · `Color, 1` Warning |
| Key | `Text, 2` „ENG“ · `Value, 2` -1 · `Color, 2` Background |
| Key | `Text, 3` „APU“ · `Value, 3` -1 · `Color, 3` Background |
| Key | `Text, 4` „BLEED“ · `Value, 4` 1 · `Color, 4` Background |
| Key | `Text, 5` „COND“ · `Value, 5` -1 · `Color, 5` Background |
| Key | `Text, 6` „PRESS“ · `Value, 6` -1 · `Color, 6` Background |
| Key | `Text, 7` „DOOR“ · `Value, 7` -1 · `Color, 7` Background |
| Key | `Text, 8` „EL/AC“ · `Value, 8` 0 · `Color, 8` Background |
| Key | `Text, 9` „WHEEL“ · `Value, 9` -1 · `Color, 9` Background |
| Key | `Text, 10` „EL/DC“ · `Value, 10` -1 · `Color, 10` Background |
| Key | `Text, 11` „F/CTL“ · `Value, 11` -1 · `Color, 11` Background |
| Key | `Text, 12` „HYD“ · `Value, 12` -1 · `Color, 12` Background |
| Key | `Text, 13` „FUEL“ · `Value, 13` -1 · `Color, 13` Background |
| Key | `Text, 14` „C/B“ · `Value, 14` -1 · `Color, 14` Background |
| Key | `Text, 15` „ALL“ · `Value, 15` -1 · `Color, 15` Background |
| Key | `Text, 16` „CLR“ · `Value, 16` -1 · `Color, 16` Background |
| Key | `Text, 17` „STS“ · `Value, 17` -1 · `Color, 17` Background |
| Key | `Text, 18` „RCL“ · `Value, 18` -1 · `Color, 18` Background |
| Key | `Text, 19` „CLR“ · `Value, 19` -1 · `Color, 19` Background |
| Caption | `Text, 20` „ECAM“ · `Color, 20` Primary · `Align` 0 · `Size` 1 · `ShownBelow` 0 |

## pfd_speed

| Teil | Eigenschaften |
| --- | --- |
| Tape | `Signal` ias · `Command` ias_cmd · `Label` „KT“ · `Window` 100 · `Low` 0 · `High` 1e+06 · `Mirrored` 0 · `Shaded` 1 · `Thousands` 0 · `Framed` 1 |

## pfd_attitude

| Teil | Eigenschaften |
| --- | --- |
| Horizon | `Pitch` pitch · `Bank` roll · `Slip` slip · `Command` fd_pitch · `Command, 1` fd_roll · `Degrees` 0 · `BankScale` 1 · `Ladder` 0 · `Round` 0 |

## pfd_altitude

| Teil | Eigenschaften |
| --- | --- |
| Tape | `Signal` alt · `Command` alt_cmd · `Label` „FT“ · `Window` 800 · `Low` 0 · `High` 1e+06 · `Mirrored` 1 · `Shaded` 1 · `Thousands` 1 · `Framed` 1 |

## pfd_baro

| Teil | Eigenschaften |
| --- | --- |
| Number | `Signal` baro · `Decimals` 2 · `Plus` 0 · `Below` 0 · `Color` Normal · `Align` 2 · `Size` 1 |
| Caption | `Text` „IN.“ · `Color, 1` Normal · `Align, 1` 1 · `Size, 1` 1 · `ShownBelow` 0 |

## standby_speed

| Teil | Eigenschaften |
| --- | --- |
| Tape | `Signal` ias · `Label` „KT“ · `Window` 80 · `Low` 0 · `High` 1e+06 · `Mirrored` 0 · `Shaded` 1 · `Thousands` 0 · `Framed` 1 |

## standby_attitude

| Teil | Eigenschaften |
| --- | --- |
| Horizon | `Pitch` pitch · `Bank` roll · `Slip` slip · `Degrees` 0 · `BankScale` 1 · `Ladder` 0 · `Round` 0 |

## standby_altitude

| Teil | Eigenschaften |
| --- | --- |
| Tape | `Signal` alt · `Label` „FT“ · `Window` 600 · `Low` 0 · `High` 1e+06 · `Mirrored` 1 · `Shaded` 1 · `Thousands` 1 · `Framed` 1 |

## baro_keys

| Teil | Eigenschaften |
| --- | --- |
| Keys | `Items` 3 · `Lamps` 0 · `Corner` 0 |
| Key | `Text` „-BARO“ · `Value` 1 · `Color` Background |
| Key | `Text, 1` „STD“ · `Value, 1` 2 · `Color, 1` Background |
| Key | `Text, 2` „BARO+“ · `Value, 2` 3 · `Color, 2` Background |

## eicas_n1_1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` rpm1 · `Label` „“ · `Low` 0 · `High` 105 · `Step` 10 · `Numerals` 1 · `Unit` 10 · `Wedge` 1 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |
| Limit | `LimitAt` 103 · `LimitColor` Warning · `LimitMark` 0 |

## eicas_n1_2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` rpm2 · `Label` „“ · `Low` 0 · `High` 105 · `Step` 10 · `Numerals` 1 · `Unit` 10 · `Wedge` 1 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |
| Limit | `LimitAt` 103 · `LimitColor` Warning · `LimitMark` 0 |

## eicas_egt1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` egt · `Label` „“ · `Low` 0 · `High` 1000 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 1 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |
| Limit | `LimitAt` 1000 · `LimitColor` Warning · `LimitMark` 0 |

## eicas_egt2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` egt2 · `Label` „“ · `Low` 0 · `High` 1000 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 1 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |
| Limit | `LimitAt` 1000 · `LimitColor` Warning · `LimitMark` 0 |

## eicas_n2_1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` n2_1 · `Label` „“ · `Low` 0 · `High` 110 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 1 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |
| Limit | `LimitAt` 110 · `LimitColor` Warning · `LimitMark` 0 |

## eicas_n2_2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` n2_2 · `Label` „“ · `Low` 0 · `High` 110 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 1 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |
| Limit | `LimitAt` 110 · `LimitColor` Warning · `LimitMark` 0 |

## eicas_oil_p1

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` oil_p1 · `Label` „“ · `Low` 0 · `High` 200 · `Side` 2 · `Decimals` 0 · `Framed` 1 · `ValueColor` Primary · `Arrow` 0 · `PointerColor` Primary |
| Limit | `LimitAt` 200 · `LimitColor` Warning |
| Limit | `LimitAt, 1` 25 · `LimitColor, 1` Warning |

## eicas_oil_p2

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` oil_p2 · `Label` „“ · `Low` 0 · `High` 200 · `Side` 3 · `Decimals` 0 · `Framed` 1 · `ValueColor` Primary · `Arrow` 0 · `PointerColor` Primary |
| Limit | `LimitAt` 200 · `LimitColor` Warning |
| Limit | `LimitAt, 1` 25 · `LimitColor, 1` Warning |

## eicas_oil_t1

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` oil_t1 · `Label` „“ · `Low` 0 · `High` 160 · `Side` 2 · `Decimals` 0 · `Framed` 1 · `ValueColor` Primary · `Arrow` 0 · `PointerColor` Primary |
| Limit | `LimitAt` 160 · `LimitColor` Warning |

## eicas_oil_t2

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` oil_t2 · `Label` „“ · `Low` 0 · `High` 160 · `Side` 3 · `Decimals` 0 · `Framed` 1 · `ValueColor` Primary · `Arrow` 0 · `PointerColor` Primary |
| Limit | `LimitAt` 160 · `LimitColor` Warning |

## eicas_ff1

| Teil | Eigenschaften |
| --- | --- |
| Box | `Text` „“ · `Framed` 1 · `Color` Primary · `ShownBelow` 0 · `Corner` 0 |
| Number | `Signal` ff1 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 1` Primary · `Align` 2 · `Size` 1 |

## eicas_ff2

| Teil | Eigenschaften |
| --- | --- |
| Box | `Text` „“ · `Framed` 1 · `Color` Primary · `ShownBelow` 0 · `Corner` 0 |
| Number | `Signal` ff2 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 1` Primary · `Align` 2 · `Size` 1 |

## eicas_oil_q1

| Teil | Eigenschaften |
| --- | --- |
| Box | `Text` „“ · `Framed` 1 · `Color` Primary · `ShownBelow` 0 · `Corner` 0 |
| Number | `Signal` oil_q1 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 1` Primary · `Align` 2 · `Size` 1 |

## eicas_oil_q2

| Teil | Eigenschaften |
| --- | --- |
| Box | `Text` „“ · `Framed` 1 · `Color` Primary · `ShownBelow` 0 · `Corner` 0 |
| Number | `Signal` oil_q2 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 1` Primary · `Align` 2 · `Size` 1 |

## eicas_fuel

| Teil | Eigenschaften |
| --- | --- |
| Box | `Text` „FUEL QTY-KG“ · `Framed` 1 · `Color` Advisory · `ShownBelow` 0 · `Corner` 0 |
| Number | `Signal` fuel_l · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 1` Primary · `Align` 2 · `Size` 1 |
| Number | `Signal, 1` fuel_r · `Decimals, 1` 0 · `Plus, 1` 0 · `Below, 1` 0 · `Color, 2` Primary · `Align, 1` 2 · `Size, 1` 1 |
| Caption | `Text, 1` „TOTAL“ · `Color, 3` Advisory · `Align, 2` 1 · `Size, 2` 1 · `ShownBelow, 1` 0 |
| Number | `Signal, 2` fob · `Decimals, 2` 0 · `Plus, 2` 0 · `Below, 2` 0 · `Color, 4` Primary · `Align, 3` 2 · `Size, 3` 1 |

## eicas_tat

| Teil | Eigenschaften |
| --- | --- |
| Caption | `Text` „TAT“ · `Color` Advisory · `Align` 1 · `Size` 1 · `ShownBelow` 0 |
| Number | `Signal` tat · `Decimals` 0 · `Plus` 1 · `Below` 0 · `Color, 1` Primary · `Align, 1` 2 · `Size, 1` 1 |
| Caption | `Text, 1` „C“ · `Color, 2` Primary · `Align, 2` 1 · `Size, 2` 1 · `ShownBelow, 1` 0 |

## tank1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` fuel_l · `Label` „TANK 1“ · `Low` 0 · `High` 1000 · `Step` 500 · `Numerals` 0 · `Unit` 1 · `Wedge` 1 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |

## tank2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` tank2 · `Label` „TANK 2“ · `Low` 0 · `High` 1000 · `Step` 500 · `Numerals` 0 · `Unit` 1 · `Wedge` 1 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |

## tank3

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` tank_c · `Label` „CTR“ · `Low` 0 · `High` 1000 · `Step` 500 · `Numerals` 0 · `Unit` 1 · `Wedge` 1 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |

## tank4

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` tank3 · `Label` „TANK 3“ · `Low` 0 · `High` 1000 · `Step` 500 · `Numerals` 0 · `Unit` 1 · `Wedge` 1 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |

## tank5

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` fuel_r · `Label` „TANK 4“ · `Low` 0 · `High` 1000 · `Step` 500 · `Numerals` 0 · `Unit` 1 · `Wedge` 1 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |

## tank6

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` tank_t · `Label` „TRIM“ · `Low` 0 · `High` 1000 · `Step` 500 · `Numerals` 0 · `Unit` 1 · `Wedge` 1 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |

## fuel_box1

| Teil | Eigenschaften |
| --- | --- |
| Caption | `Text` „TOTAL“ · `Color` Advisory · `Align` 1 · `Size` 1 · `ShownBelow` 0 |
| Box | `Text, 1` „“ · `Framed` 1 · `Color, 1` Primary · `ShownBelow, 1` 0 · `Corner` 0 |
| Number | `Signal` fob · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 2` Primary · `Align, 1` 2 · `Size, 1` 1 |

## fuel_box2

| Teil | Eigenschaften |
| --- | --- |
| Caption | `Text` „USED“ · `Color` Advisory · `Align` 1 · `Size` 1 · `ShownBelow` 0 |
| Box | `Text, 1` „“ · `Framed` 1 · `Color, 1` Primary · `ShownBelow, 1` 0 · `Corner` 0 |
| Number | `Signal` fuel_used · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 2` Primary · `Align, 1` 2 · `Size, 1` 1 |

## fuel_box3

| Teil | Eigenschaften |
| --- | --- |
| Caption | `Text` „FF/H“ · `Color` Advisory · `Align` 1 · `Size` 1 · `ShownBelow` 0 |
| Box | `Text, 1` „“ · `Framed` 1 · `Color, 1` Primary · `ShownBelow, 1` 0 · `Corner` 0 |
| Number | `Signal` ff1 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 2` Primary · `Align, 1` 2 · `Size, 1` 1 |

## mvp_ng

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` rpm1 · `Label` „“ · `Low` 0 · `High` 110 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Advisory · `RingColor` Normal · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |
| Zone | `ZoneFrom` 102 · `ZoneTo` 110 · `ZoneColor` Warning |
| Caption | `Text` „NG %“ · `Color` Primary · `Align` 1 · `Size` 1 · `ShownBelow` 0 |

## mvp_itt

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` egt · `Label` „“ · `Low` 0 · `High` 1000 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Advisory · `RingColor` Normal · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |
| Zone | `ZoneFrom` 850 · `ZoneTo` 1000 · `ZoneColor` Warning |
| Caption | `Text` „ITT ^C“ · `Color` Primary · `Align` 1 · `Size` 1 · `ShownBelow` 0 |

## mvp_np

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` prop · `Label` „“ · `Low` 0 · `High` 2600 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Advisory · `RingColor` Normal · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |
| Zone | `ZoneFrom` 100 · `ZoneTo` 700 · `ZoneColor` Caution |
| Zone | `ZoneFrom, 1` 2300 · `ZoneTo, 1` 2600 · `ZoneColor, 1` Warning |
| Caption | `Text` „NP RPM“ · `Color` Primary · `Align` 1 · `Size` 1 · `ShownBelow` 0 |

## mvp_trq

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` torque · `Label` „“ · `Low` 0 · `High` 120 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Advisory · `RingColor` Normal · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |
| Zone | `ZoneFrom` 95 · `ZoneTo` 105 · `ZoneColor` Caution |
| Zone | `ZoneFrom, 1` 105 · `ZoneTo, 1` 120 · `ZoneColor, 1` Warning |
| Caption | `Text` „TRQ PSI“ · `Color` Primary · `Align` 1 · `Size` 1 · `ShownBelow` 0 |

## strip_fuel_p

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` fuel_p · `Label` „FUEL P“ · `Low` 0 · `High` 60 · `Side` 1 · `Decimals` 1 · `Framed` 0 · `ValueColor` Normal · `Arrow` 1 · `PointerColor` Advisory |
| Zone | `ZoneFrom` 0 · `ZoneTo` 5 · `ZoneColor` Warning |
| Zone | `ZoneFrom, 1` 5 · `ZoneTo, 1` 55 · `ZoneColor, 1` Normal |
| Zone | `ZoneFrom, 2` 55 · `ZoneTo, 2` 60 · `ZoneColor, 2` Warning |

## strip_oil_p

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` oil_p1 · `Label` „OIL P“ · `Low` 0 · `High` 200 · `Side` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Arrow` 1 · `PointerColor` Advisory |
| Zone | `ZoneFrom` 0 · `ZoneTo` 20 · `ZoneColor` Warning |
| Zone | `ZoneFrom, 1` 20 · `ZoneTo, 1` 50 · `ZoneColor, 1` Caution |
| Zone | `ZoneFrom, 2` 50 · `ZoneTo, 2` 170 · `ZoneColor, 2` Normal |
| Zone | `ZoneFrom, 3` 170 · `ZoneTo, 3` 190 · `ZoneColor, 3` Caution |
| Zone | `ZoneFrom, 4` 190 · `ZoneTo, 4` 200 · `ZoneColor, 4` Warning |

## strip_oil_t

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` oil_t1 · `Label` „OIL T“ · `Low` 0 · `High` 160 · `Side` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Arrow` 1 · `PointerColor` Advisory |
| Zone | `ZoneFrom` 0 · `ZoneTo` 20 · `ZoneColor` Caution |
| Zone | `ZoneFrom, 1` 20 · `ZoneTo, 1` 145 · `ZoneColor, 1` Normal |
| Zone | `ZoneFrom, 2` 145 · `ZoneTo, 2` 160 · `ZoneColor, 2` Warning |

## strip_fuel1

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` fuel_l · `Label` „FUEL L“ · `Low` 0 · `High` 1000 · `Side` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Arrow` 1 · `PointerColor` Advisory |
| Zone | `ZoneFrom` 0 · `ZoneTo` 80 · `ZoneColor` Warning |
| Zone | `ZoneFrom, 1` 80 · `ZoneTo, 1` 200 · `ZoneColor, 1` Caution |
| Zone | `ZoneFrom, 2` 200 · `ZoneTo, 2` 1000 · `ZoneColor, 2` Normal |

## strip_fuel2

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` fuel_r · `Label` „FUEL R“ · `Low` 0 · `High` 1000 · `Side` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Arrow` 1 · `PointerColor` Advisory |
| Zone | `ZoneFrom` 0 · `ZoneTo` 80 · `ZoneColor` Warning |
| Zone | `ZoneFrom, 1` 80 · `ZoneTo, 1` 200 · `ZoneColor, 1` Caution |
| Zone | `ZoneFrom, 2` 200 · `ZoneTo, 2` 1000 · `ZoneColor, 2` Normal |

## strip_flow

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` flow · `Label` „F.FLOW“ · `Low` 0 · `High` 100 · `Side` 1 · `Decimals` 1 · `Framed` 0 · `ValueColor` Normal · `Arrow` 1 · `PointerColor` Advisory |
| Zone | `ZoneFrom` 0 · `ZoneTo` 100 · `ZoneColor` Normal |

## mvp_tiles

| Teil | Eigenschaften |
| --- | --- |
| Tile | `Text` „MIN OP“ · `Color` Warning · `Flag` Schalter · `ShownBelow` 0 · `Corner` 0 |
| Tile | `Text, 1` „OIL BP“ · `Color, 1` Caution · `Flag, 1` Schalter · `ShownBelow, 1` 0 · `Corner, 1` 0 |
| Tile | `Text, 2` „EHT“ · `Color, 2` Caution · `Flag, 2` Schalter · `ShownBelow, 2` 0 · `Corner, 2` 0 |
| Tile | `Text, 3` „CHIP“ · `Color, 3` Caution · `Flag, 3` Schalter · `ShownBelow, 3` 0 · `Corner, 3` 0 |
| Tile | `Text, 4` „BETA“ · `Color, 4` Caution · `Flag, 4` Schalter · `ShownBelow, 4` 0 · `Corner, 4` 0 |
| Tile | `Text, 5` „GEN FL“ · `Color, 5` Caution · `Flag, 5` Schalter · `ShownBelow, 5` 0 · `Corner, 5` 0 |
| Tile | `Text, 6` „FAN BRK“ · `Color, 6` Advisory · `Flag, 6` Schalter · `ShownBelow, 6` 0 · `Corner, 6` 0 |
| Tile | `Text, 7` „FUEL PMP“ · `Color, 7` Caution · `Flag, 7` Schalter · `ShownBelow, 7` 0 · `Corner, 7` 0 |
| Tile | `Text, 8` „HPR“ · `Color, 8` Advisory · `Flag, 8` Schalter · `ShownBelow, 8` 0 · `Corner, 8` 0 |
| Tile | `Text, 9` „START“ · `Color, 9` Caution · `Flag, 9` Schalter · `ShownBelow, 9` 0 · `Corner, 9` 0 |
| Tile | `Text, 10` „STALL“ · `Color, 10` Warning · `Flag, 10` Schalter · `ShownBelow, 10` 0 · `Corner, 10` 0 |

## mvp_clocks

| Teil | Eigenschaften |
| --- | --- |
| Caption | `Text` „CLOCKS“ · `Color` Primary · `Align` 1 · `Size` 1 · `ShownBelow` 0 |
| Caption | `Text, 1` „LOCAL“ · `Color, 1` Advisory · `Align, 1` 0 · `Size, 1` 1 · `ShownBelow, 1` 0 |
| Clock | `Signal` local · `Color, 2` Primary |
| Caption | `Text, 2` „ZULU“ · `Color, 3` Advisory · `Align, 2` 0 · `Size, 2` 1 · `ShownBelow, 2` 0 |
| Clock | `Signal, 1` utc · `Color, 4` Primary |

## mvp_power

| Teil | Eigenschaften |
| --- | --- |
| Caption | `Text` „VOLTS“ · `Color` Primary · `Align` 0 · `Size` 1 · `ShownBelow` 0 |
| Number | `Signal` volts · `Decimals` 1 · `Plus` 0 · `Below` 0 · `Color, 1` Normal · `Align, 1` 2 · `Size, 1` 1 |
| Caption | `Text, 1` „V“ · `Color, 2` Primary · `Align, 2` 1 · `Size, 2` 1 · `ShownBelow, 1` 0 |
| Caption | `Text, 2` „AMPS“ · `Color, 3` Primary · `Align, 3` 0 · `Size, 3` 1 · `ShownBelow, 2` 0 |
| Number | `Signal, 1` amps · `Decimals, 1` 0 · `Plus, 1` 0 · `Below, 1` 0 · `Color, 4` Normal · `Align, 4` 2 · `Size, 4` 1 |
| Caption | `Text, 3` „A“ · `Color, 5` Primary · `Align, 5` 1 · `Size, 5` 1 · `ShownBelow, 3` 0 |
| Caption | `Text, 4` „OAT“ · `Color, 6` Primary · `Align, 6` 0 · `Size, 6` 1 · `ShownBelow, 4` 0 |
| Number | `Signal, 2` sat · `Decimals, 2` 0 · `Plus, 2` 0 · `Below, 2` 0 · `Color, 7` Normal · `Align, 7` 2 · `Size, 7` 1 |
| Caption | `Text, 5` „^C“ · `Color, 8` Primary · `Align, 8` 1 · `Size, 8` 1 · `ShownBelow, 5` 0 |

## mvp_boom

| Teil | Eigenschaften |
| --- | --- |
| Caption | `Text` „BOOM P“ · `Color` Primary · `Align` 0 · `Size` 1 · `ShownBelow` 0 |
| Number | `Signal` boom · `Decimals` 1 · `Plus` 0 · `Below` 0 · `Color, 1` Normal · `Align, 1` 2 · `Size, 1` 1 |
| Caption | `Text, 1` „G-METR“ · `Color, 2` Primary · `Align, 2` 0 · `Size, 2` 1 · `ShownBelow, 1` 0 |
| Number | `Signal, 1` g · `Decimals, 1` 1 · `Plus, 1` 0 · `Below, 1` 0 · `Color, 3` Normal · `Align, 3` 2 · `Size, 3` 1 |

## b737_n1_1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` rpm1 · `Label` „“ · `Low` 0 · `High` 105 · `Step` 10 · `Numerals` 1 · `Unit` 10 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |
| Limit | `LimitAt` 101 · `LimitColor` Caution · `LimitMark` 0 |
| Limit | `LimitAt, 1` 105 · `LimitColor, 1` Warning · `LimitMark, 1` 0 |
| Limit | `LimitAt, 2` 0 · `LimitSignal, 2` n1_ref · `LimitColor, 2` Normal · `LimitMark, 2` 3 |
| Number | `Signal, 1` n1_ref · `Decimals, 1` 1 · `Plus` 0 · `Below` 0 · `Color` Normal · `Align` 2 · `Size` 1 |

## b737_n1_2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` rpm2 · `Label` „“ · `Low` 0 · `High` 105 · `Step` 10 · `Numerals` 1 · `Unit` 10 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |
| Limit | `LimitAt` 101 · `LimitColor` Caution · `LimitMark` 0 |
| Limit | `LimitAt, 1` 105 · `LimitColor, 1` Warning · `LimitMark, 1` 0 |
| Limit | `LimitAt, 2` 0 · `LimitSignal, 2` n1_ref · `LimitColor, 2` Normal · `LimitMark, 2` 3 |
| Number | `Signal, 1` n1_ref · `Decimals, 1` 1 · `Plus` 0 · `Below` 0 · `Color` Normal · `Align` 2 · `Size` 1 |

## b737_egt1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` egt · `Label` „“ · `Low` 0 · `High` 1000 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |
| Limit | `LimitAt` 930 · `LimitColor` Caution · `LimitMark` 0 |
| Limit | `LimitAt, 1` 970 · `LimitColor, 1` Warning · `LimitMark, 1` 0 |

## b737_egt2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` egt2 · `Label` „“ · `Low` 0 · `High` 1000 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |
| Limit | `LimitAt` 930 · `LimitColor` Caution · `LimitMark` 0 |
| Limit | `LimitAt, 1` 970 · `LimitColor, 1` Warning · `LimitMark, 1` 0 |

## b737_n2_1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` n2_1 · `Label` „“ · `Low` 0 · `High` 110 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |
| Limit | `LimitAt` 105 · `LimitColor` Warning · `LimitMark` 0 |

## b737_n2_2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` n2_2 · `Label` „“ · `Low` 0 · `High` 110 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |
| Limit | `LimitAt` 105 · `LimitColor` Warning · `LimitMark` 0 |

## b737_ff1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` ff1 · `Label` „“ · `Low` 0 · `High` 6000 · `Step` 1000 · `Numerals` 1 · `Unit` 1000 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |

## b737_ff2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` ff2 · `Label` „“ · `Low` 0 · `High` 6000 · `Step` 1000 · `Numerals` 1 · `Unit` 1000 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Primary · `Corner` 0 |

## b737_oil_p1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` oil_p1 · `Label` „“ · `Low` 0 · `High` 200 · `Step` 0 · `Numerals` 1 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |
| Zone | `ZoneFrom` 0 · `ZoneTo` 25 · `ZoneColor` Warning |

## b737_oil_p2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` oil_p2 · `Label` „“ · `Low` 0 · `High` 200 · `Step` 0 · `Numerals` 1 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |
| Zone | `ZoneFrom` 0 · `ZoneTo` 25 · `ZoneColor` Warning |

## b737_oil_t1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` oil_t1 · `Label` „“ · `Low` 0 · `High` 200 · `Step` 0 · `Numerals` 1 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |
| Limit | `LimitAt` 145 · `LimitColor` Caution · `LimitMark` 0 |
| Zone | `ZoneFrom` 160 · `ZoneTo` 200 · `ZoneColor` Warning |

## b737_oil_t2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` oil_t2 · `Label` „“ · `Low` 0 · `High` 200 · `Step` 0 · `Numerals` 1 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |
| Limit | `LimitAt` 145 · `LimitColor` Caution · `LimitMark` 0 |
| Zone | `ZoneFrom` 160 · `ZoneTo` 200 · `ZoneColor` Warning |

## b737_vib1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` vib1 · `Label` „“ · `Low` 0 · `High` 5 · `Step` 1 · `Numerals` 1 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |

## b737_vib2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` vib2 · `Label` „“ · `Low` 0 · `High` 5 · `Step` 1 · `Numerals` 1 · `Unit` 1 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |

## b737_hyd1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` hyd_a · `Label` „“ · `Low` 0 · `High` 4000 · `Step` 1000 · `Numerals` 1 · `Unit` 1000 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |
| Limit | `LimitAt` 3500 · `LimitColor` Caution · `LimitMark` 0 |
| Zone | `ZoneFrom` 0 · `ZoneTo` 1500 · `ZoneColor` Warning |
| Zone | `ZoneFrom, 1` 3500 · `ZoneTo, 1` 4000 · `ZoneColor, 1` Warning |

## b737_hyd2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` hyd_b · `Label` „“ · `Low` 0 · `High` 4000 · `Step` 1000 · `Numerals` 1 · `Unit` 1000 · `Wedge` 0 · `Arrow` 0 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 0 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 0 · `ValueColor` Normal · `Corner` 0 |
| Limit | `LimitAt` 3500 · `LimitColor` Caution · `LimitMark` 0 |
| Zone | `ZoneFrom` 0 · `ZoneTo` 1500 · `ZoneColor` Warning |
| Zone | `ZoneFrom, 1` 3500 · `ZoneTo, 1` 4000 · `ZoneColor, 1` Warning |

## b737_fuel

| Teil | Eigenschaften |
| --- | --- |
| Box | `Text` „FUEL QTY-KG“ · `Framed` 1 · `Color` Advisory · `ShownBelow` 0 · `Corner` 0 |
| Number | `Signal` fuel_l · `Decimals` 0 · `Plus` 0 · `Below` 700 · `Color, 1` Primary · `Align` 2 · `Size` 1 |
| Caption | `Text, 1` „LOW“ · `Color, 2` Caution · `Align, 1` 1 · `Size, 1` 1 · `ShownBy, 1` fuel_l · `ShownBelow, 1` 700 |
| Number | `Signal, 1` tank_c · `Decimals, 1` 0 · `Plus, 1` 0 · `Below, 1` 0 · `Color, 3` Primary · `Align, 2` 2 · `Size, 2` 1 |
| Number | `Signal, 2` fuel_r · `Decimals, 2` 0 · `Plus, 2` 0 · `Below, 2` 700 · `Color, 4` Primary · `Align, 3` 2 · `Size, 3` 1 |
| Caption | `Text, 2` „LOW“ · `Color, 5` Caution · `Align, 4` 1 · `Size, 4` 1 · `ShownBy, 2` fuel_r · `ShownBelow, 2` 700 |

## piston_man

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` man · `Label` „MAN“ · `Low` 0 · `High` 36 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 130 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 0 · `NumberSize` 60 · `ValueColor` Primary · `Corner` 0 |
| Limit | `LimitAt` 34 · `LimitColor` Warning · `LimitMark` 4 |
| Zone | `ZoneFrom` 8 · `ZoneTo` 28 · `ZoneColor` Normal |
| Zone | `ZoneFrom, 1` 32 · `ZoneTo, 1` 33 · `ZoneColor, 1` Caution |
| Caption | `Text` „IN“ · `Color` Primary · `Align` 1 · `Size` 1 · `ShownBelow` 0 |

## piston_rpm

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` prop · `Label` „RPM“ · `Low` 0 · `High` 3000 · `Step` 0 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 0 · `PointerColor` Primary · `RingColor` Primary · `Weight` 130 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 0 · `NumberSize` 60 · `ValueColor` Primary · `Corner` 0 |
| Limit | `LimitAt` 2550 · `LimitColor` Warning · `LimitMark` 4 |
| Zone | `ZoneFrom` 1900 · `ZoneTo` 2300 · `ZoneColor` Normal |
| Zone | `ZoneFrom, 1` 2400 · `ZoneTo, 1` 2500 · `ZoneColor, 1` Caution |

## piston_power

| Teil | Eigenschaften |
| --- | --- |
| Caption | `Text` „POWER“ · `Color` Primary · `Align` 1 · `Size` 1 · `ShownBelow` 0 |
| Number | `Signal` power1 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 1` Primary · `Align, 1` 2 · `Size, 1` 1.5 |
| Caption | `Text, 1` „%“ · `Color, 2` Primary · `Align, 2` 0 · `Size, 2` 1 · `ShownBelow, 1` 0 |

## piston_cylinders

| Teil | Eigenschaften |
| --- | --- |
| Chart | `Items` 6 · `Low` 0 · `High` 600 · `Low, 1` 0 · `High, 1` 1600 · `LimitAt` 450 · `Readout` 1 · `Text` „CHT^F“ · `Text, 1` „EGT^F“ · `Text, 2` „TIT^F“ |
| Row | `Signal` cht1 · `Signal, 1` gas1 |
| Row | `Signal, 2` cht2 · `Signal, 3` gas2 |
| Row | `Signal, 4` cht3 · `Signal, 5` gas3 |
| Row | `Signal, 6` cht4 · `Signal, 7` gas4 |
| Row | `Signal, 8` cht5 · `Signal, 9` gas5 |
| Row | `Signal, 10` cht6 · `Signal, 11` gas6 |
| Row | `Signal, 12` tit |

## flat_oil_p

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` oil_p1 · `Label` „OIL P“ · `Text` „PSI“ · `Low` 0 · `High` 200 · `Step` 0 · `Readout` 1 · `Decimals` 0 · `ValueColor` Primary · `PointerColor` Primary · `Weight` 100 |
| Limit | `LimitAt` 25 · `LimitColor` Warning |
| Limit | `LimitAt, 1` 195 · `LimitColor, 1` Warning |
| Zone | `ZoneFrom` 90 · `ZoneTo` 170 · `ZoneColor` Normal |

## flat_oil_t

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` oil_t1 · `Label` „OIL T“ · `Text` „^C“ · `Low` 0 · `High` 125 · `Step` 0 · `Readout` 1 · `Decimals` 0 · `ValueColor` Primary · `PointerColor` Primary · `Weight` 100 |
| Limit | `LimitAt` 120 · `LimitColor` Warning |
| Zone | `ZoneFrom` 0 · `ZoneTo` 118 · `ZoneColor` Normal |

## flat_fuel_p

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` fuel_p · `Label` „FUEL P“ · `Text` „PSI“ · `Low` 0 · `High` 60 · `Step` 0 · `Readout` 1 · `Decimals` 1 · `ValueColor` Primary · `PointerColor` Primary · `Weight` 100 |
| Limit | `LimitAt` 5 · `LimitColor` Warning |
| Limit | `LimitAt, 1` 55 · `LimitColor, 1` Warning |

## flat_fuel_f

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` flow · `Label` „FUEL F“ · `Text` „GPH“ · `Low` 0 · `High` 80 · `Step` 0 · `Readout` 1 · `Decimals` 1 · `ValueColor` Primary · `PointerColor` Primary · `Weight` 100 |
| Zone | `ZoneFrom` 20 · `ZoneTo` 60 · `ZoneColor` Normal |

## piston_tanks

| Teil | Eigenschaften |
| --- | --- |
| Shape | `Filled` 1 · `FillColor` Advisory · `Lined` 1 · `Color` Primary · `Size` 1 · `Dashed` 0 · `Corner` 500 · `Angle` 0 |
| Scale | `Signal` fuel_l · `Motion` 1 · `Low` 0 · `High` 1000 |
| Zone | `ZoneFrom` 0 · `ZoneTo` 150 · `ZoneColor` Warning |
| Shape | `Filled, 1` 1 · `FillColor, 1` Advisory · `Lined, 1` 1 · `Color, 1` Primary · `Size, 1` 1 · `Dashed, 1` 0 · `Corner, 1` 500 · `Angle, 1` 0 |
| Scale | `Signal, 1` fuel_r · `Motion, 1` 1 · `Low, 1` 0 · `High, 1` 1000 |
| Zone | `ZoneFrom, 3` 0 · `ZoneTo, 3` 150 · `ZoneColor, 3` Warning |
| Number | `Signal, 2` fuel_l · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 2` Primary · `Align` 2 · `Size, 2` 1 |
| Number | `Signal, 3` fuel_r · `Decimals, 1` 0 · `Plus, 1` 0 · `Below, 1` 0 · `Color, 3` Primary · `Align, 1` 2 · `Size, 3` 1 |
| Caption | `Text` „FUEL“ · `Color, 4` Primary · `Align, 2` 1 · `Size, 4` 1 · `ShownBelow` 0 |
| Caption | `Text, 1` „KG“ · `Color, 5` Primary · `Align, 3` 1 · `Size, 5` 1 · `ShownBelow, 1` 0 |

## twin_itt1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` egt · `Label` „ITT⏎^C“ · `Low` 0 · `High` 1400 · `Step` 1400 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 1 · `PointerColor` Primary · `RingColor` Primary · `Weight` -80 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Normal · `Corner` 300 |
| Limit | `LimitAt` 820 · `LimitColor` Warning · `LimitMark` 4 |
| Limit | `LimitAt, 1` 970 · `LimitColor, 1` Warning · `LimitMark, 1` 4 |
| Zone | `ZoneFrom` 310 · `ZoneTo` 800 · `ZoneColor` Normal |

## twin_itt2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` egt2 · `Label` „ITT⏎^C“ · `Low` 0 · `High` 1400 · `Step` 1400 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 1 · `PointerColor` Primary · `RingColor` Primary · `Weight` -80 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Normal · `Corner` 300 |
| Limit | `LimitAt` 820 · `LimitColor` Warning · `LimitMark` 4 |
| Limit | `LimitAt, 1` 970 · `LimitColor, 1` Warning · `LimitMark, 1` 4 |
| Zone | `ZoneFrom` 310 · `ZoneTo` 800 · `ZoneColor` Normal |

## twin_trq1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` trq1 · `Label` „TRQ⏎FT-LB“ · `Low` 0 · `High` 1600 · `Step` 1600 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 1 · `PointerColor` Primary · `RingColor` Primary · `Weight` -80 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Normal · `Corner` 300 |
| Limit | `LimitAt` 1320 · `LimitColor` Warning · `LimitMark` 4 |
| Limit | `LimitAt, 1` 1490 · `LimitColor, 1` Warning · `LimitMark, 1` 4 |
| Zone | `ZoneFrom` 20 · `ZoneTo` 1290 · `ZoneColor` Normal |

## twin_trq2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` trq2 · `Label` „TRQ⏎FT-LB“ · `Low` 0 · `High` 1600 · `Step` 1600 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 1 · `PointerColor` Primary · `RingColor` Primary · `Weight` -80 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Normal · `Corner` 300 |
| Limit | `LimitAt` 1320 · `LimitColor` Warning · `LimitMark` 4 |
| Limit | `LimitAt, 1` 1490 · `LimitColor, 1` Warning · `LimitMark, 1` 4 |
| Zone | `ZoneFrom` 20 · `ZoneTo` 1290 · `ZoneColor` Normal |

## twin_prop1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` prop · `Label` „PROP⏎RPM“ · `Low` 0 · `High` 2500 · `Step` 2500 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 1 · `PointerColor` Primary · `RingColor` Primary · `Weight` -80 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Normal · `Corner` 300 |
| Limit | `LimitAt` 2230 · `LimitColor` Warning · `LimitMark` 4 |
| Limit | `LimitAt, 1` 2410 · `LimitColor, 1` Warning · `LimitMark, 1` 4 |
| Zone | `ZoneFrom` 1120 · `ZoneTo` 2190 · `ZoneColor` Normal |

## twin_prop2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` prop2 · `Label` „PROP⏎RPM“ · `Low` 0 · `High` 2500 · `Step` 2500 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 1 · `PointerColor` Primary · `RingColor` Primary · `Weight` -80 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Normal · `Corner` 300 |
| Limit | `LimitAt` 2230 · `LimitColor` Warning · `LimitMark` 4 |
| Limit | `LimitAt, 1` 2410 · `LimitColor, 1` Warning · `LimitMark, 1` 4 |
| Zone | `ZoneFrom` 1120 · `ZoneTo` 2190 · `ZoneColor` Normal |

## twin_ng1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` rpm1 · `Label` „NG⏎%“ · `Low` 0 · `High` 108 · `Step` 108 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 1 · `PointerColor` Primary · `RingColor` Primary · `Weight` -80 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 1 · `ValueColor` Normal · `Corner` 300 |
| Limit | `LimitAt` 101 · `LimitColor` Warning · `LimitMark` 4 |
| Zone | `ZoneFrom` 58 · `ZoneTo` 99 · `ZoneColor` Normal |

## twin_ng2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` rpm2 · `Label` „NG⏎%“ · `Low` 0 · `High` 108 · `Step` 108 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 1 · `PointerColor` Primary · `RingColor` Primary · `Weight` -80 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 1 · `ValueColor` Normal · `Corner` 300 |
| Limit | `LimitAt` 101 · `LimitColor` Warning · `LimitMark` 4 |
| Zone | `ZoneFrom` 58 · `ZoneTo` 99 · `ZoneColor` Normal |

## pair_flow

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` pph1 · `Signal, 1` pph2 · `Label` „FF PPH“ · `Text` „“ · `Low` 0 · `High` 600 · `Step` 100 · `Readout` 1 · `Decimals` 0 · `ValueColor` Primary · `PointerColor` Primary · `Weight` 250 |

## pair_oil_p

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` oil_p1 · `Signal, 1` oil_p2 · `Label` „OIL PSI“ · `Text` „“ · `Low` 0 · `High` 200 · `Step` 0 · `Readout` 1 · `Decimals` 0 · `ValueColor` Normal · `PointerColor` Primary · `Weight` 250 |
| Limit | `LimitAt` 40 · `LimitColor` Warning |
| Limit | `LimitAt, 1` 180 · `LimitColor, 1` Warning |
| Zone | `ZoneFrom` 40 · `ZoneTo` 80 · `ZoneColor` Caution |
| Zone | `ZoneFrom, 1` 80 · `ZoneTo, 1` 175 · `ZoneColor, 1` Normal |

## pair_oil_t

| Teil | Eigenschaften |
| --- | --- |
| Strip | `Signal` oil_t1 · `Signal, 1` oil_t2 · `Label` „OIL ^C“ · `Text` „C“ · `Low` 0 · `High` 125 · `Step` 0 · `Readout` 1 · `Decimals` 0 · `ValueColor` Normal · `PointerColor` Primary · `Weight` 250 |
| Limit | `LimitAt` 110 · `LimitColor` Warning |
| Zone | `ZoneFrom` 30 · `ZoneTo` 108 · `ZoneColor` Normal |

## twin_sync

| Teil | Eigenschaften |
| --- | --- |
| Shape | `Filled` 1 · `FillColor` Background · `Lined` 1 · `Color` Secondary · `Size` 1 · `Angle` 0 |
| Scale | `Motion` 0 · `Low` 0 · `High` 100 |
| Shape | `Filled, 1` 1 · `FillColor, 1` Primary · `Lined, 1` 0 · `Color, 1` Primary · `Size, 1` 1 · `Dashed` 0 · `Closed` 1 · `Smooth` 0 · `Head` 0 · `Angle, 1` 0 |
| Scale | `Signal, 1` sync · `Motion, 1` 3 · `Low, 1` -360 · `High, 1` 360 |
| Shape | `Filled, 2` 1 · `FillColor, 2` Primary · `Lined, 2` 0 · `Color, 2` Primary · `Size, 2` 1 · `Dashed, 1` 0 · `Closed, 1` 1 · `Smooth, 1` 0 · `Head, 1` 0 · `Angle, 2` 90 |
| Scale | `Signal, 2` sync · `Motion, 2` 3 · `Low, 2` -360 · `High, 2` 360 |
| Shape | `Filled, 3` 1 · `FillColor, 3` Primary · `Lined, 3` 0 · `Color, 3` Primary · `Size, 3` 1 · `Dashed, 2` 0 · `Closed, 2` 1 · `Smooth, 2` 0 · `Head, 2` 0 · `Angle, 3` 180 |
| Scale | `Signal, 3` sync · `Motion, 3` 3 · `Low, 3` -360 · `High, 3` 360 |
| Shape | `Filled, 4` 1 · `FillColor, 4` Primary · `Lined, 4` 0 · `Color, 4` Primary · `Size, 4` 1 · `Dashed, 3` 0 · `Closed, 3` 1 · `Smooth, 3` 0 · `Head, 3` 0 · `Angle, 4` 270 |
| Scale | `Signal, 4` sync · `Motion, 4` 3 · `Low, 4` -360 · `High, 4` 360 |

## ga_itt1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` egt · `Label` „ITT⏎^C“ · `Low` 0 · `High` 1400 · `Step` 1400 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 1 · `PointerColor` Primary · `RingColor` Primary · `Weight` -80 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Normal · `Corner` 300 |
| Limit | `LimitAt` 820 · `LimitColor` Warning · `LimitMark` 4 |
| Limit | `LimitAt, 1` 970 · `LimitColor, 1` Warning · `LimitMark, 1` 4 |
| Zone | `ZoneFrom` 310 · `ZoneTo` 800 · `ZoneColor` Normal |

## ga_itt2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` egt2 · `Label` „ITT⏎^C“ · `Low` 0 · `High` 1400 · `Step` 1400 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 1 · `PointerColor` Primary · `RingColor` Primary · `Weight` -80 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Normal · `Corner` 300 |
| Limit | `LimitAt` 820 · `LimitColor` Warning · `LimitMark` 4 |
| Limit | `LimitAt, 1` 970 · `LimitColor, 1` Warning · `LimitMark, 1` 4 |
| Zone | `ZoneFrom` 310 · `ZoneTo` 800 · `ZoneColor` Normal |

## ga_trq1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` trq1 · `Label` „TRQ⏎FT-LB“ · `Low` 0 · `High` 1600 · `Step` 1600 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 1 · `PointerColor` Primary · `RingColor` Primary · `Weight` -80 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Normal · `Corner` 300 |
| Limit | `LimitAt` 1320 · `LimitColor` Warning · `LimitMark` 4 |
| Limit | `LimitAt, 1` 1490 · `LimitColor, 1` Warning · `LimitMark, 1` 4 |
| Zone | `ZoneFrom` 20 · `ZoneTo` 1290 · `ZoneColor` Normal |

## ga_trq2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` trq2 · `Label` „TRQ⏎FT-LB“ · `Low` 0 · `High` 1600 · `Step` 1600 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 1 · `PointerColor` Primary · `RingColor` Primary · `Weight` -80 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Normal · `Corner` 300 |
| Limit | `LimitAt` 1320 · `LimitColor` Warning · `LimitMark` 4 |
| Limit | `LimitAt, 1` 1490 · `LimitColor, 1` Warning · `LimitMark, 1` 4 |
| Zone | `ZoneFrom` 20 · `ZoneTo` 1290 · `ZoneColor` Normal |

## ga_prop1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` prop · `Label` „~Prop⏎RPM“ · `Low` 0 · `High` 2500 · `Step` 2500 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 1 · `PointerColor` Primary · `RingColor` Primary · `Weight` -80 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Normal · `Corner` 300 |
| Limit | `LimitAt` 2230 · `LimitColor` Warning · `LimitMark` 4 |
| Limit | `LimitAt, 1` 2410 · `LimitColor, 1` Warning · `LimitMark, 1` 4 |
| Zone | `ZoneFrom` 1120 · `ZoneTo` 2190 · `ZoneColor` Normal |

## ga_prop2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` prop2 · `Label` „~Prop⏎RPM“ · `Low` 0 · `High` 2500 · `Step` 2500 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 1 · `PointerColor` Primary · `RingColor` Primary · `Weight` -80 |
| Digits | `Readout` 1 · `Decimals` 0 · `Framed` 1 · `ValueColor` Normal · `Corner` 300 |
| Limit | `LimitAt` 2230 · `LimitColor` Warning · `LimitMark` 4 |
| Limit | `LimitAt, 1` 2410 · `LimitColor, 1` Warning · `LimitMark, 1` 4 |
| Zone | `ZoneFrom` 1120 · `ZoneTo` 2190 · `ZoneColor` Normal |

## ga_ng1

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` rpm1 · `Label` „NG⏎%“ · `Low` 0 · `High` 108 · `Step` 108 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 1 · `PointerColor` Primary · `RingColor` Primary · `Weight` -80 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 1 · `ValueColor` Normal · `Corner` 300 |
| Limit | `LimitAt` 101 · `LimitColor` Warning · `LimitMark` 4 |
| Zone | `ZoneFrom` 58 · `ZoneTo` 99 · `ZoneColor` Normal |

## ga_ng2

| Teil | Eigenschaften |
| --- | --- |
| Gauge | `Signal` rpm2 · `Label` „NG⏎%“ · `Low` 0 · `High` 108 · `Step` 108 · `Numerals` 0 · `Unit` 1 · `Wedge` 0 · `Arrow` 1 · `Filled` 1 · `PointerColor` Primary · `RingColor` Primary · `Weight` -80 |
| Digits | `Readout` 1 · `Decimals` 1 · `Framed` 1 · `ValueColor` Normal · `Corner` 300 |
| Limit | `LimitAt` 101 · `LimitColor` Warning · `LimitMark` 4 |
| Zone | `ZoneFrom` 58 · `ZoneTo` 99 · `ZoneColor` Normal |

## ga_flow

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Background · `ShownBelow` 0 · `Corner` 120 |
| Strip | `Signal` pph1 · `Signal, 1` pph2 · `Label` „~Fuel Flow PPH“ · `Text` „“ · `Low` 0 · `High` 600 · `Step` 100 · `Readout` 1 · `Decimals` 0 · `ValueColor` Primary · `PointerColor` Primary · `Weight` 250 |

## ga_oil_p

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Background · `ShownBelow` 0 · `Corner` 120 |
| Strip | `Signal` oil_p1 · `Signal, 1` oil_p2 · `Label` „~Oil PSI“ · `Text` „“ · `Low` 0 · `High` 200 · `Step` 0 · `Readout` 1 · `Decimals` 0 · `ValueColor` Normal · `PointerColor` Primary · `Weight` 250 |
| Limit | `LimitAt` 40 · `LimitColor` Warning |
| Limit | `LimitAt, 1` 180 · `LimitColor, 1` Warning |
| Zone | `ZoneFrom` 40 · `ZoneTo` 80 · `ZoneColor` Caution |
| Zone | `ZoneFrom, 1` 80 · `ZoneTo, 1` 175 · `ZoneColor, 1` Normal |

## ga_oil_t

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Background · `ShownBelow` 0 · `Corner` 120 |
| Strip | `Signal` oil_t1 · `Signal, 1` oil_t2 · `Label` „~Oil ^C“ · `Text` „C“ · `Low` 0 · `High` 125 · `Step` 0 · `Readout` 1 · `Decimals` 0 · `ValueColor` Normal · `PointerColor` Primary · `Weight` 250 |
| Limit | `LimitAt` 110 · `LimitColor` Warning |
| Zone | `ZoneFrom` 30 · `ZoneTo` 108 · `ZoneColor` Normal |

## ga_sync

| Teil | Eigenschaften |
| --- | --- |
| Shape | `Filled` 1 · `FillColor` Background · `Lined` 1 · `Color` Secondary · `Size` 1 · `Angle` 0 |
| Scale | `Motion` 0 · `Low` 0 · `High` 100 |
| Shape | `Filled, 1` 1 · `FillColor, 1` Primary · `Lined, 1` 0 · `Color, 1` Primary · `Size, 1` 1 · `Dashed` 0 · `Closed` 1 · `Smooth` 0 · `Head` 0 · `Angle, 1` 0 |
| Scale | `Signal, 1` sync · `Motion, 1` 3 · `Low, 1` -360 · `High, 1` 360 |
| Shape | `Filled, 2` 1 · `FillColor, 2` Primary · `Lined, 2` 0 · `Color, 2` Primary · `Size, 2` 1 · `Dashed, 1` 0 · `Closed, 1` 1 · `Smooth, 1` 0 · `Head, 1` 0 · `Angle, 2` 90 |
| Scale | `Signal, 2` sync · `Motion, 2` 3 · `Low, 2` -360 · `High, 2` 360 |
| Shape | `Filled, 3` 1 · `FillColor, 3` Primary · `Lined, 3` 0 · `Color, 3` Primary · `Size, 3` 1 · `Dashed, 2` 0 · `Closed, 2` 1 · `Smooth, 2` 0 · `Head, 2` 0 · `Angle, 3` 180 |
| Scale | `Signal, 3` sync · `Motion, 3` 3 · `Low, 3` -360 · `High, 3` 360 |
| Shape | `Filled, 4` 1 · `FillColor, 4` Primary · `Lined, 4` 0 · `Color, 4` Primary · `Size, 4` 1 · `Dashed, 3` 0 · `Closed, 3` 1 · `Smooth, 3` 0 · `Head, 3` 0 · `Angle, 4` 270 |
| Scale | `Signal, 4` sync · `Motion, 4` 3 · `Low, 4` -360 · `High, 4` 360 |

## ga_sat

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Background · `ShownBelow` 0 · `Corner` 300 |
| Box | `Text` „“ · `Framed` 1 · `Color, 1` Secondary · `ShownBelow, 1` 0 · `Corner, 1` 300 |
| Caption | `Text, 1` „SAT“ · `Color, 2` Label · `Align` 0 · `Size` 0.8 · `ShownBelow, 2` 0 |
| Number | `Signal` sat · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 3` Primary · `Align, 1` 2 · `Size, 1` 1 |
| Caption | `Text, 2` „^C“ · `Color, 4` Primary · `Align, 2` 0 · `Size, 2` 0.72 · `ShownBelow, 3` 0 |

## ga_oat

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Background · `ShownBelow` 0 · `Corner` 300 |
| Box | `Text` „“ · `Framed` 1 · `Color, 1` Secondary · `ShownBelow, 1` 0 · `Corner, 1` 300 |
| Caption | `Text, 1` „OAT“ · `Color, 2` Label · `Align` 0 · `Size` 0.8 · `ShownBelow, 2` 0 |
| Number | `Signal` tat · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 3` Primary · `Align, 1` 2 · `Size, 1` 1 |
| Caption | `Text, 2` „^C“ · `Color, 4` Primary · `Align, 2` 0 · `Size, 2` 0.72 · `ShownBelow, 3` 0 |

## ga_shp1

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Background · `ShownBelow` 0 · `Corner` 300 |
| Box | `Text` „“ · `Framed` 1 · `Color, 1` Secondary · `ShownBelow, 1` 0 · `Corner, 1` 300 |
| Caption | `Text, 1` „SHP“ · `Color, 2` Label · `Align` 0 · `Size` 0.8 · `ShownBelow, 2` 0 |
| Number | `Signal` shp1 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 3` Primary · `Align, 1` 2 · `Size, 1` 1 |

## ga_shp2

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Background · `ShownBelow` 0 · `Corner` 300 |
| Box | `Text` „“ · `Framed` 1 · `Color, 1` Secondary · `ShownBelow, 1` 0 · `Corner, 1` 300 |
| Caption | `Text, 1` „SHP“ · `Color, 2` Label · `Align` 0 · `Size` 0.8 · `ShownBelow, 2` 0 |
| Number | `Signal` shp2 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 3` Primary · `Align, 1` 2 · `Size, 1` 1 |

## ga_pwr1

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Background · `ShownBelow` 0 · `Corner` 300 |
| Box | `Text` „“ · `Framed` 1 · `Color, 1` Secondary · `ShownBelow, 1` 0 · `Corner, 1` 300 |
| Caption | `Text, 1` „%PWR“ · `Color, 2` Label · `Align` 0 · `Size` 0.8 · `ShownBelow, 2` 0 |
| Number | `Signal` power1 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 3` Primary · `Align, 1` 2 · `Size, 1` 1 |

## ga_pwr2

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Background · `ShownBelow` 0 · `Corner` 300 |
| Box | `Text` „“ · `Framed` 1 · `Color, 1` Secondary · `ShownBelow, 1` 0 · `Corner, 1` 300 |
| Caption | `Text, 1` „%PWR“ · `Color, 2` Label · `Align` 0 · `Size` 0.8 · `ShownBelow, 2` 0 |
| Number | `Signal` power2 · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 3` Primary · `Align, 1` 2 · `Size, 1` 1 |

## ga_ign

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Background · `ShownBelow` 0 · `Corner` 250 |
| Caption | `Text` „IGN“ · `Color, 1` Shade · `Align` 1 · `Size` 1 · `ShownBelow, 1` 0 |
| Tile | `Text, 1` „IGN“ · `Color, 2` Advisory · `Flag, 2` Schalter · `ShownBelow, 2` 0 · `Corner, 1` 250 |

## ga_beta

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Background · `ShownBelow` 0 · `Corner` 250 |
| Caption | `Text` „BETA“ · `Color, 1` Shade · `Align` 1 · `Size` 1 · `ShownBelow, 1` 0 |
| Tile | `Text, 1` „BETA“ · `Color, 2` Advisory · `Flag, 2` Schalter · `ShownBelow, 2` 0 · `Corner, 1` 250 |

## ga_start

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Background · `ShownBelow` 0 · `Corner` 250 |
| Caption | `Text` „START“ · `Color, 1` Shade · `Align` 1 · `Size` 1 · `ShownBelow, 1` 0 |
| Tile | `Text, 1` „START“ · `Color, 2` Advisory · `Flag, 2` Schalter · `ShownBelow, 2` 0 · `Corner, 1` 250 |

## ga_timer

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Background · `ShownBelow` 0 · `Corner` 250 |
| Caption | `Text` „--:--“ · `Color, 1` Shade · `Align` 1 · `Size` 1 · `ShownBelow, 1` 0 |

## ga_power

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Background · `ShownBelow` 0 · `Corner` 100 |
| Caption | `Text` „1 ALT 2“ · `Color, 1` Label · `Align` 1 · `Size` 1 · `ShownBelow, 1` 0 |
| Number | `Signal` amps · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 2` Primary · `Align, 1` 2 · `Size, 1` 1 |
| Caption | `Text, 1` „A“ · `Color, 3` Primary · `Align, 2` 0 · `Size, 2` 0.72 · `ShownBelow, 2` 0 |
| Number | `Signal, 1` amps2 · `Decimals, 1` 0 · `Plus, 1` 0 · `Below, 1` 0 · `Color, 4` Primary · `Align, 3` 2 · `Size, 3` 1 |
| Caption | `Text, 2` „A“ · `Color, 5` Primary · `Align, 4` 0 · `Size, 4` 0.72 · `ShownBelow, 3` 0 |
| Line | `Weight` 1 · `Color, 6` Shade · `ShownBelow, 4` 0 |
| Caption | `Text, 3` „BUS“ · `Color, 7` Label · `Align, 5` 1 · `Size, 5` 1 · `ShownBelow, 5` 0 |
| Number | `Signal, 2` volts · `Decimals, 2` 1 · `Plus, 2` 0 · `Below, 2` 0 · `Color, 8` Primary · `Align, 6` 2 · `Size, 6` 1 |
| Caption | `Text, 4` „V“ · `Color, 9` Primary · `Align, 7` 0 · `Size, 7` 0.72 · `ShownBelow, 6` 0 |

## ga_used

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Key · `ShownBelow` 0 · `Corner` 80 |
| Box | `Text` „“ · `Framed` 1 · `Color, 1` Key · `ShownBelow, 1` 0 · `Corner, 1` 80 |
| Caption | `Text, 1` „~Fuel Used“ · `Color, 2` Label · `Align` 1 · `Size` 1 · `ShownBelow, 2` 0 |
| Number | `Signal` gal_used · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 3` Primary · `Align, 1` 2 · `Size, 1` 1.5 |
| Caption | `Text, 2` „GAL“ · `Color, 4` Primary · `Align, 2` 0 · `Size, 2` 1 · `ShownBelow, 3` 0 |

## ga_left

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Key · `ShownBelow` 0 · `Corner` 80 |
| Box | `Text` „“ · `Framed` 1 · `Color, 1` Key · `ShownBelow, 1` 0 · `Corner, 1` 80 |
| Caption | `Text, 1` „~EST Fuel“ · `Color, 2` Label · `Align` 1 · `Size` 1 · `ShownBelow, 2` 0 |
| Caption | `Text, 2` „~Remaining“ · `Color, 3` Label · `Align, 1` 1 · `Size, 1` 1 · `ShownBelow, 3` 0 |
| Number | `Signal` gal_left · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 4` Primary · `Align, 2` 2 · `Size, 2` 1.5 |
| Caption | `Text, 3` „GAL“ · `Color, 5` Primary · `Align, 3` 0 · `Size, 3` 1 · `ShownBelow, 4` 0 |

## ga_range

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Key · `ShownBelow` 0 · `Corner` 80 |
| Box | `Text` „“ · `Framed` 1 · `Color, 1` Key · `ShownBelow, 1` 0 · `Corner, 1` 80 |
| Caption | `Text, 1` „~Range“ · `Color, 2` Label · `Align` 1 · `Size` 1 · `ShownBelow, 2` 0 |
| Number | `Signal` range_nm · `Decimals` 0 · `Plus` 0 · `Below` 0 · `Color, 3` Primary · `Align, 1` 2 · `Size, 1` 1.5 |
| Caption | `Text, 2` „NM“ · `Color, 4` Primary · `Align, 2` 0 · `Size, 2` 1 · `ShownBelow, 3` 0 |

## ga_menu

| Teil | Eigenschaften |
| --- | --- |
| Keys | `Items` 1 · `Lamps` 0 · `Corner` 150 |
| Key | `Text` „“ · `Value` 0 · `Color` Background |
| Area | `Color, 1` Advisory · `ShownBelow` 0 · `Corner, 1` 60 |
| Caption | `Text, 1` „~Menu“ · `Color, 2` Primary · `Align` 1 · `Size` 1 · `ShownBelow, 1` 0 |
| Line | `Weight` 2 · `Color, 3` OnAlert · `ShownBelow, 2` 0 |
| Line | `Weight, 1` 2 · `Color, 4` OnAlert · `ShownBelow, 3` 0 |
| Line | `Weight, 2` 2 · `Color, 5` OnAlert · `ShownBelow, 4` 0 |
| Area | `Color, 6` OnAlert · `ShownBelow, 5` 0 · `Corner, 2` 0 |
| Area | `Color, 7` OnAlert · `ShownBelow, 6` 0 · `Corner, 3` 0 |
| Area | `Color, 8` OnAlert · `ShownBelow, 7` 0 · `Corner, 4` 0 |

## ga_metal

| Teil | Eigenschaften |
| --- | --- |
| Area | `Color` Shade · `ShownBelow` 0 · `Corner` 0 |

