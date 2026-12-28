/*
  People's Toolkit Mega  v6.0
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

  Libraries: none to install. Everything used comes with the ESP32 board package.

  Arduino IDE settings (tested)
    Board            : Fri3d Badge 2024 (ESP32-S3-WROOM-1)
                       other boards: ESP32S3 Dev Module
    USB CDC On Boot  : Enabled
    Flash Mode       : QIO 80MHz      Flash Size: 16MB      PSRAM: OPI PSRAM
    Partition Scheme : Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS)
                       (any scheme with SPIFFS works; it holds the RPM log)

  Use
    1. Set WIFI_SSID and WIFI_PASS below (2.4 GHz WiFi or a phone hotspot).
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

  Five tabs
    Autopilot    : break-in sessions that run on this board. Your charger powers
                   the motor (made for the SkyRC NC2500 Pro and the G-Force Record
                   Buster, any steady 0.5 to 6 V supply works). The page tells you
                   what to set, the board notices when the motor starts, flips,
                   settles, stalls and stops, and says when it has nothing more to
                   gain. The phone can sleep. A power cut loses 2 minutes at most.
                   Also: Motor DNA, X-ray, A/B proof, recipe brain, QR passport.
    Speed tester : tyre speed, gearing, car torque test
    Motor RPM    : motor rpm meter and the flash log that survives WiFi dropouts
    Motor lab    : motor torque test from the armature inertia, washer
                   calibration, break-in coach, run history, saved settings
    Garage       : a profile for every motor, rankings, race check, shop mode

  Power the board from its own USB supply or a power bank. Do NOT join the
  charger's motor leads to the board GND: the motor needs no wire to the board.

  Open web API: http://<address>/api lists everything the board can tell or do,
  so anyone can build an app, a display or a new tool on top of it.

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
#include <Update.h>
#include "esp_ota_ops.h"
#include "esp_adc/adc_continuous.h"

// ===================== USER SETTINGS =====================
const char* WIFI_SSID = "";             // your 2.4 GHz WiFi or phone hotspot name
const char* WIFI_PASS = "";             // its password

const char* AP_SSID = "PEOPLES-TOOLKIT-RACE";   // fallback network made by the board
const char* AP_PASS = "toolkit123";      // 8+ characters

// Password for updating the board over WiFi (asked for on the page)
const char* UPDATE_PASS = "toolkit123";   // CHANGE THIS before using Update over WiFi

#define TCRT_PIN   5                     // TCRT5000 DO
#define TCRT_EDGE  GPIO_INTR_NEGEDGE     // DO goes LOW over white. Use GPIO_INTR_POSEDGE if yours is inverted.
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

// Autopilot (break-in sessions that run on the board). Kept above the first function too.
#define AP_STEPS   12                    // steps in one program
#define AP_SEGS    720                   // runs remembered per session
#define AP_TRACE   2400                  // points in the session chart
#define AP_CYC     100
#define AP_SPIN    160                   // turns kept while a motor spins up
struct ApStep { float v, lim; char dir; uint16_t run, rest; };      // charger volts, amp limit, F/R/A, seconds
struct ApSeg {                           // one run of the motor, from start to stop (or to a direction change)
  uint32_t t0;                           // seconds since the session began
  uint32_t revs;
  float dur, rpm, peak;                  // seconds, settled rpm, highest 1 s average
  float drift;                           // % change of rpm per minute while running
  float jit;                             // turn-to-turn unevenness, %
  float tau, ramp;                       // spin-up time constant (s), and its shape: 1.8 = free, 0.7 = held back by the amp limit
  float coast;                           // seconds to coast from 80% to 40% of full speed (0 = not seen)
  uint8_t step, cyc, odd, flags;         // odd = which way round in Auto (0 or 1)
};
struct ApState {                         // everything that must survive a power cut
  uint32_t magic, id, epoch;
  char name[40], motor[40];
  float ppr, target, plateau;            // target rpm, "gain has stopped" limit in %
  uint32_t revCap;
  uint8_t nStep, maxCyc, st, step, cyc, reason, holdAlarm, spare;
  ApStep steps[AP_STEPS];
  float cycRpm[AP_CYC];
  uint32_t runMs, sessMs, revs, revA, revB;
  uint16_t nSeg, nTr, stride, spare2;
  ApSeg seg[AP_SEGS];
  uint16_t trR[AP_TRACE];
  uint8_t  trJ[AP_TRACE];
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
float volts = -1;                        // supply volts: not used (INA219 removed)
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
// ===== AUTOPILOT ENGINE =====
// Runs a whole break-in session on the board itself, 100 times a second, in its own
// task. The phone only shows it: it can sleep, lock, or leave and come back.
// The charger (SkyRC NC2500 Pro, G-Force Record Buster or any steady supply) powers the
// motor. This code can't switch the charger, so it watches the shaft instead: it knows
// when the motor starts, flips direction, settles, coasts, stalls and stops.
enum { AP_OFF = 0, AP_SET, AP_RUN, AP_STOPME, AP_REST, AP_DONE, AP_HOLD };
enum { APR_NONE = 0, APR_TARGET, APR_PLATEAU, APR_CYCLES, APR_REVS, APR_USER };
#define AP_MAGIC 0x50544B35UL            // "PTK5"
static ApState* ap = NULL;
static bool apDirty = false, apUrgent = false;
static uint32_t apRestMs = 0, apSpunMs = 0, apIdleMs = 0, apLastMs = 0;
// live motion tracking
static struct {
  bool have;
  uint32_t last, med, per[5];
  int nPer, rej;
  uint32_t glitch;
  int revPulse;
  uint32_t revStart, lastRevUs, prevRev;
  int m;                                 // 0 stopped, 1 running, 2 slowing down
  uint32_t segUs, segRevs;
  int spinN; uint32_t spUs; float spMin;
  float spT[AP_SPIN], spR[AP_SPIN];      // spin-up: time (s) and rpm of each turn
  bool spinDone;
  float tau, ramp;
  float bin[64];                         // one-second averages, newest last (ring)
  int nBin;
  uint32_t binUs, binRevs, binSum;
  double jSum; uint32_t jN;              // whole run
  double jSec; uint32_t jSecN;           // this second
  float plate, peak, rpm, jitNow, minR;
  uint32_t t80, t40, fallUs;
  float coast;
  int odd;
} am;
static uint32_t apTrRevs = 0, apTrMs = 0;
static double apTrJ = 0; static uint32_t apTrJn = 0;

static float apBinAvg(int back, int n) {  // mean of n one-second bins, ending `back` bins ago
  float s = 0; int k = 0;
  for (int i = am.nBin - 1 - back; i >= 0 && k < n && i > am.nBin - 64; i--) { s += am.bin[i & 63]; k++; }
  return k ? s / k : 0;
}
// Spin-up: how long from 25% to 63% to 90% of full speed. No need to know when power came on.
static void apSpin() {
  am.spinDone = true;
  float f = am.plate;
  if (f < 300 || am.spinN < 4) return;
  for (int i = 0; i < am.spinN && am.spR[i] < 0.97f * f; i++)
    if (i && am.spR[i] < 0.93f * am.spR[i - 1]) return;          // a real spin-up only rises
  float lv[3] = {0.25f * f, 0.632f * f, 0.90f * f}, at[3] = {-1, -1, -1};
  for (int k = 0; k < 3; k++)
    for (int i = 1; i < am.spinN; i++)
      if (am.spR[i - 1] < lv[k] && am.spR[i] >= lv[k]) {
        if (am.spR[i] > 1.12f * f) return;
        at[k] = am.spT[i - 1] + (am.spT[i] - am.spT[i - 1]) * (lv[k] - am.spR[i - 1]) / (am.spR[i] - am.spR[i - 1]);
        break;
      }
  if (at[1] < 0 || at[2] < 0) return;
  if (at[0] >= 0 && at[1] > at[0]) {
    am.tau = (at[1] - at[0]) / 0.7123f;
    am.ramp = (at[2] - at[1]) / (at[1] - at[0]);
  } else am.tau = (at[2] - at[1]) / 1.3029f;
  if (!(am.tau > 0.012f && am.tau < 3) || (am.ramp != 0 && !(am.ramp > 0.3f && am.ramp < 6))) am.tau = am.ramp = 0;   // spoiled by a stray pulse
}
static bool apActive() { return ap && ap->id && (ap->st == AP_RUN || ap->st == AP_STOPME); }
static void apSegStart(uint32_t us) {
  am.m = 1; am.segUs = am.spinN ? am.spUs : us; am.segRevs = am.spinN; am.spinDone = false;
  if (apActive()) { ap->revs += am.spinN; if (am.odd) ap->revB += am.spinN; else ap->revA += am.spinN; }
  am.tau = am.ramp = am.coast = 0; am.nBin = 0; am.binUs = us; am.binRevs = am.binSum = 0;
  am.jSum = 0; am.jN = 0; am.jSec = 0; am.jSecN = 0; am.plate = am.peak = 0; am.t80 = am.t40 = 0; am.prevRev = 0;
}
static void apSegEnd(uint32_t us, bool flip) {
  float dur = (uint32_t)((am.fallUs ? am.fallUs : us) - am.segUs) / 1e6f;
  if (apActive() && dur >= 1.5f && am.nBin >= 1) {
    if (ap->nSeg >= AP_SEGS) {           // full: keep every first and last part, thin the middle
      int w = 0;
      for (int i = 0; i < ap->nSeg; i++)
        if (i < 40 || i >= ap->nSeg - 80 || ((i >> 1) & 1)) ap->seg[w++] = ap->seg[i];   // in pairs, so both directions stay
      ap->nSeg = w;
    }
    ApSeg& s = ap->seg[ap->nSeg];
    memset(&s, 0, sizeof(s));
    int skip = am.nBin > 2 ? 1 : 0;      // the newest second may already hold the slow-down
    float early = 0; int n = 0;
    s.rpm = apBinAvg(skip, am.nBin > 8 ? 5 : 2);
    if (am.nBin >= 25) {
      for (int i = 5; i < 10; i++) if (i > am.nBin - 64) { early += am.bin[i & 63]; n++; }
      if (n == 0) { for (int i = am.nBin - 60; i < am.nBin - 55; i++) { early += am.bin[i & 63]; n++; } }
      early /= n;
      float mins = (am.nBin - 1 - (am.nBin > 64 ? am.nBin - 58 : 8)) / 60.0f;
      if (early > 0 && mins > 0) s.drift = (s.rpm / early - 1) * 100 / mins;
    }
    s.dur = dur; s.peak = am.peak; s.revs = am.segRevs;
    s.t0 = ap->sessMs / 1000 > (uint32_t)dur ? ap->sessMs / 1000 - (uint32_t)dur : 0;
    s.jit = am.jN > 10 ? 100 * sqrt(am.jSum / am.jN / 2) : 0;
    s.tau = am.tau; s.ramp = am.ramp; s.coast = flip ? 0 : am.coast;
    s.step = ap->step; s.cyc = ap->cyc; s.odd = am.odd; s.flags = flip ? 1 : 0;
    ap->nSeg++;
    apDirty = true;
  }
  if (flip) am.odd ^= 1;
  am.m = 0; am.fallUs = 0;
}
// One full turn of the shaft
static void apRev(uint32_t us, uint32_t dt) {
  float rpm = 60e6f / dt;
  if (am.m != 1) {                       // still or slowing: the next spin-up is timed from the slowest turn
    if (rpm < am.spMin) { am.spMin = rpm; am.spinN = 0; am.spUs = us - dt; }
    if (am.spinN < AP_SPIN) { am.spT[am.spinN] = (uint32_t)(us - dt / 2 - am.spUs) / 1e6f; am.spR[am.spinN++] = rpm; }
    if (am.m == 0) return;
  }
  am.segRevs++;
  if (apActive()) { ap->revs++; if (am.odd) ap->revB++; else ap->revA++; }
  if (am.m == 1 && !am.spinDone && am.spinN < AP_SPIN) {
    am.spT[am.spinN] = (uint32_t)(us - dt / 2 - am.spUs) / 1e6f;
    am.spR[am.spinN++] = rpm;
  }
  float ref = am.med * (ap && ap->ppr >= 1 ? ap->ppr : 1);       // a turn spoiled by a stray or missed line is left out
  if (am.nPer < 5 || (dt > 0.85f * ref && dt < 1.15f * ref)) { am.binRevs++; am.binSum += dt; }
  if (am.prevRev && am.m == 1 && am.nBin >= 2) {     // successive difference: slow drift does not count
    double d = ((double)dt - am.prevRev) / dt; d *= d;
    if (d < 0.04) { am.jSum += d; am.jN++; am.jSec += d; am.jSecN++; apTrJ += d; apTrJn++; }
  }
  am.prevRev = dt;
  if (am.m == 2 && am.plate > 0) {
    if (!am.t80 && rpm < 0.8f * am.plate) am.t80 = us - dt / 2;
    if (!am.t40 && rpm < 0.4f * am.plate) { am.t40 = us - dt / 2; if (am.t80) am.coast = (uint32_t)(am.t40 - am.t80) / 1e6f; }
  }
}
// One pulse from the sensor
static void apPulse(uint32_t t) {
  if (!am.have) { am.have = true; am.last = am.revStart = t; am.nPer = am.revPulse = 0; am.med = 0; am.spMin = 1e9f; am.spUs = t; return; }
  uint32_t dt = t - am.last;
  int ppr = ap && ap->ppr >= 1 ? (int)(ap->ppr + 0.5f) : 1;
  if (dt > 600000) { am.last = am.revStart = t; am.nPer = am.revPulse = 0; am.med = 0; am.rej = 0; am.prevRev = 0; am.spinN = 0; am.spMin = 1e9f; am.spUs = t; return; }
  int k = 1;
  if (am.nPer >= 4 && am.med < 20000UL / ppr) {      // above 3000 rpm: judge each pulse by its neighbours
    if (dt < am.med * 45 / 100) {
      if (++am.rej < 12) { am.glitch++; return; }
      am.nPer = 0; am.med = 0;                       // really is that fast: start again
    } else if (dt > am.med * 180 / 100 && dt < am.med * 225 / 100 && am.m == 1 && am.spinDone) k = 2;   // one line missed
  }
  am.rej = 0;
  am.last = t;
  for (int i = 0; i < k; i++) {
    uint32_t p = dt / k;
    am.per[am.nPer % 5] = p; am.nPer++;
    if (++am.revPulse >= ppr) {
      uint32_t end = k == 2 && i == 0 ? t - p : t;
      apRev(end, end - am.revStart);
      am.revStart = end; am.revPulse = 0;
    }
  }
  int n = am.nPer < 5 ? am.nPer : 5;
  uint32_t a[5];
  for (int i = 0; i < n; i++) { uint32_t v = am.per[i]; int j = i; while (j > 0 && a[j - 1] > v) { a[j] = a[j - 1]; j--; } a[j] = v; }
  am.med = a[n / 2];
  am.lastRevUs = t;
}
static float apSettled(int step, int cyc) {          // run-weighted rpm of one step in one cycle
  float s = 0, w = 0;
  for (int i = 0; i < ap->nSeg; i++) if (ap->seg[i].step == step && ap->seg[i].cyc == cyc) {
    float k = ap->seg[i].dur < 60 ? ap->seg[i].dur : 60;
    if (ap->steps[step].dir == 'A') k = ap->nSeg - i <= 6 ? 1 : 0.0001f;      // Auto: the latest flips
    s += ap->seg[i].rpm * k; w += k;
  }
  return w > 0 ? s / w : 0;
}
static void apGo(uint8_t st) { ap->st = st; apUrgent = true; apIdleMs = apSpunMs = 0; if (st == AP_REST) apRestMs = 0; }
static void apFinish(uint8_t why) { ap->reason = why; apGo(AP_DONE); }
static bool apFlatAuto() {                           // Auto mode: compare the last 10 flips with the 10 before
  if (ap->plateau <= 0 || ap->nSeg < 24) return false;
  float a = 0, b = 0; int n = ap->nSeg;
  for (int i = n - 20; i < n; i++) {
    if (ap->seg[i].step != ap->step || ap->seg[i].cyc != ap->cyc) return false;
    if (i < n - 10) a += ap->seg[i].rpm; else b += ap->seg[i].rpm;
  }
  return a > 0 && (b / a - 1) * 100 < ap->plateau;
}
static void apStepDone() {
  bool last = ap->step + 1 >= ap->nStep;
  uint16_t rest = ap->steps[ap->step].rest;
  if (last) {
    float r = apSettled(ap->step, ap->cyc);
    ap->cycRpm[ap->cyc] = r;
    int c = ap->cyc;
    if (ap->reason) { apGo(AP_DONE); return; }
    if (ap->target > 0 && r >= ap->target) { apFinish(APR_TARGET); return; }
    if (ap->plateau > 0 && c >= 2 && ap->cycRpm[c - 2] > 0 && (r / ap->cycRpm[c - 2] - 1) * 100 < ap->plateau) { apFinish(APR_PLATEAU); return; }
    if (c + 1 >= ap->maxCyc) { apFinish(APR_CYCLES); return; }
    if (ap->revCap && ap->revs >= ap->revCap) { apFinish(APR_REVS); return; }
    ap->cyc++; ap->step = 0;
  } else ap->step++;
  ap->runMs = 0;
  am.odd = 0;
  apRestMs = 0;
  ap->spare2 = rest;                                 // length of the rest now starting
  apGo(rest ? AP_REST : AP_SET);
}
static void apTrace(uint32_t ms) {                   // session chart: thins itself out as the session grows
  if (ms - apTrMs < ap->stride * 1000UL) return;
  float el = (ms - apTrMs) / 1000.0f;
  float r = (ap->revs - apTrRevs) * 60.0f / el;
  if (am.m == 1 && am.nBin > 0) r = apBinAvg(0, ap->stride < 60 ? ap->stride : 60);     // steady running: the precise figure
  float j = apTrJn > 5 ? 100 * sqrt(apTrJ / apTrJn / 2) : 0;
  apTrMs = ms; apTrRevs = ap->revs; apTrJ = 0; apTrJn = 0;
  if (ap->nTr >= AP_TRACE) {
    for (int i = 0; i < AP_TRACE / 2; i++) {
      ap->trR[i] = ((uint32_t)ap->trR[2 * i] + ap->trR[2 * i + 1]) / 2;
      ap->trJ[i] = (ap->trJ[2 * i] + ap->trJ[2 * i + 1]) / 2;
    }
    ap->nTr = AP_TRACE / 2; ap->stride *= 2;
  }
  ap->trR[ap->nTr] = r > 65535 ? 65535 : (uint16_t)r;
  ap->trJ[ap->nTr++] = j > 12.7f ? 255 : (uint8_t)(j * 20);
}
// Every 10 ms, after the new pulses
static void apTick(uint32_t us, uint32_t ms) {
  if (!ap) return;
  uint32_t dms = ms - apLastMs;
  apLastMs = ms;
  if (dms > 5000) dms = 10;
  int ppr = ap->ppr >= 1 ? (int)(ap->ppr + 0.5f) : 1;
  // speed right now, falling away when the next pulse is overdue
  uint32_t since = (int32_t)(us - am.last) < 0 ? 0 : us - am.last;     // a pulse can be a hair newer than `us`
  float r = 0;
  if (am.have && am.med && since < 600000) {
    float p = am.med;
    if (since > 1.6f * p) p = since;
    r = 60e6f / (p * ppr);
  }
  am.rpm = r;
  if (am.m == 0) {
    if (r > 250 && am.nPer >= 3) { apSegStart(am.last - am.per[0] - am.per[1] - am.per[2]); am.minR = 1e9f; }
  } else {
    if (us - am.binUs >= 1000000 && am.binRevs >= 2) {
      float b = am.binRevs * 60e6f / am.binSum;
      am.jitNow = am.jSecN > 3 ? 100 * sqrt(am.jSec / am.jSecN / 2) : 0;
      if (am.m == 1) {
        am.bin[am.nBin & 63] = b; am.nBin++;
        if (b > am.peak && am.nBin > 1) am.peak = b;
        am.plate = am.nBin <= 2 ? b : am.plate + (b - am.plate) * 0.4f;
      }
      am.binUs = us; am.binRevs = am.binSum = 0; am.jSec = 0; am.jSecN = 0;
      if (!am.spinDone && am.nBin == 3) { am.plate = b; apSpin(); }
    }
    if (am.m == 1 && am.plate > 0 && am.nBin >= 1 && r < 0.75f * am.plate) {
      am.m = 2; am.fallUs = us; am.minR = r; am.t80 = am.t40 = 0; am.spinN = 0; am.spMin = 1e9f;
    } else if (am.m == 1 && am.plate == 0 && r == 0) apSegEnd(us, false);
    else if (am.m == 2) {
      if (r < am.minR) am.minR = r;
      if (r == 0) apSegEnd(us, false);
      else if (am.minR < 0.5f * am.plate && r > am.minR * 2 + 250 && r > 0.45f * am.plate) {       // speeding up again: Auto flipped direction
        apSegEnd(us, true); apSegStart(us); am.minR = 1e9f;
      } else if (us - am.fallUs > 4000000 && r > 250) { apSegEnd(us, false); am.spinN = 0; apSegStart(us); am.spinDone = true; }   // a lower voltage was set
      else if (r > 0.9f * am.plate) { am.m = 1; am.fallUs = 0; }           // only a wobble
    }
  }
  bool spin = am.m != 0;
  if (ap->id == 0 || ap->st == AP_OFF || ap->st == AP_DONE) return;
  ap->sessMs += dms;
  apTrace(ms);
  apIdleMs = spin ? 0 : apIdleMs + dms;
  apSpunMs = spin ? apSpunMs + dms : 0;
  const ApStep& s = ap->steps[ap->step];
  switch (ap->st) {
    case AP_SET:
      if (apSpunMs > 300) { ap->holdAlarm = 0; apGo(AP_RUN); }
      break;
    case AP_REST:
      apRestMs += dms;
      if (apSpunMs > 1500) apGo(AP_RUN);                                   // started early: fine
      else if (apRestMs >= ap->spare2 * 1000UL) apGo(AP_SET);
      break;
    case AP_RUN: {
      if (spin) ap->runMs += dms;
      static uint16_t seen = 0;
      if (s.dir == 'A' && ap->nSeg != seen) {
        seen = ap->nSeg;
        if (apFlatAuto()) {                                                  // this stage has given all it can
          if (ap->nStep == 1) ap->reason = APR_PLATEAU;
          apGo(AP_STOPME); break;
        }
      }
      if (ap->revCap && ap->revs >= ap->revCap) { ap->reason = APR_REVS; apGo(AP_STOPME); break; }
      if (!spin && apIdleMs > 4000) {
        if (ap->runMs >= s.run * 930UL) apStepDone();
        else { ap->holdAlarm = 1; apGo(AP_HOLD); }                         // stalled, tripped or switched off
      } else if (ap->runMs > s.run * 1000UL + 6000) apGo(AP_STOPME);
      break; }
    case AP_STOPME:
      if (!spin && apIdleMs > 2500) { if (ap->reason) { ap->cycRpm[ap->cyc] = apSettled(ap->step, ap->cyc); apGo(AP_DONE); } else apStepDone(); }
      break;
    case AP_HOLD:
      if (apSpunMs > 300) { ap->holdAlarm = 0; apGo(AP_RUN); }
      break;
  }
}
// "1.0,2.0,A,3600,300;3.0,2.0,F,60,300"  ->  steps
static int apParse(const char* t, ApStep* out) {
  int n = 0;
  while (*t && n < AP_STEPS) {
    char* e;
    float v = strtof(t, &e); if (e == t || *e != ',') return 0;
    t = e + 1; float l = strtof(t, &e); if (e == t || *e != ',') return 0;
    char d = e[1]; if ((d != 'F' && d != 'R' && d != 'A') || e[2] != ',') return 0;
    t = e + 3; long run = strtol(t, &e, 10); if (e == t || *e != ',') return 0;
    t = e + 1; long rest = strtol(t, &e, 10); if (e == t || (*e && *e != ';')) return 0;
    if (!(v >= 0.1f && v <= 9) || !(l >= 0.05f && l <= 10) || run < 5 || run > 36000 || rest < 0 || rest > 36000) return 0;
    out[n].v = v; out[n].lim = l; out[n].dir = d; out[n].run = run; out[n].rest = rest; n++;
    if (!*e) break;
    t = e + 1;
  }
  return n;
}
static bool apBegin(const char* name, const char* motor, const char* steps, float ppr, float target, float plateau, int cyc, uint32_t cap, uint32_t epoch, uint32_t id) {
  ApStep tmp[AP_STEPS];
  int n = apParse(steps, tmp);
  if (!ap || !n) return false;
  memset(ap, 0, sizeof(ApState));
  ap->magic = AP_MAGIC; ap->id = id ? id : 1; ap->epoch = epoch;
  strncpy(ap->name, name, sizeof(ap->name) - 1);
  strncpy(ap->motor, motor, sizeof(ap->motor) - 1);
  memcpy(ap->steps, tmp, sizeof(tmp));
  ap->nStep = n; ap->ppr = ppr >= 1 && ppr <= 64 ? ppr : 1;
  ap->target = target; ap->plateau = plateau; ap->revCap = cap;
  ap->maxCyc = cyc < 1 ? 1 : (cyc > 99 ? 99 : cyc);
  ap->stride = 1;
  apTrRevs = 0; apTrMs = apLastMs; apTrJ = 0; apTrJn = 0; am.odd = 0;
  apGo(AP_SET);
  return true;
}
static void apCtl(char c) {
  if (!ap || !ap->id) return;
  if (c == 'x') { if (ap->st != AP_DONE) { ap->cycRpm[ap->cyc] = apSettled(ap->step, ap->cyc); apFinish(APR_USER); } }     // finish now, keep the results
  else if (c == 'n' && ap->st != AP_DONE && ap->st != AP_OFF) {                                                           // next step / skip the rest
    if (ap->st == AP_REST) apGo(AP_SET); else apStepDone();
  } else if (c == 'c') { ap->id = 0; ap->st = AP_OFF; ap->nSeg = ap->nTr = 0; apUrgent = true; }
}
static uint32_t apRestLeft() { return ap->st == AP_REST && ap->spare2 * 1000UL > apRestMs ? (ap->spare2 * 1000UL - apRestMs) / 1000 : 0; }
static int apJson(char* b, size_t n) {
  if (!ap) return snprintf(b, n, "{\"api\":1,\"err\":\"no memory\"}");
  return snprintf(b, n,
    "{\"api\":1,\"id\":%lu,\"epoch\":%lu,\"st\":%d,\"step\":%d,\"cyc\":%d,\"steps\":%d,\"cycles\":%d,\"why\":%d,\"hold\":%d,"
    "\"runS\":%lu,\"stepS\":%u,\"restS\":%lu,\"sessS\":%lu,\"rpm\":%.0f,\"jit\":%.2f,\"m\":%d,\"odd\":%d,"
    "\"revs\":%lu,\"revA\":%lu,\"revB\":%lu,\"segs\":%d,\"tr\":%d,\"stride\":%d,\"glitch\":%lu,\"up\":%lu}",
    (unsigned long)ap->id, (unsigned long)ap->epoch, ap->st, ap->step, ap->cyc, ap->nStep, ap->maxCyc, ap->reason, ap->holdAlarm,
    (unsigned long)(ap->runMs / 1000), ap->steps[ap->step].run, (unsigned long)apRestLeft(), (unsigned long)(ap->sessMs / 1000),
    am.rpm, am.jitNow, am.m, am.odd, (unsigned long)ap->revs, (unsigned long)ap->revA, (unsigned long)ap->revB,
    ap->nSeg, ap->nTr, ap->stride, (unsigned long)am.glitch, (unsigned long)(apLastMs / 1000));
}
static int apSegJson(int i, char* b, size_t n) {
  const ApSeg& s = ap->seg[i];
  return snprintf(b, n, "[%lu,%.1f,%.0f,%.0f,%.2f,%.3f,%.4f,%.2f,%.3f,%lu,%d,%d,%d,%d]",
    (unsigned long)s.t0, s.dur, s.rpm, s.peak, s.drift, s.jit, s.tau, s.ramp, s.coast, (unsigned long)s.revs, s.step, s.cyc, s.odd, s.flags);
}
// ===== AUTOPILOT ENGINE END =====
// ---- Autopilot: task, saving, and the open web API ----
SemaphoreHandle_t apMux = NULL;
const char* apPath = "/ap5.bin";
void apTask(void*) {
  uint32_t tail = 0;
  TickType_t wake = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(10));
    xSemaphoreTake(apMux, portMAX_DELAY);
    for (;;) {                             // hand over the pulses that arrived since last time
      uint32_t t[32];
      int n = 0;
      portENTER_CRITICAL(&mux);
      uint32_t h = ch[CH_TCRT].head;
      if (h < tail) tail = 0;              // the sensor was restarted
      if (h - tail > RING_SIZE) tail = h - RING_SIZE;
      while (tail != h && n < 32) t[n++] = ch[CH_TCRT].ring[tail++ & RING_MASK];
      portEXIT_CRITICAL(&mux);
      for (int i = 0; i < n; i++) apPulse(t[i]);
      if (n < 32) break;
    }
    apTick((uint32_t)esp_timer_get_time(), millis());
    xSemaphoreGive(apMux);
  }
}
void apSetup() {
  ap = (ApState*)ps_malloc(sizeof(ApState));
  if (!ap) ap = (ApState*)malloc(sizeof(ApState));
  if (!ap) { Serial.println("Autopilot: not enough memory"); return; }
  bool ok = false;
  if (fsOk) {
    File f = LittleFS.open(apPath, FILE_READ);
    if (f) { ok = f.size() == sizeof(ApState) && f.read((uint8_t*)ap, sizeof(ApState)) == sizeof(ApState) && ap->magic == AP_MAGIC; f.close(); }
  }
  if (!ok) { memset(ap, 0, sizeof(ApState)); ap->magic = AP_MAGIC; ap->ppr = 1; ap->stride = 1; }
  if (ap->nSeg > AP_SEGS) ap->nSeg = 0;
  if (ap->nTr > AP_TRACE) ap->nTr = 0;
  if (ap->step >= AP_STEPS || ap->cyc >= AP_CYC) { ap->id = 0; ap->st = AP_OFF; ap->step = ap->cyc = 0; }
  if (ap->st == AP_RUN || ap->st == AP_STOPME) { ap->st = AP_HOLD; ap->holdAlarm = 2; }   // the power went off mid-run
  apTrRevs = ap->revs;
  apMux = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(apTask, "autopilot", 6144, NULL, 3, NULL, 1);
}
// Save when something important happened, and every 2 minutes during a session
void apSaveTick() {
  static uint32_t last = 0;
  if (!ap || !fsOk || logging) return;
  uint32_t ms = millis();
  if (!(apUrgent && ms - last > 3000) && !(apDirty && ms - last > 120000)) return;
  last = ms;
  uint8_t* copy = (uint8_t*)ps_malloc(sizeof(ApState));
  if (!copy) copy = (uint8_t*)malloc(sizeof(ApState));
  if (!copy) return;
  xSemaphoreTake(apMux, portMAX_DELAY);
  memcpy(copy, ap, sizeof(ApState));
  apUrgent = apDirty = false;
  xSemaphoreGive(apMux);
  File f = LittleFS.open("/ap5.tmp", FILE_WRITE);      // write a new file, then swap: a power cut can't spoil the old one
  if (f) {
    bool good = f.write(copy, sizeof(ApState)) == sizeof(ApState);
    f.close();
    if (good) LittleFS.rename("/ap5.tmp", apPath);
  }
  free(copy);
}
void apOpen() { server.sendHeader("Access-Control-Allow-Origin", "*"); server.sendHeader("Cache-Control", "no-store"); }
void handleAp() {
  static char b[900];
  if (apMux) xSemaphoreTake(apMux, portMAX_DELAY);
  apJson(b, sizeof(b));
  if (apMux) xSemaphoreGive(apMux);
  apOpen();
  server.send(200, "application/json", b);
}
void handleApProg() {                      // GET: the program now loaded. POST: load a new one and get ready
  if (!ap) { server.send(500, "text/plain", "no memory"); return; }
  if (server.method() == HTTP_POST) {
    xSemaphoreTake(apMux, portMAX_DELAY);
    bool ok = apBegin(server.arg("name").c_str(), server.arg("motor").c_str(), server.arg("steps").c_str(), server.arg("ppr").toFloat(),
                      server.arg("target").toFloat(), server.arg("plat").toFloat(), server.arg("cyc").toInt(),
                      (uint32_t)strtoul(server.arg("cap").c_str(), NULL, 10), (uint32_t)strtoul(server.arg("now").c_str(), NULL, 10), esp_random() | 1);
    xSemaphoreGive(apMux);
    server.send(ok ? 200 : 400, "text/plain", ok ? "ok" : "bad program");
    return;
  }
  String o;
  o.reserve(700);
  xSemaphoreTake(apMux, portMAX_DELAY);
  o = String(ap->name) + "\n" + ap->motor + "\n" + String(ap->target, 0) + "," + String(ap->plateau, 2) + "," + String(ap->maxCyc) + "," + String((unsigned long)ap->revCap) + "," + String(ap->ppr, 0) + "\n";
  for (int i = 0; i < ap->nStep; i++) {
    char t[64];
    const ApStep& s = ap->steps[i];
    snprintf(t, sizeof(t), "%s%.2f,%.2f,%c,%u,%u", i ? ";" : "", s.v, s.lim, s.dir, s.run, s.rest);
    o += t;
  }
  xSemaphoreGive(apMux);
  apOpen();
  server.send(200, "text/plain; charset=utf-8", o);
}
void handleApCtl() {
  if (ap && server.method() == HTTP_POST) {
    xSemaphoreTake(apMux, portMAX_DELAY);
    apCtl(server.arg("do").c_str()[0]);
    xSemaphoreGive(apMux);
  }
  handleAp();
}
void handleApSegs() {                      // every run of the session, from number `from`
  apOpen();
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  String o = "[";
  o.reserve(1600);
  bool first = true;
  int from = server.arg("from").toInt();
  if (from < 0) from = 0;
  for (int i = from; ap && i < ap->nSeg; i++) {
    char t[160];
    xSemaphoreTake(apMux, portMAX_DELAY);
    if (i < ap->nSeg) apSegJson(i, t, sizeof(t)); else t[0] = 0;
    xSemaphoreGive(apMux);
    if (!t[0]) break;
    if (!first) o += ",";
    first = false;
    o += t;
    if (o.length() > 1300) { server.sendContent(o); o = ""; }
  }
  o += "]";
  server.sendContent(o);
  server.sendContent("");
}
void handleApTrace() {                     // chart points: rpm,unevenness x20
  apOpen();
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/plain", "");
  String o;
  o.reserve(1600);
  o = ap ? String(ap->stride) : String("1");
  int from = server.arg("from").toInt();
  if (from < 0) from = 0;
  for (int i = from; ap && i < ap->nTr; i++) {
    o += ";"; o += ap->trR[i]; o += ","; o += ap->trJ[i];
    if (o.length() > 1300) { server.sendContent(o); o = ""; }
  }
  if (o.length()) server.sendContent(o);
  server.sendContent("");
}
void handleApi() {                         // so anyone can build on it: apps, displays, other boards
  apOpen();
  server.send(200, "application/json",
    "{\"name\":\"People's Toolkit Mega\",\"version\":\"5.0\",\"api\":1,\"live\":\"http port 81 /events (server-sent events)\","
    "\"get\":{\"/ap\":\"session now\",\"/ap/prog\":\"program\",\"/ap/segs?from=0\":\"runs [t0,dur,rpm,peak,drift,jitter,tau,ramp,coast,revs,step,cycle,odd,flags]\",\"/ap/trace?from=0\":\"chart\"},"
    "\"post\":{\"/ap/prog\":\"name,motor,steps=volts,amps,F|R|A,run_s,rest_s;...,ppr,target,plat,cyc,cap,now\",\"/ap/ctl\":\"do=n next, x finish, c clear\"}}");
}

const char ICON_SVG[] PROGMEM = R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64"><rect width="64" height="64" rx="14" fill="#0d1b2a"/><circle cx="32" cy="32" r="27" fill="none" stroke="#2ee59d" stroke-width="3"/><path d="M22 48c0-14 4-26 14-30 7-3 14 1 15 8 1 5-2 8-6 8l-3 0c-3 4-4 10-4 14z" fill="#2ee59d"/><path d="M36 18c6-2 12 0 15 6-4-1-8 0-10 3z" fill="#e5484d"/><path d="M51 26c3 1 4 4 3 7l-5-3z" fill="#f5c542"/><circle cx="43" cy="24" r="2.6" fill="#fff"/><circle cx="43.6" cy="24" r="1.3" fill="#0d1b2a"/><path d="M24 46c-4 4-6 8-6 12l6-4 2 5 3-10z" fill="#1f6feb"/></svg>)svg";
#include "page.h"

// ---------------------------------------------------------
// ---------------------------------------------------------

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nPeople's Toolkit Mega v6.0");

  fsOk = LittleFS.begin(true);
  if (!fsOk) Serial.println("LittleFS mount failed - RPM log unavailable (pick a partition scheme with storage)");

  // Pulse inputs, serviced from IRAM so flash writes and WiFi can't delay them
  gpio_install_isr_service(ESP_INTR_FLAG_IRAM);
  setupInput(CH_TCRT, (gpio_num_t)TCRT_PIN, TCRT_EDGE);

  loadWifi();
  if (prefs.getInt("sens", SENS_TCRT) == SENS_QRE && !applySensor(SENS_QRE, true)) applySensor(SENS_TCRT, true);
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
  static const char* wanted[] = {"X-Update-Pass"};
  server.collectHeaders(wanted, 1);
  server.on("/ver", handleVer);
  server.on("/manifest.json", []() {
    server.send(200, "application/manifest+json",
      "{\"name\":\"People's Toolkit Mega\",\"short_name\":\"Toolkit\",\"start_url\":\"/\",\"display\":\"standalone\","
      "\"background_color\":\"#0e1116\",\"theme_color\":\"#0e1116\",\"icons\":[{\"src\":\"/icon.svg\",\"sizes\":\"any\",\"type\":\"image/svg+xml\"}]}");
  });
  server.on("/icon.svg", []() { server.send_P(200, "image/svg+xml", ICON_SVG); });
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
  server.on("/ap", handleAp);
  server.on("/ap/prog", handleApProg);
  server.on("/ap/ctl", handleApCtl);
  server.on("/ap/segs", handleApSegs);
  server.on("/ap/trace", handleApTrace);
  server.on("/api", handleApi);
  apSetup();
  checkTrial();
}

void loop() {
  server.handleClient();
  acceptClients();
  serviceChatter();
  apSaveTick();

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
