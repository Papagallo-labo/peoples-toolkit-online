/*
  People's Toolkit Mega  v2.0
  ------------------------------------------------------------------------------
  One sketch with everything: the speed tester, car torque test, motor RPM
  meter, the motor lab (inertia torque test with spin-up and coast-down curves,
  friction, power, calibration, break-in coach, run history), a drag race with
  pre-stage and stage lights, a Christmas tree, a time slip, dial-your-own
  handicap starts, a solo pass (no internet needed) and an online room where
  friends anywhere in the world race their own machines. Results show live on
  any phone browser over WiFi.

  Written with AI and inputs by Pappagallo Labo.
  Free for anyone to use, copy, modify and share (MIT licence, full text at the
  end of this file). If you improve it, please share it back with everyone.

  Board   : any ESP32-S3 dev board (ESP32-S3-WROOM-1 module)
  Sensor  : one TCRT5000 reflective sensor module (digital DO pin)
            used for every test below

  Wiring (power the sensor from 3V3, never 5V)
    TCRT5000  VCC -> 3V3   GND -> GND   DO  -> GPIO5
    (If your sensor is already wired to GPIO4, change TCRT_PIN below to 4.)

  Libraries: none to install. Everything used comes with the ESP32 board package.

  Arduino IDE settings (tested)
    Board            : Fri3d Badge 2024 (ESP32-S3-WROOM-1)
                       other boards: ESP32S3 Dev Module
    USB CDC On Boot  : Enabled
    Flash Mode       : QIO 80MHz      Flash Size: 16MB      PSRAM: OPI PSRAM
    Partition Scheme : Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS)
                       (any scheme with SPIFFS works; it holds the RPM log)

  Use
    1. Set WIFI_SSID, WIFI_PASS and RACE_HOST below (2.4 GHz WiFi or a phone
       hotspot that has internet).
    2. Upload, then open the Serial Monitor at 115200 baud to see the address.
    3. On a phone on the same network open  http://peoplestoolkit-race.local
       or that IP.
    4. No network after 15 s? The board makes its own: PEOPLES-TOOLKIT-RACE,
       password toolkit123, page at  http://192.168.4.1
       Everything works there except the online race, which needs internet.
    5. The WiFi name and password can be changed later from the page
       (Motor lab tab, Settings). The board remembers them. If you edit the
       two lines below and upload again, the lines in the sketch win.

  Three tabs
    Speed tester : tyre speed, gearing, drag race, car torque test
    Motor RPM    : motor rpm meter and the flash log that survives WiFi dropouts
    Motor lab    : motor torque test from the armature inertia, washer
                   calibration, break-in coach, run history, saved settings

  Drag race (1/32 scale: 60 ft = 0.57 m, 1/8 mile = 6.29 m, 1/4 mile = 12.57 m)
    Stop the wheel, press Start (or Solo pass), roll it to the first white line
    (pre-stage light) and on to the next (stage light). When everyone is staged
    the tree runs. Leaving the line before your green is a red light. The board
    times everything from its own pulses: reaction time, 60 ft, 1/8, 1/4 and
    elapsed time, with a time slip at the end. Dial your own: each racer enters
    a dial-in time, the slower dial leaves first, and running quicker than your
    dial is a breakout. More white lines on the tyre give finer times.
  Online race
    RACE_HOST is the address of your own free race server (the
    peoples-toolkit-race-server folder, deployed on Render). Everyone who types
    the same room code races together. Each board only sends its staging state,
    distance, speed and time slip. Nothing else leaves your WiFi.

  Torque tests (torque = inertia x angular acceleration, no load cell needed)
    Speed tester tab : car on a stand, wheels free, sensor on the tyre line
    Motor lab tab    : motor on a stand, sensor on a mark on the shaft. Enter
                       the armature weight and diameter. Press Arm, switch the
                       motor on, hold full speed, switch it off and let it
                       coast. The page fits the spin-up for stall torque and
                       the coast-down for friction, then draws torque and
                       power curves with an uncertainty figure.
    All are estimates. Use the same setup when comparing motors.

  Reliability
    - Pulses are timestamped in an IRAM interrupt, so WiFi and flash writes
      can't disturb the timing.
    - Chatter guard: a sensor sitting on the edge of a line can switch on and
      off thousands of times a millisecond and freeze the chip. When that
      happens the input pauses for a moment and the page shows a warning.
    - The Motor lab adds a second filter for noisy sensors: pulses closer than
      a set Max rpm are dropped, and above 3000 rpm any pulse that arrives
      sooner than 45% of the normal spacing is dropped.
    - A phone that sleeps or walks away can't stall the board: slow
      viewers are skipped and dropped, and the page reconnects by itself.
*/

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <type_traits>
#include <errno.h>
#include "lwip/sockets.h"
#include "driver/gpio.h"
#include "soc/gpio_struct.h"
#include "esp_timer.h"

// ===================== USER SETTINGS =====================
const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

const char* AP_SSID = "PEOPLES-TOOLKIT-RACE";   // fallback network made by the board
const char* AP_PASS = "toolkit123";      // 8+ characters

// Address of your race server, e.g. "my-race-server.onrender.com"
// (no https://, no trailing slash). See the race server README.
const char* RACE_HOST = "YOUR-RACE-SERVER.onrender.com";

#define TCRT_PIN   5                     // TCRT5000 DO
#define TCRT_EDGE  GPIO_INTR_NEGEDGE     // DO goes LOW over white. Use GPIO_INTR_POSEDGE if yours is inverted.
// =========================================================

// Timing (rarely needs changing)
#define MIN_PULSE_US        150      // edges closer than this are ignored (glitch filter)
#define WINDOW_US           100000   // averaging window for the pulse rate
#define TIMEOUT_US          600000   // no pulse for this long -> rate = 0
#define STORM_EDGES_PER_MS  50       // more raw edges than this in 1 ms = chattering sensor
#define STORM_PAUSE_US      20000    // input paused this long after chatter
#define SEND_MS             50       // stream rate to the page (20 Hz)
#define CALC_INTERVAL_US    10000    // rates recalculated / logged at 100 Hz

#define RING_SIZE   256
#define RING_MASK   (RING_SIZE - 1)
#define MAX_CLIENTS 4
#define CH_TCRT     0
#define NUM_CH      1

// One pulse input. Everything the interrupt touches lives in internal RAM.
struct PulseChannel {
  volatile uint32_t ring[RING_SIZE];   // pulse timestamps (us)
  volatile uint32_t head;              // total accepted pulses
  volatile uint32_t lastPeriod;
  volatile uint32_t winStart;          // chatter guard window
  volatile uint32_t winEdges;
  volatile uint32_t trips;             // times the chatter guard paused this input
  volatile uint32_t pausedAt;
  volatile bool     paused;
  gpio_num_t        pin;
};
DRAM_ATTR PulseChannel ch[NUM_CH];
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

bool sensorOn = true;
bool online = false;      // true = joined your WiFi, false = running its own network
uint32_t sentHead = 0;    // pulses already streamed to the page
float hzNow = 0;          // latest pulse rate (updated at 100 Hz)
uint32_t nNow = 0;        // pulse count

WebServer server(80);
WiFiServer sseServer(81);
WiFiClient clients[MAX_CLIENTS];
uint8_t stalls[MAX_CLIENTS];

// Settings kept on the board (flash): the WiFi login and the Motor lab numbers
Preferences prefs;
String wifiSsid, wifiPass;

// ---------------------------------------------------------
// Turn one pin's interrupt off with a plain register write.
// Safe inside an IRAM interrupt, even while flash is being written.
static inline void IRAM_ATTR pinIntrOff(gpio_num_t pin) {
  typedef std::remove_cv<std::remove_reference<decltype(GPIO.pin[0])>::type>::type PinReg;
  PinReg r;
  r.val = GPIO.pin[pin].val;
  r.int_ena = 0;
  GPIO.pin[pin].val = r.val;
}

// Pulse capture. Runs from IRAM with a 1 us timestamp.
// An edge closer than 1/4 of the previous period (or MIN_PULSE_US) is ignored.
void IRAM_ATTR onPulse(void* arg) {
  PulseChannel* c = (PulseChannel*)arg;
  uint32_t now = (uint32_t)esp_timer_get_time();
  portENTER_CRITICAL_ISR(&mux);

  // Chatter guard
  if (now - c->winStart >= 1000) { c->winStart = now; c->winEdges = 0; }
  c->winEdges = c->winEdges + 1;
  if (c->winEdges > STORM_EDGES_PER_MS) {
    pinIntrOff(c->pin);
    c->paused = true;
    c->pausedAt = now;
    c->trips = c->trips + 1;
    portEXIT_CRITICAL_ISR(&mux);
    return;
  }

  uint32_t h = c->head;
  if (h == 0) {
    c->ring[0] = now;
    c->lastPeriod = 0;
    c->head = 1;
  } else {
    uint32_t dt = now - c->ring[(h - 1) & RING_MASK];
    bool restart = dt > TIMEOUT_US;                 // first edge after standstill
    uint32_t lock = restart ? 0 : (c->lastPeriod >> 2);
    if (lock < MIN_PULSE_US) lock = MIN_PULSE_US;
    if (dt >= lock) {
      c->lastPeriod = restart ? 0 : dt;
      c->ring[h & RING_MASK] = now;
      c->head = h + 1;
    }
  }
  portEXIT_CRITICAL_ISR(&mux);
}

void setupInput(int c, gpio_num_t pin, gpio_int_type_t edge) {
  ch[c].pin = pin;
  gpio_config_t io = {};
  io.pin_bit_mask = 1ULL << pin;
  io.mode = GPIO_MODE_INPUT;
  io.pull_up_en = GPIO_PULLUP_ENABLE;
  io.pull_down_en = GPIO_PULLDOWN_DISABLE;
  io.intr_type = edge;
  gpio_config(&io);
  gpio_isr_handler_add(pin, onPulse, (void*)&ch[c]);
}

// Re-enable an input that the chatter guard paused
void serviceChatter() {
  uint32_t now = (uint32_t)esp_timer_get_time();
  for (int c = 0; c < NUM_CH; c++) {
    bool resume = false;
    portENTER_CRITICAL(&mux);
    if (ch[c].paused && (uint32_t)(now - ch[c].pausedAt) >= STORM_PAUSE_US) {
      ch[c].paused = false;
      resume = sensorOn;
    }
    portEXIT_CRITICAL(&mux);
    if (resume) gpio_intr_enable(ch[c].pin);
  }
}

// Pulse rate in Hz, averaged over the last ~WINDOW_US of pulses.
float computeHz(int c, uint32_t &pulses) {
  uint32_t snap[RING_SIZE];
  uint32_t h;
  portENTER_CRITICAL(&mux);
  h = ch[c].head;
  for (int i = 0; i < RING_SIZE; i++) snap[i] = ch[c].ring[i];
  portEXIT_CRITICAL(&mux);

  pulses = h;
  if (h < 2) return 0;

  uint32_t now = (uint32_t)esp_timer_get_time();
  uint32_t newest = snap[(h - 1) & RING_MASK];
  uint32_t sinceLast = now - newest;
  if (sinceLast > TIMEOUT_US) return 0;

  int avail = (h < RING_SIZE) ? (int)h : RING_SIZE;
  int k = 0;
  uint32_t span = 0;
  while (k < avail - 1) {
    uint32_t a = snap[(h - 1 - k) & RING_MASK];
    uint32_t b = snap[(h - 2 - k) & RING_MASK];
    if (a - b > TIMEOUT_US) break;       // gap = stopped, don't average across it
    k++;
    span = newest - b;
    if (span >= WINDOW_US) break;
  }
  if (k == 0 || span == 0) return 0;

  float hz = k * 1e6f / (float)span;

  // Pulse is overdue (slowing down): let the reading decay instead of freezing
  float period = (float)span / (float)k;
  if (sinceLast > 1.5f * period) {
    float cap = 1e6f / (float)sinceLast;
    if (cap < hz) hz = cap;
  }
  return hz;
}

void setSensor(bool on) {
  if (on == sensorOn) return;
  sensorOn = on;
  for (int c = 0; c < NUM_CH; c++) {
    if (on) {
      portENTER_CRITICAL(&mux);
      ch[c].head = 0;
      ch[c].lastPeriod = 0;
      ch[c].paused = false;
      portEXIT_CRITICAL(&mux);
      gpio_intr_enable(ch[c].pin);
    } else {
      gpio_intr_disable(ch[c].pin);
    }
  }
}

// ---------------------------------------------------------
// Flash CSV log (LittleFS): t_ms,rpm at 100 Hz
const char* logPath = "/rpm_log.csv";
const uint32_t fsReserve = 16384;
bool fsOk = false;
File logFile;
bool logging = false, logFull = false;
uint32_t logStartUs = 0, logBytes = 0, logBudget = 0, logRows = 0;
float logPpr = 1;
char logBuf[4096];
size_t logLen = 0;

void flushLog() {
  if (logLen > 0 && logFile) {
    logFile.write((const uint8_t*)logBuf, logLen);
    logBytes += logLen;
    logLen = 0;
  }
}

void stopLog() {
  if (!logging) return;
  flushLog();
  logFile.close();
  logging = false;
}

void startLog(float ppr) {
  if (logging || !fsOk) return;
  logPpr = ppr > 0 ? ppr : 1;
  LittleFS.remove(logPath);
  logFile = LittleFS.open(logPath, FILE_WRITE);
  if (!logFile) return;
  const char* hdr = "t_ms,rpm\n";
  logFile.print(hdr);
  logBytes = strlen(hdr);
  logLen = 0;
  logRows = 0;
  logFull = false;
  uint32_t freeB = LittleFS.totalBytes() - LittleFS.usedBytes();
  logBudget = (freeB > fsReserve) ? (freeB - fsReserve) : 0;
  logStartUs = (uint32_t)esp_timer_get_time();
  logging = true;
}

void handleLog() {
  if (server.arg("v").toInt() != 0) startLog(server.arg("ppr").toFloat());
  else stopLog();
  server.send(204, "text/plain", "");
}

// "rec,sizeBytes,rows,full,storageOk"
void handleLogState() {
  uint32_t size = 0;
  if (logging) {
    size = logBytes + logLen;
  } else if (fsOk) {
    File f = LittleFS.open(logPath, FILE_READ);
    if (f) { size = f.size(); f.close(); }
  }
  server.send(200, "text/plain",
              String(logging ? 1 : 0) + "," + String(size) + "," + String(logRows) + "," +
              String(logFull ? 1 : 0) + "," + String(fsOk ? 1 : 0));
}

void handleLogDownload() {
  stopLog();                                           // finish the file first
  File f = fsOk ? LittleFS.open(logPath, FILE_READ) : File();
  if (!f) { server.send(404, "text/plain", "No log saved"); return; }
  server.sendHeader("Content-Disposition", "attachment; filename=rpm_log.csv");
  server.streamFile(f, "text/csv");
  f.close();
}

void handleLogClear() {
  stopLog();
  if (fsOk) LittleFS.remove(logPath);
  logRows = 0;
  logFull = false;
  server.send(204, "text/plain", "");
}

// ---------------------------------------------------------
// WiFi login and Motor lab settings, saved on the board
void loadWifi() {
  prefs.begin("ptk", false);
  String base = String(WIFI_SSID) + "\n" + String(WIFI_PASS);
  if (prefs.getString("base", "") != base) {       // the sketch was edited: its WiFi lines win
    prefs.remove("ssid");
    prefs.remove("pass");
    prefs.putString("base", base);
  }
  wifiSsid = prefs.getString("ssid", WIFI_SSID);
  wifiPass = prefs.getString("pass", WIFI_PASS);
}

// "WiFi name" then a new line, then the Motor lab settings text. The password is never sent.
void handleLab() {
  String ss = wifiSsid;
  ss.replace("\r", "");
  ss.replace("\n", "");
  server.send(200, "text/plain", ss + "\n" + prefs.getString("motor", ""));
}

void handleLabSave() {
  String m = server.arg("m");
  if (m.length() > 600) { server.send(413, "text/plain", "Too long"); return; }
  prefs.putString("motor", m);
  server.send(200, "text/plain", "ok");
}

void handleWifi() {
  String ss = server.arg("ssid"), pw = server.arg("pass");
  if (ss.length() == 0 || ss.length() > 32 || pw.length() > 63) {
    server.send(400, "text/plain", "Bad WiFi name or password");
    return;
  }
  prefs.putString("ssid", ss);
  prefs.putString("pass", pw);
  server.send(200, "text/plain", "Saved. Restarting...");
  delay(500);
  ESP.restart();
}

// ---------------------------------------------------------
// Server-Sent Events on port 81 (hand-rolled, no libraries)
void acceptClients() {
  WiFiClient c = sseServer.available();
  if (!c) return;

  c.setTimeout(50);
  uint32_t t0 = millis();
  while (c.connected() && millis() - t0 < 100) {      // swallow request headers
    if (!c.available()) { delay(1); continue; }
    String line = c.readStringUntil('\n');
    if (line.length() <= 1) break;
  }
  c.print("HTTP/1.1 200 OK\r\n"
          "Content-Type: text/event-stream\r\n"
          "Cache-Control: no-cache\r\n"
          "Connection: keep-alive\r\n"
          "Access-Control-Allow-Origin: *\r\n\r\n"
          "retry: 1000\n\n");
  c.setNoDelay(true);

  for (int i = 0; i < MAX_CLIENTS; i++) {
    if (!clients[i].connected()) {
      clients[i].stop();
      clients[i] = c;
      stalls[i] = 0;
      return;
    }
  }
  c.stop();   // full
}

// Non-blocking send: a slow or sleeping phone is skipped, then dropped after ~3 s
void broadcast(const char* msg, size_t len) {
  for (int i = 0; i < MAX_CLIENTS; i++) {
    if (!clients[i]) continue;
    if (!clients[i].connected()) { clients[i].stop(); continue; }
    int r = lwip_send(clients[i].fd(), msg, len, MSG_DONTWAIT);
    if (r == (int)len) { stalls[i] = 0; continue; }
    if (r < 0 && (errno == EAGAIN || errno == EWOULDBLOCK) && ++stalls[i] < 60) continue;
    clients[i].stop();          // error, half-sent frame, or stuck: the page reconnects by itself
    stalls[i] = 0;
  }
}

void printNetInfo() {
  if (online) {
    Serial.print(WiFi.status() == WL_CONNECTED ? "Open  http://" : "WiFi lost, was  http://");
    Serial.print(WiFi.localIP());
    Serial.println("   or   http://peoplestoolkit-race.local");
  } else {
    Serial.print("Own network PEOPLES-TOOLKIT-RACE, open  http://");
    Serial.println(WiFi.softAPIP());
  }
}

