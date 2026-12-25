# How to build it

Work in this order. Each part can be tested before you start the next, and you only open the phone in step 5.

1. [Connect the untouched phone](#1-connect-the-untouched-phone)
2. [Set up VoIP Stack](#2-set-up-voip-stack)
3. [Add the Home Assistant automations](#3-add-the-home-assistant-automations)
4. [Flash the display](#4-flash-the-display)
5. [Rebuild the phone](#5-rebuild-the-phone)
6. [Print and assemble the ring](#6-print-and-assemble-the-ring)
7. [Connect 5 V and close the phone](#7-connect-5-v-and-close-the-phone)

You need the [parts](parts.md), a running Home Assistant and a computer with
[ESPHome](https://esphome.io) 2026.12 or newer.

## 1. Connect the untouched phone

Test the old phone first, so you know that every later problem is new.

1. Install [VoIP Stack](https://github.com/n-IA-hane/esphome-intercom) in Home Assistant and follow its
   instructions. This project uses v2026.12.2.
2. Add a SIP account named **T65**. This gives you `sensor.t65_call_state`. Allow it to call external numbers.
3. Connect the T65 to the PHONE port of the HT801 and the HT801 to your network.
4. Open the web page of the HT801. It uses `https` with its own certificate, so the browser shows a warning.
5. Go to **Port Settings → FXS PORT** and fill in:

   | Setting | Value |
   | --- | --- |
   | SIP server | address of Home Assistant, port 5060 |
   | SIP user ID and password | those of the T65 account |
   | Ring frequency | 25 Hz |
   | Pulse dialing | off: the dial goes away |
   | Off Hook Auto Dial | leave empty for now |

6. Press **Save** and then **Apply**. Save alone changes nothing.

**Test:** call the T65 from another phone in VoIP Stack. The bell rings and you hear each other.

> [!TIP]
> After a wrong password the HT801 can wait 20 minutes before it tries again. Restart it instead of waiting.

If the bell stays silent, see the 3–4 bridge in [wiring](wiring.md#inside-the-phone).

## 2. Set up VoIP Stack

| Add | Name | For |
| --- | --- | --- |
| Automation contact, extension 200 | `Kid picks` | the HT801 calls this when the handset is lifted |
| SIP account, no phone | `Photo screen` | the display reads the phonebook with it; unknown callers end up here |
| Contacts | everyone the child may call | the faces on the display, 12 at most |
| Trunk | your SIP provider | outside numbers |

- Give contacts a photo in **Contacts** in the sidebar. Only contacts with the label *Manual* can have one.
- The order on the display is the order of the phonebook.
- Set **Off Hook Auto Dial** on the HT801 to `200`, then **Save** and **Apply**.

## 3. Add the Home Assistant automations

1. Copy [`t65_photo_phone.yaml`](../home-assistant/t65_photo_phone.yaml) to `/config/packages/`. The top of the file
   explains how to turn on packages.
2. Change the names if you used other ones in step 2.
3. Check the configuration, restart Home Assistant and set *Kid phone pick time* to 120 seconds.

**Test without the display:** lift the handset. `input_boolean.kid_phone_handset_up` turns on. Now run
`script.kid_phone_pick` with the name of a contact. The phone calls that contact.

The package also refuses callers that are not in the phonebook. The optional
[`intercom.yaml`](../home-assistant/intercom.yaml) adds a tile that plays a spoken message on your speakers.

## 4. Flash the display

1. In `firmware/`, copy `secrets.example.yaml` to `secrets.yaml` and fill it in.
2. In `t65-photo-phone.yaml`, set `ha_host` and `phonebook_username`. Check the path under `font:`; it has to exist on
   your computer.
3. Connect the display with USB-C and flash it:

   ```bash
   esphome run t65-photo-phone.yaml
   ```

4. Add the device in Home Assistant under **Settings → Devices & services**. In its ESPHome options, allow the device to
   perform Home Assistant actions; the display needs this to send its event.

**Test:** lift the handset. The faces appear. Swipe, tap one, and the call starts.

| What you see | Meaning |
| --- | --- |
| Faces with a green button | pick someone |
| Photo with an orange ring | calling |
| Photo with a blinking blue ring | incoming call |
| Photo with a green ring and a time | in a call |
| Black | handset down, or nothing picked for too long |

Later updates go over Wi-Fi: `esphome run t65-photo-phone.yaml --device <IP address>`.

### Good to know

- **The picture is rotated on purpose.** The display is mounted a quarter turn clockwise. The seam between two draw strips
  then runs vertically, where it is hard to see while swiping.
- **`data_rate: 80MHz`** makes swiping smooth. The default of 10 MHz is far too slow for a full screen.
- **`buffer_size: 25%`** is faster than 100%: about 24 against 34 ms per frame. Use 100% if you turn on the audio code.
- **Keep the logger at INFO.** At DEBUG, the whole phonebook with phone numbers ends up in the log.
- **The `#AUDIO#` lines** are an earlier version that used the speaker and microphones of the board itself. They are
  kept for people who want that. They have not been tested together with the photo component.

## 5. Rebuild the phone

> [!WARNING]
> Unplug the phone and the 5 V supply first. Take a photo before every step.

### Open it

| | |
| --- | --- |
| ![Original phone](images/01-original-phone.jpg) The phone before the work. | ![Type plate](images/02-type-plate.jpg) The type plate in the base. |
| ![Terminals](images/03-terminals-original.jpg) Under the cover in the base: terminals 1 to 12. | ![Cover off](images/04-cover-off.jpg) The green cover comes off. |

### Remove the dial

1. Lift the bracket with the dial off the base.
2. Unscrew the blue, yellow and red wires from **Bl**, **Gl** and **Rd**. No soldering needed.
3. Loosen the two screws that hold the dial in the bracket. **Keep the bracket**; the ring goes in there.

| | |
| --- | --- |
| ![Dial lifted](images/06-dial-lifted.jpg) The dial hangs on three wires. | ![Unscrewing](images/07-unscrew-dial-wires.jpg) Unscrew them from the circuit board. |
| ![Bracket screw](images/09-bracket-screw.jpg) One of the two screws. | ![Empty bracket](images/10-empty-bracket.jpg) The empty bracket with its two lugs. |

4. Put a bridge between **Gl** and **Rd**. Bl and Gn stay empty. Without this bridge the line is interrupted.

![White bridge between Gl and Rd](images/11-dial-bridge.jpg)

### Free two wires for the display

The cord has four wires and the HT801 needs only two. The other two will carry 5 V.

1. Take **green** off terminal 2 and **yellow** off terminal 4.
2. Put a bridge between terminals **3** and **4**. Blue stays on 3.
3. Drill a small hole in the base and feed yellow and green up into the phone. Fix them there with a cable tie or hot glue.
4. Insulate both ends separately.

| | | |
| --- | --- | --- |
| ![Terminal 2](images/12-terminal-2-green.jpg) Terminal 2: green goes. | ![Terminal 4](images/13-terminal-4-yellow.jpg) Terminal 4: yellow goes. | ![Wires through the base](images/14-5v-wires-through-base.jpg) Both wires through the hole. |

### Change the plug

The plug gets one wire per contact: red on **a**, blue on **b**, green on **⏚**, yellow on **EB**.

![Original plug, with yellow and blue together on b](images/15-plug-original.jpg)

This photo shows the plug **before** the change. Yellow and blue share contact b, and EB is empty. Move yellow to EB.
If you leave it there, the phone line ends up on the display and destroys it.

**Test, still without 5 V:** connect the phone. It rings and you can make a call.

## 6. Print and assemble the ring

Print the parts as described in [3D parts](../cad/README.md).

| | |
| --- | --- |
| ![Gauge](images/21-collar-gauge.jpg) The collar gauge in the cover. | ![Holder](images/23-holder.jpg) The holder. |

1. Remove threads from the holes. Melt the five inserts into the back of the ring, flush with the surface: 210–230 °C for
   PLA, 230–250 °C for PETG. Practise on a failed print first.
2. Screw the holder to the back of the ring with three M3x6. It fits in one position only.
3. Pass the wires for the display through the opening at the pins.
4. Lay the display into the ring from the front. The two flex cables go into the two cut-outs, at the side of the pins and at the side of the
   white connectors. **If it does not lie flat, stop. Do not pull it down with the screws.**
5. Fasten the display from behind with three M2x6, finger-tight.
6. Fix the wires with a cable tie through the two slots.
7. Put everything into the collar of the bracket. The dimples belong on the left and the smooth part on the right.
   Turn the ring until the inserts line up with the lugs, then fasten it with two M3x8 with washers.

![Back of the display board, with the pin header at the bottom](images/20-board-back.jpg)

| | |
| --- | --- |
| ![Above the bells](images/25-display-above-bells.jpg) The display above the bells and the circuit board. | ![In the cover](images/24-ring-in-cover.jpg) A test fit in the cover of the brown phone. |

## 7. Connect 5 V and close the phone

> **Not working yet (25 December 2026).** In our phone the display did not start on VBUS and GND of the header,
> although 5.12 V was measured there. The same board starts on USB-C. After this test it also shows two white lines
> on the screen. The cause of both is unknown. See [wiring](wiring.md#display). Do not copy this step yet.

1. Wire the junction boxes and the socket as in [wiring](wiring.md).
2. Do the four [checks](wiring.md#checks-before-connecting-the-display). Connect the display only when you measure +5 V.
3. Put the plastic sheet between the circuit board and the display. Keep the wires clear of the hook, bells and clapper.
4. Close the phone and make one call in each direction.
5. Leave the display on for an hour. The cover may get warm to the touch, not hot.

## Problems

| Problem | Look at |
| --- | --- |
| Bell does not ring, calls work | bridge 3–4 |
| No sound in the handset and no connection | bridge Gl–Rd, and red and blue in the plug |
| Handset up, display stays black | does `input_boolean.kid_phone_handset_up` turn on? If not: Off Hook Auto Dial |
| Tapping a face does nothing | is the device allowed to perform Home Assistant actions? |
| Letters instead of photos | photo in Contacts, `ha_host`, and the password of *Photo screen* |
| Display restarts by itself | voltage at the header; at least 4.2 V |
| HT801 does not register | press Apply, check the password, restart the HT801 |
