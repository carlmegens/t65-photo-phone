# 3D parts

A low ring with ten dimples, like the finger holes of the old dial, and a holder for the display behind it.
They bolt to the original dial bracket, so the phone itself stays unchanged on the outside.

![Exploded view](../docs/images/exploded-view.jpg)

| File | What |
| --- | --- |
| `ring_tilted.3mf` | **Print this ring.** Tilted 60° with break-away fins. |
| `ring_tilted_small.3mf` | The same ring with fewer triangles: 7 MB instead of 18 MB, at most about 0.01 mm different. Not printed itself yet. |
| `holder.3mf` | **Print this holder.** |
| `ring.3mf`, `ring.step`, `holder.step` | The bare parts, to print flat or to edit |
| `collar_gauge.*` | Quick test ring: does it fit the collar and the hole in your phone? |
| `glass_gauge.*` | Quick test ring: does the glass of your display fit? |
| `t65_ring.py` | Source of the ring, holder and glass gauge |
| `tilt_ring.py` | Turns `ring.3mf` into `ring_tilted.3mf` |
| `orca-settings/` | OrcaSlicer settings, made for an Elegoo Neptune 4 Pro with OpenNept4une |

Print the gauges first. They take little time and catch a phone or display that is slightly different.

## Print settings

| | Ring (tilted) | Holder |
| --- | --- | --- |
| Position | as in the file; do not auto-orient or arrange | floor of the cup on the bed |
| Layer height | 0.1 mm | 0.2 mm |
| Walls, infill | 4 walls, 25% | 4 walls, 25% |
| Support | the fins in the file | none |
| Time | about 5 hours, 31 g | – |

- **PLA for the ring:** 205 °C. **Matte PLA:** 215 °C, first layer 220 °C, for a better bond between layers. Bed 60 °C.
- Retraction 0.4 mm, extra length on restart 0.01 mm, Z-hop 0.4 mm set to *Normal*. With *Auto* the nozzle scraped over the dimples.
- Holder: set *Bridge counterbore holes* to *Partially bridged* for cleaner screw holes.
- Use PETG if the phone stands in full sun.

The settings files:

| Print | Files |
| --- | --- |
| Tilted, matte PLA | `process_ring_tilted`, `filament_ring_tilted_matte_pla`, `machine_ring` |
| Flat, normal PLA | `process_ring_flat`, `filament_ring_flat_pla`, `machine_ring` |

They contain start and stop G-code for that printer. On another printer, copy only the values you need.

**Why tilted?** Printed flat, the shallow dome shows steps and the dimples get small pits. No setting really fixed that.

| Flat | Tilted, printing | Tilted |
| --- | --- | --- |
| ![Flat print](../docs/images/27-ring-flat-result.jpg) | ![Tilted print in progress](../docs/images/22-ring-printing-tilted.jpg) | ![Tilted print](../docs/images/26-ring-tilted-result.jpg) |

After printing, break off the fins, flatten the small dots on the back and clean the inside of the hole so the glass fits.

## Change the design

All sizes are at the top of `t65_ring.py`. It writes a script for SolidCraft, which makes the model:

```bash
python3 t65_ring.py ring koepel usb-boven verzonken > ring.json
solidcraft run ring.json --out ring.step
solidcraft run ring.json --out ring.3mf --chord 0.001
python3 tilt_ring.py
```

Use `houder` instead of `ring` for the holder and `pasrand` for the glass gauge. `tilt_ring.py` needs numpy.
A newly made `ring.3mf` lacks the variable layer heights that were added in the slicer for flat printing.

The script uses Dutch names. The most important ones:

| Dutch | English |
| --- | --- |
| ring / houder / pasrand | ring / holder / glass gauge |
| koepel / verzonken | domed / display set into the ring |
| kraag / oor | collar / lug of the dial bracket |
| kuil | dimple |
| bus / zuil / oog | insert or standoff / post / screw eye |
| glas / spel | glass / clearance |
| binnen (BI) / buiten (BU) | inner / outer diameter |
| `FLEX_HOEKEN`, `FLEX_BOOG` | position and width of the cut-outs for the two flex cables |
