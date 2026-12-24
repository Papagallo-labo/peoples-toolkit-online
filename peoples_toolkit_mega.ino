/*
  People's Toolkit Mega  v2.2
  ------------------------------------------------------------------------------
  One sketch with everything: the speed tester, car torque test, motor RPM
  meter, the motor lab (inertia torque test with spin-up and coast-down curves,
  friction, power, calibration, break-in coach and run history). Results show
  live on any phone browser over WiFi. No internet needed.

  Written with AI and inputs by Pappagallo Labo.
  Free for anyone to use, copy, modify and share (MIT licence, full text at the
  end of this file). If you improve it, please share it back with everyone.

  Board   : any ESP32-S3 dev board (ESP32-S3-WROOM-1 module)
  Sensor  : one TCRT5000 reflective sensor module (digital DO pin), or
            one QRE1113 (analog output). Pick it on the page: Speed tester
            tab, Sensor. The choice is saved on the board and used by every tab.
            Both can stay wired at the same time.

  Wiring (power the sensor from 3V3, never 5V)
    TCRT5000  VCC -> 3V3   GND -> GND   DO  -> GPIO5
    QRE1113   VCC -> 3V3   GND -> GND   OUT -> GPIO4
      Use the ANALOG breakout. The "digital" one is a capacitor-timing board and
      will not work here. Bare QRE1113: LED anode to 3V3 through 100 ohm, LED
      cathode to GND, collector to GPIO4, 10k from GPIO4 to 3V3, emitter to GND.
      No knob to set: the board learns the black and white levels by itself.
      Mount it 1 to 3 mm from the tyre and shade it from sunlight.
    INA219    VCC -> 3V3   GND -> GND   SDA -> GPIO9   SCL -> GPIO18
      Optional, volts only. Battery or supply + -> VIN-. Leave VIN+ free.
      The battery or supply - must be joined to the ESP32 GND.
      Reads 0 to 26 V. Without it everything else works as before.

  Libraries: none to install. Everything used comes with the ESP32 board package.

  Arduino IDE settings (tested)
    Board            : Fri3d Badge 2024 (ESP32-S3-WROOM-1)
                       other boards: ESP32S3 Dev Module
    USB CDC On Boot  : Enabled
    Flash Mode       : QIO 80MHz      Flash Size: 16MB      PSRAM: OPI PSRAM
    Partition Scheme : Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS)
                       (any scheme with SPIFFS works; it holds the RPM log)

  Use
    1. Set WIFI_SSID and WIFI_PASS below (2.4 GHz WiFi or a phone hotspot),
       or leave them empty and set them later from the page.
    2. Upload, then open the Serial Monitor at 115200 baud to see the address.
    3. On a phone on the same network open  http://peoplestoolkit-race.local
       or that IP.
    4. No network after 15 s? The board makes its own: PEOPLES-TOOLKIT-RACE,
       password toolkit123, page at  http://192.168.4.1
       Everything works there too.
    5. The WiFi name and password can be changed later from the page
       (Motor lab tab, Settings). The board remembers them. If you edit the
       two lines below and upload again, the lines in the sketch win.
    6. Update over WiFi: upload this version once by USB. After that, in the
       Arduino IDE use Sketch > Export Compiled Binary, open the page, go to
       Motor lab > Update over WiFi and choose the file ending in .ino.bin.
       If a new version can't start, the board goes back to the old one.
       Needs a partition scheme with two app slots (the one above has them).

  Three tabs
    Speed tester : tyre speed, gearing, car torque test
    Motor RPM    : motor rpm meter and the flash log that survives WiFi dropouts
    Motor lab    : motor torque test from the armature inertia, washer
                   calibration, break-in coach, run history, saved settings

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
#include <Wire.h>
#include <Update.h>
#include "esp_ota_ops.h"
#include "esp_adc/adc_continuous.h"

// ===================== USER SETTINGS =====================
const char* WIFI_SSID = "";             // your 2.4 GHz WiFi or phone hotspot name
const char* WIFI_PASS = "";             // its password

const char* AP_SSID = "PEOPLES-TOOLKIT-RACE";   // fallback network made by the board
const char* AP_PASS = "toolkit123";      // 8+ characters. Change it if others are nearby.

// Password for updating the board over WiFi (asked for on the page)
const char* UPDATE_PASS = "toolkit123";   // CHANGE THIS before using Update over WiFi

#define TCRT_PIN   5                     // TCRT5000 DO
#define TCRT_EDGE  GPIO_INTR_NEGEDGE     // DO goes LOW over white. Use GPIO_INTR_POSEDGE if yours is inverted.
#define INA_SDA    9                     // INA219 (optional, volts only)
#define INA_SCL    18
#define INA_ADDR   0x40
#define QRE_PIN    4                     // QRE1113 analog OUT. Must be GPIO1 to GPIO10.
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

// QRE1113 line finder. These stay above the first function: the Arduino IDE needs that.
struct QreDetector {
  float hi, lo, prev;                    // black level, white level, last sample
  int   s1, s2;                          // two samples back, for the spike filter
  bool  white, ready;
};

// Time of the last sample in each block. Blocks arrive a little late now and then
// (WiFi is busy), so count samples and only follow the clock gently.
struct QreClock {
  uint32_t end, t0;
  uint32_t blocks;
  float    dur, part;                    // measured block length (us)
  int      late;
  bool     ready;
};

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

extern "C" bool verifyRollbackLater();   // see Update over WiFi

enum { SENS_TCRT = 0, SENS_QRE = 1 };
volatile int sensorType = SENS_TCRT;     // picked on the page, saved on the board
bool sensorOn = true;
bool inaOk = false;
float volts = -1;                        // -1 = no INA219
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

// Store one pulse. Call with mux held.
// An edge closer than 1/4 of the previous period (or MIN_PULSE_US) is ignored.
static inline void IRAM_ATTR storePulse(PulseChannel* c, uint32_t now) {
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
}

// TCRT5000 pulse capture. Runs from IRAM with a 1 us timestamp.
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

  storePulse(c, now);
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
      resume = sensorOn && sensorType == SENS_TCRT;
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

// ---------------------------------------------------------
// QRE1113: the sensor gives a voltage (black = high, white = low). The ADC samples
// it 50,000 times a second in the background and the code below finds the lines.
// The black and white levels are tracked all the time, so there is nothing to adjust.
#define QRE_RATE     50000               // samples per second
#define QRE_FRAME    500                 // samples handled at a time (10 ms)
#define QRE_MIN      300.0f              // smallest black-white difference that counts (of 4095)
#define QRE_FORGET   (1.0f / (2.0f * QRE_RATE))   // old levels fade over about 2 s

// One sample in. True when a white line starts; frac = where between the last two samples.
static bool qreStep(QreDetector& d, int raw, float& frac) {
  if (!d.ready) { d.s1 = d.s2 = raw; d.hi = d.lo = d.prev = raw; d.white = false; d.ready = true; }
  int a = d.s1, b = d.s2, m;             // median of 3 removes single-sample spikes
  if (a > b) { int t = a; a = b; b = t; }
  m = raw < a ? a : (raw > b ? b : raw);
  d.s1 = d.s2;
  d.s2 = raw;

  float v = m;
  if (v > d.hi) d.hi = v; else d.hi -= (d.hi - v) * QRE_FORGET;
  if (v < d.lo) d.lo = v; else d.lo += (v - d.lo) * QRE_FORGET;
  float span = d.hi - d.lo, p = d.prev;
  d.prev = v;
  if (span < QRE_MIN) return false;      // nothing moving past: ignore noise
  if (d.white) {
    if (v > d.lo + 0.6f * span) d.white = false;
    return false;
  }
  float th = d.lo + 0.4f * span;
  if (v >= th) return false;
  d.white = true;
  frac = p > v ? (p - th) / (p - v) : 1.0f;
  if (frac < 0) frac = 0;
  if (frac > 1) frac = 1;
  return true;
}

static uint32_t qreBlockEnd(QreClock& k, uint32_t now) {
  const float nominal = 1e6f * QRE_FRAME / QRE_RATE;
  if (!k.ready) {
    k.end = k.t0 = now; k.blocks = 0; k.dur = nominal; k.part = 0; k.late = 0; k.ready = true;
    return now;
  }
  k.blocks++;
  k.part += k.dur;
  uint32_t whole = (uint32_t)k.part;
  k.part -= whole;
  k.end += whole;
  int32_t err = (int32_t)(now - k.end);
  if (err < 0) k.end = now;              // a sample can't be from the future
  else if (err > 3000) {
    if (++k.late > 8) { k.ready = false; return qreBlockEnd(k, now); }   // samples were lost: start again
  } else {
    k.late = 0;
    k.end += err > 2 ? 2 : err;
    if (k.blocks >= 200) {
      float d = (float)(uint32_t)(now - k.t0) / k.blocks;
      if (d > nominal * 0.95f && d < nominal * 1.05f) k.dur = d;
      if (k.blocks >= 100000) { k.t0 = now; k.blocks = 0; }              // before the 32-bit clock wraps
    }
  }
  return k.end;
}

adc_continuous_handle_t qreAdc = NULL;
volatile bool qreIdle = true;            // the QRE1113 task is not touching the ADC
volatile bool qreRun = false, qreRestart = false, qreLost = false;
volatile uint32_t qreDone = 0, qreTimes[16];
volatile int qreBlack = 0, qreWhite = 0;   // levels for the page

static bool IRAM_ATTR onQreBlock(adc_continuous_handle_t, const adc_continuous_evt_data_t*, void*) {
  uint32_t n = qreDone;
  qreTimes[n & 15] = (uint32_t)esp_timer_get_time();
  qreDone = n + 1;
  return false;
}
static bool IRAM_ATTR onQreLost(adc_continuous_handle_t, const adc_continuous_evt_data_t*, void*) {
  qreLost = true;
  return false;
}

void qreTask(void*) {
  static uint8_t block[QRE_FRAME * SOC_ADC_DIGI_RESULT_BYTES];
  static QreDetector det;
  static QreClock clk;
  uint32_t got = 0;
  for (;;) {
    if (!qreRun) { qreIdle = true; vTaskDelay(pdMS_TO_TICKS(5)); continue; }
    qreIdle = false;
    if (qreRestart || qreLost) {
      bool lost = qreLost;
      qreRestart = false; qreLost = false;
      det.ready = false; clk.ready = false;
      got = 0;
      if (lost) {                        // fell behind: throw away the backlog and carry on
        uint32_t skip = 0;
        while (adc_continuous_read(qreAdc, block, sizeof(block), &skip, 0) == ESP_OK) {}
        got = qreDone;
      }
    }
    uint32_t bytes = 0;
    if (adc_continuous_read(qreAdc, block, sizeof(block), &bytes, 100) != ESP_OK) { vTaskDelay(1); continue; }
    uint32_t end = qreBlockEnd(clk, qreTimes[got & 15]);
    got++;
    int n = bytes / SOC_ADC_DIGI_RESULT_BYTES;
    float step = clk.dur / QRE_FRAME;
    for (int i = 0; i < n; i++) {
      const adc_digi_output_data_t* r = (const adc_digi_output_data_t*)(block + i * SOC_ADC_DIGI_RESULT_BYTES);
      float frac;
      if (!qreStep(det, r->type2.data, frac)) continue;
      uint32_t t = end - (uint32_t)((n - i - frac) * step);
      portENTER_CRITICAL(&mux);
      if (qreRun) storePulse(&ch[CH_TCRT], t);
      portEXIT_CRITICAL(&mux);
    }
    qreBlack = (int)det.hi;
    qreWhite = (int)det.lo;
  }
}

// Prepare the ADC once, the first time the QRE1113 is picked
bool qreBegin() {
  if (qreAdc) return true;
  adc_unit_t unit;
  adc_channel_t chan;
  if (adc_continuous_io_to_channel(QRE_PIN, &unit, &chan) != ESP_OK || unit != ADC_UNIT_1) {
    Serial.println("QRE_PIN must be GPIO1 to GPIO10");
    return false;
  }
  adc_continuous_handle_cfg_t hc = {};
  hc.conv_frame_size = QRE_FRAME * SOC_ADC_DIGI_RESULT_BYTES;
  hc.max_store_buf_size = hc.conv_frame_size * 8;
  adc_continuous_handle_t h = NULL;
  if (adc_continuous_new_handle(&hc, &h) != ESP_OK) return false;
  adc_digi_pattern_config_t pat = {};
  pat.atten = ADC_ATTEN_DB_12;
  pat.channel = chan;
  pat.unit = ADC_UNIT_1;
  pat.bit_width = ADC_BITWIDTH_12;
  adc_continuous_config_t cc = {};
  cc.pattern_num = 1;
  cc.adc_pattern = &pat;
  cc.sample_freq_hz = QRE_RATE;
  cc.conv_mode = ADC_CONV_SINGLE_UNIT_1;
  cc.format = ADC_DIGI_OUTPUT_FORMAT_TYPE2;
  adc_continuous_evt_cbs_t cb = {};
  cb.on_conv_done = onQreBlock;
  cb.on_pool_ovf = onQreLost;
  if (adc_continuous_config(h, &cc) != ESP_OK ||
      adc_continuous_register_event_callbacks(h, &cb, NULL) != ESP_OK) {
    adc_continuous_deinit(h);
    return false;
  }
  qreAdc = h;
  if (xTaskCreatePinnedToCore(qreTask, "qre", 4096, NULL, 10, NULL, 0) != pdPASS) {
    adc_continuous_deinit(h);
    qreAdc = NULL;
    return false;
  }
  return true;
}

// Switch the chosen sensor on or off (the other one is always off) and restart the count
bool applySensor(int type, bool on) {
  bool ok = true;
  gpio_intr_disable(ch[CH_TCRT].pin);
  if (qreRun) {
    qreRun = false;
    for (int i = 0; i < 40 && !qreIdle; i++) delay(5);   // let the task finish its block
    adc_continuous_stop(qreAdc);
  }
  portENTER_CRITICAL(&mux);
  sensorType = type;
  sensorOn = on;
  if (on) { ch[CH_TCRT].head = 0; ch[CH_TCRT].lastPeriod = 0; }
  ch[CH_TCRT].paused = false;
  portEXIT_CRITICAL(&mux);
  if (!on) return true;
  if (type == SENS_TCRT) {
    gpio_intr_enable(ch[CH_TCRT].pin);
  } else {
    ok = qreBegin();
    if (ok) {
      qreDone = 0;
      qreBlack = 0;
      qreWhite = 0;
      qreRestart = true;
      adc_continuous_flush_pool(qreAdc);
      ok = adc_continuous_start(qreAdc) == ESP_OK;
      qreRun = ok;
    }
    if (!ok) Serial.println("QRE1113 input could not start");
  }
  return ok;
}

void setSensor(bool on) {
  if (on != sensorOn) applySensor(sensorType, on);
}

// Page picked a sensor: v = 0 TCRT5000, 1 QRE1113
void handleSensorType() {
  int v = server.arg("v").toInt() == 1 ? SENS_QRE : SENS_TCRT;
  bool ok = applySensor(v, true);
  if (!ok) { v = SENS_TCRT; applySensor(v, true); }
  prefs.putInt("sens", v);
  server.send(ok ? 200 : 500, "text/plain", ok ? "ok" : "QRE1113 input could not start");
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
// INA219 used as a voltmeter: bus voltage register, 4 mV steps
bool inaRead(uint8_t reg, uint16_t& v) {
  Wire.beginTransmission(INA_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)INA_ADDR, 2) != 2) return false;
  v = ((uint16_t)Wire.read() << 8) | Wire.read();
  return true;
}
void inaBegin() {
  Wire.begin(INA_SDA, INA_SCL, 100000);
  Wire.setTimeOut(5);
  uint16_t v;
  inaOk = inaRead(0x00, v);
  Serial.println(inaOk ? "INA219 found: volts on" : "No INA219 (volts off)");
}
void inaPoll() {
  static uint32_t last = 0, miss = 0, retry = 0;
  uint32_t ms = millis();
  if (!inaOk) {                             // plugged in later? look again every 5 s
    if (ms - retry > 5000) { retry = ms; uint16_t v; inaOk = inaRead(0x00, v); miss = 0; }
    return;
  }
  if (ms - last < 50) return;
  last = ms;
  uint16_t v;
  if (!inaRead(0x02, v)) { if (++miss > 10) { inaOk = false; volts = -1; } return; }
  miss = 0;
  float now = (v >> 3) * 0.004f;
  volts = volts < 0 ? now : volts + (now - volts) * 0.3f;
}

// ---------------------------------------------------------
// Update over WiFi. The new program goes into the spare slot, so the running one is
// untouched until the whole file has arrived and passed its checksum. After the
// restart the new program is on trial: if it crashes before it has run for 15 s,
// the board goes back to the old one.
String otaError;
bool otaStarted = false, otaDone = false, otaTrial = false, otaPaused = false, otaWasOn = true;
uint32_t otaTrialAt = 0;

bool verifyRollbackLater() { return true; }   // tells the ESP32 core we confirm the new program ourselves

void checkTrial() {
  esp_ota_img_states_t st;
  otaTrial = esp_ota_get_state_partition(esp_ota_get_running_partition(), &st) == ESP_OK &&
             st == ESP_OTA_IMG_PENDING_VERIFY;
  otaTrialAt = millis();
}

// "build time,slot name,on trial,slot size"
void handleVer() {
  const esp_partition_t* run = esp_ota_get_running_partition();
  const esp_partition_t* next = esp_ota_get_next_update_partition(NULL);
  uint32_t room = (next && next != run) ? next->size : 0;
  server.send(200, "text/plain", String(__DATE__ " " __TIME__) + "," + run->label + "," +
              (otaTrial ? "1" : "0") + "," + String(room));
}

// Is this the start of an ESP32-S3 program? (not a bootloader, merged or unrelated file)
bool looksLikeProgram(const uint8_t* b, size_t n) {
  return n >= 36 && b[0] == 0xE9 && b[12] == 9 && b[13] == 0 &&
         b[32] == 0x32 && b[33] == 0x54 && b[34] == 0xCD && b[35] == 0xAB;
}

// Update failed: put the sensor back the way it was
void otaResume() {
  if (otaStarted) Update.abort();
  otaStarted = false;
  if (otaPaused) applySensor(sensorType, otaWasOn);
  otaPaused = false;
}

// Called for each piece of the file as it arrives
void handleUpdateData() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    otaError = "";
    otaStarted = otaDone = false;
    if (server.header("X-Update-Pass") != UPDATE_PASS) otaError = "Wrong update password";
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (otaError.length()) return;
    if (!otaStarted) {
      if (!looksLikeProgram(up.buf, up.currentSize)) {
        otaError = "That is not a program for this board. Choose the file ending in .ino.bin";
        return;
      }
      stopLog();
      otaWasOn = sensorOn;
      otaPaused = true;
      applySensor(sensorType, false);              // nothing else running during the update
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) { otaError = Update.errorString(); return; }
      otaStarted = true;
    }
    if (Update.write(up.buf, up.currentSize) != up.currentSize) otaError = Update.errorString();
  } else if (up.status == UPLOAD_FILE_END) {
    if (otaError.length()) return;
    if (!otaStarted) otaError = "The file is empty";
    else if (Update.end(true)) otaDone = true;     // checks the whole file, then selects it
    else otaError = Update.errorString();
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    otaError = "Upload interrupted";
    otaResume();
  }
}

// Called once the whole request is in
void handleUpdateEnd() {
  if (otaDone) {
    otaDone = false;
    server.send(200, "text/plain", "ok");
    delay(800);
    ESP.restart();
  }
  otaResume();
  server.send(400, "text/plain", otaError.length() ? otaError : String("No file received"));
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
  <div style="display:flex;align-items:center;gap:6px"><b id="volt" style="display:none;font-variant-numeric:tabular-nums;color:var(--wa)"></b><span id="dot" class="dot"></span><button id="sens" class="on">Sensor ON</button></div>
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
  <div class="row" style="margin-bottom:0">
    <div><label for="selSens">Sensor</label><select id="selSens"><option value="0">TCRT5000 (GPIO5)</option><option value="1">QRE1113 (GPIO4)</option></select></div>
    <div id="sigBox" style="display:none"><label>Line signal</label><b id="sig" style="font-size:16px">--</b></div>
  </div>
  <small id="sigTip" style="display:none">Mount the QRE1113 1 to 3 mm from the tire and roll the white line past it. It learns the black and white levels by itself. If the signal is weak, move it closer or shade it from sunlight. This choice applies to all three tabs.</small>
</section>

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
  <h2>Break-in coach · fuzzy logic and self-learning model</h2>
  <div class="grid2" style="grid-template-columns:repeat(auto-fit,minmax(250px,1fr))">
    <div>
      <p class="note">An INA219 on GPIO9/18 adds supply volts: each run is saved with its voltage and the rpm is corrected to the first run's voltage. Runs shorter than 20 s are kept but not learned from. Use a steady low voltage (a bench power supply is ideal here). With the smart coach on, your run and rest times are only the starting point: it lengthens or shortens them from how the motor behaves, tells you why, and warns you if friction or roughness jumps. The coach times each run, watches for heat (rpm falling while running), measures friction on every coast-down, and learns the bedding-in curve to tell you when the motor is done.</p>
      <div class="grid2">
        <label>Motor name<input id="m_biName" placeholder="e.g. Motor B #2"></label>
        <label>Voltage (note)<input id="m_biVolt" placeholder="e.g. 1.5 V"></label>
        <label>Run each cycle, s<input id="m_biRun" type="number" min="10" max="900" value="60"></label>
        <label>Cool between, s<input id="m_biCool" type="number" min="0" max="1800" value="120"></label>
        <label>Heat alarm, % drop/min<input id="m_biHeat" type="number" step="0.1" min="0.2" max="10" value="1.5"></label>
        <label>Done when gain over 3 cycles &lt; %<input id="m_biDone" type="number" step="0.05" min="0.05" max="5" value="0.3"></label>
      </div>
      <div class="row">
        <label style="display:flex;gap:5px;align-items:center;color:var(--tx)"><input type="checkbox" id="m_biFz" checked style="width:auto"> smart coach (adjusts run and rest)</label>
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
        <div><b id="m_biNext">—</b><span>Next run / rest, s</span></div>
        <div><b id="m_biConf">—</b><span>Sure it is finished</span></div>
        <div><b id="m_biWob">—</b><span>Speed wobble, turn to turn</span></div>
        <div><b id="m_biV">—</b><span>Supply volts (start → now)</span></div>
      </div>
      <div id="m_biWhy" class="note"></div>
    </div>
  </div>
  <canvas id="m_cBi"></canvas>
  <div class="tw" style="margin-top:8px"><table id="m_biTab"><thead><tr><th>#</th><th>Dir</th><th>Run s</th><th>Volts</th><th>Settled rpm</th><th>Δ vs first %</th><th>Heat %/min</th><th>Friction mN·m</th><th>Wobble %</th><th>Cool s</th><th>Coach</th></tr></thead><tbody></tbody></table></div>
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


<section class="card">
  <h2>Update over WiFi</h2>
  <p class="note" id="m_upVer">Program: --</p>
  <div class="grid2">
    <label>Program file (.ino.bin)<input id="m_upFile" type="file" accept=".bin,application/octet-stream"></label>
    <label>Update password<input id="m_upPass" type="password" autocomplete="off"></label>
  </div>
  <div class="row"><button id="m_bUp" class="pri">Update board</button></div>
  <div id="m_upBar" style="display:none;height:8px;background:var(--bg);border-radius:4px;overflow:hidden"><div id="m_upFill" style="height:8px;width:0;background:var(--ok)"></div></div>
  <div id="m_upMsg" style="font-weight:600;margin:8px 0"></div>
  <p class="note">In the Arduino IDE: Sketch, Export Compiled Binary, then Sketch, Show Sketch Folder. Look in the build folder for the file ending in .ino.bin (not bootloader, partitions or merged). Stop the motor and keep the board powered until this says it is finished. Your settings and history are kept.</p>
</section>

<div id="m_toast"></div>
</div>

<small style="text-align:center;margin:16px 0 8px">People's Toolkit Mega v2.2 &middot; free and open source &middot; written with AI and inputs by Pappagallo Labo</small>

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

let sensT=-1,sensBusy=0;
$('selSens').onchange=()=>{
  sensBusy=Date.now()+1500;
  fetch('/senstype?v='+$('selSens').value).then(r=>{if(!r.ok)r.text().then(alert)}).catch(()=>{}).then(()=>{sensBusy=Date.now()+300});
};
function sensTick(d){
  if(d.s===undefined)return;
  if(d.s!==sensT&&Date.now()>sensBusy){sensT=d.s;$('selSens').value=String(d.s)}
  const q=d.s===1;
  $('sigBox').style.display=$('sigTip').style.display=q?'':'none';
  if(!q)return;
  const pc=Math.round((d.b-d.l)/40.95),e=$('sig');
  e.textContent=!sensorOn?'Sensor off':pc<8?'No line seen. Roll the tire':(pc<25?'Weak ':'Good ')+pc+'%';
  e.style.color=!sensorOn||pc<8?'':pc<25?'#ffb020':'#3ddc97';
}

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
  d.ts=(d.p||[]).map(tqTsec);                                                 // pulse times in seconds, counted once
  if(d.n<nZero)nZero=0;                       // sensor was restarted
  sensorOn=!!d.on;
  const b=$('sens');b.textContent=sensorOn?T('sOn'):T('sOff');b.className=sensorOn?'on':'off';
  if(d.w!==undefined){const tw=+d.w;if(lastTrips!==null&&tw>lastTrips)warnUntil=Date.now()+4000;lastTrips=tw}
  $('warn').style.display=Date.now()<warnUntil?'block':'none';
  sensTick(d);
  {const v=+d.v,e=$('volt');window.boardV=v>0.05?v:NaN;e.style.display=v>=0?'':'none';if(v>=0)e.textContent=v.toFixed(2)+' V';}
  const c=calc(sensorOn?d.hz:0);lastC=c;
  if(c.v>peakV)peakV=c.v;
  if(c.motor>peakM)peakM=c.motor;
  hist.push(c.v);if(hist.length>HIST)hist.shift();
  if(log.length<MAXLOG)log.push([(d.t-tRef)/1000,c.hz,c.rpm,c.v*3.6,c.motor]);
  if(cfg.mode==='speed'){render(c);draw()}
  tqTick(d);tachTick(d);
  if(window.labTick)window.labTick(d);
};
setInterval(()=>{if(Date.now()-lastMsg>1500)$('dot').classList.remove('ok')},500);
window.addEventListener('resize',()=>{draw();tqDraw();tDraw()});

const esc=x=>String(x).replace(/[&<>\x22\x27]/g,c=>'&#'+c.charCodeAt(0)+';');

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
function fmt(v,d){return typeof v==='number'&&isFinite(v)?v.toFixed(d):'—';}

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
  $('iNote').textContent='Using I = '+(cfg.I*1e7).toFixed(3)+' g·cm², '+cfg.ppr+' strip'+(cfg.ppr>1?'s':'')+'/rev · pulses timed on the board';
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
  fetch('/cfg').then(r=>r.text()).then(t=>{boardOnline=(t.trim()==='1');fillCfg();}).catch(()=>{});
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

// ---------------- Update over WiFi ----------------
let upSlot='',upRoom=0,upBusy=false;
async function getVer(){
  const ab=new AbortController(),tm=setTimeout(()=>ab.abort(),3000);
  try{const r=await fetch('/ver',{signal:ab.signal,cache:'no-store'});if(!r.ok)throw 0;return (await r.text()).trim().split(',');}
  finally{clearTimeout(tm);}
}
function showVer(v){upSlot=v[1];upRoom=+v[3];$('upVer').textContent='Program built '+v[0];}
function upSay(t,c){$('upMsg').textContent=t;$('upMsg').style.color=c?'var(--'+c+')':'';}
getVer().then(showVer).catch(()=>{});
const upWait=ms=>new Promise(r=>setTimeout(r,ms));
async function upWatch(old){
  const t0=Date.now();
  while(Date.now()-t0<90000){
    await upWait(2000);
    let v;try{v=await getVer();}catch(e){continue;}
    if(v[1]===old){if(Date.now()-t0<8000)continue;showVer(v);upSay('The new program could not start, so the board went back to the old one.','er');return;}
    if(v[2]==='1'){upSay('New program is running. Checking it for a few seconds, keep the power on...','wa');continue;}
    showVer(v);upSay('Update finished. Reloading the page...','ok');setTimeout(()=>location.reload(),1500);return;
  }
  upSay('The board has not come back on this address. Check your phone is on the same network, then reload the page.','wa');
}
$('bUp').onclick=async()=>{
  if(upBusy)return;
  const f=$('upFile').files[0];
  if(!f){upSay('Choose the .ino.bin file first','wa');return;}
  if(/(bootloader|partitions|merged)\.bin$/i.test(f.name)){upSay('Wrong file. Choose the one ending in .ino.bin','er');return;}
  try{showVer(await getVer());}catch(e){upSay('The board is not answering. Check the WiFi.','er');return;}
  if(!upRoom){upSay('This partition scheme has no room for WiFi updates. Pick one with two app slots and upload by USB once.','er');return;}
  if(f.size>upRoom){upSay('That file is too big for the board ('+Math.round(f.size/1024)+' KB, limit '+Math.round(upRoom/1024)+' KB).','er');return;}
  if(liveRpm>50){upSay('Stop the motor first','wa');return;}
  if(!confirm('Update the board with '+f.name+'?'))return;
  upBusy=true;$('bUp').disabled=true;$('upBar').style.display='';$('upFill').style.width='0';
  const old=upSlot,fd=new FormData(),x=new XMLHttpRequest();
  fd.append('f',f,'program.bin');
  const end=()=>{upBusy=false;$('bUp').disabled=false;$('upBar').style.display='none';};
  x.open('POST','/update');x.setRequestHeader('X-Update-Pass',$('upPass').value.replace(/[^\x20-\x7e]/g,'?'));
  x.upload.onprogress=e=>{if(!e.lengthComputable)return;const p=Math.round(100*e.loaded/e.total);$('upFill').style.width=p+'%';upSay(p<100?'Sending '+p+'%. Keep this page open.':'Checking the file...');};
  x.onload=async()=>{
    if(x.status!==200){upSay('Not updated: '+(x.responseText||'error '+x.status),'er');end();return;}
    upSay('Installed. The board is restarting...','wa');await upWatch(old);end();
  };
  x.onerror=async()=>{upSay('Connection dropped. Checking the board...','wa');await upWait(4000);
    let v=null;for(let i=0;i<8&&!v;i++){try{v=await getVer();}catch(e){await upWait(2000);}}
    if(v&&v[1]!==old)await upWatch(old);
    else upSay('Not updated: the connection dropped. The old program is still on the board, so just try again.','er');
    end();};
  x.send(fd);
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
const BI={plan:null,fz:null,st:'off',cyc:[],cur:null,cool0:0,beepT:0,model:{},audio:null};
try{const s=JSON.parse(localStorage.getItem('ptk_breakin')||'null');if(s&&s.cyc)BI.cyc=s.cyc.map(k=>{if(!(k.cool>=0&&k.cool<1e6))k.cool=null;for(const f of ['heat','fric','wob','rs','re','v'])if(typeof k[f]!=='number')k[f]=NaN;return k;});if(s&&s.plan)BI.plan=s.plan;if(s&&s.name)$('biName').value=s.name;}catch(e){}
function biSave(){try{localStorage.setItem('ptk_breakin',JSON.stringify({cyc:BI.cyc,plan:BI.plan,name:$('biName').value}));}catch(e){}}
function biSay(t,cls){const e=$('biCoach');e.textContent=t;e.className='state'+(cls?' '+cls:'');}
function biBeep(n,f){
  if(!$('biSnd').checked)return;
  try{if(!BI.audio)BI.audio=new (window.AudioContext||window.webkitAudioContext)();const a=BI.audio;
    for(let i=0;i<n;i++){const o=a.createOscillator(),g=a.createGain();o.frequency.value=f||880;o.connect(g);g.connect(a.destination);
      const t=a.currentTime+i*0.25;g.gain.setValueAtTime(0.0001,t);g.gain.exponentialRampToValueAtTime(0.3,t+0.02);g.gain.exponentialRampToValueAtTime(0.0001,t+0.18);o.start(t);o.stop(t+0.2);}}catch(e){}
  try{navigator.vibrate&&navigator.vibrate(n>1?[200,100,200]:200);}catch(e){}
}
// Settled rpm corrected to the session's first voltage (rpm rises about in step with volts)
function biVref(){const k=BI.cyc.find(c=>isFinite(c.v)&&c.v>0.3);return k?k.v:NaN;}
function biR(k){const vr=biVref();return isFinite(vr)&&isFinite(k.v)&&k.v>0.3?k.rpm*vr/k.v:k.rpm;}
const biUse=k=>!k.skip&&k.rpm>0;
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
    const c=BI.cyc.filter(k=>k.dir===d&&biUse(k));if(!c.length)continue;
    const x=c.map(k=>k.tCum/60),y=c.map(k=>biR(k));
    const f=biFitSat(x,y),last3=c.slice(-4);
    let recent=NaN;if(last3.length>=4)recent=100*(last3[3].rpm-last3[0].rpm)/last3[0].rpm;
    let prog=NaN,eta=NaN,pred=NaN;
    if(f&&f.A>0){prog=1-Math.exp(-x[x.length-1]/f.tau);eta=Math.max(0,f.tau*Math.log(20)-x[x.length-1]);pred=f.R;}
    out[d]={c,x,y,f,recent,prog,eta,pred,gain:100*(y[y.length-1]-y[0])/y[0]};
  }
  BI.model=out;return out;
}
function biUpdateUI(){
  biShowFz();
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
  all.forEach((k,i)=>{if(!(k.dir in first)&&!k.skip)first[k.dir]=biR(k);const tr=document.createElement('tr');
    tr.innerHTML='<td>'+(i+1)+'</td><td>'+k.dir+'</td><td>'+Math.round(k.run)+'</td><td>'+fmt(k.v,2)+'</td><td>'+Math.round(k.rpm)+(k.skip?'*':'')+'</td><td>'+(100*(biR(k)-first[k.dir])/first[k.dir]).toFixed(2)+'</td><td>'+fmt(k.heat,2)+'</td><td>'+fmt(k.fric,4)+'</td><td>'+fmt(k.wob,3)+'</td><td>'+(k.cool!=null?Math.round(k.cool):'')+'</td><td style="text-align:left">'+esc(k.note||'')+'</td>';tb.appendChild(tr);});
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
// ---- Fuzzy coach ----
// Each reading is turned into a degree from 0 (not at all) to 1 (fully), rules combine the
// degrees, and the answers are blended, so there are no sudden jumps at a cut-off.
// The user's run and rest times are the starting point; the coach moves away from them
// a bit at a time, within limits. The heat alarm stays a hard limit on top of this.
const ramp=(v,a,b)=>Math.max(0,Math.min(1,(v-a)/(b-a)));
const biBase=()=>({run:clampN($('biRun').value,10,900,60),cool:clampN($('biCool').value,0,1800,120)});
const biSmart=()=>$('biFz').checked;
function biPlan(){const b=biBase();return biSmart()&&BI.plan?BI.plan:b;}
function biFeatures(){
  const k=BI.cyc[BI.cyc.length-1],same=BI.cyc.filter(c=>c.dir===k.dir&&biUse(c)),p=same.slice(0,-1),last=p[p.length-1],before=BI.cyc[BI.cyc.length-2];
  const lim=Math.max(0.2,+$('biHeat').value||1.5),f={n:same.length,heat:isFinite(k.heat)?-k.heat/lim:0,gain:NaN,rec:1,fric:NaN,wob:NaN,cut:false};
  const g=same.slice(-4);
  if(g.length>=3){const l=linreg(g.map((c,i)=>i),g.map(c=>biR(c)));f.gain=100*l.m/biR(g[0]);}          // % rpm per cycle
  else if(g.length===2)f.gain=100*(biR(g[1])-biR(g[0]))/biR(g[0]);
  if(last&&isFinite(last.rs)&&isFinite(last.re)&&isFinite(k.rs)){                                     // did the last rest bring the rpm back?
    const sag=last.rs-last.re;if(sag>0.003*last.rs)f.rec=Math.max(0,Math.min(1,(k.rs-last.re)/sag));
  }
  // RPM gained from wearing in hides RPM lost to heat, so take the wear-in rate (start of run to
  // start of run, both rested) back out of the slope seen during the run
  if(last&&isFinite(last.rs)&&isFinite(k.rs)&&isFinite(k.heat)&&last.run>0){
    // wear-in rate now, from the fitted bedding-in curve (steadier than two single readings)
    const md=BI.model[k.dir],ft=md&&md.f;let wear=0;
    if(ft&&ft.A>0&&ft.r2>0.5){const xm=k.tCum/60-k.run/120;wear=100*(ft.A/ft.tau)*Math.exp(-xm/ft.tau)/ft.R;}
    f.heat=(Math.min(wear,8)-k.heat)/lim;
  }
  f.heat=Math.min(f.heat,f.heat*lim*k.run/60/1.2);   // a loss well under 1% over the run is nothing to worry about
  f.cut=!!(before&&before.cool!=null&&before.pc>0&&before.cool<0.8*before.pc);
  const base=q=>{const v=p.slice(-4).map(c=>c[q]).filter(x=>isFinite(x)&&x>0);return v.length>=2?median(v):NaN;};
  const bf=base('fric'),bw=base('wob');
  if(isFinite(bf)&&isFinite(k.fric))f.fric=100*(k.fric-bf)/bf;
  if(isFinite(bw)&&isFinite(k.wob))f.wob=k.wob/bw;
  return f;
}
function biFuzzy(f,thr){
  const g=isFinite(f.gain)?f.gain:null,min=Math.min,max=Math.max;
  const known=g===null?0:1,gainHi=known*ramp(g,thr,4*thr),gainLo=known-gainHi,falling=g===null||f.n<4?0:ramp(-g,2*thr,6*thr);
  const cold=1-ramp(f.heat,0.15,0.5),hot=ramp(f.heat,0.5,1),warm=max(0,1-cold-hot);
  const tired=(1-ramp(f.rec,0.6,0.95))*(f.cut?0.3:1);
  const fr=isFinite(f.fric)?f.fric:0,wb=isFinite(f.wob)?f.wob:1;
  const jump=ramp(fr,15,35),rough=ramp(wb,2,4);
  const fault=max(jump,rough,min(ramp(fr,10,25),ramp(wb,1.4,2.2)),min(falling,ramp(fr,8,20)),falling*0.7);
  // [strength, run x, rest x, reason]
  const rules=[
    [min(1-known,1-hot),1,1,'Still learning this motor'],
    [min(gainHi,cold),1.15,0.85,'RPM still climbing and the motor stays cool'],
    [min(gainHi,warm),0.9,1.15,'RPM still climbing but it is warming up'],
    [min(gainLo,cold),1,1,'Gains are getting small, motor is cool'],
    [min(gainLo,warm),0.75,1.3,'Small gains and it is warming up'],
    [hot,0.6,1.7,'RPM sagged a lot during the run: getting hot'],
    [tired,0.85,1.6,'RPM had not recovered after the last rest'],
    [fault,0.5,1.8,'Something changed in the motor']];
  let w=0,a=0,b=0;for(const r of rules){w+=r[0];a+=r[0]*r[1];b+=r[0]*r[2];}
  const why=rules.filter(r=>r[0]>=0.25).sort((x,y)=>y[0]-x[0]).slice(0,2).map(r=>r[3]);
  let warn='';
  if(fault>=0.6)warn=jump>=0.6||fr>20?'Friction jumped '+Math.round(fr)+'%. Check the oil, the shaft and that nothing is rubbing.':
    rough>=0.6||wb>1.4&&falling<0.6?'The speed is '+wb.toFixed(1)+' times rougher than before. Check the brushes, the leads and the sensor mark.':
    'RPM is falling from run to run. Check the voltage is steady, then the motor.';
  return{calm:min(gainLo,cold,1-tired,1-fault),run:w?a/w:1,cool:w?b/w:1,fault,why,warn};
}
// How sure (0 to 1) that the motor is finished: levelled off in every direction, and healthy
function biSure(m,thr,fault){
  const need=$('biAlt').checked&&BI.cyc.length>1?['FWD','REV']:Object.keys(m);if(!need.length||BI.cyc.length<4)return 0;
  let s=1;
  for(const d of need){const md=m[d];if(!md)return 0;
    const c=md.recent,flat=isFinite(c)?Math.min(1-ramp(c,0.8*thr,2.5*thr),1-ramp(-c,2*thr,6*thr)):0;
    const near=isFinite(md.prog)&&md.f&&isFinite(c)?Math.min(ramp(md.prog,0.85,0.97),ramp(md.f.r2,0.6,0.9),1-ramp(-c,2*thr,6*thr)):0;
    s=Math.min(s,Math.max(flat,near));}
  return Math.min(s,1-fault);
}
function biThink(){                       // after every cycle
  if(!biSmart()){BI.fz=null;return;}
  if(BI.cyc[BI.cyc.length-1].skip&&BI.fz)return;          // a short run teaches nothing: keep the plan
  const b=biBase(),cur=BI.plan||b,thr=Math.max(0.02,+$('biDone').value||0.3),k=BI.cyc[BI.cyc.length-1];
  biModel();const z=biFuzzy(biFeatures(),thr/3);
  const pull=0.3*z.calm,runNow=cur.run+(b.run-cur.run)*pull,coolNow=cur.cool+(b.cool-cur.cool)*pull;   // calm: drift back to the user's times
  BI.plan={run:Math.round(clampN(runNow*z.run,Math.min(b.run,Math.max(20,0.5*b.run)),1.5*b.run,b.run)),
           cool:Math.round(clampN(Math.max(coolNow,20)*z.cool,0.6*b.cool,Math.max(120,4*b.cool),b.cool))};
  z.sure=biSure(biModel(),thr,z.fault);if(z.sure>=0.75)z.why=['RPM has levelled off and nothing looks wrong'];BI.fz=z;
  const vr=biVref();
  if(!z.warn&&isFinite(vr)&&isFinite(k.v)&&k.v<0.95*vr)z.warn='Supply dropped from '+vr.toFixed(2)+' V to '+k.v.toFixed(2)+' V. Charge or swap the battery: RPM is corrected, but a steady supply is best.';
  if(z.warn)k.note=(k.note?k.note+' · ':'')+z.warn;
}
function biShowFz(){
  const p=biPlan(),z=BI.fz,k=BI.cyc[BI.cyc.length-1];
  $('biNext').textContent=Math.round(p.run)+' / '+Math.round(p.cool);
  $('biConf').textContent=z?Math.round(100*z.sure)+'%':'—';
  {const vr=biVref(),vn=window.boardV;$('biV').textContent=isFinite(vr)?vr.toFixed(2)+' → '+(isFinite(vn)?vn.toFixed(2):'—'):isFinite(vn)?vn.toFixed(2)+' V':'—';}
  $('biWob').textContent=k&&isFinite(k.wob)?'±'+k.wob.toFixed(3)+'%':'—';
  const e=$('biWhy');e.textContent=z?(z.warn?'CHECK: '+z.warn+' ':'')+'Why: '+z.why.join('. ')+'.':'';e.style.color=z&&z.warn?'var(--wa)':'';
}
['biRun','biCool','biFz'].forEach(id=>$(id).addEventListener('change',()=>{BI.plan=null;BI.fz=null;biShowFz();}));
// Turn-to-turn speed wobble in %, from the latest pulses
function biWobble(){
  const p=cfg.ppr|0||1,m=Math.min(eCnt-2*p-1,ERING-2*p-2,400),d=[];if(m<30)return NaN;
  for(let i=1;i<m;i+=p){const a=ering[(eCnt-i)&EM],b=ering[(eCnt-i-p)&EM],c=ering[(eCnt-i-2*p)&EM],t=a-b,u=b-c;if(t>0&&u>0&&t<STOP_S&&u<STOP_S)d.push(Math.abs(t-u)/((t+u)/2));}
  return d.length>=15?median(d)*100*1.05:NaN;     // median difference to 1 sigma of one turn
}

function biDoneCheck(){
  if(biSmart())return BI.fz&&BI.fz.sure>=0.75?'Break-in COMPLETE — rpm has levelled off ('+Math.round(100*BI.fz.sure)+'% sure). Stop now to save the brushes.':null;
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
      if(BI.st==='cool'&&BI.cyc.length&&BI.cool0!==null){const k=BI.cyc[BI.cyc.length-1];k.cool=(now-BI.cool0);k.pc=biPlan().cool;if(k.cool<0.8*k.pc&&!/started early/.test(k.note||''))k.note=(k.note?k.note+' · ':'')+'next run started early';}
      BI.cur={t0:now,wob:[],vs:[],bad:0,gates:[],dir:biDir(),coast:[],peak:0,warned:false,offSaid:false};BI.st='run';biBeep(1,660);
    } else if(BI.st==='cool'){
      const left=BI.cool0===null?0:Math.ceil(biPlan().cool-(now-BI.cool0));
      if(left>0)biSay((BI.fz&&BI.fz.warn?'CHECK THE MOTOR. '+BI.fz.warn+' ':'')+'Cooling… '+left+' s. Next: '+biDir()+($('biAlt').checked?' (swap the motor leads)':''),BI.fz&&BI.fz.warn?'armed':'');
      else{biSay('Ready — switch ON for run '+(BI.cyc.length+1)+' ('+biDir()+')','armed');if(now-BI.beepT>15){biBeep(2,990);BI.beepT=now;}}
    }
    return;
  }
  if(BI.st==='run'){
    const c=BI.cur,el=now-c.t0,runS=biPlan().run;
    if(rpm>c.peak)c.peak=rpm;
    if(c.peak>2000&&rpm<0.9*(c.gates.length?c.gates[c.gates.length-1][1]:c.peak)){BI.st='coast';c.tOff=now;c.coast=[];return;}
    if(el>=runS){biSay('Switch OFF now — run '+(BI.cyc.length+1)+' done','rec');if(!c.offSaid||now-BI.beepT>5){biBeep(3,880);BI.beepT=now;c.offSaid=true;}}
    else if(!c.warned)biSay('Running '+c.dir+' · '+Math.round(runS-el)+' s left'+(el<15?' (settling)':''),'rec');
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
  if(el>4&&rpm>0){c.gates.push([el,rpm]);const w=biWobble();if(isFinite(w))c.wob.push(w);}
  // heat watch: slope over the last 10 gates
  if(isFinite(window.boardV)&&el>2)c.vs.push(window.boardV);
  // heat watch: ignore the first 15 s, look at 30 s, and only alarm after 5 bad seconds in a row
  const hg=c.gates.filter(v=>v[0]>=15);
  if(hg.length>=20){
    const g=hg.slice(-30),r=linreg(g.map(v=>v[0]),g.map(v=>v[1]));
    const pm=r.m*60/g[g.length-1][1]*100; c.heatNow=pm;
    c.bad=pm<-+$('biHeat').value?c.bad+1:0;
    if(c.bad>=5&&!c.warned){c.warned=true;biSay('HOT — rpm falling '+pm.toFixed(1)+'%/min. Switch OFF and cool','rec');biBeep(4,520);c.note='heat alarm';}
  }
}
function biFinishCycle(now){
  const c=BI.cur;BI.cur=null;
  const g=c.gates,run=(c.tOff||now)-c.t0;
  // settled rpm: median of the last 60% of gates
  const tail=g.slice(Math.floor(g.length*0.4)).map(v=>v[1]);
  const rpm=tail.length?median(tail):NaN;
  let heat=NaN;{const hg=g.filter(v=>v[0]>=15);if(hg.length>=8){const r=linreg(hg.map(v=>v[0]),hg.map(v=>v[1]));heat=r.m*60/rpm*100;}}
  // friction from coast: decel between 70% and 30% of settled speed
  let fric=NaN;const pts=c.coast.filter(p=>p[1]<0.7*rpm&&p[1]>0.3*rpm);
  if(pts.length>=8){const r=linreg(pts.map(p=>p[0]),pts.map(p=>p[1]*TAU/60));if(r&&r.m<0)fric=-r.m*cfg.I*1000;}
  if(!isFinite(rpm)||run<8){biSay('Run too short to learn from — run at least 20 s','armed');BI.st='cool';BI.cool0=now;return;}
  const skip=run<20;
  // friction must look like the others: drop wild coast-downs (cut short or bumped)
  {const fv=BI.cyc.filter(k=>isFinite(k.fric)&&k.fric>0).slice(-6).map(k=>k.fric);
   if(isFinite(fric)&&(fric<=0||fv.length>=2&&(fric<0.5*median(fv)||fric>2*median(fv)))){fric=NaN;c.note=(c.note?c.note+' · ':'')+'friction reading ignored (coast-down looked wrong)';}}
  const vAvg=c.vs.length>=3?median(c.vs):NaN;
  if(skip)c.note=(c.note?c.note+' · ':'')+'short run, not used for learning';
  const avg=a=>a.length?a.reduce((x,y)=>x+y[1],0)/a.length:NaN,settled=g.filter(v=>v[0]<=run-1);
  BI.cyc.push({dir:c.dir,run,rpm,heat,fric,rs:avg(settled.filter(v=>v[0]>=15).slice(0,3)),re:avg(settled.slice(-3)),wob:c.wob.length?median(c.wob):NaN,tCum:BI.cyc.filter(k=>k.dir===c.dir).reduce((a,k)=>a+k.run,0)+run,skip,v:vAvg,cool:null,note:c.note||'',time:new Date().toISOString()});
  biThink();biSave();biUpdateUI();
  if(skip)biSay('Short run ('+Math.round(run)+' s), not used. Next time run at least 20 s.','armed');
  if(BI.fz&&BI.fz.warn)biBeep(4,520);
  const done=biDoneCheck();
  if(done){biSay(done,'rec');biBeep(5,1200);BI.st='off';return;}
  BI.st='cool';BI.cool0=now;
}
$('biStart').onclick=()=>{
  try{if(!BI.audio)BI.audio=new (window.AudioContext||window.webkitAudioContext)();BI.audio.resume();}catch(e){}
  try{navigator.wakeLock&&navigator.wakeLock.request('screen').catch(()=>{});}catch(e){}
  BI.st=BI.cyc.length?'cool':'wait';BI.cool0=null;
  biSay(BI.cyc.length?'Session resumed — switch ON for run '+(BI.cyc.length+1)+' ('+biDir()+')':'Switch the motor ON ('+biDir()+') to start run 1','armed');
};
$('biEnd').onclick=()=>{BI.st='off';BI.cur=null;biSay('Session paused. Press Start to continue.','');};
$('biReset').onclick=()=>{if(!confirm('Clear this break-in session?'))return;BI.cyc=[];BI.plan=null;BI.fz=null;BI.st='off';BI.cur=null;biSave();biUpdateUI();biSay('Not started','');
  ['biProg','biEta','biGain','biPred','biFric','biFit'].forEach(id=>$(id).textContent='—');plot($('cBi'),{series:[],xMin:0,xMax:1,yMin:0,yMax:1});};
$('biCsv').onclick=()=>{if(!BI.cyc.length){toast('No cycles yet');return;}
  const out=['motor,voltage,cycle,dir,time,run_s,volts,settled_rpm,rpm_at_start_volts,used,heat_pct_per_min,friction_mNm,wobble_pct,cool_s,note'];
  BI.cyc.forEach((k,i)=>out.push(['\x22'+$('biName').value.replace(/\x22/g,'\x22\x22')+'\x22','\x22'+$('biVolt').value.replace(/\x22/g,'\x22\x22')+'\x22',i+1,k.dir,k.time,k.run.toFixed(1),fmt(k.v,3),k.rpm.toFixed(1),biR(k).toFixed(1),k.skip?0:1,fmt(k.heat,3),fmt(k.fric,5),fmt(k.wob,4),k.cool!=null?k.cool.toFixed(0):'','\x22'+k.note+'\x22'].join(',')));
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
  Serial.println("\nPeople's Toolkit Mega v2.2");

  fsOk = LittleFS.begin(true);
  if (!fsOk) Serial.println("LittleFS mount failed - RPM log unavailable (pick a partition scheme with storage)");

  // Pulse inputs, serviced from IRAM so flash writes and WiFi can't delay them
  gpio_install_isr_service(ESP_INTR_FLAG_IRAM);
  setupInput(CH_TCRT, (gpio_num_t)TCRT_PIN, TCRT_EDGE);

  inaBegin();
  loadWifi();
  if (prefs.getInt("sens", SENS_TCRT) == SENS_QRE && !applySensor(SENS_QRE, true)) applySensor(SENS_TCRT, true);
  WiFi.setHostname("peoplestoolkit-race");
  WiFi.mode(WIFI_STA);
  if (wifiSsid.length()) {
    WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
    for (int i = 0; i < 30 && WiFi.status() != WL_CONNECTED; i++) delay(500);   // wait up to 15 s
  }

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
  static const char* wanted[] = {"X-Update-Pass"};
  server.collectHeaders(wanted, 1);
  server.on("/ver", handleVer);
  server.on("/update", HTTP_POST, handleUpdateEnd, handleUpdateData);
  server.on("/senstype", handleSensorType);
  server.on("/cfg", []() {                    // tells the page if the board is on your WiFi (1) or its own network (0)
    server.send(200, "text/plain", online ? "1" : "0");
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
  checkTrial();
}

void loop() {
  server.handleClient();
  acceptClients();
  serviceChatter();
  inaPoll();

  uint32_t ms = millis();
  if (otaTrial && ms - otaTrialAt > 15000) {             // a new program has run fine for a while: keep it
    esp_ota_mark_app_valid_cancel_rollback();
    otaTrial = false;
    Serial.println("Update confirmed");
  }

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
                     "data: {\"hz\":%.2f,\"n\":%lu,\"on\":%d,\"t\":%lu,\"w\":%lu,\"s\":%d,\"b\":%d,\"l\":%d,\"v\":%.3f,\"p\":[",
                     hzNow, (unsigned long)nNow, sensorOn ? 1 : 0, (unsigned long)ms,
                     (unsigned long)trips, (int)sensorType, (int)qreBlack, (int)qreWhite, volts);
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
