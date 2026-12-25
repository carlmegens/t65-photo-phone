# T65 photo phone

An old Dutch rotary phone (PTT T65) that a small child can use alone. The dial is replaced by a round
touch screen with faces. Lift the handset, swipe to a face, tap it, and the phone calls that person.
Incoming calls ring the original bell and show the caller's photo.

![The same green T65 before and after: first with its rotary dial, then with a round display showing a face and a green call button](docs/images/before-after.jpg)

*Before and after. The picture on the display is a mock-up with a stock photo from Pexels.*

**Start here: [the complete how-to](docs/how-to.md).**

Only want to print the ring and holder? They are also
[on Printables](https://www.printables.com/model/1977767-ptt-t65-rotary-phone-ring-for-a-round-175-touch-sc).

## How it works

![The handset is connected through the HT801 to Home Assistant, which calls phone numbers through a SIP trunk. The display tells Home Assistant over Wi-Fi who to call.](docs/images/overview.png)

The display only picks a contact. The sound goes through the original handset.

1. Handset up: the HT801 calls the extension "Kid picks". Home Assistant turns the display on.
2. The child taps a face. The display tells Home Assistant which contact that is.
3. Home Assistant forwards the waiting call to that contact.
4. Handset down: the display turns black.

New contacts and photos come from Home Assistant. They appear on the display without reflashing.

## What is in here

| Folder | Contents |
| --- | --- |
| [`docs/`](docs/how-to.md) | How-to, [parts list](docs/parts.md) and [wiring](docs/wiring.md) |
| [`firmware/`](firmware/) | ESPHome configuration and components for the display |
| [`home-assistant/`](home-assistant/) | Helpers, script and automations |
| [`cad/`](cad/README.md) | 3D models (STEP and 3MF), source script and print settings |

## Status (25 December 2026)

| Part | Status |
| --- | --- |
| Calling in and out with the T65, picking on the display | Works |
| Contact photos from Home Assistant | Works |
| Bell with the 3–4 bridge | Works on the brown test phone |
| Firmware in this repo | Compiles; it is a cleaned-up version of the running one and has not been flashed itself |
| Current ring, with room for both flex cables | Printed, and the display sits in it in the green phone |
| Heat-set inserts and final screwing | Works in the green phone, with the sizes in the [parts list](docs/parts.md#mechanical) |
| 5 V through the original cord | **Not working yet**: 5.12 V at the header, but the display does not start. See [wiring](docs/wiring.md#display) |
| "Whole house" intercom tile | Built, not tried with a real recording |

## Credits

Calls run on [VoIP Stack](https://github.com/n-IA-hane/esphome-intercom) by n-IA-hane. `phone_client`,
`ldap_protocol.*` and `photo_http.h` in `firmware/components/` are unmodified files from that project's
v2026.12.2 release, under the MIT licence in
[`LICENSE-n-IA-hane`](firmware/components/LICENSE-n-IA-hane).

The rest of this repository, including the 3D models and the documentation, is under the [MIT licence](LICENSE).
The face in the before-and-after picture is a stock photo under the [Pexels licence](https://www.pexels.com/license/).
