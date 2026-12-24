# Parts

## Electronics

| Part | Notes |
| --- | --- |
| PTT T65 phone | Built with a 1973 "de Luxe". Check the wire colours on yours. |
| Waveshare ESP32-S3-Touch-AMOLED-1.75 | Round, 466 × 466, CO5300 display and CST9217 touch |
| Grandstream HT801 V2 with its own power supply | Turns the phone into a SIP phone. Tested with firmware 1.0.9.3 |
| 5 V supply, at least 1 A | For the display only. A USB-A charger with a cut cable will do. |
| Fuse, 1 A resettable, in the +5 V wire | For a supply of 2 A or more. A 1 A charger can do without. |
| 4-core phone cable with an RJ11 (6P4C) plug | Or one plug and two junction boxes, see [wiring](wiring.md) |
| 2 junction boxes with 4 screw terminals | One at the HT801, one at the phone |
| 4-pole PTT wall socket | All four contacts are used |
| Two short wires with spade lugs, about 0.5 mm² | Bridges in the phone. The wires of the old dial are fine. |
| 2-pin 2.54 mm plug with thin wires | From the cord to the display header |
| Heat-shrink, small cable tie | Insulation and strain relief |
| Plastic sheet, 0.5–1 mm | Insulation between the T65 circuit board and the back of the display |

You also need Home Assistant with VoIP Stack, and a SIP trunk to call outside numbers.

## Mechanical

| Part | Amount | Size |
| --- | --- | --- |
| Printed ring | 1 | `cad/ring_tilted.3mf` |
| Printed holder | 1 | `cad/holder.3mf` |
| Heat-set inserts in the ring | 5 | M3×4×5 (4 mm long, 5 mm wide) |
| Display to holder | 3 | M2x6 (M2x5 also fits). Not longer. |
| Holder to ring | 3 | M3x6. M3x8 turned out to be too long. |
| Phone bracket to ring | 2 | M3x8 with washer. If it bottoms out, use M3x6. |

## Tools

Screwdrivers, multimeter, soldering iron with an insert tip, wire stripper, RJ11 crimping tool, 3D printer.
