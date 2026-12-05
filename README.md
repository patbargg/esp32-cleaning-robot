<h1 align="center">ESP32 Cleaning Robot</h1>

<p align="center">
  A round, fully 3D-printed floor sweeper with a spinning brush roller, a dust drawer,<br>
  gyro-guided autonomous cleaning and a phone-friendly web dashboard. No app to install, no cloud.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/MCU-ESP32-E7352C?logo=espressif&logoColor=white" alt="ESP32">
  <img src="https://img.shields.io/badge/Arduino-ESP32%20core-00979D?logo=arduino&logoColor=white" alt="Arduino">
  <img src="https://img.shields.io/badge/3D%20printed-PLA-6E44FF" alt="3D printed">
  <img src="https://img.shields.io/badge/code-MIT-green" alt="MIT">
  <img src="https://img.shields.io/badge/hardware-CC%20BY%204.0-lightgrey" alt="CC BY 4.0">
</p>

<p align="center">
  <img src="docs/media/robot-closed-side.jpg" width="60%" alt="The finished robot">
  <img src="docs/media/demo.gif" width="25%" alt="The robot driving">
</p>

<p align="center"><a href="docs/media/demo.mp4"><b>▶ Watch the full video (MP4)</b></a></p>

---

## Features

- **Brush roller with a dust drawer.** A 130 mm roller with a spiral brush strip, driven from both ends by two gear motors, sweeps dirt backwards into a snap-in drawer.
- **Autonomous cleaning.** Drives in straight rows like a lawn mower and makes U-turns at obstacles. In tight spaces it switches to a random bounce pattern. Runs for 5, 10, 20 or 30 minutes.
- **Heading hold.** An MPU6050 gyro keeps the rows straight and measures the turn angles.
- **Obstacle detection.** An HC-SR04 sonar slows the robot down and stops it before walls. The accelerometer detects bumps, and the robot backs away.
- **Web dashboard.** Two on-screen joysticks (drive and turn), speed presets, a brush toggle, a cleaning card and live sensor data. Works on a phone or a PC, served by the robot itself.
- **Safe by default.** Motors stop 1 s after the last command. Lifting the robot ends cleaning. Wheels brake actively and every start is ramped.
- **OTA updates.** New firmware goes over WiFi with no cable. Each reset is logged with its cause in `/diag`.
- **Solderless wiring.** Everything sits on one breadboard. Wire joins use screw terminals, and only the BMS and charger pads are soldered.

## At a glance

| | |
|---|---|
| Size | Ø 236 mm × 92.5 mm (fits a 256 mm print bed) |
| Controller | ESP32 DevKit V1 (ESP-WROOM-32) |
| Drive | 2× TT gear motor 1:48 + Ø66 mm wheels, L298N H-bridge, front skid |
| Cleaning | 1 brush roller (Ø26 mm core + brush strip), 2× TT motors, IRLZ44N low-side switches |
| Sensors | HC-SR04 ultrasonic, MPU6050 gyro/accelerometer, battery voltage divider |
| Power | 2× 18650 Li-ion (2S, 7.4 V), 2S BMS, USB-C charger, 5 A fuse, rocker switch |
| Logic supply | 5 V from the L298N on-board 78M05 regulator |
| Printed parts | PLA, ~390 g, ~13–16 h on a Bambu P2S |
| Firmware | Arduino (ESP32 core), single sketch, no external libraries |

## Gallery

<p align="center">
  <img src="docs/media/robot-closed-front.jpg" width="32%" alt="Front view with the sonar and the switch">
  <img src="docs/media/robot-open-top.jpg" width="32%" alt="Top view without the shell">
  <img src="docs/media/robot-open-side.jpg" width="32%" alt="Side view without the shell">
</p>
<p align="center"><sub>Front view · without the shell, from the top · without the shell, from the side</sub></p>

## How it works

<p align="center"><img src="docs/images/system-overview.png" alt="System overview"></p>

The battery feeds the motors directly. The L298N drives the two wheels and its regulator makes 5 V for the ESP32 and the sensors.
The brush motors are switched on the low side by two logic-level MOSFETs from one PWM pin.
The ESP32 runs a non-blocking loop that serves the web page, ramps the motors, reads the sensors and runs the cleaning state machine.

