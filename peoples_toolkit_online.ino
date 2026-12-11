/*
  People's Toolkit Online  v1.0
  ------------------------------------------------------------------------------
  The People's Toolkit speed tester, torque tester and RPM meter, plus an online
  drag race: friends anywhere in the world each race their own machine and see
  the same live leaderboard. Results show live on any phone browser over WiFi.

  Written with AI and inputs by Pappagallo Labo.
  Free for anyone to use, copy, modify and share (MIT licence, full text at the
  end of this file). If you improve it, please share it back with everyone.

  Board   : any ESP32-S3 dev board (ESP32-S3-WROOM-1 module)
  Sensor  : one TCRT5000 reflective sensor module (digital DO pin)
            used for the speed tester, the online race, the car torque test,
            the motor RPM meter and the flywheel torque test

  Wiring (power the sensor from 3V3, never 5V)
    TCRT5000  VCC -> 3V3   GND -> GND   DO  -> GPIO5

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

  Online race
    RACE_HOST is the address of your own free race server (the
    peoples-toolkit-race-server folder, deployed on Render). Everyone who types
    the same room code races together. Each board only sends its distance and
    speed. Nothing else leaves your WiFi.

  Torque tests (spin-up method: torque = inertia x angular acceleration)
    Speed tester tab : car on a stand, wheels free, sensor on the tyre line
    Motor RPM tab    : motor on a stand with a flywheel on the shaft, sensor on
                       the flywheel mark. Enter the flywheel's mass and
                       diameter, and any extra weight on the shaft.
    Both are estimates. Use the same setup when comparing motors.

  Reliability
    - Pulses are timestamped in an IRAM interrupt, so WiFi and flash writes
      can't disturb the timing.
    - Chatter guard: a sensor sitting on the edge of a line can switch on and
      off thousands of times a millisecond and freeze the chip. When that
      happens the input pauses for a moment and the page shows a warning.
    - A phone that sleeps or walks away can't stall the board: slow
      viewers are skipped and dropped, and the page reconnects by itself.
*/

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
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

