# Firmware

[← back to README](../README.md)

- [Building and flashing](#building-and-flashing)
- [Code structure](#code-structure)
- [Main loop](#main-loop)
- [Motion control](#motion-control)
- [Brush](#brush)
- [Sensors](#sensors)
- [Cleaning algorithm](#cleaning-algorithm)
- [HTTP API](#http-api)
- [Tuning](#tuning)
- [Troubleshooting](#troubleshooting)

## Building and flashing

**Requirements:**

- Arduino IDE 2.x or arduino-cli
- the "esp32 by Espressif Systems" board package, tested with **4.0.0**
- no external libraries

**1. WiFi settings.** Copy `firmware/cleaning_robot/secrets.example.h` to `secrets.h` in the same folder and fill in your network:

```cpp
const char *WIFI_SSID = "your-network";
const char *WIFI_PASSWORD = "your-password";

const char *AP_SSID = "cleaning-robot";
const char *AP_PASSWORD = "cleanfloor";

const char *OTA_PASSWORD = "robot";
```

`secrets.h` is listed in `.gitignore`. Without it the sketch builds with the example file and starts in access-point mode.

**2. First flash over USB.** Remove the battery fuse first, so the USB port and the battery never power the board at the same time.

- Arduino IDE: open `cleaning_robot.ino`, choose the board **ESP32 Dev Module** and your COM port, then click **Upload**.
- arduino-cli:

  ```sh
  arduino-cli core install esp32:esp32@4.0.0
  arduino-cli compile --fqbn esp32:esp32:esp32 firmware/cleaning_robot
  arduino-cli upload  --fqbn esp32:esp32:esp32 -p COM5 firmware/cleaning_robot
  ```

Open the serial monitor at 115200 baud. It prints the IP address and the dashboard URL.

**3. Updates over WiFi (OTA).** With the robot on the same network, the Arduino IDE lists a network port called **cleaning-robot**. Choose it and click Upload. The OTA password is `OTA_PASSWORD`.
Motors and cleaning stop when an update starts. You can also upload with `espota.py` from the ESP32 package:

```sh
python espota.py -i cleaning-robot.local -a robot -f build/cleaning_robot.ino.bin
```

**WiFi.** The robot tries your network for 15 s. If that fails, it starts its own access point `cleaning-robot` (password `cleanfloor`) at `http://192.168.4.1`.
It turns off the WPA3 compatibility mode of the newer ESP32 cores, because some WPA2/WPA3 routers refused the connection with it on.

## Code structure

| File | Contents |
|---|---|
| [`cleaning_robot.ino`](../firmware/cleaning_robot/cleaning_robot.ino) | WiFi, OTA, web server, HTTP handlers, `setup()` and `loop()` |
| [`pins.h`](../firmware/cleaning_robot/pins.h) | pin numbers and the battery divider ratio |
| [`wheels.h`](../firmware/cleaning_robot/wheels.h) | L298N driver: ramps, start kick, active brake, trim, joystick mixing, deadman timer |
| [`brush.h`](../firmware/cleaning_robot/brush.h) | brush PWM with a start kick and a slow ramp, power limit, auto-off timer |
| [`sensors.h`](../firmware/cleaning_robot/sensors.h) | HC-SR04 on an interrupt, battery voltage, MPU6050 (heading, bumps, tilt) |
| [`cleaning.h`](../firmware/cleaning_robot/cleaning.h) | the autonomous cleaning state machine |
| [`diag.h`](../firmware/cleaning_robot/diag.h) | reset cause and last action, kept across resets, log of the last 12 resets in flash |
| [`web_page.h`](../firmware/cleaning_robot/web_page.h) | the dashboard: one HTML page with inline CSS and JavaScript |
| [`secrets.example.h`](../firmware/cleaning_robot/secrets.example.h) | WiFi, access point and OTA passwords |

Settings are saved in flash (NVS) in three namespaces:

- `wheels` holds the trim
- `sensors` holds the battery calibration and the bump threshold
- `diag` holds the reset log

## Main loop

Nothing in the loop blocks. Every module has an `update…()` function that checks `millis()` and returns at once when it has nothing to do.

```cpp
void loop() {
  ArduinoOTA.handle();
  if (otaRunning) return;
  server.handleClient();
  updateCleaning();
  updateWheels();
  updateBrush();
  updateSensors();
}
```

The on-board LED blinks at 1 Hz while the loop runs. Every 2 s a status line goes to the serial port.

## Motion control

TT motors on an L298N at 7–8 V do not start at low PWM, and a hard start pulls the battery voltage down. A sudden stop throws the robot forward. The wheel driver handles all three:

| Feature | How it works |
|---|---|
| **Start kick** | Each wheel that starts from standstill gets PWM 140 for 200–400 ms, then goes to its target. |
| **Ramp** | The speed rises from 60 in steps of 6 every 10 ms and falls in steps of 15. |
| **Active brake** | A stop shorts the motor (both inputs high, enable on) for 300 ms, then lets it coast. |
| **Trim** | ±25 %. A positive value speeds up the right wheel, a negative value the left one. Set it so the robot drives straight. |
| **Brush limit** | While the brush runs, the wheels are limited to PWM 140, or 128 when spinning on the spot. This keeps the 5 V regulator above its dropout. |
| **Deadman** | If no `/control` request arrives for 1 s, the wheels stop. The dashboard sends one every 100 ms while a joystick is held. |

**Joystick mixing.** The page sends `d` (throttle) and `t` (turn), each −100…100, and `m` (speed limit, %).

1. Values under 6 % are ignored (deadzone).
2. Both go through the curve `(x + x·|x|/100) / 2`, which gives finer control near the centre.
3. Left = throttle + turn, right = throttle − turn, normalised to ±100 and scaled by `m`.
4. The result is mapped onto PWM 110…255, so even the smallest stick movement actually moves the wheels.

## Brush

- Both brush motors share one PWM pin, D12, at 1 kHz.
- Power is limited to **35 %** (PWM 89). More gives no better cleaning and risks a brownout.
- Start: PWM 153 for 250 ms, then down to 50 and up by 1 every 10 ms to the target.
- The brush ramp waits while the wheels are starting, so two motors never start at the same moment.
- Every brush command has a timeout. The dashboard and the cleaning loop renew it, so the brush stops by itself if the page closes.

## Sensors

**HC-SR04.** The trigger fires every 60 ms. An interrupt on the echo pin measures the pulse, so the loop never waits.
The distance is the median of the last 3 readings. No echo within 25 ms (about 4 m) counts as "nothing in front".

**Battery.** 16 ADC samples every 200 ms, filtered, times 3 (the divider) and times a calibration factor.
To calibrate it, measure the battery with a multimeter and type the value into Settings. The factor must be between 0.6 and 1.6.
The percentage comes from a Li-ion cell curve, from 3.2 V (0 %) to 4.2 V (100 %). The reading is only shown on the dashboard and never stops the robot.

**MPU6050.** I²C at 400 kHz, gyro ±500 °/s, accelerometer ±8 g, digital low-pass filter 44 Hz.

| Signal | How it is used |
|---|---|
| **Heading** | The Z rate minus the bias, integrated over time. Rates under 0.3 °/s are ignored to limit drift. The bias comes from 200 samples taken at start and from Settings → Calibrate gyro, with the robot standing still. |
| **Bump** | A horizontal acceleration jump above the threshold (default 0.5 g, range 0.2–2 g) counts as a collision. Bumps closer than 300 ms apart count as one. |
| **Tilt** | If the vertical acceleration `az` drops under 0.85 g, the robot is tilted or lifted. |

## Cleaning algorithm

The robot cleans in **rows**, like a lawn mower.

1. It drives straight and holds its heading with the gyro.
2. When the sonar sees something under 15 cm, or the accelerometer feels a bump, it backs up.
3. It turns 90°, moves sideways by one robot width, turns another 90° and starts the next row in the opposite direction. The next U-turn goes the other way.
4. If it gets **3 short rows in a row** (each under 1.5 s), the space is too tight for rows. It switches to **bounce mode** for 30 s: after each obstacle it turns by a random 100–170° and drives straight again.

```mermaid
stateDiagram-v2
    [*] --> Starting: /clean?start=min
    Starting --> Driving: 0.8 s, brush up to speed
    Driving --> BackingUp: sonar under 15 cm, bump, or 20 s row
    BackingUp --> Pause: 200 ms (sonar) / 500 ms (bump)
    Pause --> Turning: 90° U-turn half, or random 100–170° in bounce mode
    Turning --> Shifting: first half of a U-turn
    Shifting --> Pause: 0.7 s, or obstacle
    Pause --> Turning2: second half
    Turning2 --> Driving: new row, opposite direction
    Turning --> Driving: bounce mode
    Turning --> BackingUp: turn takes over 5 s, try the other way
    Driving --> [*]: time up, robot lifted, gyro lost, manual control, Stop
```

| Parameter | Value |
|---|---|
| Driving speed | PWM 130, 118 when closer than 35 cm to an obstacle |
| Turning speed | PWM 128, wheels in opposite directions |
| Heading hold | P controller, 2 PWM per degree of error, limited to ±15 |
| Turn end | 8° before the target angle, which allows for coasting |
| Row timeout | 20 s, then a U-turn anyway |
| Turn timeout | 5 s, then back up and try the other direction |
| Sideways shift | 0.7 s |
| Bump back-up | 500 ms; a sonar stop backs up 200 ms |
| Bump blanking | bumps in the first 400 ms of a new state are ignored, because the start kick shakes the robot |
| Brush | 35 % for the whole run |

**Gyro sign.** The MPU6050 can be mounted upside down or rotated. During the first turn the firmware compares the measured rotation with the direction it commanded, and sets the sign itself.

**Cleaning stops** when:

- the time is up (5–30 min on the dashboard, 1–60 via the API)
- the robot is tilted or lifted for more than 0.5 s
- the gyro stops responding
- you move a joystick, press STOP or press Stop cleaning

The reason is shown on the dashboard as `finished: …`.

## HTTP API

All endpoints are plain `GET` requests, so they work from a browser, `curl` or a script. There is no authentication; use the robot only on a network you trust.

| Endpoint | Parameters | Reply |
|---|---|---|
| `/` | | the dashboard |
| `/state.json` | | live state (see below) |
| `/info.json` | | `version`, `wifi`, `ip`, `heap` (kB free), `boot` (reset cause) |
| `/control` | `d` throttle −100…100, `t` turn −100…100, `m` max % (default 70), `b` brush 1/0 | state JSON. Any `d`/`t` stops cleaning. Send it at least once a second while driving |
| `/clean` | `start=<minutes>` or `stop=1` | text |
| `/drive` | `cmd` = `forward` `back` `left` `right` `L` `R` `stop`, `pct` (default 60), `ms` 200–10000 (default 1500) | text. A timed move, for tests |
| `/brush` | `pct` 0–35, `ms` 200–10000 (default 1500) | text. A timed brush run |
| `/settings` | one of: `trim=-25…25`, `bump=0.2…2.0`, `battery=<measured volts>`, `calibrate=1`, `zero=1` | text. The values are saved in flash |
| `/diag` | `clear=1` (optional) | text: uptime and the last 12 resets with their causes |

`cmd=L` and `cmd=R` run only the left or right wheel forward. They are useful for checking the wiring.

### `/state.json`

| Field | Meaning |
|---|---|
| `dist` | sonar distance in cm, `-1` = nothing in range |
| `sonar` | 1 if the sonar answers |
| `vbat`, `batPct`, `batCal` | battery voltage, estimated %, calibration factor |
| `imu`, `calibrating` | 1 if the MPU6050 answers / gyro calibration in progress |
| `heading`, `gz` | heading in degrees, rotation rate in °/s |
| `ax`, `ay`, `az` | acceleration in g |
| `bumps`, `bumpForce`, `bumpThr` | bump counter, force of the last bump, threshold in g |
| `tilted` | 1 if tilted or lifted |
| `brush`, `brushPct` | brush on/off and power in % |
| `wl`, `wr` | left and right wheel power in %, negative = backwards |
| `trim` | wheel trim in % |
| `dropouts` | how many times the deadman stopped the wheels |
| `cleaning`, `cleanStatus` | 1 while cleaning; text such as `rows · driving` or `finished: time is up` |
| `cleanTime`, `cleanLimit` | seconds since the start and the time limit in seconds |
| `obstacles` | obstacles met during this run |
| `rssi` | WiFi signal in dBm, 0 in access-point mode |
| `uptime` | seconds since boot |

**Examples:**

```sh
curl "http://cleaning-robot.local/clean?start=10"
curl "http://cleaning-robot.local/drive?cmd=forward&pct=60&ms=1000"
curl "http://cleaning-robot.local/settings?trim=8"
curl -s "http://cleaning-robot.local/state.json" | python -m json.tool
```

## Tuning

| What | Where | Default |
|---|---|---|
| Wheel direction | `INVERT_LEFT`, `INVERT_RIGHT` in `wheels.h` | `false`, `true` |
| Wheels on swapped L298N channels | `RIGHT_ON_CHANNEL_A` in `wheels.h` | `true` |
| Minimum PWM that moves the robot | `MIN_DRIVE_PWM` | 110 |
| Start kick | `KICK_PWM`, `KICK_MS` | 140, 400 ms |
| Wheel limits with the brush on | `LIMIT_DRIVE_WITH_BRUSH`, `LIMIT_SPIN_WITH_BRUSH` | 140, 128 |
| Brush power limit | `BRUSH_MAX_PERCENT` in `brush.h` | 35 |
| Cleaning speeds | `CLEAN_SPEED`, `CLEAN_SLOW`, `CLEAN_TURN_PWM` in `cleaning.h` | 130, 118, 128 |
| Obstacle distances | `OBSTACLE_CM`, `SLOW_DOWN_CM` | 15, 35 cm |
| Row and turn timeouts | `MAX_ROW_MS`, `MAX_TURN_MS`, `SHIFT_MS` | 20 s, 5 s, 0.7 s |
| Bounce mode | `SHORT_ROW_MS`, `BOUNCE_MODE_MS` | 1.5 s, 30 s |

The trim, bump threshold and battery factor are set from the dashboard, with no rebuild.

## Troubleshooting

Open `http://cleaning-robot.local/diag`. Every reset is logged with its cause and the last thing the robot was doing:

```text
Resets, newest first:
#7: brownout; last action: drive 80%, turn 0% at 312.4 s, brush 35%, left 55%, right 55%
#6: software restart; last action: ota update at 95.1 s, brush 0%, left 0%, right 0%
#5: power on; last action: n/a
```

| Symptom | Likely cause | Fix |
|---|---|---|
| `brownout`, or `software restart without update`, while driving with the brush on | the 5 V regulator drops out | charge the battery; lower the wheel limits or `BRUSH_MAX_PERCENT` |
| Robot does not drive straight | different motor friction | Settings → Trim |
| Rows curve or turns are too short | gyro bias | Settings → Calibrate with the robot still, on a flat floor |
| Bumps counted on every start | threshold too low | raise it in Settings → Bump |
| Wall hits not detected | threshold too high | lower it |
| Sonar shows `-1` all the time | Echo or Trig wiring, or a missing divider ground | check f32/f36/j40 and j49/j58 |
| Robot not found at `cleaning-robot.local` | mDNS is blocked on your network or PC | use the IP from the serial monitor or from your router |
| WiFi `wrong password` or `WPA2/WPA3 mismatch` in the serial log | router settings | check `secrets.h`; try WPA2 only on the router |
