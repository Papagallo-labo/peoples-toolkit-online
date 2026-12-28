# People's Toolkit Mega v6.0

A free, open-source motor break-in lab, speed tester and motor analyser for Mini 4WD and other small brushed motors. It runs on one ESP32-S3 board and one cheap reflective sensor. Everything shows on your phone's browser over WiFi, in English or Japanese. No app, account or internet is needed.

Written with AI and inputs by Pappagallo Labo. MIT licence: use it, change it, share it.

> **Not a Tamiya product.** This is an independent hobby project. It is not made, approved or supported by, or affiliated with, Tamiya.

![Set the charger](images/1_set_charger.png)

## What's new in v6

- INA219 voltmeter support has been removed. One reflective sensor is all you need.
- The web page now lives in its own file, `page.h`, which fixes the "'function' does not name a type" error in the Arduino IDE on Windows. Keep `page.h` in the same folder as the sketch.
- Shop mode has a large "Back to tools" button (it still asks for your exit code).
- Everything from v5, including Autopilot. The last GitHub release before this was v2.2.

More sensors will be added in future versions.

## The charger this was built around

This project was built around the **G-Force Record Buster** as the power source for the motor. The firmware on our charger was upgraded by **[Minicellpro.com](https://minicellpro.com)**, who specialise in charger reflashing.

The toolkit doesn't connect to the charger or change its firmware. You set the charger by hand and the board watches the motor. Reflashing a charger is your own choice and risk, so check what it means for the warranty first.

## Autopilot

Your charger supplies clean, known volts. This board watches the shaft and does the thinking. It suits the **G-Force Record Buster** and **SkyRC NC2500 Pro** (0.5 to 6 V, 0.1 to 2 A, Auto/Forward/Reverse, 1 to 60 min), and any steady supply works.

- **Runs on the board, not the phone.** Lock your phone, close it or walk out of range, and the session carries on. After a power cut it picks up where it was (2 minutes lost at most).
- **Tells you exactly what to set** on the charger, then notices by itself when the motor starts, flips, settles, stalls or stops.
- **Uses every direction change as a test.** The charger's Auto mode flips every 30 seconds, so an hour gives up to 120 measurements of each motor.
- **Knows when to stop.** It learns the bedding-in curve from turns, not time, and says how much rpm is left to gain, with an honest range.
- **Programmes** for carbon and copper brushes, race warm-up and freshening up, plus your own with up to 12 steps, 99 cycles, a target rpm and a turn limit. Share a recipe as one line of text.
- **Motor DNA.** Five short runs at known voltages separate what break-in can improve (brushes and friction) from what it can't (winding and magnet). It warns about a **false gain**, when a motor only got faster because its magnet got weaker.
- **X-ray.** Estimates winding resistance, stall torque, currents, power and efficiency **with no current sensor**, from how the motor spins up and coasts down.
- **Prove it.** An A/B test with real statistics, for oils, cleaners and other claims.
- **Recipe brain.** Learns which recipe gives new motors the most rpm. Merge results files from friends and it learns faster.
- **Motor passport.** A card with a QR code for the motor's box. Any phone camera can read it offline.
- **Open web API** at `http://<address>/api`, so anyone can build on it.

![Coach](images/3_coach.png) ![Motor DNA](images/4_motor_dna.png)

## Also included

- **Speed tester:** tyre speed, gearing, distance, car torque test, CSV
- **Motor RPM:** live rpm, peak, and a log saved on the board
- **Motor lab:** torque test from armature inertia, calibration, history, smart coach, WiFi settings
- **Garage:** motor profiles, leaderboard, matched pairs, race-day check, fade test, calculators, result cards, backup, several boards on one screen, shop mode

## Status: please read

- The full v6 sketch compiles, and the break-in engine was tested against a computer model of a motor and charger. An earlier version's break-in coach was used on a real Hyper-Dash 3: over 8 short runs, speeds in the same direction stayed within about 4% of each other. That session showed no break-in gain. **The v6 Autopilot break-in still needs checking on real motors.** The screenshots show simulated data.
- **Restarts:** earlier test builds sometimes restarted by themselves. v6 has not restarted in our own testing. Aim the TCRT5000 so its LED switches cleanly on the mark. If your board does restart, please open an issue with the serial log.
- Resistance, torque and current are estimates. They depend on the armature weight and diameter you enter in Motor lab.

## Parts

| Part | Notes |
|---|---|
| ESP32-S3 dev board | Developed on a Fri3d Badge 2024 clone (ESP32-S3-WROOM-1). Other ESP32-S3 boards should work. |
| TCRT5000 module **or** QRE1113 module | The QRE1113 must be the **analog** version |
| White paint or tape | One mark on the motor's rpm cap or a black tyre |
| Charger or bench supply | Powers the motor only |

## Wiring

| Sensor | VCC | GND | Signal |
|---|---|---|---|
| TCRT5000 | 3V3 | GND | DO → GPIO5 |
| QRE1113 (analog) | 3V3 | GND | OUT → GPIO4 |

**Do not join the charger's motor leads to the board's GND.** The motor needs no wire to the board at all. Power the board from its own USB supply or a power bank, not from the charger's USB port.

## Install

1. Install the **Arduino IDE** and the **esp32 by Espressif Systems** board package (version 3.x).
2. Press **Code → Download ZIP** on GitHub and unzip it. Open `peoples_toolkit_mega/peoples_toolkit_mega.ino`, keeping `page.h` beside it. If you like, fill in `WIFI_SSID` and `WIFI_PASS` (2.4 GHz only), and change `UPDATE_PASS`.
3. Board: *Fri3d Badge 2024 (ESP32-S3-WROOM-1)* or *ESP32S3 Dev Module*. USB CDC On Boot: Enabled. Partition Scheme: *Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS)*.
4. Upload, then open the Serial Monitor at 115200 to see the address.
5. No WiFi set? Join the board's own network `PEOPLES-TOOLKIT-RACE` (password `toolkit123`) and open `http://192.168.4.1`.

## First break-in

1. Put one white mark on the motor's cap and aim the sensor at it. Check the rpm looks right.
2. **Autopilot → Motor DNA → Start.** Follow the blue panel: set the charger, press START on it.
3. Let the motor cool, then choose **One knob** (carbon) or **Copper quick** (copper) and press Start.
4. When it says stop, stop. Let it cool, then run **Motor DNA** again to see what you really gained.

## Safety

Stay within the motor's rated voltage (2.4 to 3.0 V for Tamiya Mini 4WD motors). Do not leave a running motor alone: this board can warn you, but it can't switch the charger off. Check your race's rules on motor treatment.

## Sources

Motor figures are from Tamiya's motor guide. Break-in habits come from what racers have published. The reminder to clean at about 3 million turns comes from [mini4wd_engineer's logging tests](https://note.com/mini4wd_engineer/n/nc135154e13ff).

Tamiya, Mini 4WD, SkyRC and G-Force are trademarks of their owners. This project is not affiliated with any of them.
