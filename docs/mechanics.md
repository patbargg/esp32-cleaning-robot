# Mechanics

[← back to README](../README.md)

- [Overview](#overview)
- [Printed parts](#printed-parts)
- [Print settings](#print-settings)
- [Test prints](#test-prints)
- [Assembly](#assembly)
- [Mounting the electronics](#mounting-the-electronics)
- [Opening the robot](#opening-the-robot)
- [Tips](#tips)

## Overview

<p align="center"><img src="images/render-exploded.png" alt="Exploded view"></p>

- **Round body, Ø 236 mm × 92.5 mm.** It fits a 256 mm print bed. Without corners it turns on the spot next to a wall without getting stuck.
- **Wheels on the centre axis.** Two TT motors lie in printed tunnels with bolt-on roofs. The robot turns around its own centre.
- **Front skid.** A low-friction dome under the front bridge. The L298N sits on the bridge above it.
- **One brush roller at the back.** It is 130 mm long and driven from both ends by two upright TT motors in "towers". The bottom of the roller throws dirt backwards over a low step into the drawer.
- **Snap-in dust drawer.** It slides out backwards on angled rails, centres itself and clicks in behind the drawer stop.
- **Battery in front of the wheel axle.** Two single 18650 holders in a pocket, held by a velcro strap. The deck with the breadboard sits on four legs above it.
- **Fixed bumper.** Protects the front of the shell. Collisions are detected by the accelerometer.
- **Shell with 4 snap latches.** It holds the HC-SR04 and the power switch.

<table>
<tr>
<td width="50%"><img src="images/render-assembly.png" alt="Assembled robot"></td>
<td width="50%"><img src="images/render-section.png" alt="Section through the robot"></td>
</tr>
<tr>
<td><img src="media/robot-open-top.jpg" alt="Robot without the shell, top view"></td>
<td><img src="media/robot-open-side.jpg" alt="Robot without the shell, side view"></td>
</tr>
</table>

## Printed parts

<p align="center"><img src="images/parts-gallery.png" alt="All printable parts"></p>

All files are in [`hardware/stl`](../hardware/stl). Every part already lies in its print orientation.

| File | Part | Size (mm) | Qty | Notes |
|---|---|---|---:|---|
| `01_chassis` | base plate with motor cradles, roller towers, drawer rails, battery pocket | 208 × 220 × 76 | 1 | biggest print |
| `02_shell` | top shell with sonar holes, switch cutout and 4 snap latches | 236 × 236 × 86 | 1 | printed upside down, print it last |
| `03_brush_roller` | roller core Ø26 with two spiral grooves and D-holes at both ends | 26 × 26 × 130 | 1 | printed upright |
| `04_dust_drawer` | drawer with snap noses and two feet | 47 × 130 × 42 | 1 | |
| `05_roller_cover` | cover over the roller and drawer, holds the charger and BMS | 94 × 134 × 9 | 1 | |
| `06_front_bridge` | bridge for the skid and the L298N | 56 × 58 × 28 | 1 | |
| `06b_front_skid` | skid plate with a dome that rests on the floor | 38 × 32 × 36 | 1 | 100 % infill |
| `06c_skid_pins` | 5 headed pins for the skid (4 + 1 spare) | 56 × 8 × 9 | 1 set | |
| `06d_l298n_standoffs` | 4 standoff extensions, 18 mm, in a frame | 44 × 44 × 21 | 1 set | lift the L298N to 23 mm so its screw terminals can be reached |
| `07_deck` | deck for the breadboard | 90 × 160 × 2 | 1 | |
| `08_bumper` | front bumper | 60 × 204 × 47 | 1 | |
| `09_small_parts` | everything small, see below | 177 × 109 × 14 | 1 set | |

**What's in `09_small_parts`:**

- 2 motor tunnel roofs, left and right (mirrored)
- 14 short pins: 8 for the roofs, 4 for the front bridge, 2 spare
- 7 long pins for the roller towers (6 + 1 spare)
- bumper clips
- 4 L298N standoffs (the `06d` extensions go on top of them)
- 2 encoder discs (optional; no encoder sensor is used yet)
- caster pins (only needed if you use a swivel caster instead of the skid)

**Optional solderless clamps** in [`hardware/stl/solderless`](../hardware/stl/solderless). They press header pins into a module's holes, so you don't have to solder them. Pin 1 is marked with a dot.

| File | Use |
|---|---|
| `10_header_pin_clamps` | one 4-pin and one 8-pin clamp (MPU6050) |
| `10b_pin_clamps_1x_2x` | 5 single and 5 double clamps, 2.54 mm pitch |
| `10c_bms_pad_wedges` | 9 wedges that press a resistor leg onto a BMS pad, in 3 strengths |

## Print settings

Tested on a Bambu Lab P2S with generic PLA.

| Setting | Value |
|---|---|
| Material | PLA |
| Layer height | 0.2 mm |
| Walls | 3 |
| Infill | 15 % gyroid (the skid 100 %) |
| Supports | **none**, the parts are designed without overhangs |
| Brim | auto for the chassis and the deck. **No brim on the shell**, it is 236 mm wide and a brim would not fit on a 256 mm bed |
| Filament | about 390 g for the whole robot |
| Print time | about 13–16 h in total. The chassis takes about 4 h and the shell is the longest print |

- **Do not rotate the parts in the slicer.** They are already oriented.
- **Roller:** it stands upright. Print it at normal speed, not faster, or it will wobble.
- **Drawer:** print it bottom down. If the snap is too tight, file the two snap noses a little.
- **Shell:** print it last, after the switch has arrived. The cutout is 26.8 × 10.8 mm. If your switch is bigger, file the opening.

## Test prints

Print these first, in [`hardware/stl/test-prints`](../hardware/stl/test-prints). They take about 2 h together and check the fits that matter before the big parts.

| File | What it checks |
|---|---|
| `00a_motor_cradle_test` | a TT motor drops into the cradle, the roof sits flat and the pins lock it so it does not move at all |
| `00c_d_shaft_hole_test` | the motor shaft goes into the D-hole tightly, without a hammer |
| `00d_roller_tower_test` | a roller motor slides into the tower, the 3 long pins lock it and the roller turns |

Measured TT motor (yellow 1:48 gearbox): gearbox 18 mm thick along the shaft, 22.3 mm wide; shaft Ø5.5 mm with flats 3.7 mm apart, 10 mm long on each side.
Other brands may differ by a millimetre, so the test prints are worth the time.

## Assembly

1. **Drive motors.** Drop each motor into its cradle from above, with the silver motor facing the front of the robot and the shaft towards the wheel. Lay the tunnel roof on top and press in 4 short pins.
   The ribbed pins are tight: push them with your thumb or flat pliers and pull them out by the head.
2. **Wheels.** Press the wheels onto the shafts from the outside, through the wheel arches.
3. **Brush roller.**
   1. Stick the brush seal strip into the two spiral grooves (about 2 × 16 cm).
   2. Put the roller between the towers. Slide the first motor into its tower from the side, with the shaft through the hole and into the roller's D-hole. The motor's mounting ear runs in a slot in the plate. Push it in until the gearbox touches the tower wall.
   3. Lock it with 3 long pins pushed horizontally through both tower walls. The **top pin** goes right above the motor and stops the brush from pushing it up. Insert it **flat side up**.
   4. Do the same on the other side. Do this before you fit the wheel on that side.
4. **Drawer.** Slide it in from the back on the angled rails until it clicks.
5. **Skid and front bridge.** Pin the skid under the bridge with the 4 headed pins from `06c` and a drop of glue. Put the bridge on the 4 pegs of the chassis and **lock it with 4 short pins** pushed through the side ears. The skid carries the front of the robot, so without these pins the bridge would lift.
6. **L298N.** Put the 4 standoffs from `09` into the bridge (drop of glue), slide the `06d` extensions onto them and push the L298N onto the extensions.
7. **Battery.** Place the two cell holders side by side in the pocket in front of the axle. Thread the velcro strap through the groove under them and close it on top.
8. **Bumper.** Slide it onto the posts with its shelves and fit the clips into the post grooves. Push it forward and put a drop of glue at each post so it doesn't rattle.
9. **Roller cover and deck.** Put the cover on the roller walls. Press the deck onto its 4 legs; the holes have crush ribs, so it stays in place and comes off with a pull. Stick the breadboard onto the deck.
10. **Charger and BMS.** Stick the USB-C charger with double-sided tape on the back of the roller cover, in the middle, socket facing back and flush with the rear edge. The BMS goes next to it.
11. **Wiring.** Wire everything as in [electronics.md](electronics.md). Six small cable-tie anchors on the chassis hold the wire bundles and the fuse holder.
12. **Shell.** Leave the switch wires about 25 cm long, so the shell can lie next to the robot while it is open. Put the shell on from above, with the rear tabs over the 2 pegs on the plate, and press down until you hear **4 clicks**.

## Mounting the electronics

| Part | Where | How |
|---|---|---|
| ESP32, MPU6050, brush MOSFETs | breadboard on the deck | pressed in |
| L298N | front bridge, 23 mm high | 4 standoffs + `06d` extensions |
| 2× 18650 holders | battery pocket in front of the axle | velcro strap |
| BMS, charger | roller cover | double-sided foam tape |
| Fuse holder | chassis | cable tie to an anchor |
| HC-SR04 | two holes in the front of the shell | wrap each "eye" with 4–6 layers of electrical tape and press it into its hole from the inside, until it is flush with the shell. Add a drop of glue if it is loose |
| Rocker switch | top of the shell | snaps into the 26.8 × 10.8 mm cutout |
| MPU6050 | flat on the breadboard | component side up; the firmware detects the gyro sign itself |

## Opening the robot

There are 4 latches: 2 at the front, between the bumper opening and the wheel arches, and 2 at the back, just behind the wheel arches.
Each one is a springy tongue at the bottom of the shell, with a hook that goes 1 mm under the plate and a thumb tab on the outside.

To open, pull the thumb tabs on one side, lift that side, and repeat on the other side.

## Tips

- **Empty the drawer** by pulling it straight back. It needs a small tug, because the snap holds it in place while the robot drives.
- **Hair on the roller.** Switch off, take off the shell and the roller cover, remove the wheel and the 3 pins on one side and slide that motor out. The roller then comes out.
- **Brush direction.** The bottom of the roller must move backwards, towards the drawer. If it doesn't, swap the two wires of each brush motor.
- **Noise.** The skid is the main noise source on hard floors. A 100 % infill skid is quieter than a hollow one, and a ball caster would be quieter still.
