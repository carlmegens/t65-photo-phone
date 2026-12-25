# Wiring

One cable carries both the phone line and 5 V for the display.

> [!WARNING]
> The phone line carries about 48 V DC, and more while ringing. It gives an unpleasant shock and destroys
> the display if it reaches the 5 V wires. Unplug the HT801 and the 5 V supply before touching anything.

![Wiring diagram](images/wiring.png)

## Socket and cable

| Function | Junction box position | Flat cable | T65 plug | T65 cord |
| --- | --- | --- | --- | --- |
| Line | top left | green | a | red |
| Line | top right | red | b | blue |
| GND of the 5 V | bottom left | black | ⏚ | green |
| +5 V | bottom right | yellow | EB | yellow |

**Green has two meanings.** In the flat cable it is the phone line. In the T65 cord it is GND of the 5 V.

Label the socket. A normal phone does not belong in it, and this phone does not belong in a normal socket.

## Inside the phone

| Terminal | Before (this phone) | After |
| --- | --- | --- |
| 1 | red | red |
| 2 | green | empty |
| 3 | blue | blue, plus the bridge to 4 |
| 4 | yellow | only the bridge to 3 |
| 5–12 | – | unchanged |

- **Bridge 3–4** makes the bell ring. Many plugs or sockets have this link between blue and yellow. It has to
  move into the phone, because yellow now carries 5 V.
- **Yellow and green** go straight from the cord to the display. Do not park them on a free terminal:
  2, 5 and 6 are connected to the line inside the phone.
- **Bridge Gl–Rd** on the circuit board replaces the dial. Bl and Gn stay empty.

## Display

> **Not working yet (25 December 2026).** In our phone the display did not start on VBUS and GND of the header,
> although 5.12 V was measured there. The same board starts on USB-C. After this test it also shows two white lines
> on the screen. The cause of both is unknown. Do not copy this part yet.

| Cord | Display header |
| --- | --- |
| yellow | VBUS |
| green | GND |

GND sits between VBUS and 3V3. 5 V on 3V3 destroys the board, so count twice.
Never connect USB-C while VBUS is powered: assume that both are the same rail.

## Checks before connecting the display

1. **Everything unplugged, wires loose:** yellow and green show no connection to red, blue or each other.
2. **HT801 still unplugged, 5 V on:** at the wires for the display, red probe on yellow and black probe on green
   reads about **+5 V**. Minus means that the wires are swapped.
3. **Display connected and on:** at least **4.2 V** at the header. Less means too much loss in the cable.
4. **HT801 connected:** the bell rings, there is no hum in the handset and the display stays on.
