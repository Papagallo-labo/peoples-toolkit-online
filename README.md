# People's Toolkit Mega v2.2

A free, open-source speed tester, motor RPM meter and motor lab for small DC motors and model cars. It runs on one ESP32-S3 board and one cheap reflective sensor, and shows everything live on your phone's browser over WiFi. No app and no extra libraries are needed.

Written with AI and inputs by Pappagallo Labo. MIT licence: use it, change it, share it. If you improve it, please share it back.

## What's new in v2.2

- QRE1113 analog sensor support, selectable on the page
- Smart break-in coach with fuzzy logic, calmer heat checks and fault warnings
- Optional INA219 voltmeter, with RPM corrected for voltage
- Update over WiFi
- WiFi can be set from the page, so the sketch needs no editing
- The drag race and online race room have been removed. They are still in v2.0 in this repo's history.

## Features

**Speed tester**
- Tyre speed (km/h, mph, m/s), tyre RPM and motor RPM from your gear ratio
- Peak speed, rolled distance and a 10-second chart
- Car torque test from the wheels' spin-up (no load cell)
- CSV download

**Motor RPM**
- Live RPM with peak and chart
- Log saved on the board at 100 Hz, so a WiFi dropout loses nothing

**Motor lab**
- Torque test from the armature's inertia: stall torque, no-load RPM, peak power, friction and time constant, with an uncertainty figure
- Torque and power curves
- Inertia calibration with a washer, to make torque more accurate
- Run history and repeatability per motor
- **Break-in coach:** times each run and rest, watches for heat, measures friction and turn-to-turn wobble, learns the bedding-in curve, and tells you when the motor has levelled off
- **Smart coach:** adjusts run and rest times using fuzzy logic, explains each change, and warns if friction, roughness or voltage changes
- **Update over WiFi** with automatic fallback to the old version

**Sensors**
- TCRT5000 module (digital) or QRE1113 module (analog), selectable on the page
- Optional INA219 as a voltmeter: supply volts saved with each run, and RPM corrected for voltage

## Parts

| Part | Notes |
|---|---|
| ESP32-S3 dev board | Tested on a Fri3d Badge 2024 clone (ESP32-S3-WROOM-1). Other ESP32-S3 boards should work. |
| TCRT5000 module | Digital DO output. Adjust its knob so the LED switches cleanly on the white mark. |
| QRE1113 module (optional) | Must be the **analog** version. The "digital" (capacitor-timing) version will not work. |
| INA219 module (optional) | Used for volts only |
| White paint or tape | One mark on a black tyre, or strips on the motor's RPM cap |

## Wiring

Power the sensors from **3V3**, never 5V.

| Sensor | VCC | GND | Signal |
|---|---|---|---|
| TCRT5000 | 3V3 | GND | DO → GPIO5 |
| QRE1113 (analog) | 3V3 | GND | OUT → GPIO4 |
| INA219 | 3V3 | GND | SDA → GPIO9, SCL → GPIO18 |

**INA219 for volts:** connect battery or supply **+** to **VIN−** and leave VIN+ unconnected. The battery or supply **−** must be joined to the ESP32 GND. It reads 0–26 V.

Mount the QRE1113 1–3 mm from the tyre, and shade it from sunlight. It learns the black and white levels by itself, so there's nothing to adjust.

If your board uses different pins, change `TCRT_PIN`, `QRE_PIN` (GPIO1–10 only), `INA_SDA` and `INA_SCL` near the top of the sketch.

## Install

1. Install the **Arduino IDE** and the **esp32 by Espressif Systems** board package (version 3.x).
2. Open `peoples_toolkit_mega.ino`. If the Arduino IDE offers to put it in a folder of the same name, click OK.
3. Optional: type your WiFi name and password into `WIFI_SSID` and `WIFI_PASS`. You can leave them empty and set them from the page later.
4. **Change `UPDATE_PASS`** to your own password. Anyone who knows it can update your board over WiFi.
5. Tools menu settings (tested):

| Setting | Value |
|---|---|
| Board | Fri3d Badge 2024 (ESP32-S3-WROOM-1), or ESP32S3 Dev Module |
| USB CDC On Boot | Enabled |
| Flash Size | 16MB (or your board's size) |
| PSRAM | OPI PSRAM (if your board has it) |
| Partition Scheme | Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS) |

The partition scheme needs storage (for the RPM log) and two app slots (for WiFi updates). The default one has both.

6. Click **Upload**, then open the Serial Monitor at 115200 baud to see the address.

## First use

- **On your WiFi:** open `http://peoplestoolkit-race.local` or the IP address shown in the Serial Monitor. Your phone must be on the same network.
- **No WiFi set, or not found within 15 seconds:** the board makes its own network called `PEOPLES-TOOLKIT-RACE` (password `toolkit123`). Join it and open `http://192.168.4.1`.
- **To set or change WiFi:** go to **Motor lab → Settings · WiFi login**. The board remembers it. If you later edit the WiFi lines in the sketch and upload, the sketch wins.
- **Sensor:** pick TCRT5000 or QRE1113 on the Speed tester tab. The choice is saved and used on all tabs. With the QRE1113, roll the white line past until **Line signal** says **Good**.

## Update over WiFi

1. Upload once by USB.
2. In the Arduino IDE, choose **Sketch → Export Compiled Binary**, then **Sketch → Show Sketch Folder**.
3. In the **build** folder, find the file ending in **.ino.bin**. Don't use the bootloader, partitions or merged files.
4. Open the page on a computer or phone on the same network, go to **Motor lab → Update over WiFi**, choose the file and enter your update password.

The new version goes into a spare slot. If it can't start, the board goes back to the old one. Keep the board powered until the page says it's finished.

## Break-in coach tips

- Use a **steady supply**, ideally a bench supply. A battery going flat looks like a motor problem. The INA219 helps by recording and correcting for voltage.
- Runs of **about 60 seconds** work well. The first 15 seconds of each run are treated as settling. Runs under 20 seconds are saved but not used for learning.
- With **alternate FWD / REV** ticked, swap the motor leads when the coach asks.
- Untick **smart coach** to use your own fixed run and rest times.
- Download the CSV after each session to keep a record.

## Torque and accuracy

Torque is worked out from inertia × angular acceleration, so no load cell is needed. Results are estimates:
- Motor lab torque depends on the armature weight, diameter and shape factor you enter. Expect about ±30% until you do the washer calibration, and a few % after.
- The car torque test only counts the wheels' inertia, so it reads low.
- Use the same setup and supply when comparing motors.

## Reliability

- Pulses are timestamped in an interrupt, so WiFi and flash writes can't disturb the timing.
- A chattering sensor is paused briefly and the page shows a warning.
- Slow or sleeping phones are dropped, and the page reconnects by itself.

## Known limits

- v2.2 has been built and tested in simulation, but not yet on real hardware. Earlier versions ran on a Fri3d Badge 2024. Real-world results are welcome.
- The break-in coach's warning levels are starting values and may need tuning for different motors.
- While recording a Motor RPM log, the TCRT5000 is the safer sensor.

## Licence

MIT. See the end of the sketch for the full text.