// ---------------------------------------------------------
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>People's Toolkit Mega</title>
<style>
:root{--bg:#0e1116;--card:#171c24;--line:#2a323e;--txt:#e8edf3;--mut:#8b96a5;--acc:#3ddc97;--bad:#ff5c5c;--tx:#e8edf3;--mu:#8b96a5;--ac:#39d0ff;--ok:#3fb950;--wa:#e3b341;--er:#f85149;--tq:#ff7ad9;--pw:#ffd166;--fr:#a78bfa}
*{box-sizing:border-box}
body{margin:0 auto;max-width:760px;padding:12px;background:var(--bg);color:var(--txt);font:15px/1.4 system-ui,-apple-system,Segoe UI,sans-serif}
header{display:flex;justify-content:space-between;align-items:center;gap:8px;margin-bottom:10px}
h1{font-size:16px;margin:0;line-height:1.2}
header button{padding:6px 10px;white-space:nowrap}
.dot{display:inline-block;width:10px;height:10px;border-radius:50%;background:var(--bad);margin-right:8px}
.dot.ok{background:var(--acc)}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:12px;margin-bottom:10px}
.hero{text-align:center}
.big{font-size:76px;font-weight:700;line-height:1.05;font-variant-numeric:tabular-nums;color:var(--acc)}
.unit{font-size:22px;color:var(--mut);margin-left:8px;font-weight:500}
.tabs{display:flex;gap:6px;justify-content:center;margin-bottom:6px}
button,select,input{font:inherit;color:var(--txt);background:#0f141b;border:1px solid var(--line);border-radius:8px;padding:8px 12px}
button{cursor:pointer}
button.on,.tabs button.on{background:var(--acc);color:#04130c;border-color:var(--acc);font-weight:600}
button.off,button.rec{background:var(--bad);border-color:var(--bad);color:#fff}
a.btn{flex:1;font:inherit;color:var(--txt);background:#0f141b;border:1px solid var(--line);border-radius:8px;padding:8px 12px;text-decoration:none;text-align:center}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.grid .card{margin:0}
label{display:block;color:var(--mut);font-size:12px;margin-bottom:2px}
.grid b,.row b{font-size:22px;font-variant-numeric:tabular-nums}
canvas{width:100%;height:180px;display:block}
.row{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:10px}
.row>div{display:flex;flex-direction:column;gap:6px}
.row select,.row input{width:100%}
.btns{display:flex;gap:8px}
.btns button{flex:1}
small{color:var(--mut);display:block;margin-top:8px}
section{margin-top:10px}
#warn{display:none;border-color:var(--bad);color:var(--bad);font-weight:600}
.tree{display:flex;flex-direction:column;align-items:center;gap:6px;padding:8px 10px;background:#05070a;border:1px solid var(--line);border-radius:10px}
.tree i{display:block;border-radius:50%;background:#1d242e}
.tree .s{width:12px;height:12px}
.tree .a,.tree .g{width:28px;height:28px}
.tree .r{width:18px;height:18px}
.tree .s.on{background:#dfe6ee;box-shadow:0 0 8px #dfe6ee}
.tree .a.on{background:#ffb020;box-shadow:0 0 14px #ffb020}
.tree .g.on{background:#3ddc97;box-shadow:0 0 14px #3ddc97}
.tree .r.on{background:#ff5c5c;box-shadow:0 0 14px #ff5c5c}
.slip{max-width:340px;margin:14px auto 0;padding:12px 16px;background:#f3efe3;color:#1b1b1b;border-radius:4px;font:14px/1.7 ui-monospace,Menlo,Consolas,monospace}
.slip div{display:flex;justify-content:space-between;gap:12px}
.slip .sh{display:block;text-align:center;letter-spacing:3px;margin-bottom:4px}
.slip hr{border:0;border-top:1px dashed #777;margin:6px 0}
#viewLab .pills{display:flex;gap:6px;flex-wrap:wrap}
#viewLab .pill{padding:2px 9px;border-radius:99px;font-size:12px;border:1px solid var(--line);color:var(--mu);font-variant-numeric:tabular-nums}
#viewLab .pill.on{color:var(--ok);border-color:#2f6f3a}
#viewLab .pill.off{color:var(--er);border-color:#7a2d2a}
#viewLab .card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:14px}
#viewLab .card h2{font-size:12px;text-transform:uppercase;letter-spacing:.09em;color:var(--mu);margin:0 0 10px;font-weight:600}
#viewLab .wide{grid-column:1/-1}
#viewLab .big{font:700 72px/1 ui-monospace,Menlo,Consolas,monospace;color:var(--ac);text-align:center;font-variant-numeric:tabular-nums;letter-spacing:-.02em}
#viewLab .big .u{font-size:18px;color:var(--mu);font-weight:500;margin-left:6px}
#viewLab .stats{display:grid;grid-template-columns:repeat(auto-fit,minmax(100px,1fr));gap:6px;margin:12px 0}
#viewLab .stat{background:var(--bg);border:1px solid var(--line);border-radius:10px;padding:7px 8px;text-align:center}
#viewLab .stat b{display:block;font:600 19px ui-monospace,Menlo,monospace;font-variant-numeric:tabular-nums}
#viewLab .stat span{font-size:11px;color:var(--mu)}
#viewLab button,#viewLab select,#viewLab input{font:inherit;color:var(--tx);background:#1d2530;border:1px solid var(--line);border-radius:9px;padding:7px 11px}
#viewLab input{width:100%}
#viewLab button{cursor:pointer}
#viewLab button:hover{border-color:var(--ac)}
#viewLab button:disabled{opacity:.45;cursor:default}
#viewLab button.pri{background:#1f6feb;border-color:#1f6feb}
#viewLab button.go{background:#238636;border-color:#238636}
#viewLab button.dan{background:#b62324;border-color:#b62324}
#viewLab .row{display:flex;flex-wrap:wrap;gap:6px;align-items:center;margin:8px 0}
#viewLab .sp{flex:1}
#viewLab canvas{width:100%;height:270px;display:block;background:var(--bg);border:1px solid var(--line);border-radius:10px;touch-action:none}
#viewLab canvas.tall{height:320px}
#viewLab .state{padding:10px 12px;border-radius:10px;border:1px dashed var(--line);margin:8px 0;font-weight:600}
#viewLab .state.armed{border-color:var(--wa);color:var(--wa)}
#viewLab .state.rec{border-color:var(--ok);color:var(--ok)}
#viewLab ol{margin:4px 0 8px 18px;padding:0;color:var(--mu)}
#viewLab ol li{margin:2px 0}
#viewLab .res{display:grid;grid-template-columns:repeat(auto-fit,minmax(140px,1fr));gap:6px;margin:10px 0}
#viewLab .res div{background:var(--bg);border:1px solid var(--line);border-radius:10px;padding:8px}
#viewLab .res b{display:block;font:600 20px ui-monospace,Menlo,monospace;font-variant-numeric:tabular-nums}
#viewLab .res span{font-size:11px;color:var(--mu)}
#viewLab .res .hl{border-color:var(--tq)}
#viewLab .res .hl b{color:var(--tq)}
#viewLab .warn{color:var(--wa);font-size:13px;margin:4px 0}
#viewLab .err{color:var(--er);font-weight:600}
#viewLab table{width:100%;border-collapse:collapse;font-size:13px;font-variant-numeric:tabular-nums}
#viewLab th,#viewLab td{padding:6px 6px;border-bottom:1px solid var(--line);text-align:right;white-space:nowrap}
#viewLab th:first-child,#viewLab td:first-child,#viewLab th:nth-child(2),#viewLab td:nth-child(2){text-align:left}
#viewLab th{color:var(--mu);font-weight:500;font-size:12px}
#viewLab .tw{overflow-x:auto}
#viewLab .grid2{display:grid;grid-template-columns:1fr 1fr;gap:8px}
#viewLab label{font-size:12px;color:var(--mu);display:block}
#viewLab label input{margin-top:3px}
#viewLab .note{font-size:12px;color:var(--mu)}
#viewLab .mono{font-family:ui-monospace,Menlo,monospace}
#m_toast{position:fixed;left:50%;bottom:18px;transform:translateX(-50%);background:#30363d;color:#fff;padding:10px 16px;border-radius:10px;opacity:0;transition:opacity .25s;pointer-events:none;z-index:9;max-width:90%}
#m_toast.show{opacity:1}
#viewLab .card{margin-bottom:10px}
</style></head><body>
<header>
  <h1 data-i="title">People's Toolkit Mega</h1>
  <div style="display:flex;align-items:center;gap:6px"><span id="dot" class="dot"></span><button id="sens" class="on">Sensor ON</button></div>
</header>
<div class="tabs" id="modes" style="margin-bottom:10px">
  <button data-m="speed" data-i="mSpeed">Speed tester</button><button data-m="tach" data-i="mTach">Motor RPM</button><button data-m="lab" data-i="mLab">Motor lab</button>
</div>
<div id="warn" class="card" data-i="warn">Sensor signal is chattering</div>

<div id="viewSpeed">

<div class="card hero">
  <div class="tabs" id="tabs">
    <button data-u="kmh">km/h</button><button data-u="mph">mph</button><button data-u="ms">m/s</button>
  </div>
  <div class="big"><span id="spd">0.0</span><span class="unit" id="spdU">km/h</span></div>
</div>

<div class="grid">
  <div class="card"><label data-i="lRpm">Tire RPM</label><b id="rpm">0</b></div>
  <div class="card"><label data-i="lMrpm">Motor RPM (from gearing)</label><b id="mrpm">0</b></div>
  <div class="card"><label data-i="lPk">Peak speed</label><b id="pk">0.0</b></div>
  <div class="card"><label data-i="lPkm">Peak motor RPM</label><b id="pkm">0</b></div>
  <div class="card"><label data-i="lHz">Line pulse rate</label><b id="hz">0.0 Hz</b></div>
  <div class="card"><label data-i="lDist">Rolled distance</label><b id="dist">0.0 m</b></div>
</div>

<section class="card"><label data-i="lChart">Speed, last 10 s</label><canvas id="chart"></canvas></section>

<section class="card">
  <div class="row">
    <div><label data-i="lOD">Tire OD (mm)</label>
      <select id="selOD"></select>
      <input id="inOD" type="number" step="0.1" min="5" max="60" data-ip="phOD" placeholder="OD in mm" style="display:none">
    </div>
    <div><label data-i="lGear">Gear ratio</label>
      <select id="selGear"></select>
      <input id="inGear" type="number" step="0.01" min="1" max="12" data-ip="phGear" placeholder="ratio, e.g. 4.2" style="display:none">
    </div>
  </div>
  <div class="row">
    <div><label data-i="lLines">White lines on tire</label>
      <select id="selLines"><option>1</option><option>2</option><option>3</option><option>4</option></select>
    </div>
    <div class="btns" style="align-self:end">
      <button id="reset" data-i="bReset">Reset run</button>
      <button id="csv">CSV</button>
    </div>
  </div>
  <small data-i="nSpeed">Speed is the free-spinning tire speed (OD x tire RPM), not on-track speed under load. Measure your real OD with calipers. Changing OD, gearing or line count resets the run.</small>
</section>

<section class="card">
  <label data-i="lRace">Drag race</label>
  <div class="row">
    <div><input id="rRoom" placeholder="Room code (online)" maxlength="8"></div>
    <div><input id="rName" placeholder="Your name" maxlength="16"></div>
  </div>
  <div class="row">
    <div><label>Distance (1/32 scale)</label><select id="rTgt"><option value="0.57">60 ft (0.57 m)</option><option value="6.29">1/8 mile (6.29 m)</option><option value="12.57" selected>1/4 mile (12.57 m)</option><option value="10">10 m</option><option value="20">20 m</option><option value="30">30 m</option><option value="50">50 m</option><option value="100">100 m</option><option value="custom">Custom</option></select></div>
    <div><label>Dial-in time (s)</label><input id="rDial" type="number" step="0.001" min="0.3" max="120" placeholder="optional"></div>
  </div>
  <input id="rLen" type="number" step="0.01" min="0.5" max="200" placeholder="Run length in metres (0.5 to 200)" style="display:none;width:100%;margin-bottom:10px">
  <div class="row">
    <div><label>Starting lights</label><select id="rTreeSel"><option value="sport">Sportsman tree</option><option value="pro">Pro tree</option></select></div>
    <div><label>Stage roll (white lines)</label><select id="rStgK"><option value="1">1</option><option value="2">2</option><option value="3">3</option><option value="4">4</option></select></div>
  </div>
  <label style="display:flex;gap:6px;align-items:center"><input type="checkbox" id="rBr" style="width:auto"> Dial your own online: the slower dial leaves first</label>
  <label style="display:flex;gap:6px;align-items:center"><input type="checkbox" id="rSnd" style="width:auto"> Sound</label>
  <div class="row" style="margin-top:8px">
    <div><button id="rBtn">Join</button></div>
    <div><button id="rStart">Start</button></div>
    <div><button id="rSolo">Solo pass</button></div>
  </div>
  <div id="rStat" style="font-weight:600;margin:8px 0">Not connected</div>
  <div style="display:flex;gap:14px"><div id="rTree"></div><div id="rList" style="flex:1"></div></div>
  <div id="rSlip"></div>
  <small data-i="nRace">Solo pass works anywhere. Online racing needs a room code and a WiFi network with internet. Stop the wheel, press Start (or Solo pass), then roll it to the first white line (pre-stage) and on to the next (stage). When everyone is staged the lights start. Leaving the line before your green is a red light. Times are measured by the board from the white-line pulses, so use several white lines for finer reaction and elapsed times. Distance is tyre OD x revolutions from the settings above, scaled 1/32: 60 ft is 0.57 m, 1/8 mile 6.29 m, 1/4 mile 12.57 m. Dial your own: everyone enters a dial-in time, the slower dial leaves first, and running quicker than your dial is a breakout.</small>
</section>

<section class="card">
  <label data-i="lTq">Torque test (car on a stand, wheels free, sensor on the tire line)</label>
  <div class="hero">
    <div class="big" style="font-size:48px"><span id="qTl">--</span><span class="unit">&micro;N&middot;m</span></div>
    <small id="qMsg">--</small>
  </div>
  <div class="row" style="margin-top:10px">
    <div><label data-i="lTqm">Peak torque (mN&middot;m)</label><b id="qTlm">--</b></div>
    <div><label data-i="lQrpm">Live motor RPM</label><b id="qRpm">0</b></div>
  </div>
  <div class="row">
    <div><label data-i="lPkR">Peak torque happened at</label><b id="qPkR" style="font-size:16px">--</b></div>
    <div><label data-i="lTop">Top motor RPM reached</label><b id="qTop">--</b></div>
  </div>
  <canvas id="qChart"></canvas>
  <div class="row" style="margin-top:10px">
    <div><label data-i="lMass">Mass of one wheel + tire (g)</label><input id="qMass" type="number" step="0.01" min="0"></div>
    <div><label data-i="lWh">Driven wheels</label><select id="qWh"><option>2</option><option>4</option></select></div>
  </div>
  <div class="row">
    <div><label data-i="lK">Wheel shape</label><select id="qK"><option value="0.5" data-i="kDisc">Solid disc</option><option value="0.75" data-i="kRim">Mostly rim and tire</option><option value="1" data-i="kRing">Thin ring</option></select></div>
    <div><label data-i="lScale">Calibration factor (1.00 = none)</label><input id="qScale" type="number" step="0.01" min="0.01"></div>
  </div>
  <div class="btns"><button id="qArm" class="on" data-i="bArm">Arm</button><button id="qClr" data-i="bClr">Clear</button><button id="qCsv">CSV</button></div>
  <small data-i="nTq">Uses the tire OD, gear ratio and white-line count set above. Torque is shown at the motor shaft, and the card reports the peak of the run. Only the wheels' inertia is counted, so expect it to read low: raise the calibration factor if you know the true value. 1 mN&middot;m = 1000 &micro;N&middot;m. Use fresh batteries or a 2.4-3.0 V supply.</small>
</section>

</div>

<div id="viewTach" style="display:none">
  <div class="card hero">
    <label data-i="lTrpm">Motor RPM</label>
    <div class="big"><span id="tRpm">0</span><span class="unit">RPM</span></div>
  </div>
  <div class="grid">
    <div class="card"><label data-i="lTpk">Peak RPM</label><b id="tPk">0</b></div>
    <div class="card"><label data-i="lThz">Pulse rate</label><b id="tHz">0.0 Hz</b></div>
  </div>
  <section class="card"><label data-i="lTchart">RPM, last 10 s</label><canvas id="tChart"></canvas></section>
  <section class="card">
    <div class="row">
      <div><label data-i="lPpr">Pulses per revolution</label><input id="tPpr" type="number" min="1" max="360" step="1"></div>
      <div></div>
    </div>
    <div id="tLs" style="color:var(--mut);margin:4px 0 10px">--</div>
    <div class="btns"><button id="tLogBtn">Start log</button><a class="btn" href="/log.csv" download="rpm_log.csv" data-i="bDl">Download CSV</a></div>
    <div class="btns" style="margin-top:8px"><button id="tPkRst" data-i="bPkRst">Reset peak</button><button id="tClr" data-i="bDel">Delete log</button></div>
    <small data-i="nTach">Put one strip of white tape (or an evenly spaced set) on the motor shaft, point the sensor at it and set the pulses per revolution. The log is saved on the board (t_ms,rpm at 100 Hz), so a WiFi dropout can't lose data. Starting a new log overwrites the saved one.</small>
  </section>
  <section class="card">
    <small style="margin:0">Motor torque test: open the <b>Motor lab</b> tab. It uses the armature weight and diameter, fits the spin-up and the coast-down, and draws torque and power curves.</small>
  </section>
</div>

<div id="viewLab" style="display:none">


<div class="pills" style="margin-bottom:10px"><span id="m_pConn" class="pill off">offline</span><span id="m_pFps" class="pill">0 samples/s</span><span id="m_pLost" class="pill">0 chatter trips</span></div>
<section class="card">
  <h2>Live</h2>
  <div class="big"><span id="m_rpm">0</span><span class="u">rpm</span></div>
  <div class="stats">
    <div class="stat"><b id="m_sPeak">0</b><span>Peak rpm</span></div>
    <div class="stat"><b id="m_sAvg">0</b><span>Avg 1 s</span></div>
    <div class="stat"><b id="m_sTq">0.00</b><span>Torque mN·m</span></div>
    <div class="stat"><b id="m_sRps">0</b><span>rev / s</span></div>
    <div class="stat"><b id="m_sGl">0</b><span>Glitches</span></div>
  </div>
  <div class="stats" style="margin-top:0">
    <div class="stat" style="border-color:#1f6feb"><b id="m_pRpm">—</b><span>Precision rpm (1 s gate)</span></div>
    <div class="stat" style="border-color:#1f6feb"><b id="m_pMean">—</b><span>Mean of last 10 gates</span></div>
    <div class="stat"><b id="m_pSd">—</b><span>± 1σ (gate to gate)</span></div>
    <div class="stat"><b id="m_pRip">—</b><span>Ripple ± 1σ (4 ms)</span></div>
  </div>
  <div class="row">
    <button id="m_bPeak">Reset peak</button>
    <button id="m_bRec">● Record CSV</button>
  </div>
  <p class="note">Torque here is live I·α: positive while speeding up, negative while slowing down. Use the torque test for stall torque.</p>
</section>

<section class="card">
  <h2>Live chart · 4 ms samples</h2>
  <div class="row">
    <select id="m_win"><option value="2">2 s</option><option value="5" selected>5 s</option><option value="10">10 s</option><option value="20">20 s</option><option value="30">30 s</option></select>
    <label style="display:flex;gap:5px;align-items:center;color:var(--tx)"><input type="checkbox" id="m_showTq" checked style="width:auto"> torque</label>
    <span class="sp"></span>
    <button id="m_bPause">Pause</button>
  </div>
  <canvas id="m_cLive" class="tall"></canvas>
</section>

<section class="card wide">
  <h2>Torque test · from armature inertia</h2>
  <div class="grid2" style="grid-template-columns:repeat(auto-fit,minmax(250px,1fr))">
    <div>
      <ol>
        <li>Motor stopped, battery fresh, nothing on the shaft but the RPM cap.</li>
        <li>Press <b>Arm</b>.</li>
        <li>Switch the motor <b>ON</b>, let it reach full speed and hold it 3–5 s (fast motors need longer).</li>
        <li>Switch it <b>OFF</b> and let it coast to a stop. Don't touch it.</li>
      </ol>
      <label>Motor name / note<input id="m_label" placeholder="e.g. Motor A, 2.4 V"></label>
      <div class="row">
        <button id="m_bArm" class="pri">Arm</button>
        <button id="m_bCancel">Cancel</button>
      </div>
      <div id="m_state" class="state">Idle</div>
      <div class="note mono" id="m_iNote"></div>
    </div>
    <div>
      <div id="m_resMsg"></div>
      <div class="res" id="m_res">
        <div class="hl"><b id="m_rStall">—</b><span>Stall torque mN·m</span></div>
        <div class="hl"><b id="m_rStallG">—</b><span>Stall torque g·cm</span></div>
        <div class="hl"><b id="m_rUnc">—</b><span>Uncertainty ± (95%)</span></div>
        <div><b id="m_rNoLoad">—</b><span>No-load rpm</span></div>
        <div><b id="m_rPow">—</b><span>Peak output W</span></div>
        <div><b id="m_rFric">—</b><span>Friction @ full speed mN·m</span></div>
        <div><b id="m_rGross">—</b><span>Stall incl. friction mN·m</span></div>
        <div><b id="m_rTau">—</b><span>Time constant ms</span></div>
        <div><b id="m_rT90">—</b><span>0→90% time ms</span></div>
        <div><b id="m_rR2">—</b><span>Fit R²</span></div>
        <div><b id="m_rPul">—</b><span>Pulses / glitches</span></div>
      </div>
    </div>
  </div>
  <div class="grid2" style="grid-template-columns:repeat(auto-fit,minmax(300px,1fr))">
    <canvas id="m_cRun"></canvas>
    <canvas id="m_cTq"></canvas>
  </div>
</section>

<section class="card wide" id="m_biCard">
  <h2>Break-in coach · self-learning model</h2>
  <div class="grid2" style="grid-template-columns:repeat(auto-fit,minmax(250px,1fr))">
    <div>
      <p class="note">Use a steady low voltage (a bench power supply is ideal here). The coach times each run, watches for heat (rpm falling while running), measures friction on every coast-down, and learns the bedding-in curve to tell you when the motor is done.</p>
      <div class="grid2">
        <label>Motor name<input id="m_biName" placeholder="e.g. Motor B #2"></label>
        <label>Voltage (note)<input id="m_biVolt" placeholder="e.g. 1.5 V"></label>
        <label>Run each cycle, s<input id="m_biRun" type="number" min="10" max="900" value="60"></label>
        <label>Cool between, s<input id="m_biCool" type="number" min="0" max="1800" value="120"></label>
        <label>Heat alarm, % drop/min<input id="m_biHeat" type="number" step="0.1" min="0.2" max="10" value="1.5"></label>
        <label>Done when gain over 3 cycles &lt; %<input id="m_biDone" type="number" step="0.05" min="0.05" max="5" value="0.3"></label>
      </div>
      <div class="row">
        <label style="display:flex;gap:5px;align-items:center;color:var(--tx)"><input type="checkbox" id="m_biAlt" checked style="width:auto"> alternate FWD / REV</label>
        <label style="display:flex;gap:5px;align-items:center;color:var(--tx)"><input type="checkbox" id="m_biSnd" checked style="width:auto"> sound + vibrate</label>
      </div>
      <div class="row">
        <button id="m_biStart" class="pri">Start session</button>
        <button id="m_biEnd">End session</button>
        <button id="m_biCsv">Download CSV</button>
        <button id="m_biReset" class="dan">Reset</button>
      </div>
    </div>
    <div>
      <div id="m_biCoach" class="state" style="font-size:18px;min-height:64px">Not started</div>
      <div class="res">
        <div class="hl"><b id="m_biProg">—</b><span>Break-in progress</span></div>
        <div><b id="m_biEta">—</b><span>Run time left (est.)</span></div>
        <div><b id="m_biCyc">0</b><span>Cycles</span></div>
        <div><b id="m_biMin">0.0</b><span>Total run min</span></div>
        <div><b id="m_biGain">—</b><span>RPM gain so far</span></div>
        <div><b id="m_biPred">—</b><span>Predicted final rpm</span></div>
        <div><b id="m_biFric">—</b><span>Friction trend</span></div>
        <div><b id="m_biFit">—</b><span>Model fit (R²)</span></div>
      </div>
    </div>
  </div>
  <canvas id="m_cBi"></canvas>
  <div class="tw" style="margin-top:8px"><table id="m_biTab"><thead><tr><th>#</th><th>Dir</th><th>Run s</th><th>Settled rpm</th><th>Δ vs first %</th><th>Heat %/min</th><th>Friction mN·m</th><th>Cool s</th><th>Coach</th></tr></thead><tbody></tbody></table></div>
</section>

<section class="card wide">
  <h2>Run history</h2>
  <div class="tw"><table id="m_hist"><thead><tr><th>#</th><th>Motor</th><th>Time</th><th>No-load rpm</th><th>Stall mN·m</th><th>Stall g·cm</th><th>Peak W</th><th>Friction mN·m</th><th>±95%</th><th>τ ms</th><th>R²</th><th></th></tr></thead><tbody></tbody></table></div>
  <h2 style="margin-top:14px">Repeatability · by motor</h2>
  <div class="tw"><table id="m_summ"><thead><tr><th>Motor</th><th>Runs</th><th>Stall mN·m mean</th><th>± SD</th><th>CV %</th><th>±95% of mean</th><th>No-load rpm mean</th><th>± SD</th><th>Friction mN·m</th></tr></thead><tbody></tbody></table></div>
  <p class="note">Lab practice: 5+ runs per motor, same battery state, motor warmed up 30 s first. CV under 2% = very repeatable.</p>
  <div class="row"><button id="m_bHistCsv">Download CSV</button><button id="m_bRunCsv">Last run raw pulses CSV</button><span class="sp"></span><button id="m_bHistClr" class="dan">Clear history</button></div>
</section>

<section class="card">
  <h2>Settings · armature</h2>
  <div class="grid2">
    <label>Strips per rev (PPR)<input id="m_fPpr" type="number" min="1" max="16" step="1"></label>
    <label>Max rpm (hard ceiling)<input id="m_fMr" type="number" min="1000" max="300000" step="1000"></label>
    <label>Armature weight g<input id="m_fAm" type="number" step="0.01"></label>
    <label>Armature diameter mm<input id="m_fAd" type="number" step="0.1"></label>
    <label>Shape factor (0.5 = solid)<input id="m_fK" type="number" step="0.01" min="0.1" max="1"></label>
    <label>&nbsp;<span class="mono" id="m_fI" style="color:var(--tx)"></span></label>
    <label>RPM cap weight g<input id="m_fCm" type="number" step="0.01"></label>
    <label>RPM cap diameter mm<input id="m_fCd" type="number" step="0.1"></label>
  </div>
  <div class="row"><button id="m_bSave" class="pri">Save to board</button></div>
  <p class="note">Weigh the armature on its own (kitchen scale is fine) and measure the iron stack with calipers. Torque scales directly with inertia, so a 10% error in weight or diameter² gives a 10% error in torque. Max rpm is only a hard ceiling (default 100000). Above 3000 rpm a smart filter rejects any pulse that arrives sooner than 45% of the normal spacing, at any speed.</p>
</section>

<section class="card">
  <h2>Inertia calibration · lab method</h2>
  <p class="note">Removes the guesswork in the shape factor. You measure the armature's real inertia by adding a known one (a flat steel washer glued or pressed onto the RPM cap) and comparing how fast it coasts down. Coast-down doesn't depend on the power supply, so a bench supply is fine here.</p>
  <ol>
    <li>Run a torque test as normal (switch OFF and let it coast). Press <b>Use last run as A</b>.</li>
    <li>Fit the washer. Weigh it and measure it. Run again, press <b>Use last run as B</b>.</li>
    <li>Press <b>Calculate</b>, then <b>Apply</b>. Remove the washer.</li>
  </ol>
  <div class="grid2">
    <label>Washer weight g<input id="m_cWm" type="number" step="0.01" value="3.00"></label>
    <label>Outer diameter mm<input id="m_cWo" type="number" step="0.05" value="20"></label>
    <label>Hole diameter mm<input id="m_cWi" type="number" step="0.05" value="8.4"></label>
    <label>&nbsp;<span class="mono" id="m_cWI" style="color:var(--tx)"></span></label>
  </div>
  <div class="row"><button id="m_bCalA">Use last run as A</button><button id="m_bCalB">Use last run as B</button><button id="m_bCalc" class="pri">Calculate</button><button id="m_bCalApply" class="go" disabled>Apply</button></div>
  <div id="m_calOut" class="note mono"></div>
</section>

<section class="card">
  <h2>Settings · WiFi login</h2>
  <div class="grid2">
    <label>WiFi or hotspot name<input id="m_wS" autocomplete="off"></label>
    <label>Password<input id="m_wP" type="password" autocomplete="off"></label>
  </div>
  <div class="row"><button id="m_bWifi">Save &amp; restart</button></div>
  <p class="note" id="m_netInfo"></p>
  <p class="note">Tip: keep the phone close to the board and the screen on while a test runs.</p>
</section>


<div id="m_toast"></div>
</div>

<small style="text-align:center;margin:16px 0 8px">People's Toolkit Mega v2.0 &middot; free and open source &middot; written with AI and inputs by Pappagallo Labo</small>

<script>
const $=id=>document.getElementById(id);

// ---- Text ----
const L={
en:{title:'People\'s Toolkit Mega',mSpeed:'Speed tester',mTach:'Motor RPM',mLab:'Motor lab',sOn:'Sensor ON',sOff:'Sensor OFF',
warn:'Sensor signal is chattering. Adjust the sensor height or the module\'s sensitivity knob.',
lRpm:'Tire RPM',lMrpm:'Motor RPM (from gearing)',lPk:'Peak speed',lPkm:'Peak motor RPM',lHz:'Line pulse rate',lDist:'Rolled distance',lChart:'Speed, last 10 s',
lOD:'Tire OD (mm)',lGear:'Gear ratio',lLines:'White lines on tire',bReset:'Reset run',custom:'Custom...',phOD:'OD in mm',phGear:'ratio, e.g. 4.2',
nSpeed:'Speed is the free-spinning tire speed (OD x tire RPM), not on-track speed under load. Measure your real OD with calipers. Changing OD, gearing or line count resets the run.',
lTq:'Torque test (car on a stand, wheels free, sensor on the tire line)',lTqm:'Peak torque (mN·m)',lQrpm:'Live motor RPM',lPkR:'Peak torque happened at',lTop:'Top motor RPM reached',
lMass:'Mass of one wheel + tire (g)',lWh:'Driven wheels',lK:'Wheel shape',kDisc:'Solid disc',kRim:'Mostly rim and tire',kRing:'Thin ring',lScale:'Calibration factor (1.00 = none)',bArm:'Arm',bClr:'Clear',
nTq:'Uses the tire OD, gear ratio and white-line count set above. Torque is shown at the motor shaft, and the card reports the peak of the run. Only the wheels\' inertia is counted, so expect it to read low: raise the calibration factor if you know the true value. 1 mN·m = 1000 µN·m. Use fresh batteries or a 2.4-3.0 V supply.',
qIdle:'Enter the wheel details, press Arm, then power the motor',qArmed:'Armed. Now power the motor.',qDone:'Run complete. Press Arm for another run.',qFail:'Not enough pulses - check the sensor and white line.',
lTrpm:'Motor RPM',lTpk:'Peak RPM',lThz:'Pulse rate',lTchart:'RPM, last 10 s',lPpr:'Pulses per revolution',bDl:'Download CSV',bPkRst:'Reset peak',bDel:'Delete log',
nTach:'Put one strip of white tape (or an evenly spaced set) on the motor shaft, point the sensor at it and set the pulses per revolution. The log is saved on the board (t_ms,rpm at 100 Hz), so a WiFi dropout can\'t lose data. Starting a new log overwrites the saved one.',
logStart:'Start log',logStop:'Stop log',lsNoFs:'Flash storage unavailable: pick a partition scheme that includes storage',lsRec:'REC',lsRows:'rows',lsFull:'Log stopped: flash full',lsSaved:'Idle · saved log',lsNone:'Idle · no log saved',
cOver:'Starting a new log overwrites the saved one. Continue?',cDel:'Delete the saved log?',
lRace:'Drag race',nRace:'Solo pass works anywhere. Online racing needs a room code and a WiFi network with internet. Stop the wheel, press Start (or Solo pass), then roll it to the first white line (pre-stage) and on to the next (stage). When everyone is staged the lights start. Leaving the line before your green is a red light. Times are measured by the board from the white-line pulses, so use several white lines for finer reaction and elapsed times. Distance is tyre OD x revolutions from the settings above, scaled 1/32: 60 ft is 0.57 m, 1/8 mile 6.29 m, 1/4 mile 12.57 m. Dial your own: everyone enters a dial-in time, the slower dial leaves first, and running quicker than your dial is a breakout.',
lFt:'Torque test (motor on a stand with a flywheel on the shaft, sensor on the flywheel mark)',lFMass:'Flywheel mass (g)',lFDia:'Flywheel diameter (mm)',lXm:'Extra weight on shaft (g)',lXd:'Extra part diameter (mm)',lInert:'Total inertia',
fIdle:'Enter the flywheel details, press Arm, then power the motor',
nFt:'Uses the pulses per revolution set above. Torque = flywheel inertia x how fast it spins up. Weigh the flywheel and measure its diameter with calipers. Put a coupling or any other part on the shaft under Extra weight. Pick a flywheel that takes about 1 to 3 seconds to reach full speed. The motor\'s own rotor and friction are not counted, so treat the result as a guide for comparing motors on the same setup. Raise the calibration factor only if you know the true torque of a reference motor. 1 mN·m = 1000 µN·m.'},};

const OD=[17,19,20,21,22,24,25,26,27,28];
const GEAR=[3.5,3.7,4,4.2,4.5,5];
const U={kmh:{f:3.6,l:'km/h',d:1},mph:{f:2.23694,l:'mph',d:1},ms:{f:1,l:'m/s',d:2}};
const HIST=200, MAXLOG=20000;
let cfg={od:26,gear:4,lines:1,unit:'kmh',mode:'speed'};
try{Object.assign(cfg,JSON.parse(localStorage.getItem('ptk')||'{}'))}catch(e){}
const save=()=>{try{localStorage.setItem('ptk',JSON.stringify(cfg))}catch(e){}};
const T=k=>L.en[k]||k;

let nZero=0,lastN=0,lastT=0,tRef=0,peakV=0,peakM=0,hist=[],log=[],sensorOn=true,lastMsg=0,lastC={hz:0,v:0,rpm:0,motor:0};
let lastTrips=null,warnUntil=0;

function fill(sel,inp,list,fmt,cur){
  sel.innerHTML=list.map(v=>`<option value="${v}">${fmt(v)}</option>`).join('')+'<option value="custom" data-i="custom">'+T('custom')+'</option>';
  if(list.includes(cur)){sel.value=String(cur);inp.style.display='none'}
  else{sel.value='custom';inp.value=cur;inp.style.display=''}
}
fill($('selOD'),$('inOD'),OD,v=>v+' mm',cfg.od);
fill($('selGear'),$('inGear'),GEAR,v=>v.toFixed(1)+' : 1',cfg.gear);
$('selLines').value=String(cfg.lines);

function applyLang(){
  document.title=T('title');
  document.querySelectorAll('[data-i]').forEach(e=>{e.textContent=T(e.dataset.i)});
  document.querySelectorAll('[data-ip]').forEach(e=>{e.placeholder=T(e.dataset.ip)});
  TQ.speed.setMsg(TQ.speed.msg);
  $('sens').textContent=sensorOn?T('sOn'):T('sOff');
  tLogPoll();
}

function readCfg(){
  const so=$('selOD'),sg=$('selGear');
  $('inOD').style.display=so.value==='custom'?'':'none';
  $('inGear').style.display=sg.value==='custom'?'':'none';
  cfg.od=so.value==='custom'?(parseFloat($('inOD').value)||26):parseFloat(so.value);
  cfg.gear=sg.value==='custom'?(parseFloat($('inGear').value)||4):parseFloat(sg.value);
  cfg.lines=parseInt($('selLines').value)||1;
  save();resetRun();
}
['selOD','inOD','selGear','inGear','selLines'].forEach(id=>$(id).addEventListener('change',readCfg));

document.querySelectorAll('#tabs button').forEach(b=>b.onclick=()=>{cfg.unit=b.dataset.u;save();tabs();render(lastC);draw()});
function tabs(){document.querySelectorAll('#tabs button').forEach(b=>b.classList.toggle('on',b.dataset.u===cfg.unit))}
tabs();

function setMode(m){
  cfg.mode=m;save();
  $('viewSpeed').style.display=m==='speed'?'':'none';
  $('viewTach').style.display=m==='tach'?'':'none';
  $('viewLab').style.display=m==='lab'?'':'none';
  document.querySelectorAll('#modes button').forEach(b=>b.classList.toggle('on',b.dataset.m===m));
  if(m==='tach')tLogPoll();
  if(m==='lab'&&window.labShow)window.labShow();
  draw();tqDraw();tDraw();
}
document.querySelectorAll('#modes button').forEach(b=>b.onclick=()=>setMode(b.dataset.m));

function resetRun(){nZero=lastN;tRef=lastT;peakV=0;peakM=0;hist=[];log=[]}
$('reset').onclick=resetRun;

function dl(name,text){
  const a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob([text],{type:'text/csv'}));
  a.download=name;a.click();
  setTimeout(()=>URL.revokeObjectURL(a.href),1000);
}
$('csv').onclick=()=>dl(`toolkit_${cfg.od}mm_${cfg.gear}to1.csv`,
  't_s,pulse_hz,tire_rpm,speed_kmh,motor_rpm\n'+log.map(r=>r.map(v=>v.toFixed(3)).join(',')).join('\n'));

$('sens').onclick=()=>fetch('/sensor?on='+(sensorOn?0:1)).catch(()=>{});

function calc(hz){
  const rps=hz/cfg.lines, circ=Math.PI*cfg.od/1000;
  return {hz,rpm:rps*60,v:rps*circ,motor:rps*60*cfg.gear};
}

function render(c){
  const u=U[cfg.unit];
  $('spd').textContent=(c.v*u.f).toFixed(u.d);
  $('spdU').textContent=u.l;
  $('rpm').textContent=Math.round(c.rpm).toLocaleString();
  $('mrpm').textContent=Math.round(c.motor).toLocaleString();
  $('pk').textContent=(peakV*u.f).toFixed(u.d)+' '+u.l;
  $('pkm').textContent=Math.round(peakM).toLocaleString();
  $('hz').textContent=c.hz.toFixed(1)+' Hz';
  $('dist').textContent=(((lastN-nZero)/cfg.lines)*Math.PI*cfg.od/1000).toFixed(1)+' m';
}

function prep(id){
  const cv=$(id),x=cv.getContext('2d'),dpr=window.devicePixelRatio||1;
  const w=cv.clientWidth,h=cv.clientHeight;
  if(!w||!h)return null;
  if(cv.width!==Math.round(w*dpr)||cv.height!==Math.round(h*dpr)){cv.width=Math.round(w*dpr);cv.height=Math.round(h*dpr)}
  x.setTransform(dpr,0,0,dpr,0,0);x.clearRect(0,0,w,h);
  x.font='11px system-ui';x.fillStyle='#8b96a5';x.strokeStyle='#2a323e';x.lineWidth=1;
  return {x,w,h};
}
function lineChart(id,data,scale,mx,left,fmt){
  const g=prep(id);if(!g)return;const {x,w,h}=g;
  for(let i=0;i<=4;i++){
    const y=h-14-(h-24)*i/4;
    x.beginPath();x.moveTo(left,y);x.lineTo(w,y);x.stroke();
    x.fillText(fmt(mx*i/4),0,y+4);
  }
  if(data.length<2)return;
  x.strokeStyle='#3ddc97';x.lineWidth=2;x.beginPath();
  data.forEach((v,i)=>{
    const px=left+(w-left)*i/(HIST-1),py=h-14-(h-24)*(v*scale/mx);
    i?x.lineTo(px,py):x.moveTo(px,py);
  });
  x.stroke();
}
function draw(){
  if(cfg.mode!=='speed')return;
  const f=U[cfg.unit].f;
  let mx=5;for(const v of hist)if(v*f>mx)mx=v*f;mx*=1.15;
  lineChart('chart',hist,f,mx,34,v=>v.toFixed(0));
}

const es=new EventSource('http://'+location.hostname+':81/events');
es.onopen=()=>$('dot').classList.add('ok');
es.onerror=()=>$('dot').classList.remove('ok');
es.onmessage=e=>{
  let d;try{d=JSON.parse(e.data)}catch(err){return}
  lastMsg=Date.now();$('dot').classList.add('ok');
  lastN=d.n;lastT=d.t;
  const bt=(d.t-(bt0===null?(bt0=d.t):bt0))>>>0,wn=performance.now();       // board ms since the first message
  if(offMin===null||wn-bt<offMin)offMin=wn-bt;                                // page clock minus board clock, least delayed message
  d.ts=(d.p||[]).map(tqTsec);                                                 // pulse times in seconds, counted once
  d.pw=(d.p||[]).map(m=>offMin+bt-((d.t*1000-m)|0)/1000);                    // pulse times on the page clock (ms)
  if(d.n<nZero)nZero=0;                       // sensor was restarted
  sensorOn=!!d.on;
  const b=$('sens');b.textContent=sensorOn?T('sOn'):T('sOff');b.className=sensorOn?'on':'off';
  if(d.w!==undefined){const tw=+d.w;if(lastTrips!==null&&tw>lastTrips)warnUntil=Date.now()+4000;lastTrips=tw}
  $('warn').style.display=Date.now()<warnUntil?'block':'none';
  const c=calc(sensorOn?d.hz:0);lastC=c;
  if(c.v>peakV)peakV=c.v;
  if(c.motor>peakM)peakM=c.motor;
  hist.push(c.v);if(hist.length>HIST)hist.shift();
  if(log.length<MAXLOG)log.push([(d.t-tRef)/1000,c.hz,c.rpm,c.v*3.6,c.motor]);
  if(cfg.mode==='speed'){render(c);draw()}
  raceTick(d,c);tqTick(d);tachTick(d);
  if(window.labTick)window.labTick(d);
};
setInterval(()=>{if(Date.now()-lastMsg>1500)$('dot').classList.remove('ok')},500);
window.addEventListener('resize',()=>{draw();tqDraw();tDraw()});

// ---- Drag race: staging beams, Christmas tree, time slip, online room and solo pass ----
const SCALE=32,FT=0.3048;
const MK=[60*FT/SCALE,660*FT/SCALE,1320*FT/SCALE];       // 60 ft, 1/8 mile, 1/4 mile at 1/32 scale (metres)
const MPH=SCALE*2.23694;                                  // model speed in m/s to scale mph
const nn=x=>Number(x)||0;
const esc=x=>String(x).replace(/[&<>\x22\x27]/g,c=>'&#'+c.charCodeAt(0)+';');
const rc=loadJ('ptk_race',{room:'',name:'',dial:'',tgt:'12.57',tree:'sport',k:1,br:0,snd:1});
const rcSave=()=>saveJ('ptk_race',rc);
let rws=null,rWant=false,rs={phase:'lobby',players:[]},rPh='lobby',ac=null,rHost='',rNet=0,rMe='',pStp=0,rSent=0;
let rNote='',rNoteT=0,bt0=null,offMin=null;
const RB={on:false,st:0,k:0,n:0,t0:0,t0pw:0,G:0,gotG:false,fin:false,foul:false,rt:0,mk:[0,0,0],et:0,vf:0,tl:[],sent:false,target:12.57};
const lineGap=()=>Math.PI*cfg.od/1000/cfg.lines;          // metres between two white lines
const stageK=()=>parseInt($('rStgK').value)||1;
const solo={on:false,tm:[],p:null,tree:'sport',target:12.57,hold:false,winner:'',last:0};

$('rRoom').value=rc.room;$('rName').value=rc.name;$('rDial').value=rc.dial;
$('rTgt').value=rc.tgt;if(!$('rTgt').value)$('rTgt').value='12.57';
$('rLen').style.display=$('rTgt').value==='custom'?'':'none';
$('rTreeSel').value=rc.tree;$('rStgK').value=String(rc.k);$('rBr').checked=!!rc.br;$('rSnd').checked=!!rc.snd;
$('rRoom').onchange=()=>{rc.room=$('rRoom').value;rcSave()};
$('rName').onchange=()=>{rc.name=$('rName').value;rcSave()};
$('rTgt').onchange=()=>{rc.tgt=$('rTgt').value;rcSave();$('rLen').style.display=$('rTgt').value==='custom'?'':'none'};
$('rTreeSel').onchange=()=>{rc.tree=$('rTreeSel').value;rcSave()};
$('rStgK').onchange=()=>{rc.k=stageK();rcSave()};
$('rBr').onchange=()=>{rc.br=$('rBr').checked?1:0;rcSave()};
$('rSnd').onchange=()=>{rc.snd=$('rSnd').checked?1:0;rcSave()};
$('rDial').onchange=()=>{rc.dial=$('rDial').value;rcSave();if(rws&&rws.readyState===1)rSend({t:'dial',v:nn($('rDial').value)})};

function tgName(t){
  const near=(a,b)=>Math.abs(a-b)<0.03;
  if(near(t,MK[0]))return '60 ft';
  if(near(t,MK[1]))return '1/8 mile';
  if(near(t,MK[2]))return '1/4 mile';
  return t+' m';
}
function raceLen(){
  const v=$('rTgt').value;
  return v==='custom'?Math.max(0.5,Math.min(200,parseFloat($('rLen').value)||12.57)):+v;
}
function audio(){try{if(!ac)ac=new(window.AudioContext||window.webkitAudioContext)();if(ac.state==='suspended')ac.resume()}catch(e){}}
function beep(f,ms){
  if(!ac||!$('rSnd').checked)return;
  const o=ac.createOscillator(),g=ac.createGain();
  o.frequency.value=f;g.gain.value=0.15;o.connect(g);g.connect(ac.destination);
  o.start();o.stop(ac.currentTime+ms/1000);
}
function rSay(msg){rNote=msg;rNoteT=Date.now()+5000;$('rStat').textContent=msg}
function rSend(o){
  if(solo.on){soloRecv(o);return}
  if(rws&&rws.readyState===1)rws.send(JSON.stringify(o));
}

// ---- staging beams and timing on the board, driven by white-line pulses ----
//   pre-stage = first white line seen, stage = the next line(s), then the board holds still.
//   Distance 0 is the stage line. The first line after that is the rollout: reaction time and
//   elapsed time both stop or start there, like the beam being cleared on a real strip.
function rbReset(m){
  Object.assign(RB,{on:true,st:0,k:0,n:0,t0:0,t0pw:0,G:0,gotG:false,fin:false,foul:false,rt:0,mk:[0,0,0],et:0,vf:0,tl:[],sent:false,target:nn(m.target)||12.57});
}
function rPulse(ts,pw){
  if(!RB.on||RB.fin)return;
  if(RB.st<2){
    RB.k++;RB.st=RB.k>=1+stageK()?2:1;
    if(RB.st===2)RB.tl=[[0,ts]];
    return;
  }
  const g=lineGap();
  RB.n++;
  const dist=RB.n*g,prevD=(RB.n-1)*g,prevT=RB.tl[RB.tl.length-1][1];
  RB.tl.push([RB.n,ts]);if(RB.tl.length>6)RB.tl.shift();
  const reach=m=>RB.n===1?ts:prevT+(m-prevD)/(dist-prevD)*(ts-prevT);   // time the car reached distance m
  if(RB.n===1){
    RB.t0=ts;RB.t0pw=pw;
    if(RB.gotG){RB.rt=(pw-RB.G)/1000;if(RB.rt<0)RB.foul=true}else RB.foul=true;   // left before green
  }
  MK.forEach((m,i)=>{
    if(!RB.mk[i]&&m<RB.target-0.03&&dist>=m)RB.mk[i]=Math.max(0.0001,reach(m)-RB.t0);
  });
  if(dist>=RB.target){
    RB.et=Math.max(0.0001,reach(RB.target)-RB.t0);
    const a=RB.tl[0];                                      // speed over the last few lines
    RB.vf=ts>a[1]?(RB.n-a[0])*g/(ts-a[1]):0;
    RB.fin=true;
  }
}
function raceTick(d,c){
  (d.ts||[]).forEach((t,i)=>rPulse(t,d.pw[i]));
  if(!RB.on)return;
  const r4=x=>Math.round(x*10000)/10000;
  if(RB.fin){
    if(!RB.sent){RB.sent=true;rSend({t:'slip',rt:r4(RB.rt),et:r4(RB.et),mk:RB.mk.map(r4),vf:r4(RB.vf),f:RB.foul?1:0})}
    return;
  }
  if(Date.now()-rSent<50)return;
  rSent=Date.now();
  rSend({t:'p',s:RB.st,d:r4(RB.n*lineGap()),v:r4(c.v),f:RB.foul?1:0});
}

// ---- state from the server (online) or from the local referee (solo pass) ----
function onState(m){
  rs=m;
  const me=(m.players||[]).find(p=>p.name===rMe);
  if(m.phase==='stage'&&rPh!=='stage'&&me){rbReset(m);pStp=0}
  if(m.phase==='lobby'||m.phase==='done')RB.on=false;
  if(me&&RB.on&&me.stp===4&&!RB.gotG&&m.phase!=='stage'){
    RB.gotG=true;RB.G=performance.now();
    if(RB.n>=1){RB.rt=(RB.t0pw-RB.G)/1000;RB.foul=true}
  }
  if(me&&me.stp!==pStp){
    if(me.stp>=1&&me.stp<=3)beep(660,120);
    if(me.stp===4)beep(1000,450);
    pStp=me.stp;
  }
  rPh=m.phase;
  rDraw();
}
function treeHTML(me,ph){
  const o=x=>x?' on':'',act=ph==='count'||ph==='running',stg=ph==='stage'||act;
  const st=me&&stg?me.st:0,sp=me&&act?me.stp:0;
  return '<div class="tree"><i class="s'+o(st>=1)+'"></i><i class="s'+o(st>=2)+'"></i>'+
    [1,2,3].map(k=>'<i class="a'+o(sp>=k&&sp<4)+'"></i>').join('')+
    '<i class="g'+o(sp===4)+'"></i><i class="r'+o(me&&me.foul&&(act||ph==='done'))+'"></i></div>';
}
function slipHTML(m,me){
  const row=(a,b)=>'<div><span>'+a+'</span><b>'+b+'</b></div>',f3=x=>nn(x).toFixed(3),mk=me.mk||[0,0,0];
  let h=row('NAME',esc(me.name))+row('LANE',solo.on?'SOLO':esc(m.room||''))+row('DISTANCE',tgName(nn(m.target)))+'<hr>';
  if(nn(me.dial))h+=row('DIAL-IN',f3(me.dial));
  h+=row('R/T',(nn(me.rt)<0?'-':'')+f3(Math.abs(nn(me.rt))));
  if(nn(mk[0]))h+=row('60 FT',f3(mk[0]));
  if(nn(mk[1]))h+=row('1/8 MILE',f3(mk[1]));
  if(nn(mk[2]))h+=row('1/4 MILE',f3(mk[2]));
  h+=row('E.T.',nn(me.et)?f3(me.et):'---');
  if(nn(me.vf))h+=row('SPEED',(nn(me.vf)*3.6).toFixed(1)+' km/h')+row('SCALE MPH',(nn(me.vf)*MPH).toFixed(1));
  if(nn(me.dial)&&nn(me.et))h+=row('DELTA',(me.et-me.dial>=0?'+':'')+(me.et-me.dial).toFixed(3));
  const res=me.foul?'RED LIGHT':solo.on?(me.bo?'BREAKOUT':'CLEAN PASS'):m.winner===me.name?(me.bo?'WIN (BREAKOUT)':'WIN'):me.bo?'BREAKOUT':'LOSS';
  return '<div class="slip"><b class="sh">TIME SLIP</b>'+h+'<hr>'+row('RESULT',res)+'</div>';
}
function rDraw(){
  const m=rs,ph=m.phase,tg=nn(m.target)||12.57,me=(m.players||[]).find(p=>p.name===rMe)||null;
  let t;
  if(ph==='stage')t=!me?'Staging':me.st>=2?'Staged. Hold still':me.st===1?'Pre-stage. Roll to the next white line':'Roll the wheel to the first white line';
  else if(ph==='count')t=me&&me.stp===0?'Wait for your tree...':'Get ready...';
  else if(ph==='running')t=me&&me.stp<4?'Wait for your tree...':'GO!';
  else if(ph==='done')t=solo.on?(me&&me.foul?'Red light':me&&me.bo?'Breakout':'Pass complete'):(m.winner?'Winner: '+esc(m.winner):'No winner');
  else t=rWant?'Lobby':'Not connected';
  const kind=ph==='lobby'?'':' - '+tgName(tg)+(m.mode==='dial'?' - dial your own':'');
  $('rStat').innerHTML=(Date.now()<rNoteT?esc(rNote)+'<br>':'')+t+kind;
  $('rTree').innerHTML=treeHTML(me,ph);
  $('rList').innerHTML=(m.players||[]).map((p,i)=>{
    let r;
    if(p.foul)r='<b style="color:#ff5c5c">RED LIGHT</b>';
    else if(p.bo)r='<b style="color:#ffb020">BREAKOUT</b>';
    else if(nn(p.et))r='<b>'+nn(p.et).toFixed(3)+' s</b>';
    else if(ph==='stage')r='<b>'+(p.st>=2?'Staged':p.st===1?'Pre-stage':'Rolling in')+'</b>';
    else r='<b>'+nn(p.d).toFixed(1)+' m</b>';
    const s=nn(p.et)?'<small style="margin:0">RT '+nn(p.rt).toFixed(3)+' | ET '+nn(p.et).toFixed(3)+' | '+(nn(p.vf)*3.6).toFixed(1)+' km/h</small>':'';
    return `<div style="margin-top:8px;display:flex;justify-content:space-between"><span>${i+1}. ${esc(p.name)}</span>${r}</div><div style="height:6px;background:#2a323e;border-radius:3px"><div style="height:6px;border-radius:3px;background:#3ddc97;width:${Math.min(100,nn(p.d)/tg*100)}%"></div></div>${s}`;
  }).join('');
  $('rSlip').innerHTML=ph==='done'&&me?slipHTML(m,me):'';
}

// ---- online room ----
async function rConnect(){
  const room=$('rRoom').value.trim().toUpperCase().replace(/[^A-Z0-9]/g,''),name=$('rName').value.trim();
  $('rRoom').value=room;
  if(!room){rSay('Enter a room code (letters and numbers)');rWant=false;return}
  if(!rHost){try{const c=(await (await fetch('/cfg')).text()).trim().split(',');rHost=c[0];rNet=+c[1]}catch(e){}}
  if(!rNet){rSay('The board is on its own network. Put it on a WiFi or hotspot with internet to race online, or use Solo pass.');rWant=false;return}
  if(!rHost||rHost.indexOf('YOUR-')===0){rSay('Set RACE_HOST in the program first.');rWant=false;return}
  rc.room=room;rc.name=name;rcSave();
  rWant=true;
  rws=new WebSocket('wss://'+rHost+'/ws');
  rws.onopen=()=>{rws.send(JSON.stringify({t:'join',room,name,dial:nn($('rDial').value)}));$('rBtn').textContent='Leave'};
  rws.onmessage=e=>{
    let m;try{m=JSON.parse(e.data)}catch(err){return}
    if(m.t==='hi')rMe=m.name;
    if(m.t==='state')onState(m);
    if(m.t==='note'||m.t==='err')rSay(String(m.msg||'Error'));
  };
  rws.onclose=ev=>{
    if(rWant&&ev.code<4000){$('rStat').textContent='Connecting (a free server can take about a minute to wake)...';setTimeout(rConnect,5000)}
    else{rWant=false;$('rBtn').textContent='Join'}
  };
}
function rLeave(){
  rWant=false;if(rws)rws.close();RB.on=false;rs={phase:'lobby',players:[]};rPh='lobby';
  $('rBtn').textContent='Join';$('rStat').textContent='Not connected';$('rList').innerHTML='';$('rTree').innerHTML='';$('rSlip').innerHTML='';
}
$('rBtn').onclick=()=>{
  audio();
  if(solo.on)soloStop();
  if(rWant)rLeave();else rConnect();
};
$('rStart').onclick=()=>{
  audio();
  if(rws&&rws.readyState===1)rSend({t:'start',target:raceLen(),dial:$('rBr').checked?1:0,tree:$('rTreeSel').value});
};

// ---- solo pass: a local referee, no internet needed ----
function soloClear(){solo.tm.forEach(clearTimeout);solo.tm=[]}
function soloStop(){soloClear();solo.on=false;RB.on=false;rs={phase:'lobby',players:[]};rPh='lobby';rDraw()}
function soloPush(ph){
  onState({t:'state',room:'SOLO',phase:ph,target:solo.target,mode:'heads',tree:solo.tree,winner:solo.winner,players:[Object.assign({},solo.p)]});
}
function soloBegin(){
  soloClear();solo.on=true;solo.hold=false;solo.winner='';solo.last=0;
  solo.tree=$('rTreeSel').value==='pro'?'pro':'sport';solo.target=raceLen();
  solo.p={name:rMe,st:0,stp:0,d:0,v:0,fin:0,rt:0,et:0,mk:[0,0,0],vf:0,foul:false,bo:false,dial:nn($('rDial').value)};
  soloPush('stage');
  solo.tm.push(setTimeout(()=>{if(rs.phase==='stage')soloStop()},60000));
}
function soloTree(){
  if(!solo.on||rs.phase!=='stage')return;
  const p=solo.p,pro=solo.tree==='pro',green=pro?400:1500,later=(ms,fn)=>solo.tm.push(setTimeout(fn,ms));
  soloPush('count');
  if(pro)later(0,()=>{p.stp=3;soloPush('count')});
  else[1,2,3].forEach(k=>later((k-1)*500,()=>{p.stp=k;soloPush('count')}));
  later(green,()=>{p.stp=4;soloPush('running')});
  later(green+90000,()=>{if(rs.phase==='running'){soloClear();soloPush('done')}});
}
function soloRecv(o){
  const p=solo.p;if(!p)return;
  if(o.t==='p'){
    if(rs.phase==='stage'){
      if(o.s!==p.st){p.st=o.s;soloPush('stage')}
      if(p.st>=2&&!solo.hold){solo.hold=true;solo.tm.push(setTimeout(soloTree,1000))}
    }else if(rs.phase==='count'||rs.phase==='running'){
      p.d=Math.min(o.d,solo.target);p.v=o.v;
      if(o.f||(rs.phase==='count'&&o.d>0))p.foul=true;
      if(Date.now()-solo.last>100){solo.last=Date.now();soloPush(rs.phase)}
    }
  }else if(o.t==='slip'&&p.fin===0&&(rs.phase==='running'||rs.phase==='count')){
    p.rt=o.rt;p.et=o.et;p.mk=o.mk;p.vf=o.vf;p.d=solo.target;p.fin=Math.max(o.rt,0)+o.et;
    if(o.rt<0||o.f)p.foul=true;
    p.bo=p.dial>0&&p.et<p.dial;
    solo.winner=p.foul?'':p.name;
    soloClear();soloPush('done');
  }
}
$('rSolo').onclick=()=>{
  audio();
  if(rWant){rSay('Leave the online room first');return}
  if(solo.on&&rs.phase!=='lobby'&&rs.phase!=='done'){soloStop();return}
  rMe=$('rName').value.trim().replace(/[<>&]/g,'').slice(0,16)||'Solo';
  soloBegin();
};


// ---- Torque tests: spin-up method (torque = inertia x angular acceleration) ----
const TQN=4;                          // consecutive pulses used for each acceleration estimate
function loadJ(k,def){const o=Object.assign({},def);try{Object.assign(o,JSON.parse(localStorage.getItem(k)||'{}'))}catch(e){}return o}
function saveJ(k,o){try{localStorage.setItem(k,JSON.stringify(o))}catch(e){}}

// One engine per tab. sp = {pre, mode, idle, csv, minSpan, ppr(), gear(), inertia(), scale()}
//   minSpan  each acceleration estimate covers at least this many seconds of pulses (0 = just TQN pulses).
//            A longer window averages out timer noise, which matters at high pulse rates.
//   ppr()  pulses per revolution of the part the sensor watches (tyre or flywheel)
//   gear() motor turns per turn of that part (4.2 for a car, 1 for a flywheel on the shaft)
function mkTq(sp){
  const E={armed:false,started:false,pulseAt:0,prev:null,pts:[],curve:[],peak:0,peakR:0,top:0,msg:sp.idle};
  const el=s=>$(sp.pre+s);
  E.setMsg=k=>{E.msg=k;el('Msg').textContent=T(k)};
  E.clear=()=>{E.pts=[];E.curve=[];E.peak=0;E.peakR=0;E.top=0;E.prev=null};
  E.step=t=>{                          // one new pulse at time t (seconds)
    if(!E.armed){E.prev=t;return}
    if(E.prev!==null&&t>E.prev){
      const w=2*Math.PI/(sp.ppr()*(t-E.prev));          // rad/s of the watched part over this interval
      E.pts.push([(t+E.prev)/2,w]);
      if(E.pts.length>64)E.pts.shift();
      E.started=true;
      if(E.pts.length>=TQN){
        let k=TQN;
        while(k<E.pts.length&&E.pts[E.pts.length-1][0]-E.pts[E.pts.length-k][0]<sp.minSpan)k++;
        const win=E.pts.slice(-k),n=win.length,g=sp.gear();
        const mt=win.reduce((s,p)=>s+p[0],0)/n,mw=win.reduce((s,p)=>s+p[1],0)/n;
        let num=0,den=0;
        win.forEach(p=>{num+=(p[0]-mt)*(p[1]-mw);den+=(p[0]-mt)*(p[0]-mt)});
        const alpha=den>0?num/den:0;                    // rad/s^2
        const mrpm=mw*g*60/(2*Math.PI);                 // motor RPM
        const tqv=sp.inertia()*alpha/g*1e6;             // micro newton metres at the motor shaft
        if(alpha>0&&E.curve.length<5000){E.curve.push([mrpm,tqv]);if(tqv>E.peak){E.peak=tqv;E.peakR=mrpm}}
        if(mrpm>E.top)E.top=mrpm;
      }
    }
    E.prev=t;
  };
  E.show=()=>{
    const s=sp.scale();
    el('Tl').textContent=E.peak>0?Math.round(E.peak*s).toLocaleString():'--';
    el('Tlm').textContent=E.peak>0?(E.peak*s/1000).toFixed(2)+' mN·m':'--';
    el('PkR').textContent=E.peak>0?Math.round(E.peakR).toLocaleString()+' RPM':'--';
    el('Top').textContent=E.top>0?Math.round(E.top).toLocaleString()+' RPM':'--';
  };
  E.draw=()=>{
    if(cfg.mode!==sp.mode)return;
    const g=prep(sp.pre+'Chart');if(!g)return;const {x,w,h}=g;
    const s=sp.scale(),mxR=Math.max(5000,E.top*1.05),mxT=Math.max(500,E.peak*s*1.15);
    for(let i=0;i<=4;i++){
      const y=h-16-(h-26)*i/4;
      x.beginPath();x.moveTo(44,y);x.lineTo(w,y);x.stroke();
      x.fillText(Math.round(mxT*i/4),0,y+4);
    }
    x.fillText('RPM 0',44,h-2);x.fillText(Math.round(mxR).toLocaleString(),w-44,h-2);
    x.fillStyle='#3ddc97';
    E.curve.forEach(p=>{x.fillRect(44+(w-44)*p[0]/mxR-2,h-16-(h-26)*Math.max(0,p[1]*s)/mxT-2,5,5)});
  };
  E.tick=()=>{
    if(E.armed&&E.started&&Date.now()-E.pulseAt>600){   // pulses stopped: run is over
      E.armed=false;E.started=false;
      E.setMsg(E.curve.length?'qDone':'qFail');
    }
    if(cfg.mode!==sp.mode)return;
    E.show();E.draw();
  };
  el('Arm').onclick=()=>{E.clear();E.armed=true;E.started=false;E.setMsg('qArmed')};
  el('Clr').onclick=()=>{E.armed=false;E.started=false;E.clear();E.show();E.draw();E.setMsg(sp.idle)};
  el('Csv').onclick=()=>dl(sp.csv,'motor_rpm,torque_uNm\n'+E.curve.map(p=>p[0].toFixed(0)+','+(p[1]*sp.scale()).toFixed(0)).join('\n'));
  return E;
}

// Car torque test (speed tester tab): wheel inertia
const tq=loadJ('ptk_tq',{mass:4,wh:4,k:0.75,scale:1});
const tqSave=()=>saveJ('ptk_tq',tq);
function tqInertia(){const r=cfg.od/2000;return tq.wh*tq.k*(tq.mass/1000)*r*r}   // kg*m^2 of the driven wheels
$('qMass').value=tq.mass;
$('qMass').onchange=()=>{tq.mass=parseFloat($('qMass').value)||0;tqSave()};
$('qScale').value=tq.scale;
$('qScale').onchange=()=>{tq.scale=parseFloat($('qScale').value)>0?parseFloat($('qScale').value):1;$('qScale').value=tq.scale;tqSave();TQ.speed.show();TQ.speed.draw()};
$('qWh').value=String(tq.wh);$('qWh').onchange=()=>{tq.wh=parseInt($('qWh').value)||4;tqSave()};
$('qK').value=String(tq.k);$('qK').onchange=()=>{tq.k=parseFloat($('qK').value)||0.75;tqSave()};

const TQ={};
TQ.speed=mkTq({pre:'q',mode:'speed',idle:'qIdle',minSpan:0,csv:'toolkit_torque.csv',ppr:()=>cfg.lines,gear:()=>cfg.gear,inertia:tqInertia,scale:()=>tq.scale});
function tqShow(){TQ.speed.show()}
function tqDraw(){TQ.speed.draw()}

let tqLast=null,tqAcc=0;
function tqTsec(m){                   // unwrap 32-bit microseconds to seconds
  if(tqLast===null){tqLast=m;tqAcc=0}else{tqAcc+=((m-tqLast)>>>0);tqLast=m}
  return tqAcc/1e6;
}
function tqTick(d){
  (d.ts||[]).forEach(t=>{
    const now=Date.now();
    TQ.speed.pulseAt=now;
    TQ.speed.step(t);
  });
  TQ.speed.tick();
  if(cfg.mode==='speed')$('qRpm').textContent=Math.round((sensorOn?d.hz:0)/cfg.lines*60*cfg.gear).toLocaleString();
}

// ---- Motor RPM ----
let tc={ppr:1};
try{Object.assign(tc,JSON.parse(localStorage.getItem('ptk_tach')||'{}'))}catch(e){}
const tcSave=()=>{try{localStorage.setItem('ptk_tach',JSON.stringify(tc))}catch(e){}};
let tHist=[],tPeak=0,tRec=0,tSize=0;
$('tPpr').value=tc.ppr;
$('tPpr').onchange=()=>{tc.ppr=Math.max(1,parseFloat($('tPpr').value)||1);$('tPpr').value=tc.ppr;tcSave();tPeak=0;tHist=[]};
$('tPkRst').onclick=()=>{tPeak=0};
function tachTick(d){
  const hz=sensorOn?d.hz:0,rpm=hz*60/tc.ppr;
  if(rpm>tPeak)tPeak=rpm;
  tHist.push(rpm);if(tHist.length>HIST)tHist.shift();
  if(cfg.mode!=='tach')return;
  $('tRpm').textContent=Math.round(rpm).toLocaleString();
  $('tPk').textContent=Math.round(tPeak).toLocaleString();
  $('tHz').textContent=hz.toFixed(1)+' Hz';
  tDraw();
}
function tDraw(){
  if(cfg.mode!=='tach')return;
  let mx=1000;for(const v of tHist)if(v>mx)mx=v;mx=Math.ceil(mx*1.1/1000)*1000;
  lineChart('tChart',tHist,1,mx,44,v=>Math.round(v).toLocaleString());
}
$('tLogBtn').onclick=async()=>{
  if(!tRec&&tSize>0&&!confirm(T('cOver')))return;
  try{await fetch('/log?v='+(tRec?0:1)+'&ppr='+tc.ppr)}catch(e){}
  tLogPoll();
};
$('tClr').onclick=async()=>{
  if(!confirm(T('cDel')))return;
  try{await fetch('/logclear')}catch(e){}
  tLogPoll();
};
async function tLogPoll(){
  try{
    const t=(await (await fetch('/logstate')).text()).trim().split(',');
    tRec=+t[0];tSize=+t[1];const rows=+t[2],full=+t[3],fs=+t[4];
    const kb=(tSize/1024).toFixed(1),ls=$('tLs'),bl=$('tLogBtn');
    if(!fs)ls.textContent=T('lsNoFs');
    else if(tRec)ls.innerHTML='<b style="color:var(--bad)">&#9679; '+T('lsRec')+'</b> &nbsp;'+rows+' '+T('lsRows')+' &middot; '+kb+' KB';
    else if(full)ls.textContent=T('lsFull')+' ('+kb+' KB)';
    else ls.textContent=tSize>0?T('lsSaved')+' '+kb+' KB':T('lsNone');
    bl.textContent=tRec?T('logStop'):T('logStart');
    bl.className=tRec?'rec':'';
  }catch(e){}
}
setInterval(()=>{if(cfg.mode==='tach')tLogPoll()},1000);

// ---- Motor lab: torque test from inertia, calibration, break-in coach, history ----
(function(){
const $=id=>document.getElementById('m_'+id);

const TAU=2*Math.PI, GCM=10.197162; // mN·m -> g·cm
let cfg={ppr:1,am:8,ad:14,k:0.5,cm:0,cd:0,mr:100000,I:1.96e-7,hz:1e6,hw:0,max:0,ssid:''};
const N=7500; // 30 s of 4 ms frames
const tB=new Float64Array(N),rB=new Float32Array(N),qB=new Float32Array(N);
let head=0,cnt=0,lastSeq=-1,lost=0,fpsCnt=0,peak=0,paused=false,devState=0,sensorOn=true;
let rec=null,ws=null,lastRun=null,lastGlitch=0,gates=[],lastResult=null,calA=null,calB=null,calRes=null;

function toast(t){const e=$('toast');e.textContent=t;e.classList.add('show');clearTimeout(e._t);e._t=setTimeout(()=>e.classList.remove('show'),2600);}
function fmt(v,d){return isFinite(v)?v.toFixed(d):'—';}

// ---------------- Pulse feed (from the board stream) ----------------
// The board sends every pulse time (microseconds). Here they are turned into the
// same 4 ms samples (rpm and live torque) the motor tests need.
const STOP_S=0.6,RUN_END_S=0.8,FAST_REV_S=0.02,ERING=1024,EM=ERING-1,RUN_MAX=200000;
const ering=new Float64Array(ERING);
let eCnt=0,eLast=0,haveEdge=false,glitch=0;
let anchM=null,anchS=0,gridS=null,labN=0,msgCnt=0;
let pend=[],pi=0;
let testState=0,recBuf=[];
let liveRpm=0,lastSeen=0,lastOmega=0,lastOmegaT=0,haveOmega=false,torqueF=0;
let gTimer=0,gCnt=0,gT=0,gHave=false;
let boardOnline=null,lastMsgWall=0;

function minPeriodS(){return 60/(cfg.mr*(cfg.ppr|0||1));}

// One pulse: reject chatter (hard floor from Max rpm, then a smart filter above 3000 rpm)
function accept(s){
  const p=cfg.ppr|0||1;
  if(haveEdge&&(s-eLast)<STOP_S){
    const dt=s-eLast;
    let bad=dt<minPeriodS();
    if(!bad&&eCnt>p){
      const rev=eLast-ering[(eCnt-1-p)&EM];
      if(rev<FAST_REV_S&&dt*p<rev*0.45)bad=true;
    }
    if(bad){glitch++;return false;}
  }
  eLast=s;haveEdge=true;ering[eCnt&EM]=s;eCnt++;
  return true;
}
function ingest(g){
  while(pi<pend.length&&pend[pi]<=g){
    const s=pend[pi++];
    if(accept(s)){
      if(testState===1){testState=2;}
      if(testState===2&&recBuf.length<RUN_MAX)recBuf.push(s);
    }
  }
  if(pi>2000){pend=pend.slice(pi);pi=0;}
}
// One 4 ms sample: de-jittered rpm (median of 3 revolutions) and live torque I x alpha
function frameAt(g){
  const p=cfg.ppr|0||1,c=eCnt;
  let r1=0,r2=0,r3=0,eMid=0;
  if(c>3*p){
    const e0=ering[(c-1)&EM],e1=ering[(c-1-p)&EM],e2=ering[(c-1-2*p)&EM],e3=ering[(c-1-3*p)&EM];
    r1=e0-e1;r2=e1-e2;r3=e2-e3;eMid=e1;
  }
  let tRev=0;
  if(r1>0&&r2>0&&r3>0)tRev=[r1,r2,r3].sort((a,b)=>a-b)[1];
  let since=g-eLast;if(since<0)since=0;
  const valid=haveEdge&&tRev>0&&r1<STOP_S&&tRev<STOP_S&&since<STOP_S;
  let rpm=0;
  if(valid){
    rpm=60/tRev;
    if(since*p>1.5*tRev){const cap=60/(p*since);if(cap<rpm)rpm=cap;}
  }
  if(valid&&c!==lastSeen){
    const omega=TAU/tRev,tMid=eMid-r2/2;
    if(haveOmega){
      const dt=tMid-lastOmegaT;
      if(dt>0&&dt<0.2){const tq=cfg.I*(omega-lastOmega)/dt,a=dt/(0.016+dt);torqueF+=a*(tq-torqueF);}
    }
    lastOmega=omega;lastOmegaT=tMid;haveOmega=true;lastSeen=c;
  }else if(!valid){torqueF*=0.85;haveOmega=false;lastSeen=c;}
  return [rpm,torqueF*1000];
}
// Precision rpm: whole revolutions counted over a 1 s gate, divided by their exact time
function gate(){
  const pp=cfg.ppr|0||1,c=eCnt;
  let tb=0,cb=0,ok=false;
  if(gHave&&liveRpm>0&&c>gCnt+pp&&(c-gCnt)<1000000){
    const k=(((c-1-gCnt)/pp)|0)*pp;cb=gCnt+k;tb=ering[cb&EM];ok=true;
  }else if(c>0){cb=c-1;tb=ering[cb&EM];}
  let rp=0;
  if(ok&&tb!==gT){rp=60*((cb-gCnt)/pp)/(tb-gT);}
  onPrec(rp);
  gHave=(c>0&&liveRpm>0);gCnt=cb;gT=tb;
}
function pushFrame(t,rpm,tq){
  tB[head]=t;rB[head]=rpm;qB[head]=tq;head=(head+1)%N;if(cnt<N)cnt++;
  fpsCnt++;
  if(rpm>peak)peak=rpm;
  if(rec)rec.push(Math.round(t*1000)+','+rpm.toFixed(1)+','+(tq*1000).toFixed(2));
  if(BI.st!=='off')biFrame(t,rpm);
}
// Called by the page for every board message
function labTick(d){
  msgCnt++;lastMsgWall=Date.now();
  const x=(d.t*1000)>>>0;
  if(anchM===null){anchM=x;anchS=0;}
  sensorOn=!!d.on;
  if(d.n<labN||!sensorOn){haveEdge=false;pend=[];pi=0;}
  labN=d.n;
  if(sensorOn)(d.p||[]).forEach(m=>{pend.push(anchS+(((m-anchM)|0)/1e6));});
  const sNow=anchS+(((x-anchM)|0)/1e6);
  if(sNow>anchS){anchM=x;anchS=sNow;}
  if(gridS===null){gridS=sNow;gTimer=sNow;}
  const limit=sNow-0.003;
  let g=gridS;
  while(g+0.004<=limit){
    g+=0.004;
    ingest(g);
    const f=frameAt(g);
    liveRpm=f[0];
    pushFrame(g,f[0],f[1]);
    if(g-gTimer>=1){gTimer=g;gate();}
    if(testState===2&&(g-eLast>RUN_END_S||recBuf.length>=RUN_MAX))finishTest();
  }
  gridS=g;
  $('sGl').textContent=glitch;
  if(d.w!==undefined)$('pLost').textContent=d.w+' chatter trips';
}
window.labTick=labTick;

// ---------------- Test control ----------------
function armTest(){
  if(!sensorOn){toast('Turn the sensor ON first (top right).');return;}
  if(liveRpm>50){toast('Stop the motor before arming.');return;}
  recBuf=[];glitch=0;testState=1;
  setState(1,0);
}
function cancelTest(){testState=0;recBuf=[];setState(0,0);}
function finishTest(){
  testState=0;
  const ts=recBuf.map(s=>Math.round(s*1e6)>>>0);
  recBuf=[];
  lastGlitch=glitch;
  setState(0,0);
  lastRun=ts;
  lastResult=analyze(ts);
  showResult(lastResult,ts.length,true);
}

function onPrec(rp){
  biGate(rp);
  if(rp>0){gates.push(rp);if(gates.length>10)gates.shift();$('pRpm').textContent=rp.toFixed(1);}
  else{gates=[];$('pRpm').textContent='—';}
  if(gates.length>=2){const n=gates.length,mm=gates.reduce((a,b)=>a+b,0)/n,sd=Math.sqrt(gates.reduce((a,b)=>a+(b-mm)*(b-mm),0)/(n-1));
    $('pMean').textContent=mm.toFixed(1);$('pSd').textContent=sd.toFixed(1);}
  else{$('pMean').textContent='—';$('pSd').textContent='—';}
  // 4 ms ripple over the last second
  const k=Math.min(cnt,250);if(k>10){let s=0,s2=0;for(let j=1;j<=k;j++){const v=rB[(head-j+N)%N];s+=v;s2+=v*v;}const mu=s/k;$('pRip').textContent=mu>0?Math.sqrt(Math.max(0,s2/k-mu*mu)).toFixed(1):'—';}
}

function setState(s,run){
  const e=$('state');
  if(s===1){e.className='state armed';e.textContent='ARMED — switch the motor ON';}
  else if(s===2){e.className='state rec';e.textContent='Recording… '+run+' pulses. Hold full speed 3–5 s, then switch OFF and let it coast.';}
  else{e.className='state';e.textContent='Idle';}
  $('bArm').disabled=s!==0;
}

// ---------------- Live display ----------------
setInterval(()=>{
  $('pFps').textContent=fpsCnt+' samples/s';fpsCnt=0;
  const live=Date.now()-lastMsgWall<1500;
  $('pConn').className='pill '+(live?'on':'off');$('pConn').textContent=live?'live':'offline';
},1000);
setInterval(()=>{if(testState===2)setState(2,recBuf.length);},250);

setInterval(()=>{
  if(!cnt)return;
  const i=(head-1+N)%N;
  $('rpm').textContent=Math.round(rB[i]);
  $('sPeak').textContent=Math.round(peak);
  $('sTq').textContent=qB[i].toFixed(2);
  $('sRps').textContent=(rB[i]/60).toFixed(1);
  let s=0,k=Math.min(cnt,250);for(let j=1;j<=k;j++)s+=rB[(head-j+N)%N];
  $('sAvg').textContent=Math.round(s/k);
},100);

function drawLive(){
  requestAnimationFrame(drawLive);
  if(paused||!cnt||$('win').offsetParent===null)return;
  const win=+$('win').value, last=tB[(head-1+N)%N];
  let k=0;while(k<cnt&&last-tB[(head-1-k+N)%N]<=win)k++;
  const x=new Float64Array(k),y=new Float32Array(k),q=new Float32Array(k);
  let ymax=1000,qmax=0.1;
  for(let j=0;j<k;j++){const i=(head-k+j+N)%N;x[j]=tB[i]-last;y[j]=rB[i];q[j]=qB[i];if(y[j]>ymax)ymax=y[j];const a=Math.abs(q[j]);if(a>qmax)qmax=a;}
  const series=[{x,y,color:'#39d0ff',width:1.6,label:'rpm'}];
  const showTq=$('showTq').checked;
  if(showTq)series.push({x,y:q,color:'#ff7ad9',width:1.2,axis:2,label:'torque mN·m'});
  plot($('cLive'),{series,xMin:-win,xMax:0,xExact:true,yMin:0,yMax:ymax*1.08,
    y2:showTq,y2Min:-qmax*1.15,y2Max:qmax*1.15,xLabel:'seconds',yLabel:'rpm',y2Label:'mN·m'});
}

// ---------------- Plotting ----------------
function nice(min,max,n){
  if(!(max>min))max=min+1;
  const st0=(max-min)/n,mag=Math.pow(10,Math.floor(Math.log10(st0))),r=st0/mag;
  const step=(r<1.5?1:r<3?2:r<7?5:10)*mag;
  const lo=Math.floor(min/step)*step,hi=Math.ceil(max/step)*step,ticks=[];
  for(let v=lo;v<=hi+step*1e-6;v+=step)ticks.push(+v.toPrecision(10));
  return{lo,hi,step,ticks};
}
function tickTxt(v,step){const d=Math.max(0,-Math.floor(Math.log10(step)+1e-9));return Math.abs(v)>=10000?(v/1000).toFixed(d>0?1:0)+'k':v.toFixed(d);}
function plot(cv,o){
  const dpr=window.devicePixelRatio||1,W=cv.clientWidth,H=cv.clientHeight;
  if(!W||!H)return;
  if(cv.width!==Math.round(W*dpr)||cv.height!==Math.round(H*dpr)){cv.width=Math.round(W*dpr);cv.height=Math.round(H*dpr);}
  const c=cv.getContext('2d');c.setTransform(dpr,0,0,dpr,0,0);c.clearRect(0,0,W,H);
  const L=50,R=o.y2?48:12,T=22,B=30,pw=W-L-R,ph=H-T-B;
  const xa=nice(o.xMin,o.xMax,6);
  if(o.xExact){xa.lo=o.xMin;xa.hi=o.xMax;xa.ticks=xa.ticks.filter(v=>v>=o.xMin-1e-9&&v<=o.xMax+1e-9);}
  const ya=nice(o.yMin,o.yMax,5),y2a=o.y2?nice(o.y2Min,o.y2Max,5):null;
  const X=v=>L+(v-xa.lo)/(xa.hi-xa.lo)*pw;
  const Y=v=>T+ph-(v-ya.lo)/(ya.hi-ya.lo)*ph;
  const Y2=y2a?(v=>T+ph-(v-y2a.lo)/(y2a.hi-y2a.lo)*ph):Y;
  c.font='11px system-ui,sans-serif';c.lineWidth=1;
  c.strokeStyle='#222b36';c.fillStyle='#8b97a5';
  c.textAlign='right';c.textBaseline='middle';
  for(const v of ya.ticks){const py=Math.round(Y(v))+.5;c.beginPath();c.moveTo(L,py);c.lineTo(L+pw,py);c.stroke();c.fillText(tickTxt(v,ya.step),L-6,py);}
  if(y2a){c.textAlign='left';for(const v of y2a.ticks)c.fillText(tickTxt(v,y2a.step),L+pw+6,Y2(v));
    if(y2a.lo<0&&y2a.hi>0){c.strokeStyle='#3a2a3a';c.beginPath();c.moveTo(L,Y2(0));c.lineTo(L+pw,Y2(0));c.stroke();c.strokeStyle='#222b36';}}
  c.textAlign='center';c.textBaseline='top';
  for(const v of xa.ticks){const px=Math.round(X(v))+.5;c.beginPath();c.moveTo(px,T);c.lineTo(px,T+ph);c.stroke();c.fillText(tickTxt(v,xa.step),px,T+ph+5);}
  c.strokeStyle='#2a333f';c.strokeRect(L+.5,T+.5,pw,ph);
  if(o.xLabel){c.textAlign='right';c.fillText(o.xLabel,L+pw,T+ph+17);}
  c.save();c.beginPath();c.rect(L,T,pw,ph);c.clip();
  for(const s of o.series){
    const yf=s.axis===2?Y2:Y;c.strokeStyle=c.fillStyle=s.color;c.lineWidth=s.width||1.5;
    c.setLineDash(s.dash||[]);
    if(s.dots){for(let i=0;i<s.x.length;i++){const py=yf(s.y[i]);if(isFinite(py))c.fillRect(X(s.x[i])-1.6,py-1.6,3.2,3.2);}}
    else{c.beginPath();let f=true;for(let i=0;i<s.x.length;i++){const px=X(s.x[i]),py=yf(s.y[i]);if(!isFinite(py)){f=true;continue;}if(f){c.moveTo(px,py);f=false;}else c.lineTo(px,py);}c.stroke();}
  }
  c.restore();c.setLineDash([]);
  // legend
  let lx=L+4;c.textAlign='left';c.textBaseline='middle';
  for(const s of o.series){if(!s.label)continue;c.fillStyle=s.color;c.fillRect(lx,8,10,3);c.fillStyle='#c9d1d9';c.fillText(s.label,lx+14,10);lx+=c.measureText(s.label).width+28;}
  c.fillStyle='#8b97a5';c.textAlign='left';
  if(o.yLabel&&!o.series.some(s=>s.label)){c.fillText(o.yLabel,L+4,10);}
}

// ---------------- Analysis ----------------
function linreg(x,y){
  const n=x.length;if(n<2)return null;
  let sx=0,sy=0,sxx=0,sxy=0,syy=0;
  for(let i=0;i<n;i++){sx+=x[i];sy+=y[i];sxx+=x[i]*x[i];sxy+=x[i]*y[i];syy+=y[i]*y[i];}
  const d=n*sxx-sx*sx;if(d===0)return null;
  const m=(n*sxy-sx*sy)/d,c=(sy-m*sx)/n,st=syy-sy*sy/n;
  let se=0;for(let i=0;i<n;i++){const e=y[i]-(m*x[i]+c);se+=e*e;}
  const Sx=sxx0(x,sx/n);
  return{m,c,r2:st>0?1-se/st:1,sem:n>2&&Sx>0?Math.sqrt(se/(n-2)/Sx):NaN,n};
}
function sxx0(x,mx){let s=0;for(const v of x)s+=(v-mx)*(v-mx);return s;}
function median(a){const b=Array.from(a).sort((p,q)=>p-q),n=b.length;return n?(n%2?b[(n-1)/2]:(b[n/2-1]+b[n/2])/2):0;}
function smooth(a,k){const h=k>>1,o=new Array(a.length);for(let i=0;i<a.length;i++){let s=0,c=0;for(let j=Math.max(0,i-h);j<=Math.min(a.length-1,i+h);j++){s+=a[j];c++;}o[i]=s/c;}return o;}
function slopeAt(T,W,i,h,lo0,hi0){const lo=Math.max(lo0,i-h),hi=Math.min(hi0,i+h);if(hi-lo<2)return NaN;const r=linreg(T.slice(lo,hi+1),W.slice(lo,hi+1));return r?r.m:NaN;}

function analyze(ts){
  const P=cfg.ppr,I=cfg.I,warn=[],n=ts.length;
  if(n<P+12)return{err:'Only '+n+' pulses recorded. Check the sensor sees the tape, then try again.'};
  // timestamps are in ticks of cfg.hz (1 MHz interrupt or 80 MHz hardware); unwrap 32-bit
  const hz=cfg.hz||1e6,t=new Array(n);t[0]=0;for(let i=1;i<n;i++)t[i]=t[i-1]+((ts[i]-ts[i-1])>>>0)/hz;
  // angular speed over each full revolution
  const T=[],Wr=[];
  for(let i=P;i<n;i++){const dt=t[i]-t[i-P];if(dt>0){T.push((t[i]+t[i-P])/2);Wr.push(TAU/dt);}}
  // de-jitter: median of 3 neighbouring revolutions
  const Wraw=Wr.slice();for(let i=1;i<Wr.length-1;i++){const x=Wraw[i-1],y=Wraw[i],z=Wraw[i+1];Wr[i]=Math.max(Math.min(x,y),Math.min(Math.max(x,y),z));}
  const Ws=smooth(Wr,5);let max=0;for(const v of Ws)if(v>max)max=v;
  let a=-1,b=-1;for(let i=0;i<Ws.length;i++)if(Ws[i]>=0.98*max){if(a<0)a=i;b=i;}
  const w0=median(Wr.slice(a,b+1)),plateau=T[b]-T[a];
  const base={T,Wr,w0,a,b,n};
  if(plateau<0.3)warn.push('Full speed held only '+Math.round(plateau*1000)+' ms. Hold 3–5 s so the motor fully settles.');
  if(Wr[0]>0.3*w0)warn.push('First reading was already '+Math.round(Wr[0]/w0*100)+'% of full speed. Arm with the motor stopped.');
  // spin-up fit: w(t)=w0(1-e^-(t-t0)/tau)  ->  ln(1-w/w0) = c - t/tau
  const ux=[],uy=[];
  for(let i=0;i<a;i++){const r=Wr[i]/w0;if(r>0.1&&r<0.9){ux.push(T[i]);uy.push(Math.log(1-r));}}
  if(ux.length<4)return Object.assign(base,{err:'Only '+ux.length+' spin-up points (need 4+). Add more tape strips (PPR) or test at a lower voltage so the spin-up lasts longer.'});
  const fit=linreg(ux,uy),tau=-1/fit.m;
  if(!(tau>0))return Object.assign(base,{err:'Spin-up fit failed — the signal looks noisy.'});
  if(fit.r2<0.95)warn.push('Spin-up fit R² '+fit.r2.toFixed(3)+': noisy signal, sagging battery or power ramping up.');
  if(ux.length<8)warn.push('Only '+ux.length+' spin-up points. More tape strips will tighten the result.');
  const stall=I*w0/tau; // N·m (net, from acceleration)
  // measured torque points during spin-up
  const su={w:[],q:[]};
  for(let i=0;i<a;i++){const s=slopeAt(T,Wr,i,2,0,a);if(isFinite(s)){su.w.push(Wr[i]);su.q.push(I*s);}}
  // power-ramp check: a sudden switch-on gives the MOST torque at the start
  {let m=0,pr=0,c=0;for(let i=0;i<su.w.length;i++){if(su.w[i]>0.1*w0&&su.w[i]<0.35*w0){m+=su.q[i];pr+=I*(w0-su.w[i])/tau;c++;}}
   if(c>=3&&m<0.8*pr)warn.push('Power seems to come on as a RAMP (soft-start / PWM / current limit): torque at low rpm is '+Math.round(100*m/pr)+'% of what a sudden switch-on gives. Stall torque will read LOW. Use a battery + switch, or turn off soft-start.');
   base.rampPct=c>=3?Math.round(100*m/pr):null;}
  // coast-down: friction torque = -I*alpha
  const cw=[],cq=[],cdec=[];
  for(let i=b+1;i<Wr.length;i++){const r=Wr[i]/w0;if(r<0.95&&r>0.05){const s=slopeAt(T,Wr,i,4,b+1,Wr.length-1);if(isFinite(s)&&s<0){cw.push(Wr[i]);cq.push(-I*s);cdec.push(-s);}}}
  let fr=null;
  if(cw.length>=8)fr=linreg(cw,cq);
  else warn.push('No coast-down captured. Switch the motor OFF and let it spin down freely to measure friction.');
  const c0=fr?Math.max(0,fr.c):0,c1=fr?fr.m:0;
  const fricFull=fr?Math.max(0,c0+c1*w0):NaN;
  const gross=stall+c0;
  let pGross=0;for(let j=0;j<=200;j++){const w=w0*j/200,p=(I*(w0-w)/tau+c0+c1*w)*w;if(p>pGross)pGross=p;}
  // uncertainty (95%): inertia + spin-up fit + no-load speed
  const relI=inertiaRelUnc(), relTau=isFinite(fit.sem)?fit.sem/Math.abs(fit.m):0;
  const relW0=Wr.length>a?sdRel(Wr.slice(a,b+1))/Math.sqrt(Math.max(1,b-a+1)):0;
  const unc=2*Math.sqrt(relI*relI+relTau*relTau+relW0*relW0);
  return Object.assign(base,{warn,fit,tau,stall,su,cw,cq,cdec,fr,c0,c1,fricFull,gross,unc,relI,
    pNet:stall*w0/4,pGross,noLoad:w0*60/TAU});
}

function sdRel(a){const n=a.length;if(n<2)return 0;let m=0;for(const v of a)m+=v;m/=n;let s=0;for(const v of a)s+=(v-m)*(v-m);return Math.sqrt(s/(n-1))/m;}
// 1-sigma relative uncertainty of the inertia
function inertiaRelUnc(){
  const c=getCal();
  if(c&&Math.abs(c.k-cfg.k)<1e-3&&Math.abs(c.am-cfg.am)<1e-3&&Math.abs(c.ad-cfg.ad)<1e-3)return c.rel;
  // not calibrated: scale ±0.05 g, caliper ±0.03 mm, shape factor guess ±15%
  const rm=0.05/Math.max(0.1,cfg.am),rd=2*0.03/Math.max(1,cfg.ad);
  return Math.sqrt(rm*rm+rd*rd+0.15*0.15);
}
function getCal(){try{return JSON.parse(localStorage.getItem('ptk_cal')||'null');}catch(e){return null;}}

function showResult(r,np,save){
  const set=(id,v)=>$(id).textContent=v;
  ['rStall','rStallG','rUnc','rNoLoad','rPow','rFric','rGross','rTau','rT90','rR2'].forEach(id=>set(id,'—'));
  set('rPul',np+' / '+lastGlitch);
  let h='';
  if(r.err)h+='<p class="err">'+r.err+'</p>';
  if(r.warn)for(const w of r.warn)h+='<p class="warn">⚠ '+w+'</p>';
  $('resMsg').innerHTML=h;
  // rpm vs time chart
  if(r.T&&r.T.length){
    const rpm=r.Wr.map(w=>w*60/TAU);
    const series=[{x:r.T,y:rpm,color:'#39d0ff',dots:true,label:'measured rpm'}];
    if(!r.err){
      const t0=r.fit.c*r.tau,t1=r.T[r.b],fx=[],fy=[];
      for(let j=0;j<=120;j++){const tt=t0+(t1-t0)*j/120;fx.push(tt);fy.push(r.noLoad*(1-Math.exp(r.fit.c-tt/r.tau)));}
      series.push({x:fx,y:fy,color:'#ffd166',width:2,label:'spin-up fit'});
    }
    let ymax=0;for(const v of rpm)if(v>ymax)ymax=v;
    plot($('cRun'),{series,xMin:0,xMax:r.T[r.T.length-1],yMin:0,yMax:ymax*1.08,xLabel:'seconds',yLabel:'rpm'});
  }
  if(r.err){plot($('cTq'),{series:[],xMin:0,xMax:1,yMin:0,yMax:1});return;}
  const mN=v=>v*1000;
  set('rUnc',fmt(r.unc*100,1)+'%');
  if(r.relI>0.1)$('resMsg').innerHTML+='<p class="note">Most of the uncertainty is the guessed shape factor. Run the <b>Inertia calibration</b> once to bring it down to a few %.</p>';
  set('rStall',fmt(mN(r.stall),3));set('rStallG',fmt(mN(r.stall)*GCM,2));
  set('rNoLoad',Math.round(r.noLoad));set('rPow',fmt(r.pNet,3));
  set('rFric',fmt(mN(r.fricFull),3));set('rGross',r.fr?fmt(mN(r.gross),3):'—');
  set('rTau',fmt(r.tau*1000,1));set('rT90',fmt(r.tau*Math.LN10*1000,0));set('rR2',fmt(r.fit.r2,4));
  // torque & power vs rpm chart
  const k=60/TAU,series=[];
  series.push({x:r.su.w.map(w=>w*k),y:r.su.q.map(mN),color:'#ff7ad9',dots:true,label:'measured'});
  series.push({x:[0,r.noLoad],y:[mN(r.stall),0],color:'#ff7ad9',width:2,label:'torque'});
  if(r.fr){
    series.push({x:r.cw.map(w=>w*k),y:r.cq.map(mN),color:'#a78bfa',dots:true});
    series.push({x:[0,r.noLoad],y:[mN(r.c0),mN(r.fricFull)],color:'#a78bfa',width:1.5,dash:[5,4],label:'friction'});
  }
  const px=[],py=[];for(let j=0;j<=100;j++){const w=r.w0*j/100;px.push(w*k);py.push(r.stall*(1-w/r.w0)*w);}
  series.push({x:px,y:py,color:'#ffd166',width:2,axis:2,label:'power W'});
  let qmax=mN(r.stall);for(const v of r.su.q)if(mN(v)>qmax)qmax=mN(v);
  plot($('cTq'),{series,xMin:0,xMax:r.noLoad*1.05,yMin:0,yMax:qmax*1.12,y2:true,y2Min:0,y2Max:r.pNet*1.25,xLabel:'rpm',yLabel:'mN·m',y2Label:'W'});
  if(save)addHist({motor:$('label').value||'—',time:new Date().toLocaleString(),noLoad:Math.round(r.noLoad),
    stall:+mN(r.stall).toFixed(4),stallG:+(mN(r.stall)*GCM).toFixed(3),pw:+r.pNet.toFixed(4),
    fric:r.fr?+mN(r.fricFull).toFixed(4):'',unc:+(r.unc*100).toFixed(1),tau:+(r.tau*1000).toFixed(2),r2:+r.fit.r2.toFixed(4),
    ppr:cfg.ppr,am:cfg.am,ad:cfg.ad,k:cfg.k});
}

// ---------------- History ----------------
let hist=[];
try{hist=JSON.parse(localStorage.getItem('ptk_rpm_runs')||'[]');}catch(e){hist=[];}
function saveHist(){try{localStorage.setItem('ptk_rpm_runs',JSON.stringify(hist));}catch(e){}}
function addHist(h){hist.push(h);if(hist.length>200)hist.shift();saveHist();drawHist();}
function drawHist(){
  const tb=$('hist').tBodies[0];tb.innerHTML='';
  hist.slice().reverse().forEach((h,ri)=>{
    const i=hist.length-1-ri,tr=document.createElement('tr');
    tr.innerHTML='<td>'+(i+1)+'</td><td>'+esc(h.motor)+'</td><td>'+esc(h.time)+'</td><td>'+h.noLoad+'</td><td>'+h.stall+'</td><td>'+h.stallG+'</td><td>'+h.pw+'</td><td>'+h.fric+'</td><td>'+(h.unc!==undefined?h.unc+'%':'')+'</td><td>'+h.tau+'</td><td>'+h.r2+'</td><td><button data-i="'+i+'" style="padding:2px 8px">✕</button></td>';
    tb.appendChild(tr);
  });
  tb.querySelectorAll('button').forEach(b=>b.onclick=()=>{hist.splice(+b.dataset.i,1);saveHist();drawHist();});
  drawSumm();
}
// t-values for 95% confidence of a mean (n-1 degrees of freedom)
const TV=[0,12.71,4.30,3.18,2.78,2.57,2.45,2.36,2.31,2.26,2.23];
function drawSumm(){
  const g={};for(const h of hist){(g[h.motor]=g[h.motor]||[]).push(h);}
  const tb=$('summ').tBodies[0];tb.innerHTML='';
  const ms=a=>{const n=a.length,m=a.reduce((x,y)=>x+y,0)/n;const sd=n>1?Math.sqrt(a.reduce((x,y)=>x+(y-m)*(y-m),0)/(n-1)):NaN;return{n,m,sd};};
  for(const k in g){
    const s=ms(g[k].map(h=>+h.stall)),w=ms(g[k].map(h=>+h.noLoad)),fr=g[k].filter(h=>h.fric!=='').map(h=>+h.fric);
    const tv=s.n>1?(s.n-1<TV.length?TV[s.n-1]:1.96):NaN,ci=tv*s.sd/Math.sqrt(s.n);
    const tr=document.createElement('tr');
    tr.innerHTML='<td>'+esc(k)+'</td><td>'+s.n+'</td><td>'+s.m.toFixed(4)+'</td><td>'+fmt(s.sd,4)+'</td><td>'+fmt(100*s.sd/s.m,2)+'</td><td>'+fmt(ci,4)+'</td><td>'+Math.round(w.m)+'</td><td>'+fmt(w.sd,0)+'</td><td>'+(fr.length?ms(fr).m.toFixed(4):'—')+'</td>';
    tb.appendChild(tr);
  }
}
function download(name,text){const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([text],{type:'text/csv'}));a.download=name;document.body.appendChild(a);a.click();setTimeout(()=>{URL.revokeObjectURL(a.href);a.remove();},500);}
function stamp(){return new Date().toISOString().slice(0,19).replace(/[:T]/g,'-');}

// ---------------- Settings ----------------
function calcI(){const am=+$('fAm').value,ad=+$('fAd').value,k=+$('fK').value,cm=+$('fCm').value,cd=+$('fCd').value;
  return k*am/1000*Math.pow(ad/2000,2)+0.5*cm/1000*Math.pow(cd/2000,2);}
function showI(){$('fI').textContent='I = '+(calcI()*1e7).toFixed(3)+' g·cm²';}
function fillCfg(){
  $('fPpr').value=cfg.ppr;$('fMr').value=cfg.mr;$('fAm').value=cfg.am;$('fAd').value=cfg.ad;$('fK').value=cfg.k;$('fCm').value=cfg.cm;$('fCd').value=cfg.cd;
  if(document.activeElement!==$('wS'))$('wS').value=cfg.ssid||'';
  showI();
  $('iNote').textContent='Using I = '+(cfg.I*1e7).toFixed(3)+' g·cm², '+cfg.ppr+' strip'+(cfg.ppr>1?'s':'')+'/rev · timing: 1 µs, taken in the board interrupt';
  $('netInfo').textContent=(boardOnline===null?'':(boardOnline?'Board is on your WiFi network':'Board is running its own network'))+' · address '+location.host;
}
['fAm','fAd','fK','fCm','fCd'].forEach(id=>$(id).addEventListener('input',showI));

// ---------------- Buttons ----------------
$('bPeak').onclick=()=>{peak=0;};
$('bPause').onclick=()=>{paused=!paused;$('bPause').textContent=paused?'Resume':'Pause';};
$('bRec').onclick=()=>{
  if(!rec){rec=['t_ms,rpm,torque_uNm'];$('bRec').textContent='■ Stop & save';$('bRec').className='dan';}
  else{download('live-'+stamp()+'.csv',rec.join('\n'));toast((rec.length-1)+' samples saved');rec=null;$('bRec').textContent='● Record CSV';$('bRec').className='';}
};
$('bArm').onclick=armTest;
$('bCancel').onclick=cancelTest;
$('bHistCsv').onclick=()=>{
  if(!hist.length){toast('No runs yet');return;}
  const keys=['motor','time','noLoad','stall','stallG','pw','fric','unc','tau','r2','ppr','am','ad','k'];
  const head='motor,time,no_load_rpm,stall_mNm,stall_gcm,peak_W,friction_mNm,uncertainty95_pct,tau_ms,r2,ppr,armature_g,armature_mm,shape_k';
  download('torque-runs-'+stamp()+'.csv',[head].concat(hist.map(h=>keys.map(k=>'\x22'+String(h[k]).replace(/\x22/g,'\x22\x22')+'\x22').join(','))).join('\n'));
};
$('bRunCsv').onclick=()=>{
  if(!lastRun||!lastRun.length){toast('No run yet');return;}
  const P=cfg.ppr,hz=cfg.hz||1e6,k=1e6/hz,out=['pulse,t_us,rev_period_us,rpm'];let tt=0;
  for(let i=0;i<lastRun.length;i++){if(i>0)tt+=((lastRun[i]-lastRun[i-1])>>>0)*k;let per='',rpm='';if(i>=P){const pt=((lastRun[i]-lastRun[i-P])>>>0)*k;per=pt.toFixed(3);rpm=(60e6/pt).toFixed(2);}out.push(i+','+tt.toFixed(3)+','+per+','+rpm);}
  download('run-pulses-'+stamp()+'.csv',out.join('\n'));
};
$('bHistClr').onclick=()=>{if(confirm('Clear all saved runs?')){hist=[];saveHist();drawHist();}};
const clampN=(v,lo,hi,d)=>{v=parseFloat(v);if(!isFinite(v))v=d;return Math.min(hi,Math.max(lo,v));};
function computeI(){return cfg.k*cfg.am/1000*Math.pow(cfg.ad/2000,2)+0.5*cfg.cm/1000*Math.pow(cfg.cd/2000,2);}
function parseCfg(o){
  for(const k of ['ppr','am','ad','k','cm','cd','mr']){if(o[k]!==undefined&&o[k]!==null&&o[k]!==''&&isFinite(+o[k]))cfg[k]=+o[k];}
  cfg.ppr=Math.max(1,Math.min(16,Math.round(cfg.ppr)));
  cfg.I=computeI();
}
function syncPpr(){
  try{tc.ppr=cfg.ppr;tcSave();document.getElementById('tPpr').value=tc.ppr;}catch(e){}
}
function storeCfg(){
  const blob=JSON.stringify({ppr:cfg.ppr,am:cfg.am,ad:cfg.ad,k:cfg.k,cm:cfg.cm,cd:cfg.cd,mr:cfg.mr});
  try{localStorage.setItem('ptk_motor',blob);}catch(e){}
  syncPpr();
  return fetch('/labsave?m='+encodeURIComponent(blob));
}
function loadBoard(){
  try{parseCfg(JSON.parse(localStorage.getItem('ptk_motor')||'{}'));}catch(e){}
  fillCfg();
  fetch('/lab').then(r=>r.text()).then(t=>{
    const i=t.indexOf('\n');
    cfg.ssid=i<0?t:t.slice(0,i);
    const m=i<0?'':t.slice(i+1).trim();
    if(m){try{parseCfg(JSON.parse(m));syncPpr();}catch(e){}}
    fillCfg();
  }).catch(()=>{});
  fetch('/cfg').then(r=>r.text()).then(t=>{boardOnline=(t.split(',')[1]==='1');fillCfg();}).catch(()=>{});
}
$('bSave').onclick=()=>{
  if(testState!==0){toast('Finish the test first');return;}
  cfg.ppr=Math.round(clampN($('fPpr').value,1,16,cfg.ppr));
  cfg.mr=clampN($('fMr').value,1000,300000,cfg.mr);
  cfg.am=clampN($('fAm').value,0.1,500,cfg.am);
  cfg.ad=clampN($('fAd').value,1,200,cfg.ad);
  cfg.k=clampN($('fK').value,0.05,1.5,cfg.k);
  cfg.cm=clampN($('fCm').value,0,200,cfg.cm);
  cfg.cd=clampN($('fCd').value,0,200,cfg.cd);
  cfg.I=computeI();fillCfg();
  storeCfg().then(()=>toast('Saved to board')).catch(()=>toast('Saved in this browser only (board not reached)'));
};
$('bWifi').onclick=()=>{
  const s=$('wS').value.trim();if(!s){toast('Enter the WiFi name');return;}
  if(!confirm('Save and restart the board? It will join: '+s))return;
  fetch('/wifi?'+new URLSearchParams({ssid:s,pass:$('wP').value})).then(()=>toast('Restarting. Reconnect your phone to the same network')).catch(()=>toast('Restarting...'));
};

// ---------------- Inertia calibration ----------------
function washerI(){const m=+$('cWm').value/1000,ro=+$('cWo').value/2000,ri=+$('cWi').value/2000;return 0.5*m*(ro*ro+ri*ri);}
function showWI(){$('cWI').textContent='ΔI = '+(washerI()*1e7).toFixed(3)+' g·cm²';}
['cWm','cWo','cWi'].forEach(id=>$(id).addEventListener('input',showWI));showWI();
function grabRun(){
  if(!lastResult||lastResult.err){toast('Do a torque test first');return null;}
  if(!lastResult.fr){toast('That run has no coast-down. Switch OFF and let it coast.');return null;}
  return {w:lastResult.cw.slice(),d:lastResult.cdec.slice(),w0:lastResult.w0,tau:lastResult.tau,ramp:lastResult.warn.some(x=>x.indexOf('RAMP')>=0)};
}
$('bCalA').onclick=()=>{const r=grabRun();if(r){calA=r;$('calOut').textContent='Run A stored ('+r.w.length+' coast points). Now fit the washer and do run B.';}};
$('bCalB').onclick=()=>{const r=grabRun();if(r){calB=r;$('calOut').textContent='Run B stored ('+r.w.length+' coast points). Press Calculate.';}};
$('bCalc').onclick=()=>{
  if(!calA||!calB){toast('Store run A and run B first');return;}
  const dI=washerI();if(!(dI>0)){toast('Enter the washer size');return;}
  const fA=linreg(calA.w,calA.d),fB=linreg(calB.w,calB.d);
  if(!fA||!fB){toast('Not enough coast data');return;}
  // compare decelerations at the same speeds, low-speed band where air drag is small
  const w0m=Math.min(calA.w0,calB.w0),mn=x=>x.reduce((a,b)=>Math.min(a,b)),mx=x=>x.reduce((a,b)=>Math.max(a,b));
  const wLo=Math.max(0.1*w0m,mn(calA.w),mn(calB.w)),wHi=Math.min(mx(calA.w),mx(calB.w),Math.max(0.5*w0m,wLo+0.2*w0m)),est=[];
  if(!(wHi>wLo)){$('calOut').textContent='Runs A and B do not share a coast-down speed range. Let both coast right down to a stop.';return;}
  for(let j=0;j<=20;j++){const w=wLo+(wHi-wLo)*j/20,dA=fA.m*w+fA.c,dB=fB.m*w+fB.c;if(dA>dB&&dB>0)est.push(dI*dB/(dA-dB));}
  if(est.length<5){$('calOut').textContent='Run B did not slow down more gently than run A. Is the washer on, and big enough (ΔI at least half the armature)?';return;}
  const Ic=median(est),sp=sdRel(est);
  let line='Coast-down method: I = '+(Ic*1e7).toFixed(3)+' g·cm²  (spread ±'+(sp*100).toFixed(1)+'%)';
  let Is=NaN;
  if(!calA.ramp&&!calB.ramp&&calB.tau>calA.tau){Is=dI*calA.tau/(calB.tau-calA.tau);line+='\nSpin-up method:    I = '+(Is*1e7).toFixed(3)+' g·cm²';}
  else line+='\nSpin-up method skipped (power ramp detected or runs out of order).';
  const rC=cfg.cd/2000,Icap=0.5*cfg.cm/1000*rC*rC,rA=cfg.ad/2000;
  const kNew=(Ic-Icap)/(cfg.am/1000*rA*rA);
  // relative 1-sigma: spread of estimates + washer measurement (scale/caliper)
  const relW=Math.sqrt(Math.pow(0.05/+$('cWm').value,2)+Math.pow(2*0.03/+$('cWo').value,2));
  const rel=Math.sqrt(sp*sp/Math.max(1,est.length/4)+relW*relW+0.02*0.02);
  calRes={k:kNew,rel,I:Ic};
  line+='\nArmature shape factor k = '+kNew.toFixed(3)+'  (guess was '+cfg.k.toFixed(3)+')';
  line+='\nInertia uncertainty after calibration ≈ ±'+(rel*100).toFixed(1)+'% (1σ)';
  if(kNew<0.2||kNew>1.0)line+='\n⚠ k looks unrealistic — check the washer numbers and repeat.';
  $('calOut').style.whiteSpace='pre-wrap';$('calOut').textContent=line;$('bCalApply').disabled=false;
};
$('bCalApply').onclick=()=>{
  if(!calRes)return;
  cfg.k=+calRes.k.toFixed(4);cfg.I=computeI();fillCfg();
  try{localStorage.setItem('ptk_cal',JSON.stringify({k:cfg.k,am:cfg.am,ad:cfg.ad,rel:calRes.rel,date:new Date().toISOString()}));}catch(e){}
  storeCfg().catch(()=>{});
  toast('Calibration applied. Remove the washer!');$('bCalApply').disabled=true;
};

// ======================= Break-in coach (self-learning) =======================
// Model: settled rpm vs cumulative run time  R(t) = Rinf - A*exp(-t/tau)
// fitted by least squares (grid over tau, exact linear solve for Rinf and A),
// separately for FWD and REV. Progress = 1 - exp(-t/tau). Done at 95% or when
// the last 3 cycles gained less than the set threshold.
const BI={st:'off',cyc:[],cur:null,cool0:0,beepT:0,model:{},audio:null};
try{const s=JSON.parse(localStorage.getItem('ptk_breakin')||'null');if(s&&s.cyc)BI.cyc=s.cyc;if(s&&s.name)$('biName').value=s.name;}catch(e){}
function biSave(){try{localStorage.setItem('ptk_breakin',JSON.stringify({cyc:BI.cyc,name:$('biName').value}));}catch(e){}}
function biSay(t,cls){const e=$('biCoach');e.textContent=t;e.className='state'+(cls?' '+cls:'');}
function biBeep(n,f){
  if(!$('biSnd').checked)return;
  try{if(!BI.audio)BI.audio=new (window.AudioContext||window.webkitAudioContext)();const a=BI.audio;
    for(let i=0;i<n;i++){const o=a.createOscillator(),g=a.createGain();o.frequency.value=f||880;o.connect(g);g.connect(a.destination);
      const t=a.currentTime+i*0.25;g.gain.setValueAtTime(0.0001,t);g.gain.exponentialRampToValueAtTime(0.3,t+0.02);g.gain.exponentialRampToValueAtTime(0.0001,t+0.18);o.start(t);o.stop(t+0.2);}}catch(e){}
  try{navigator.vibrate&&navigator.vibrate(n>1?[200,100,200]:200);}catch(e){}
}
function biDir(){return $('biAlt').checked&&(BI.cyc.length%2===1)?'REV':'FWD';}
function biFitSat(x,y){
  const n=x.length;if(n<3)return null;
  const xl=x[n-1]||1;let best=null;
  for(let j=0;j<80;j++){
    const tau=xl*0.05*Math.pow(400,j/79); // 5%..20x of run time so far
    const e=x.map(v=>Math.exp(-v/tau)),r=linreg(e,y);if(!r)continue;
    let sse=0;for(let i=0;i<n;i++){const d=y[i]-(r.c+r.m*e[i]);sse+=d*d;}
    if(!best||sse<best.sse)best={tau,R:r.c,A:-r.m,sse,r2:r.r2};
  }
  return best;
}
function biModel(){
  const out={};
  for(const d of ['FWD','REV']){
    const c=BI.cyc.filter(k=>k.dir===d&&k.rpm>0);if(!c.length)continue;
    const x=c.map(k=>k.tCum/60),y=c.map(k=>k.rpm);
    const f=biFitSat(x,y),last3=c.slice(-4);
    let recent=NaN;if(last3.length>=4)recent=100*(last3[3].rpm-last3[0].rpm)/last3[0].rpm;
    let prog=NaN,eta=NaN,pred=NaN;
    if(f&&f.A>0){prog=1-Math.exp(-x[x.length-1]/f.tau);eta=Math.max(0,f.tau*Math.log(20)-x[x.length-1]);pred=f.R;}
    out[d]={c,x,y,f,recent,prog,eta,pred,gain:100*(y[y.length-1]-y[0])/y[0]};
  }
  BI.model=out;return out;
}
function biUpdateUI(){
  const m=biModel(),ds=Object.keys(m),all=BI.cyc;
  $('biCyc').textContent=all.length;
  $('biMin').textContent=(all.reduce((a,k)=>a+k.run,0)/60).toFixed(1);
  if(ds.length){
    const p=ds.map(d=>m[d].prog).filter(isFinite),e=ds.map(d=>m[d].eta).filter(isFinite);
    $('biProg').textContent=p.length?Math.round(100*Math.min(...p))+'%':'learning…';
    $('biEta').textContent=e.length?Math.ceil(Math.max(...e))+' min':'—';
    $('biGain').textContent=ds.map(d=>d[0]+' '+(m[d].gain>=0?'+':'')+m[d].gain.toFixed(2)+'%').join(' ');
    $('biPred').textContent=ds.map(d=>isFinite(m[d].pred)?d[0]+' '+Math.round(m[d].pred):'').filter(Boolean).join(' ')||'—';
    $('biFit').textContent=ds.map(d=>m[d].f?m[d].f.r2.toFixed(3):'').filter(Boolean).join(' / ')||'—';
  }
  const fr=all.filter(k=>isFinite(k.fric));
  $('biFric').textContent=fr.length>=2?((fr[fr.length-1].fric-fr[0].fric)/fr[0].fric*100).toFixed(1)+'%':(fr.length?fr[0].fric.toFixed(4):'—');
  // table
  const tb=$('biTab').tBodies[0];tb.innerHTML='';const first={};
  all.forEach((k,i)=>{if(!(k.dir in first))first[k.dir]=k.rpm;const tr=document.createElement('tr');
    tr.innerHTML='<td>'+(i+1)+'</td><td>'+k.dir+'</td><td>'+Math.round(k.run)+'</td><td>'+Math.round(k.rpm)+'</td><td>'+(100*(k.rpm-first[k.dir])/first[k.dir]).toFixed(2)+'</td><td>'+fmt(k.heat,2)+'</td><td>'+fmt(k.fric,4)+'</td><td>'+(k.cool!=null?Math.round(k.cool):'')+'</td><td style="text-align:left">'+esc(k.note||'')+'</td>';tb.appendChild(tr);});
  // chart
  const series=[];let ymin=1e9,ymax=0,xmax=1,fmax=0;
  const col={FWD:'#39d0ff',REV:'#3fb950'};
  for(const d of ds){const md=m[d];series.push({x:md.x,y:md.y,color:col[d],dots:true,label:d+' rpm'});
    md.y.forEach(v=>{ymin=Math.min(ymin,v);ymax=Math.max(ymax,v);});xmax=Math.max(xmax,md.x[md.x.length-1]);
    if(md.f&&md.f.A>0){const T=Math.max(xmax,md.f.tau*3.2),fx=[],fy=[];for(let j=0;j<=80;j++){const t=T*j/80;fx.push(t);fy.push(md.f.R-md.f.A*Math.exp(-t/md.f.tau));}
      series.push({x:fx,y:fy,color:col[d],width:1.5,dash:[5,4],label:d+' model'});ymax=Math.max(ymax,md.f.R);xmax=Math.max(xmax,T);}}
  if(fr.length){series.push({x:fr.map(k=>k.tCum/60),y:fr.map(k=>k.fric),color:'#a78bfa',dots:true,axis:2,label:'friction mN·m'});fr.forEach(k=>fmax=Math.max(fmax,k.fric));}
  if(series.length){const pad=Math.max(50,(ymax-ymin)*0.15);
    plot($('cBi'),{series,xMin:0,xMax:xmax*1.05,yMin:ymin-pad,yMax:ymax+pad,y2:fr.length>0,y2Min:0,y2Max:fmax*1.3||1,xLabel:'run minutes',yLabel:'rpm'});}
}
function biDoneCheck(){
  const m=BI.model,ds=Object.keys(m);if(!ds.length)return null;
  const thr=+$('biDone').value;
  const ok=ds.every(d=>{const md=m[d];return (isFinite(md.recent)&&md.recent<thr)||(isFinite(md.prog)&&md.prog>=0.95);});
  if(ok&&BI.cyc.length>=4)return 'Break-in COMPLETE — rpm has levelled off. Stop now to save the brushes.';
  return null;
}
// called for every 4 ms frame
function biFrame(t,rpm){
  if(BI.st==='off')return;
  const now=t;
  if(BI.st==='wait'||BI.st==='cool'){
    if(rpm>800){
      if(BI.st==='cool'&&BI.cyc.length){const k=BI.cyc[BI.cyc.length-1];k.cool=(now-BI.cool0);if(k.cool<0.8*+$('biCool').value)k.note=(k.note?k.note+' · ':'')+'next run started early';}
      BI.cur={t0:now,gates:[],dir:biDir(),coast:[],peak:0,warned:false,offSaid:false};BI.st='run';biBeep(1,660);
    } else if(BI.st==='cool'){
      const left=Math.ceil(+$('biCool').value-(now-BI.cool0));
      if(left>0)biSay('Cooling… '+left+' s. Next: '+biDir()+(biDir()==='REV'?' (swap the motor leads)':''),'');
      else{biSay('Ready — switch ON for run '+(BI.cyc.length+1)+' ('+biDir()+')','armed');if(now-BI.beepT>15){biBeep(2,990);BI.beepT=now;}}
    }
    return;
  }
  if(BI.st==='run'){
    const c=BI.cur,el=now-c.t0,runS=+$('biRun').value;
    if(rpm>c.peak)c.peak=rpm;
    if(c.peak>2000&&rpm<0.9*(c.gates.length?c.gates[c.gates.length-1][1]:c.peak)){BI.st='coast';c.tOff=now;c.coast=[];return;}
    if(el>=runS){biSay('Switch OFF now — run '+(BI.cyc.length+1)+' done','rec');if(!c.offSaid||now-BI.beepT>5){biBeep(3,880);BI.beepT=now;c.offSaid=true;}}
    else if(!c.warned)biSay('Running '+c.dir+' · '+Math.round(runS-el)+' s left','rec');
    return;
  }
  if(BI.st==='coast'){
    const c=BI.cur;c.coast.push([now,rpm]);
    if(rpm<300||now-c.tOff>30)biFinishCycle(now);
  }
}
// called every 1 s precision gate
function biGate(rpm){
  if(BI.st!=='run'||!BI.cur)return;
  const c=BI.cur,el=(tB[(head-1+N)%N])-c.t0;
  if(el>4&&rpm>0)c.gates.push([el,rpm]);
  // heat watch: slope over the last 10 gates
  if(c.gates.length>=10){
    const g=c.gates.slice(-10),r=linreg(g.map(v=>v[0]),g.map(v=>v[1]));
    const pm=r.m*60/g[g.length-1][1]*100; c.heatNow=pm;
    if(pm<-+$('biHeat').value&&!c.warned){c.warned=true;biSay('HOT — rpm falling '+pm.toFixed(1)+'%/min. Switch OFF and cool','rec');biBeep(4,520);c.note='heat alarm';}
  }
}
function biFinishCycle(now){
  const c=BI.cur;BI.cur=null;
  const g=c.gates,run=(c.tOff||now)-c.t0;
  // settled rpm: median of the last 60% of gates
  const tail=g.slice(Math.floor(g.length*0.4)).map(v=>v[1]);
  const rpm=tail.length?median(tail):NaN;
  let heat=NaN;if(g.length>=6){const r=linreg(g.map(v=>v[0]),g.map(v=>v[1]));heat=r.m*60/rpm*100;}
  // friction from coast: decel between 70% and 30% of settled speed
  let fric=NaN;const pts=c.coast.filter(p=>p[1]<0.7*rpm&&p[1]>0.3*rpm);
  if(pts.length>=8){const r=linreg(pts.map(p=>p[0]),pts.map(p=>p[1]*TAU/60));if(r&&r.m<0)fric=-r.m*cfg.I*1000;}
  if(!isFinite(rpm)||run<8){biSay('Run too short to learn from — run at least 10 s','armed');BI.st='cool';BI.cool0=now;return;}
  BI.cyc.push({dir:c.dir,run,rpm,heat,fric,tCum:BI.cyc.filter(k=>k.dir===c.dir).reduce((a,k)=>a+k.run,0)+run,cool:null,note:c.note||'',time:new Date().toISOString()});
  biSave();biUpdateUI();
  const done=biDoneCheck();
  if(done){biSay(done,'rec');biBeep(5,1200);BI.st='off';return;}
  BI.st='cool';BI.cool0=now;
}
$('biStart').onclick=()=>{
  try{if(!BI.audio)BI.audio=new (window.AudioContext||window.webkitAudioContext)();BI.audio.resume();}catch(e){}
  try{navigator.wakeLock&&navigator.wakeLock.request('screen').catch(()=>{});}catch(e){}
  BI.st=BI.cyc.length?'cool':'wait';BI.cool0=-1e9;
  biSay(BI.cyc.length?'Session resumed — switch ON for run '+(BI.cyc.length+1)+' ('+biDir()+')':'Switch the motor ON ('+biDir()+') to start run 1','armed');
};
$('biEnd').onclick=()=>{BI.st='off';BI.cur=null;biSay('Session paused. Press Start to continue.','');};
$('biReset').onclick=()=>{if(!confirm('Clear this break-in session?'))return;BI.cyc=[];BI.st='off';BI.cur=null;biSave();biUpdateUI();biSay('Not started','');
  ['biProg','biEta','biGain','biPred','biFric','biFit'].forEach(id=>$(id).textContent='—');plot($('cBi'),{series:[],xMin:0,xMax:1,yMin:0,yMax:1});};
$('biCsv').onclick=()=>{if(!BI.cyc.length){toast('No cycles yet');return;}
  const out=['motor,voltage,cycle,dir,time,run_s,settled_rpm,heat_pct_per_min,friction_mNm,cool_s,note'];
  BI.cyc.forEach((k,i)=>out.push(['\x22'+$('biName').value.replace(/\x22/g,'\x22\x22')+'\x22','\x22'+$('biVolt').value.replace(/\x22/g,'\x22\x22')+'\x22',i+1,k.dir,k.time,k.run.toFixed(1),k.rpm.toFixed(1),fmt(k.heat,3),fmt(k.fric,5),k.cool!=null?k.cool.toFixed(0):'','\x22'+k.note+'\x22'].join(',')));
  download('breakin-'+stamp()+'.csv',out.join('\n'));};
biUpdateUI();

window.labShow=function(){drawHist();biUpdateUI();if(lastRun)showResult(analyze(lastRun),lastRun.length,false);};
drawHist();loadBoard();requestAnimationFrame(drawLive);
window.addEventListener('resize',()=>{if(lastRun&&$('win').offsetParent!==null)showResult(analyze(lastRun),lastRun.length,false);});

})();

applyLang();
setMode(cfg.mode==='tach'||cfg.mode==='lab'?cfg.mode:'speed');
</script></body></html>
)rawliteral";

// ---------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nPeople's Toolkit Mega v2.0");

  fsOk = LittleFS.begin(true);
  if (!fsOk) Serial.println("LittleFS mount failed - RPM log unavailable (pick a partition scheme with storage)");

  // Pulse inputs, serviced from IRAM so flash writes and WiFi can't delay them
  gpio_install_isr_service(ESP_INTR_FLAG_IRAM);
  setupInput(CH_TCRT, (gpio_num_t)TCRT_PIN, TCRT_EDGE);

  loadWifi();
  WiFi.setHostname("peoplestoolkit-race");
  WiFi.mode(WIFI_STA);
  WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
  for (int i = 0; i < 30 && WiFi.status() != WL_CONNECTED; i++) delay(500);   // wait up to 15 s

  if (WiFi.status() == WL_CONNECTED) {
    online = true;
    WiFi.setSleep(false);                   // smoother streaming
  } else {                                  // no network found: make our own
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
  }
  if (MDNS.begin("peoplestoolkit-race")) MDNS.addService("http", "tcp", 80);   // http://peoplestoolkit-race.local
  printNetInfo();

  server.on("/", []() { server.send_P(200, "text/html", INDEX_HTML); });   // served straight from flash
  server.on("/sensor", []() {
    setSensor(server.arg("on") == "1");
    server.send(200, "text/plain", "ok");
  });
  server.on("/cfg", []() {                    // tells the page where the race server is
    server.send(200, "text/plain", String(RACE_HOST) + "," + (online ? "1" : "0"));
  });
  server.on("/lab", handleLab);
  server.on("/labsave", handleLabSave);
  server.on("/wifi", handleWifi);
  server.on("/log", handleLog);
  server.on("/logstate", handleLogState);
  server.on("/log.csv", handleLogDownload);
  server.on("/logclear", handleLogClear);
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  server.begin();
  sseServer.begin();
  sseServer.setNoDelay(true);
}

void loop() {
  server.handleClient();
  acceptClients();
  serviceChatter();

  uint32_t ms = millis();

  static uint32_t lastInfo = 0, lastTrips = 0;
  if (ms - lastInfo >= 5000) {              // repeat the address so you can't miss it
    lastInfo = ms;
    printNetInfo();
    if (online && WiFi.status() != WL_CONNECTED) WiFi.reconnect();
    uint32_t trips = ch[CH_TCRT].trips;
    if (trips != lastTrips) {
      Serial.println("Sensor signal chattering: adjust the sensor height or the module's sensitivity knob");
      lastTrips = trips;
    }
  }

  // Rate calculation and flash logging at 100 Hz
  static uint32_t lastCalcUs = 0;
  uint32_t nowUs = (uint32_t)esp_timer_get_time();
  if ((uint32_t)(nowUs - lastCalcUs) >= CALC_INTERVAL_US) {
    lastCalcUs = nowUs;
    if (sensorOn) {
      hzNow = computeHz(CH_TCRT, nNow);
    } else {
      hzNow = 0;
      portENTER_CRITICAL(&mux);
      nNow = ch[CH_TCRT].head;
      portEXIT_CRITICAL(&mux);
    }
    if (logging) {
      uint32_t t = nowUs - logStartUs;
      float rpm = hzNow * 60.0f / logPpr;
      logLen += snprintf(logBuf + logLen, sizeof(logBuf) - logLen, "%lu.%03lu,%.2f\n",
                         (unsigned long)(t / 1000), (unsigned long)(t % 1000), rpm);
      logRows++;
      if (logLen > sizeof(logBuf) - 48) {
        flushLog();
        if (logBytes >= logBudget) { stopLog(); logFull = true; }
      }
    }
  }

  static uint32_t lastSend = 0;
  // Normally every 50 ms, sooner when many pulses are waiting (fast motors)
  if (ms - lastSend < SEND_MS && (uint32_t)(ch[CH_TCRT].head - sentHead) < 100) return;
  lastSend = ms;

  // Pulse timestamps that arrived since the last message (used by the torque test)
  uint32_t snap[RING_SIZE];
  uint32_t h, trips;
  portENTER_CRITICAL(&mux);
  h = ch[CH_TCRT].head;
  for (int i = 0; i < RING_SIZE; i++) snap[i] = ch[CH_TCRT].ring[i];
  trips = ch[CH_TCRT].trips;
  portEXIT_CRITICAL(&mux);
  if (h < sentHead) sentHead = h;                           // sensor was restarted
  if (h - sentHead > RING_SIZE) sentHead = h - RING_SIZE;   // fell behind: skip the oldest

  static char buf[2600];
  int len = snprintf(buf, sizeof(buf),
                     "data: {\"hz\":%.2f,\"n\":%lu,\"on\":%d,\"t\":%lu,\"w\":%lu,\"p\":[",
                     hzNow, (unsigned long)nNow, sensorOn ? 1 : 0, (unsigned long)ms,
                     (unsigned long)trips);
  uint32_t i = sentHead;
  for (; i != h && len < (int)sizeof(buf) - 24; i++) {
    len += snprintf(buf + len, sizeof(buf) - len, "%s%lu", (i == sentHead) ? "" : ",", (unsigned long)snap[i & RING_MASK]);
  }
  len += snprintf(buf + len, sizeof(buf) - len, "]}\n\n");
  sentHead = i;                                             // anything that did not fit goes next time
  broadcast(buf, len);
}

/*
  MIT License

  Copyright (c) 2026 Pappagallo Labo

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in all
  copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
  SOFTWARE.
*/