<table>
<tr>
<td width="50%"><img src="docs/images/render-assembly.png" alt="3D render"></td>
<td width="50%"><img src="docs/images/render-section.png" alt="Section"></td>
</tr>
</table>

## Web dashboard

<img align="right" src="docs/images/web-ui.png" width="260" alt="Web dashboard">

Open `http://cleaning-robot.local` (or the robot's IP) in any browser on the same network.
If the robot cannot join your WiFi, it starts its own access point.

- **Battery bar** shows the voltage and an estimated percentage.
- **Tiles** show the distance to the obstacle, a heading compass, the bump counter and the brush and wheel power.
- **Cleaning card:** pick a duration, start, and watch the progress. Touching a joystick or STOP ends cleaning at once.
- **Joysticks:** the left one drives forward and back, the right one turns. Releasing a joystick stops that motion.
- **Settings:** straight-line trim, bump sensitivity, battery calibration and gyro calibration. They are saved in flash.
- **Info:** firmware version, WiFi, signal, uptime, free memory and the last reset cause.

The same features are available as a small HTTP API, described in [docs/firmware.md](docs/firmware.md#http-api).

<br clear="right">

## Getting started

1. **Print the parts.** See [docs/mechanics.md](docs/mechanics.md). All STL files are in [`hardware/stl`](hardware/stl) and already lie in print orientation.
2. **Build the power system and wire the breadboard.** See [docs/electronics.md](docs/electronics.md). It covers the full schematic, the complete breadboard layout and a checklist for the first power-on.
3. **Flash the firmware.**
   ```text
   firmware/cleaning_robot/secrets.example.h  →  copy to  secrets.h  and fill in your WiFi
   Arduino IDE: board "ESP32 Dev Module", open cleaning_robot.ino, Upload
   ```
   Flash the first time over USB **with the fuse removed**. Later updates go over WiFi. Details are in [docs/firmware.md](docs/firmware.md).
4. **Drive.** Open the dashboard, try the joysticks with the wheels in the air, then put the robot on the floor and press **Start cleaning**.

## Documentation

| Document | What's inside |
|---|---|
| [docs/electronics.md](docs/electronics.md) | Bill of materials, power system, schematic, breadboard layout, pinout, first power-on |
| [docs/mechanics.md](docs/mechanics.md) | Printed parts, print settings, assembly order, renders |
| [docs/firmware.md](docs/firmware.md) | Building and flashing, code structure, motion control, cleaning algorithm, HTTP API |
| [hardware/stl](hardware/stl) | All printable parts, plus test prints and optional solderless pin clamps |

## Repository layout

```text
esp32-cleaning-robot/
├── firmware/cleaning_robot/   Arduino sketch (ESP32)
├── hardware/stl/              printable parts (STL)
│   ├── test-prints/           small fit tests to print first
│   └── solderless/            optional clamps that replace soldered headers
└── docs/
    ├── images/                schematics, breadboard layout, renders
    └── media/                 photos and video
```

## Safety

- Li-ion cells can burn. Use a protected 2S BMS, keep the fuse in place and never leave the robot charging unattended.
- Never connect the USB cable from a computer while the battery is switched on. Flash over USB only with the fuse removed.
- The robot has **no cliff sensors**. Do not let it clean near stairs or on a table.
- The breadboard has two voltages. The bottom rails carry the battery (up to 8.4 V) and must never reach the ESP32 or the sensors.

## Known limitations

- The 5 V rail comes from the L298N regulator, which needs about 7 V at its input. With a nearly empty battery and all four motors running, the ESP32 can brown out. The firmware limits motor power while the brush spins and ramps every start. A 5 V buck-boost converter would remove this limit.
- The battery reading depends on the ADC and needs calibration with a multimeter (Settings → Battery). It is shown for information only and never blocks driving.
- The encoder discs are printed and mounted, but the robot has no encoder sensors yet. Distance is not measured.

## License

- Firmware (`firmware/`): [MIT](LICENSE)
- 3D models, drawings, photos and documentation (`hardware/`, `docs/`): [CC BY 4.0](hardware/LICENSE.md)