#define RING_SIZE   128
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
<title>People's Toolkit Online</title>
<style>
:root{--bg:#0e1116;--card:#171c24;--line:#2a323e;--txt:#e8edf3;--mut:#8b96a5;--acc:#3ddc97;--bad:#ff5c5c}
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
.tree .s.on{background:#dfe6ee;box-shadow:0 0 8px #dfe6ee}
.tree .a.on{background:#ffb020;box-shadow:0 0 14px #ffb020}
.tree .g.on{background:#3ddc97;box-shadow:0 0 14px #3ddc97}
</style></head><body>
<header>
  <h1 data-i="title">People's Toolkit Online</h1>
  <div style="display:flex;align-items:center;gap:6px"><span id="dot" class="dot"></span><button id="sens" class="on">Sensor ON</button></div>
</header>
<div class="tabs" id="modes" style="margin-bottom:10px">
  <button data-m="speed" data-i="mSpeed">Speed tester</button><button data-m="tach" data-i="mTach">Motor RPM</button>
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
  <label data-i="lRace">Online race</label>
  <div class="row">
    <div><input id="rRoom" placeholder="Room code" maxlength="8"></div>
    <div><input id="rName" placeholder="Your name" maxlength="16"></div>
  </div>
  <div class="row">
    <div><button id="rBtn">Join</button></div>
    <div style="flex-direction:row;gap:6px"><select id="rTgt"><option>10</option><option>20</option><option>30</option><option selected>50</option><option>75</option><option>100</option><option>150</option><option>200</option><option value="custom">Custom</option></select><button id="rStart" style="flex:1">Start</button></div>
  </div>
  <input id="rLen" type="number" min="5" max="200" placeholder="Race length in metres (5-200)" style="display:none;width:100%;margin-bottom:10px">
  <label style="display:flex;gap:6px;align-items:center"><input type="checkbox" id="rSnd" checked style="width:auto"> Sound</label>
  <div id="rStat" style="font-weight:600;margin:8px 0">Not connected</div>
  <div style="display:flex;gap:14px"><div id="rTree"></div><div id="rList" style="flex:1"></div></div>
  <small data-i="nRace">Everyone who joins the same room code races together. Leave the car still while the lights count down: moving early is a red light. Distance is tyre OD x revolutions from the settings above. The board needs a WiFi network with internet.</small>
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
    <label data-i="lFt">Torque test (motor on a stand with a flywheel on the shaft, sensor on the flywheel mark)</label>
    <div class="hero">
      <div class="big" style="font-size:48px"><span id="fTl">--</span><span class="unit">&micro;N&middot;m</span></div>
      <small id="fMsg">--</small>
    </div>
    <div class="row" style="margin-top:10px">
      <div><label data-i="lTqm">Peak torque (mN&middot;m)</label><b id="fTlm">--</b></div>
      <div><label data-i="lTop">Top motor RPM reached</label><b id="fTop">--</b></div>
    </div>
    <div class="row">
      <div><label data-i="lPkR">Peak torque happened at</label><b id="fPkR" style="font-size:16px">--</b></div>
      <div><label data-i="lInert">Total inertia</label><b id="fInert" style="font-size:16px">--</b></div>
    </div>
    <canvas id="fChart"></canvas>
    <div class="row" style="margin-top:10px">
      <div><label data-i="lFMass">Flywheel mass (g)</label><input id="fMass" type="number" step="0.01" min="0"></div>
      <div><label data-i="lFDia">Flywheel diameter (mm)</label><input id="fDia" type="number" step="0.1" min="0"></div>
    </div>
    <div class="row">
      <div><label data-i="lK">Wheel shape</label><select id="fK"><option value="0.5" data-i="kDisc">Solid disc</option><option value="0.75" data-i="kRim">Mostly rim and tire</option><option value="1" data-i="kRing">Thin ring</option></select></div>
      <div><label data-i="lScale">Calibration factor (1.00 = none)</label><input id="fScale" type="number" step="0.01" min="0.01"></div>
    </div>
    <div class="row">
      <div><label data-i="lXm">Extra weight on shaft (g)</label><input id="fXm" type="number" step="0.01" min="0"></div>
      <div><label data-i="lXd">Extra part diameter (mm)</label><input id="fXd" type="number" step="0.1" min="0"></div>
    </div>
    <div class="btns"><button id="fArm" class="on" data-i="bArm">Arm</button><button id="fClr" data-i="bClr">Clear</button><button id="fCsv">CSV</button></div>
    <small data-i="nFt">Uses the pulses per revolution set above. Torque = flywheel inertia x how fast it spins up. Weigh the flywheel and measure its diameter with calipers. Put a coupling or any other part on the shaft under Extra weight. Pick a flywheel that takes about 1 to 3 seconds to reach full speed. The motor's own rotor and friction are not counted, so treat the result as a guide for comparing motors on the same setup. Raise the calibration factor only if you know the true torque of a reference motor. 1 mN&middot;m = 1000 &micro;N&middot;m.</small>
  </section>
</div>

<small style="text-align:center;margin:16px 0 8px">People's Toolkit Online v1.0 &middot; free and open source &middot; written with AI and inputs by Pappagallo Labo</small>

<script>
const $=id=>document.getElementById(id);

// ---- Text ----
const L={
en:{title:'People\'s Toolkit Online',mSpeed:'Speed tester',mTach:'Motor RPM',sOn:'Sensor ON',sOff:'Sensor OFF',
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
lRace:'Online race',nRace:'Everyone who joins the same room code races together. Leave the car still while the lights count down: moving early is a red light. Distance is tyre OD x revolutions from the settings above. The board needs a WiFi network with internet.',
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
  TQ.speed.setMsg(TQ.speed.msg);TQ.fly.setMsg(TQ.fly.msg);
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
  document.querySelectorAll('#modes button').forEach(b=>b.classList.toggle('on',b.dataset.m===m));
  if(m==='tach')tLogPoll();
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
};
setInterval(()=>{if(Date.now()-lastMsg>1500)$('dot').classList.remove('ok')},500);
window.addEventListener('resize',()=>{draw();tqDraw();tDraw()});

// ---- Online race ----
let rws=null,rWant=false,rs={players:[]},nGo=0,rSent=0,pStep=0,pPh='',ac=null,rHost='',rNet=0;
const esc=x=>String(x).replace(/[&<>\x22\x27]/g,c=>'&#'+c.charCodeAt(0)+';');
const nn=x=>Number(x)||0;
try{const s=JSON.parse(localStorage.getItem('ptk_race')||'{}');$('rRoom').value=s.room||'';$('rName').value=s.name||''}catch(e){}
function audio(){try{if(!ac)ac=new(window.AudioContext||window.webkitAudioContext)();if(ac.state==='suspended')ac.resume()}catch(e){}}
function beep(f,ms){
  if(!ac||!$('rSnd').checked)return;
  const o=ac.createOscillator(),g=ac.createGain();
  o.frequency.value=f;g.gain.value=0.15;o.connect(g);g.connect(ac.destination);
  o.start();o.stop(ac.currentTime+ms/1000);
}
async function rConnect(){
  const room=$('rRoom').value.trim().toUpperCase().replace(/[^A-Z0-9]/g,''),name=$('rName').value.trim();
  $('rRoom').value=room;
  if(!room){$('rStat').textContent='Enter a room code (letters and numbers)';rWant=false;return}
  if(!rHost){try{const c=(await (await fetch('/cfg')).text()).trim().split(',');rHost=c[0];rNet=+c[1]}catch(e){}}
  if(!rNet){$('rStat').textContent='The board is on its own network. Put it on a WiFi or hotspot with internet to race online.';rWant=false;return}
  if(!rHost||rHost.indexOf('YOUR-')===0){$('rStat').textContent='Set RACE_HOST in the program first.';rWant=false;return}
  try{localStorage.setItem('ptk_race',JSON.stringify({room,name}))}catch(e){}
  rWant=true;
  rws=new WebSocket('wss://'+rHost+'/ws');
  rws.onopen=()=>{rws.send(JSON.stringify({t:'join',room,name}));$('rBtn').textContent='Leave'};
  rws.onmessage=e=>{
    let m;try{m=JSON.parse(e.data)}catch(err){return}
    if(m.t==='stage')nGo=lastN;
    if(m.t==='state'){rs=m;rDraw()}
    if(m.t==='err')$('rStat').textContent=String(m.msg||'Error');
  };
  rws.onclose=ev=>{
    if(rWant&&ev.code<4000){$('rStat').textContent='Connecting (a free server can take about a minute to wake)...';setTimeout(rConnect,5000)}
    else{rWant=false;$('rBtn').textContent='Join'}
  };
}
$('rBtn').onclick=()=>{
  audio();
  if(rWant){rWant=false;if(rws)rws.close();$('rStat').textContent='Not connected';$('rList').innerHTML='';$('rTree').innerHTML=''}
  else rConnect();
};
$('rTgt').onchange=()=>{$('rLen').style.display=$('rTgt').value==='custom'?'':'none'};
function raceLen(){return $('rTgt').value==='custom'?Math.max(5,Math.min(200,parseInt($('rLen').value)||50)):+$('rTgt').value}
$('rStart').onclick=()=>{audio();if(rws&&rws.readyState===1)rws.send(JSON.stringify({t:'start',target:raceLen()}))};
function raceTick(d,c){
  if(!rws||rws.readyState!==1||(rs.phase!=='count'&&rs.phase!=='running')||Date.now()-rSent<50)return;
  rSent=Date.now();
  rws.send(JSON.stringify({t:'p',d:((d.n-nGo)/cfg.lines)*Math.PI*cfg.od/1000,v:c.v}));
}
function treeHTML(ph,step){
  const o=x=>x?' on':'',c=ph==='count';
  return '<div class="tree"><i class="s'+o(c)+'"></i><i class="s'+o(c)+'"></i>'+
    [1,2,3].map(k=>'<i class="a'+o(c&&step>=k)+'"></i>').join('')+
    '<i class="g'+o(ph==='running')+'"></i></div>';
}
function rDraw(){
  const ph=rs.phase,tg=nn(rs.target);
  const t=ph==='count'?(rs.step?'Get ready...':'Stage your car'):ph==='running'?'GO!':ph==='done'?(rs.winner?'Winner: '+esc(rs.winner):'No winner'):'Lobby';
  $('rStat').innerHTML=t+' - '+tg+' m';
  $('rTree').innerHTML=treeHTML(ph,nn(rs.step));
  $('rList').innerHTML=(rs.players||[]).map((p,i)=>{
    const r=p.foul?'<b style="color:#ff5c5c">RED LIGHT</b>':'<b>'+(nn(p.fin)?nn(p.fin).toFixed(2)+' s':nn(p.d).toFixed(1)+' m')+'</b>';
    const s=nn(p.fin)?'<small style="margin:0">RT '+nn(p.rt).toFixed(2)+' | ET '+nn(p.et).toFixed(2)+' | '+(nn(p.v)*3.6).toFixed(1)+' km/h</small>':'';
    return `<div style="margin-top:8px;display:flex;justify-content:space-between"><span>${i+1}. ${esc(p.name)}</span>${r}</div><div style="height:6px;background:#2a323e;border-radius:3px"><div style="height:6px;border-radius:3px;background:#3ddc97;width:${Math.min(100,nn(p.d)/(tg||1)*100)}%"></div></div>${s}`;
  }).join('');
  if(ph==='count'&&rs.step>0&&rs.step!==pStep)beep(660,120);
  if(ph==='running'&&pPh!=='running')beep(1000,450);
  pStep=ph==='count'?nn(rs.step):0;pPh=ph;
}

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

// Flywheel torque test (motor RPM tab): flywheel inertia + any extra weight on the shaft
const fw=loadJ('ptk_fw',{mass:30,dia:25,k:0.5,xm:0,xd:8,scale:1});
const fwSave=()=>saveJ('ptk_fw',fw);
function fwInertia(){                  // kg*m^2: flywheel (shape factor k) + extra part as a solid cylinder
  const r=fw.dia/2000,rx=fw.xd/2000;
  return fw.k*(fw.mass/1000)*r*r+0.5*(fw.xm/1000)*rx*rx;
}
function fwShow(){const I=fwInertia();$('fInert').textContent=(I*1e7).toFixed(1)+' g·cm²'}
const fwNum=(id,key)=>{$(id).value=fw[key];$(id).onchange=()=>{fw[key]=Math.max(0,parseFloat($(id).value)||0);fwSave();fwShow()}};
fwNum('fMass','mass');fwNum('fDia','dia');fwNum('fXm','xm');fwNum('fXd','xd');
$('fK').value=String(fw.k);$('fK').onchange=()=>{fw.k=parseFloat($('fK').value)||0.5;fwSave();fwShow()};
$('fScale').value=fw.scale;
$('fScale').onchange=()=>{fw.scale=parseFloat($('fScale').value)>0?parseFloat($('fScale').value):1;$('fScale').value=fw.scale;fwSave();TQ.fly.show();TQ.fly.draw()};
fwShow();

const TQ={};
TQ.speed=mkTq({pre:'q',mode:'speed',idle:'qIdle',minSpan:0,csv:'toolkit_torque.csv',ppr:()=>cfg.lines,gear:()=>cfg.gear,inertia:tqInertia,scale:()=>tq.scale});
TQ.fly=mkTq({pre:'f',mode:'tach',idle:'fIdle',minSpan:0.05,csv:'toolkit_flywheel_torque.csv',ppr:()=>tc.ppr,gear:()=>1,inertia:fwInertia,scale:()=>fw.scale});
function tqShow(){TQ.speed.show();TQ.fly.show()}
function tqDraw(){TQ.speed.draw();TQ.fly.draw()}

let tqLast=null,tqAcc=0;
function tqTsec(m){                   // unwrap 32-bit microseconds to seconds
  if(tqLast===null){tqLast=m;tqAcc=0}else{tqAcc+=((m-tqLast)>>>0);tqLast=m}
  return tqAcc/1e6;
}
function tqTick(d){
  (d.p||[]).forEach(m=>{
    const t=tqTsec(m),now=Date.now();
    TQ.speed.pulseAt=now;TQ.fly.pulseAt=now;
    TQ.speed.step(t);TQ.fly.step(t);
  });
  TQ.speed.tick();TQ.fly.tick();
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

applyLang();
setMode(cfg.mode==='tach'?'tach':'speed');
</script></body></html>
)rawliteral";

// ---------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nPeople's Toolkit Online v1.0");

  fsOk = LittleFS.begin(true);
  if (!fsOk) Serial.println("LittleFS mount failed - RPM log unavailable (pick a partition scheme with storage)");

  // Pulse inputs, serviced from IRAM so flash writes and WiFi can't delay them
  gpio_install_isr_service(ESP_INTR_FLAG_IRAM);
  setupInput(CH_TCRT, (gpio_num_t)TCRT_PIN, TCRT_EDGE);

  WiFi.setHostname("peoplestoolkit-race");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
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
  if (ms - lastSend < SEND_MS) return;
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

  static char buf[1700];
  int len = snprintf(buf, sizeof(buf),
                     "data: {\"hz\":%.2f,\"n\":%lu,\"on\":%d,\"t\":%lu,\"w\":%lu,\"p\":[",
                     hzNow, (unsigned long)nNow, sensorOn ? 1 : 0, (unsigned long)ms,
                     (unsigned long)trips);
  for (uint32_t i = sentHead; i != h && len < (int)sizeof(buf) - 24; i++) {
    len += snprintf(buf + len, sizeof(buf) - len, "%s%lu", (i == sentHead) ? "" : ",", (unsigned long)snap[i & RING_MASK]);
  }
  len += snprintf(buf + len, sizeof(buf) - len, "]}\n\n");
  sentHead = h;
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
