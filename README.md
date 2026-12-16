# People's Toolkit Mega

One ESP32-S3 sketch and one TCRT5000 sensor for hobby racers: speed tester, drag race
(staging beams, Christmas tree, time slip, dial-your-own, solo pass, online rooms),
car torque test, motor RPM meter, and a Motor lab for motor torque, friction, power
and break-in. Free and open source (MIT).

Written with AI and inputs by Pappagallo Labo.

## What is in it

| Tab | What it does |
|---|---|
| Speed tester | Tyre speed and RPM from white lines, drag race, car torque test |
| Motor RPM | Live motor RPM, peak, flash log (100 Hz) that survives WiFi dropouts |
| Motor lab | Torque from armature inertia (spin-up fit and coast-down friction), torque and power curves, uncertainty, washer calibration, break-in coach, run history, CSV export |

The Motor lab replaces the old flywheel torque card. It needs the armature weight and
diameter (kitchen scale and calipers), plus the weight and diameter of anything else on the shaft.

## Wiring

TCRT5000: VCC to 3V3, GND to GND, DO to **GPIO5**. If your sensor is already on GPIO4,
change `TCRT_PIN` near the top of the sketch to 4.

## Install

1. Arduino IDE with the ESP32 board package. No extra libraries are needed.
2. Board: Fri3d Badge 2024 (or ESP32S3 Dev Module), USB CDC On Boot enabled, PSRAM OPI,
   partition scheme with storage (for example Default 4MB with spiffs).
3. Edit `WIFI_SSID`, `WIFI_PASS` and (for online races) `RACE_HOST` near the top.
4. Upload, open the Serial Monitor at 115200 baud, then open the address it prints
   (or `http://peoplestoolkit-race.local`) on a phone on the same WiFi.
5. No WiFi after 15 s: the board makes its own network `PEOPLES-TOOLKIT-RACE`
   (password `toolkit123`), page at `http://192.168.4.1`. Everything works there except online races.

## Settings kept on the board

Motor lab settings (strips per revolution, armature weight and diameter, shape factor,
max rpm) and the WiFi login are saved in the board's flash, so any phone sees the same values.
The WiFi login can be changed from the page (Motor lab, bottom). The password is never sent
back to the page. If you edit the WiFi lines in the sketch and upload again, the sketch wins.
Anyone on your WiFi network can open the page and change these settings, so use a network you trust.

## Motor torque test

1. Motor on a stand, tape mark on the shaft or RPM cap, sensor looking at it.
2. Enter the settings and press Save.
3. Press Arm, switch the motor on, hold full speed 3 to 5 s, switch it off and let it coast.
4. Read stall torque, no-load rpm, friction, peak power and the uncertainty figure.
5. For a better number run the Inertia calibration once (adds a known washer to the shaft).

Torque is an estimate (inertia times angular acceleration). Compare motors with the same setup.

## Drag race and online rooms

See the header of the sketch. Online races use your own race server (`peoples-toolkit-race-server`,
unchanged from the previous release). Each board sends only its staging state, distance, speed and time slip.

## Keep your WiFi password private

Never upload a sketch that contains your real WiFi password to GitHub or share it. Keep the
placeholders in the public copy and use a separate private copy for your own board.

## Licence

MIT. See the end of the sketch.
