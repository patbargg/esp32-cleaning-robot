# Electronics

[← back to README](../README.md)

- [Bill of materials](#bill-of-materials)
- [Power system](#power-system)
- [Full schematic](#full-schematic)
- [Breadboard layout](#breadboard-layout)
- [ESP32 pinout](#esp32-pinout)
- [Design notes](#design-notes)
- [First power-on checklist](#first-power-on-checklist)

## Bill of materials

### Electronics

| Qty | Part | Notes |
|---:|---|---|
| 1 | ESP32 DevKit V1 (ESP-WROOM-32, 30 pins) | 55 × 28 mm board, sits across the breadboard centre |
| 1 | L298N dual H-bridge module | ENA/ENB jumpers removed, 5V-EN jumper left on |
| 4 | TT gear motor 1:48, 3–6 V | 2 for the wheels, 2 for the brush roller. Dual-shaft versions are recommended |
| 2 | Wheel Ø65–66 × 26 mm for TT motors | |
| 1 | HC-SR04 ultrasonic sensor | mounted in the shell, facing forward |
| 1 | MPU6050 module (GY-521) | lies flat on the breadboard |
| 2 | IRLZ44N N-MOSFET (TO-220) | logic-level, switches the brush motors |
| 2 | 1N4007 diode | flyback diode across each brush motor |
| 4 | 10 nF ceramic capacitor | one across each motor |
| 2 | 220 µF / 25 V electrolytic capacitor | across the battery rails |
| 2 | 220 Ω resistor | MOSFET gate resistors |
| 4 | 10 kΩ resistor | 2 gate pull-downs, echo divider, battery divider |
| 2 | 20 kΩ resistor | echo divider, battery divider |
| 1 | Breadboard, 830 points (164 × 54 × 9 mm) | self-adhesive, stuck on the deck |
| ~40 | Jumper wires 20 cm, male-male and female-male | |

### Power

| Qty | Part | Notes |
|---:|---|---|
| 2 | 18650 Li-ion cell, Samsung INR18650-25R (2500 mAh, 20 A) | or any similar high-drain cell |
| 2 | Single 18650 holder with leads | two single holders expose the middle point for the balancer |
| 1 | 2S BMS 8.4 V with balancer (HW-391 type) | protects both cells |
| 1 | 2S Li-ion charger module, USB-C, 2 A (MRB045 type) | built in, charges like a phone. A small stick-on heatsink helps |
| 1 | Inline fuse holder + 5 A fuse (5 × 20 mm) | |
| 1 | Rocker switch On-Off (KCD1 / IRS-101 type) | in the top of the shell, cutout 26.8 × 10.8 mm |
| 3 | 2-pole screw terminal block (ARK) | all wire-to-wire joins |
| 1 m | 2-core 20 AWG wire | battery current path |

### Mechanics

| Qty | Part | Notes |
|---:|---|---|
| ~390 g | PLA filament | see [mechanics.md](mechanics.md) |
| ~0.4 m | Self-adhesive brush door seal, 7 × 12 mm | 2 strips of ~16 cm in the roller grooves |
| 1 | Battery velcro strap, 20 mm (e.g. GPX 350 mm) | holds the cell holders |
| | Cable ties 2.5 mm, double-sided foam tape, cyanoacrylate glue | |

## Power system

<p align="center"><img src="images/system-overview.png" alt="System overview" width="90%"></p>

```text
cell A ─┬─ cell B          (2S, 6.4–8.4 V)
        │
       BMS 2S ── P+ ─┬─ 5 A fuse ── switch ──► +BAT ──┬─► L298N 12V input ──► 78M05 ──► +5 V rail
                     │                                ├─► brush motors (low-side MOSFETs)
       USB-C charger ┘                                ├─► 2× 220 µF
                                                      └─► battery divider (GPIO36)
```

- **Cells.** Cell A's `+` and cell B's `−` meet in one screw terminal together with the BMS `BM` (balance) wire. Cell A's `−` goes to `B−` and cell B's `+` to `B+`.
- **BMS outputs.** `P+` and `P−` lead to two screw terminals, *ARK PLUS* and *ARK MINUS*. The charger's `BAT` / `GND` join there too, so the charger works even when the robot is switched off.
- **Fuse and switch.** From *ARK PLUS* the current goes through the 5 A fuse and the rocker switch to the L298N `12V` terminal. From there it continues to the bottom + rail of the breadboard. *ARK MINUS* goes to the L298N `GND` terminal.
- **5 V.** The L298N's own 78M05 regulator (5V-EN jumper on) feeds the top + rail. The ESP32 `VIN`, the HC-SR04 and the MPU6050 run from it.
- **Ground.** Three wires share the L298N `GND` screw: the battery minus, the bottom − rail and the top − rail.

## Full schematic

<p align="center"><img src="images/schematic.png" alt="Electrical schematic"></p>

Net labels with the same name (for example `ENA`, `BRUSH`, `ECHO`) are connected.

## Breadboard layout

<p align="center"><img src="images/breadboard-layout.png" alt="Breadboard layout"></p>

The breadboard is viewed from the back of the robot. Column 1 is on the left, row **a** is next to the brush roller and row **j** faces the L298N.
Holes a–j in columns 1–4 are hidden under a printed wall, so all parts start at column 5. The rails can be used along their whole length.

| Rail | Net | Used by |
|---|---|---|
| bottom, outer | **+BAT** (6.4–8.4 V) | brush motors, 220 µF, battery divider |
| bottom, inner | GND | MOSFET sources, pull-downs, capacitors |
| top, inner | **+5 V** | ESP32 VIN, HC-SR04, MPU6050 |
| top, outer | GND | ESP32, HC-SR04, MPU6050, echo divider |

### Brush driver (columns 5–23)

| Part | Holes |
|---|---|
| Q1 IRLZ44N (G, D, S) | e8, e9, e10, printed side facing you |
| Q2 IRLZ44N (G, D, S) | e18, e19, e20 |
| D1 1N4007 | c5–c9, stripe at c5 |
| D2 1N4007 | c19–c23, stripe at c23 |
| 10 nF | d5–d9 and d19–d23 |
| 220 Ω | b8–b13 and c13–c18 |
| 10 kΩ pull-downs | a8 → GND and a18 → GND |
| power | a5 and a23 → +BAT, a10 and a20 → GND |
| PWM from ESP32 | j50 (D12) → a13 |
| motor M1 | b5 and a9 |
| motor M2 | b23 and a19 |

If the roller spins the wrong way, swap the two wires of that motor. The bottom of the roller must move backwards, towards the drawer.

### Sensors

| Circuit | Connections |
|---|---|
| Battery divider | a25 → +BAT, 20 kΩ b25–b29, 10 kΩ a29 → GND, d29 → j60 (GPIO36) |
| Echo divider | HC-SR04 Echo → f32, 10 kΩ g32–g36, 20 kΩ h36–h40, j40 → top GND, f36 → j58 (D34) |
| HC-SR04 | VCC → top +5 V, Gnd → top GND, Trig → j49 (D13) |
| MPU6050 | pins in g20–g27 (VCC at g20), f20 → +5 V, f21 → GND, f22 → a40 (SCL), f23 → a37 (SDA) |
| I²C under the ESP32 | e57 → e37 (D21 SDA), d60 → d40 (D22 SCL) |

### L298N

| L298N | Goes to |
|---|---|
| ENA, IN1, IN2 | j54 (D25), j53 (D26), j52 (D27) |
| IN3, IN4, ENB | j55 (D33), j56 (D32), j51 (D14) |
| OUT1 / OUT2 | right wheel motor, 10 nF under the same screws |
| OUT3 / OUT4 | left wheel motor, 10 nF under the same screws |
| 12V | +BAT from the switch, plus a wire to the bottom + rail |
| GND | battery minus, bottom − rail, top − rail |
| 5V | top + rail |

## ESP32 pinout

| GPIO | Label | Hole | Function |
|---:|---|---|---|
| 25 | D25 | j54 | L298N ENA, PWM for the right wheel |
| 26 | D26 | j53 | L298N IN1 |
| 27 | D27 | j52 | L298N IN2 |
| 14 | D14 | j51 | L298N ENB, PWM for the left wheel |
| 33 | D33 | j55 | L298N IN3 |
| 32 | D32 | j56 | L298N IN4 |
| 12 | D12 | j50 | brush PWM to both MOSFET gates |
| 13 | D13 | j49 | HC-SR04 Trig |
| 34 | D34 | j58 | HC-SR04 Echo, through the 10k/20k divider |
| 36 | VP | j60 | battery voltage ÷ 3 |
| 21 | D21 | a57 (via e37) | MPU6050 SDA |
| 22 | D22 | a60 (via d40) | MPU6050 SCL |
| 2 | D2 | – | on-board LED, blinks at 1 Hz |
| – | VIN | j47 | +5 V rail |
| – | GND | j48 | GND rail |

If your wheels turn the wrong way, you don't need to rewire them. Change `INVERT_LEFT` / `INVERT_RIGHT` in [`wheels.h`](../firmware/cleaning_robot/wheels.h).
If the wheels are swapped (left on OUT1/OUT2), change `RIGHT_ON_CHANNEL_A`.

## Design notes

- **Why MOSFETs for the brush.** A roller blocked by hair makes a TT motor draw about 1–1.5 A. A small BJT such as the 2N2222 would burn. The IRLZ44N switches fully on from 3.3 V and fits a breadboard.
- **Why GPIO12 is safe here.** GPIO12 is a boot strapping pin and must be low at reset. The 10 kΩ gate pull-downs keep it low.
- **Echo divider.** The HC-SR04 outputs 5 V. The 10k/20k divider brings it down to 3.3 V for the input-only pin D34.
- **Battery divider.** The 20k/10k divider gives a third of the battery voltage, at most 2.8 V. Put the 20 kΩ on the battery side. Swapped resistors would put 5.6 V on GPIO36 and damage the ESP32.
- **Capacitors.** The 10 nF caps across every motor and the 220 µF caps on the battery rails keep the WiFi from resetting when the motors start.
- **Brownout margin.** The 78M05 needs about 7 V in. The firmware ramps every motor start and lets the wheels start before the brush. While the brush spins, it limits the wheels to 55 % (50 % when turning on the spot).

## First power-on checklist

Do this with the cells in, **the fuse out** and **USB unplugged**.

1. **Continuity.** With a multimeter in beep mode, each rail must beep end to end.
2. **No shorts.** Measure ohms between bottom + and −, and between top + and −. Neither may read about 0 Ω.
3. **Battery divider.** Insert the fuse and measure d29 against the bottom − rail. Expect 2.3–2.8 V. Above 3.3 V means the resistors are swapped: pull the fuse and fix it before you connect d29 → j60.
4. **5 V rail.** Expect 4.9–5.1 V on the top rails.
5. **Wheels in the air.** Flash the firmware and test each joystick direction. Then test the brush button.
6. **Floor test.** Calibrate the gyro (Settings → Calibrate) with the robot standing still, adjust the trim until it drives straight, then start a 5-minute cleaning run.
