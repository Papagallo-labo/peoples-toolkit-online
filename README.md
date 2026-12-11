# People's Toolkit Online

The People's Toolkit speed tester, torque tester and RPM meter, plus an **online drag race** and a **flywheel torque test** for motors on a stand. Same board, same single sensor, same wiring as the main People's Toolkit.

Written with AI and inputs by **Pappagallo Labo**. Free for anyone to use, copy, modify and share under the MIT licence.

## What's new compared with the main sketch

- **Online race:** join a room code, race friends anywhere, see one leaderboard with reaction time, elapsed time and top speed. Needs the free [race server](../peoples-toolkit-race-server) and a WiFi network with internet.
- **Flywheel torque test** on the Motor RPM tab: put a flywheel on the motor shaft, enter its mass and diameter (plus any coupling or other weight on the shaft), press Arm and run the motor. Torque = inertia x how fast it spins up. The page shows peak torque, the RPM it happened at, total inertia and a torque-vs-RPM chart with CSV export. It has its own calibration factor.
- Everything from the main sketch: chatter guard, non-blocking streaming, flash RPM log.

## Wiring

| TCRT5000 pin | ESP32-S3 pin |
|---|---|
| VCC | 3V3 (never 5V) |
| GND | GND |
| DO | GPIO5 |

## Set up

1. Open `peoples_toolkit_online/peoples_toolkit_online.ino` in Arduino IDE (folder and file name must match).
2. Set `WIFI_SSID` and `WIFI_PASS`. For the race, the network needs internet (a phone hotspot works).
3. Set `RACE_HOST` to your race server's address, for example `my-race.onrender.com` (no `https://`, no trailing slash).
4. Use the same Arduino settings as the main sketch (see the header of the `.ino`). Upload.
5. Open `http://peoplestoolkit-race.local` or the IP shown in the Serial Monitor. If no WiFi is found after 15 seconds the board makes its own network, `PEOPLES-TOOLKIT-RACE` (password `toolkit123`) at `http://192.168.4.1`. The race does not work there.

## Racing

1. Set the tyre OD, gear ratio and white-line count on the Speed tester tab.
2. Type a room code (3 to 8 letters or numbers) and your name, then press **Join**. Everyone using the same code races together.
3. Choose a distance and press **Start**. Keep the car still during the light countdown: moving early is a red light.
4. Friends can watch from the race server's main web address.

## Flywheel torque test

1. Mount the motor on a stand. Fit a flywheel on the shaft and put one white mark on it. Point the sensor at the mark and set **Pulses per revolution** to 1.
2. Weigh the flywheel and measure its diameter with calipers. Enter them. If a coupling or other part sits on the shaft, enter its weight and diameter under **Extra weight**.
3. Press **Arm**, then switch the motor on. The run ends by itself when the pulses stop.
4. Choose a flywheel that takes about 1 to 3 seconds to reach full speed. A very light one spins up too quickly to measure.

The result is an estimate: the motor's own rotor and friction are not counted. Use the same flywheel, power supply and settings when comparing motors, and treat the numbers as a guide.

## Licence

MIT. Copyright (c) 2026 Pappagallo Labo
