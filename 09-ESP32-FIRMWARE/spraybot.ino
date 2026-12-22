/* ============================================================
   SPRAYBOT v5.1  -  ESP32 Controller
   ------------------------------------------------------------
   File gabungan ini +- 2590 baris. Halaman web disimpan sebagai
   raw string PROGMEM (cari: PAGE_HTML). Compiler tidak boleh
   melihat <div> di luar string itu.
   Kalau Arduino IDE menunjukkan > 3000 baris, atau error
   "extended character" di baris ribuan, yang terbuka BUKAN file
   ini. Tutup tab, buka ulang file yang benar.
   ------------------------------------------------------------
   Fitur:
   - ESP32 jadi hotspot sendiri (mode AP) -> buka 192.168.4.1
   - Bisa atur WiFi tujuan dari halaman web (pindah lokasi)
   - Stepper NEMA 23 + driver TB6600 (1/8 microstep, maks 4.000 step/detik)
   - Stepper naik/turun, kecepatan naik & turun diatur terpisah
   - Pompa via relay, durasi bisa diatur
   - Tombol RUN: pompa + stepper jalan bersamaan
   - Sensor DHT22 (suhu & kelembapan)
   - Riwayat penyemprotan dengan tanggal & jam
   ------------------------------------------------------------
   Board : ESP32 DevKit (WROOM-32)
   Library: "DHT sensor library" by Adafruit
   ============================================================ */

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <time.h>
#include <sys/time.h>
#include "esp_timer.h"
#include "web_ui.h"

#define FW_VER "5.1"   // tampil di halaman web (tab Setelan > Tentang)

/* ---------------- PIN ---------------- */
// Driver TB6600 + motor NEMA 23 (200 step/putaran, 1,8 derajat).
// Mikrostep TB6600 diset lewat DIP S1-S3: OFF, ON, OFF -> 1/8 (1600 step/putaran).
// Cek tabel yang tercetak di badan modul karena urutan DIP bisa beda batch.
#define PIN_STEP      26   // pulsa langkah  -> TB6600 PUL+
#define PIN_DIR       27   // arah putar     -> TB6600 DIR+
#define PIN_EN        25   // ENA driver (tidak dipakai pada wiring final)

/* ENA / enable driver.
   Wiring final cara-pasang-6 (TB6600 common cathode):
     PUL+ -> GPIO26, DIR+ -> GPIO27, PUL-/DIR- -> GND
     ENA+ dan ENA- KOSONG -> driver selalu aktif.
   Karena itu MOTOR_USE_EN = 0: GPIO25 dibiarkan LOW dan tidak dipakai.
   Ini disengaja: kalau ENA dipakai untuk melepas motor saat idle, carriage
   lift vertikal bisa turun sendiri karena kehilangan torsi tahan.

   Kalau memakai A4988/DRV8825, atau TB6600 dengan ENA disambung:
     ENA+ -> GPIO25, ENA- -> GND (common cathode)
     set MOTOR_USE_EN = 1, EN_LEVEL_ON = LOW, EN_LEVEL_OFF = HIGH.
   Untuk A4988/DRV8825 (EN aktif LOW) nilainya sama: ON=LOW, OFF=HIGH. */
#define MOTOR_USE_EN   0
#define EN_LEVEL_ON    LOW
#define EN_LEVEL_OFF   HIGH
#define PIN_LIM_TOP   32   // limit switch atas  (NO ke GND)
#define PIN_LIM_BOT   33   // limit switch bawah (NO ke GND)
#define PIN_PUMP      13   // relay pompa
#define PIN_DHT        4   // data DHT22
#define PIN_FLOAT     18   // float switch NC: LOW = air cukup
#define PIN_FLOAT_WARN 19  // float switch 15% (opsional)
#define PIN_LED_Y     21   // LED kuning (15%)
#define PIN_LED_R     22   // LED merah (5%)
#define PIN_BUZZER    23   // buzzer aktif

#define HAS_WARN_FLOAT 0   // 1 = ada sensor float kedua (opsional)

/* Lebar pulsa STEP.
   TB6600 / opto  : opto-coupler lambat, 5 us sering TIDAK terbaca
                    -> gejala: motor bergetar/dengung tapi tidak berputar.
   Pakai 20 us: aman untuk opto TB6600.
   TB6600 butuh minimal ~2,5 us; sisa waktu interval masih cukup untuk low time. */
#define STEP_PULSE_US  20UL
// Batas kecepatan NEMA 23 + TB6600: interval tercepat 250 us = 4.000 step/detik.
// Di atas ini NEMA 23 pada 12-14,5 V sering kehilangan langkah (terutama saat beban).
// Naikkan hanya kalau PSU 24 V dan motor sudah diuji tidak slip.
#define MOTOR_MIN_US   250UL
#define MOTOR_MAX_SPS  (1000000UL / MOTOR_MIN_US)
// Hanya dipakai kalau MOTOR_USE_EN = 1: lepas motor setelah diam selama ini.
#define EN_IDLE_MS     900UL

// kapasitas tangki: 5 L / 3 L per menit = 100 detik pompa penuh
#define TANK_FULL_SEC  100UL

/* ---------------- KONSTANTA ---------------- */
#define AP_PASS        "spraybot123"
#define LOG_MAX        40
#define LOG_FILE       "/log.csv"
#define TZ_WIB         "WIB-7"

/* ---------------- GLOBAL ---------------- */
Preferences prefs;
WebServer   server(80);
DNSServer   dns;

// setting (tersimpan di NVS)
// 1/8 microstep + pulley GT2 20T = 1600 step/putaran = 40 step/mm
// 1200 mm langkah penuh -> 48.000 step (berlaku sama untuk NEMA 23 1,8 derajat)
uint32_t maxSteps   = 48000;
uint32_t speedUp    = 1200;     // step/detik jog manual naik (45 rpm)
uint32_t speedDown  = 1500;     // step/detik jog manual turun (56 rpm)
uint32_t pumpSec    = 10;      // durasi tes pompa manual (detik)

// kalibrasi durasi (semua diatur dari web, disimpan NVS)
uint32_t upMs       = 40000;   // durasi naik penuh (ms)
uint32_t downMs     = 38000;   // durasi turun penuh (ms)
uint32_t dwellMs    = 400;     // jeda di ujung atas/bawah (ms)
uint32_t pumpOnMs   = 5000;    // relay pompa nyala (ms)
uint32_t pumpOffMs  = 2000;    // relay pompa mati (ms)
uint8_t  passes     = 1;       // jumlah bolak-balik

// mode lahan: aktif (semprot+gerak) / jeda (mati+diam)
uint32_t rowActiveMs = 30000;  // durasi fase aktif (ms)
uint32_t rowGapMs    = 10000;  // durasi fase jeda (ms)
uint16_t rows        = 0;      // 0 = terus sampai STOP

String   staSsid    = "";
String   apSsid     = "";

// posisi & gerak
long     curPos     = 0;
long     targetPos  = 0;
int8_t   dir        = 0;
bool     moving     = false;
bool     motorEnabled = false;
uint32_t stepIntervalUs = 800;
uint32_t lastStepUs = 0;
uint32_t lastMoveMs = 0;

enum : uint8_t { MODE_IDLE, MODE_JOG, MODE_HOME, MODE_SWEEP, MODE_SPIN };
uint8_t  mode        = MODE_IDLE;
uint8_t  sweepPhase  = 0;      // 1 = naik, 2 = turun
uint32_t jogStartMs  = 0;

// pompa
bool     pumpOn     = false;
uint32_t pumpEndMs  = 0;
bool     pumpCycle  = false;   // mode siklus nyala/mati
uint8_t  pumpPhase  = 0;       // 1 = nyala, 2 = mati
uint32_t pumpNextMs = 0;

// putar berdurasi (uji motor / belt): "putar selama N menit/detik"
bool     spinOn      = false;
uint32_t spinEndMs   = 0;
uint32_t spinTotalMs = 0;

// sweep terjadwal
uint8_t  sweepNext   = 0;      // 1 = naik, 2 = turun
uint32_t sweepWaitMs = 0;
uint8_t  passDone    = 0;

// mode lahan
bool     rowMode     = false;
uint8_t  rowPhase    = 0;      // 0 idle, 1 aktif, 2 jeda
uint32_t rowEndMs    = 0;
uint16_t rowDone     = 0;

// sensor
float    tempC      = NAN;
float    humPct     = NAN;
uint32_t lastDhtMs  = 0;

// level air
bool     waterLowStable  = false;
bool     waterWarnStable = false;
uint32_t usedSec         = 0;      // total detik pompa menyala (estimasi tangki)
uint32_t buzzerNextMs    = 0;
bool     buzzerOn        = false;

// waktu & wifi
bool     timeSynced = false;
bool     ntpStarted = false;
bool     staTrying  = false;
uint32_t staStartMs = 0;
uint32_t staLastTry = 0;
uint32_t lastEpochSave = 0;

// riwayat
struct LogEntry { time_t t; float temp; float hum; uint16_t dur; uint8_t pct; };
LogEntry logs[LOG_MAX];
uint8_t  logHead = 0;
uint8_t  logCount = 0;

/* ============================================================
   UTIL
   ============================================================ */
String fmtTime(time_t t, const char* fmt) {
  struct tm ti;
  localtime_r(&t, &ti);
  char b[40];
  strftime(b, sizeof(b), fmt, &ti);
  return String(b);
}

String jsonEsc(const String& s) {
  String o;
  for (uint16_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c == '\n') o += "\\n";
    else o += c;
  }
  return o;
}

uint32_t spsToInterval(uint32_t sps) {
  if (sps < 50) sps = 50;
  if (sps > MOTOR_MAX_SPS) sps = MOTOR_MAX_SPS;   // batas NEMA 23 + TB6600
  uint32_t us = 1000000UL / sps;
  if (us < MOTOR_MIN_US) us = MOTOR_MIN_US;
  return us;
}

// durasi penuh (ms) -> interval per step (us)
uint32_t intervalForDuration(uint32_t ms) {
  if (maxSteps < 1) return 1000;
  if (ms < 100) ms = 100;
  uint32_t us = (ms * 1000UL) / maxSteps;
  if (us < MOTOR_MIN_US) us = MOTOR_MIN_US;
  if (us > 200000) us = 200000;
  return us;
}

// durasi efektif setelah dibatasi kecepatan maksimum motor
uint32_t effectiveMs(uint32_t ms) {
  if (maxSteps < 1) return ms;
  uint64_t full = (uint64_t)intervalForDuration(ms) * (uint64_t)maxSteps / 1000ULL;
  return (uint32_t)full;
}

/* ============================================================
   SIMPAN / MUAT SETTING
   ============================================================ */
void saveSettings() {
  // key "V2": kalibrasi mekanik (1/8 microstep, GT2 20T); tetap berlaku untuk NEMA 23
  prefs.putUInt("maxStepsV2", maxSteps);
  prefs.putUInt("speedUpV2", speedUp);
  prefs.putUInt("speedDownV2", speedDown);
  prefs.putUInt("pumpSec", pumpSec);
  prefs.putUInt("upMsV2", upMs);
  prefs.putUInt("downMsV2", downMs);
  prefs.putUInt("dwellMs", dwellMs);
  prefs.putUInt("pumpOnMs", pumpOnMs);
  prefs.putUInt("pumpOffMs", pumpOffMs);
  prefs.putUChar("passes", passes);
  prefs.putUInt("rowActiveMs", rowActiveMs);
  prefs.putUInt("rowGapMs", rowGapMs);
  prefs.putUShort("rows", rows);
  prefs.putUInt("usedSec", usedSec);
}

void loadSettings() {
  prefs.begin("spraybot", false);
  maxSteps  = prefs.getUInt("maxStepsV2", 48000);
  speedUp   = prefs.getUInt("speedUpV2", 1200);
  speedDown = prefs.getUInt("speedDownV2", 1500);
  pumpSec   = prefs.getUInt("pumpSec", 10);
  upMs      = prefs.getUInt("upMsV2", 40000);
  downMs    = prefs.getUInt("downMsV2", 38000);
  dwellMs   = prefs.getUInt("dwellMs", 400);
  pumpOnMs  = prefs.getUInt("pumpOnMs", 5000);
  pumpOffMs = prefs.getUInt("pumpOffMs", 2000);
  passes    = prefs.getUChar("passes", 1);
  rowActiveMs = prefs.getUInt("rowActiveMs", 30000);
  rowGapMs    = prefs.getUInt("rowGapMs", 10000);
  rows        = prefs.getUShort("rows", 0);
  usedSec     = prefs.getUInt("usedSec", 0);
  staSsid   = prefs.getString("ssid", "");
  if (maxSteps < 100) maxSteps = 100;
  if (passes < 1) passes = 1;
  if (upMs < 100) upMs = 100;
  if (downMs < 100) downMs = 100;

  time_t last = (time_t)prefs.getULong("epoch", 0);
  if (last > 1600000000) {
    struct timeval tv = { last, 0 };
    settimeofday(&tv, nullptr);
  }
}

/* ---------------- forward declaration ---------------- */
void startMove(long target, uint32_t intervalUs);
void onArrive();
void stopPumpCycle();

/* ============================================================
   MOTOR STEPPER (non-blocking, driver TB6600 STEP/DIR)
   ============================================================ */
void motorEnable(bool en) {
#if !MOTOR_USE_EN
  // ENA tidak disambung: TB6600 selalu aktif, GPIO25 tidak dipakai.
  (void)en;
  motorEnabled = true;
#else
  if (en == motorEnabled) return;
  motorEnabled = en;
  digitalWrite(PIN_EN, en ? EN_LEVEL_ON : EN_LEVEL_OFF);
#endif
}

void stopMotor() {
  moving = false;
  lastMoveMs = millis();
}

void onArrive() {
  moving = false;
  spinOn = false;              // putar berdurasi ikut berhenti (mis. kena limit)
  if (mode == MODE_SPIN) mode = MODE_IDLE;
  lastMoveMs = millis();

  if (mode == MODE_SWEEP) {
    if (rowMode) {
      // mode lahan: balik arah terus selama fase aktif
      sweepPhase  = (sweepPhase == 1) ? 2 : 1;
      sweepNext   = sweepPhase;
      sweepWaitMs = millis() + dwellMs;
    } else if (sweepPhase == 1) {
      // selesai naik -> jeda -> turun
      sweepPhase = 2;
      sweepNext  = 2;
      sweepWaitMs = millis() + dwellMs;
    } else {
      // selesai turun
      passDone++;
      if (passDone < passes) {
        sweepPhase  = 1;
        sweepNext   = 1;
        sweepWaitMs = millis() + dwellMs;
      } else {
        sweepPhase = 0;
        sweepNext  = 0;
        mode       = MODE_IDLE;
        stopPumpCycle();
      }
    }
  } else if (mode == MODE_HOME) {
    curPos = 0;
    mode = MODE_IDLE;
  } else if (mode == MODE_JOG) {
    mode = MODE_IDLE;
  }
}

void startMove(long target, uint32_t intervalUs) {
  if (target < 0) target = 0;
  if (target > (long)maxSteps) target = (long)maxSteps;

  targetPos = target;
  if (curPos == targetPos) { onArrive(); return; }

  dir = (targetPos > curPos) ? 1 : -1;

  digitalWrite(PIN_DIR, dir > 0 ? HIGH : LOW);
  stepIntervalUs = intervalUs;
  motorEnable(true);
  motorEnabled   = true;
  lastStepUs     = micros();
  moving         = true;
  lastMoveMs     = millis();
}

// putar terus selama durasi tertentu, tidak peduli posisi (tetap dijaga limit)
void startSpin(uint8_t d, uint32_t ms, uint32_t sps) {
  if (ms < 200) ms = 200;
  if (ms > 7200000UL) ms = 7200000UL;      // maksimal 2 jam
  dir = d ? 1 : -1;
  digitalWrite(PIN_DIR, dir > 0 ? HIGH : LOW);
  stepIntervalUs = spsToInterval(sps);
  motorEnable(true);
  motorEnabled   = true;
  lastStepUs     = micros();
  lastMoveMs     = millis();
  spinOn         = true;
  spinTotalMs    = ms;
  spinEndMs      = millis() + ms;
  moving         = true;
  mode           = MODE_SPIN;
}

void motionTick() {
  if (!moving) {
    if (MOTOR_USE_EN && motorEnabled && (uint32_t)(millis() - lastMoveMs) > EN_IDLE_MS)
      motorEnable(false);
    return;
  }

  bool topHit = (digitalRead(PIN_LIM_TOP) == LOW);
  bool botHit = (digitalRead(PIN_LIM_BOT) == LOW);

  if (dir > 0 && topHit) { curPos = (long)maxSteps; onArrive(); return; }
  if (dir < 0 && botHit) { curPos = 0;             onArrive(); return; }

  uint32_t now = micros();
  if ((uint32_t)(now - lastStepUs) >= stepIntervalUs) {
    lastStepUs += stepIntervalUs;

    // satu pulsa STEP: HIGH -> tunggu STEP_PULSE_US -> LOW
    digitalWrite(PIN_STEP, HIGH);
    delayMicroseconds(STEP_PULSE_US);
    digitalWrite(PIN_STEP, LOW);

    curPos += dir;
    if (spinOn) {
      if (curPos < 0) curPos = 0;
      if (curPos > (long)maxSteps) curPos = (long)maxSteps;
    }

    if (!spinOn && ((dir > 0 && curPos >= targetPos) || (dir < 0 && curPos <= targetPos))) {
      curPos = targetPos;
      onArrive();
    }
  }
}

/* ============================================================
   POMPA
   ============================================================ */
void startPump(uint32_t sec) {
  if (waterLowStable) return;            // jangan nyala kalau air kritis
  pumpCycle = false;
  pumpPhase = 0;
  digitalWrite(PIN_PUMP, HIGH);
  pumpOn    = true;
  pumpEndMs = millis() + (sec * 1000UL);
}

void stopPump() {
  digitalWrite(PIN_PUMP, LOW);
  pumpOn = false;
}

// siklus nyala/mati sesuai kalibrasi
void startPumpCycle() {
  if (waterLowStable) return;            // fail-safe level air
  pumpCycle = true;
  pumpPhase = 1;
  digitalWrite(PIN_PUMP, HIGH);
  pumpOn      = true;
  pumpNextMs  = millis() + pumpOnMs;
}

void stopPumpCycle() {
  pumpCycle = false;
  pumpPhase = 0;
  stopPump();
}

void pumpTick() {
  // hitung pemakaian air (estimasi dari waktu pompa menyala)
  static uint32_t lastSecMs = 0;
  if (pumpOn) {
    if ((uint32_t)(millis() - lastSecMs) >= 1000) {
      lastSecMs += 1000;
      usedSec++;
      if (usedSec % 60 == 0) prefs.putUInt("usedSec", usedSec);
    }
  } else {
    lastSecMs = millis();
  }

  if (pumpCycle) {
    if ((int32_t)(millis() - pumpNextMs) >= 0) {
      if (pumpPhase == 1) {
        pumpPhase = 2;
        stopPump();
        pumpNextMs = millis() + pumpOffMs;
      } else {
        pumpPhase = 1;
        digitalWrite(PIN_PUMP, HIGH);
        pumpOn     = true;
        pumpNextMs = millis() + pumpOnMs;
      }
    }
    return;
  }
  if (pumpOn && (int32_t)(millis() - pumpEndMs) >= 0) stopPump();
}

/* ============================================================
   SENSOR DHT22 (tanpa library, bit-bang)
   ============================================================ */
bool dhtRead(float &tOut, float &hOut) {
  uint8_t data[5] = {0, 0, 0, 0, 0};

  // start signal
  pinMode(PIN_DHT, OUTPUT);
  digitalWrite(PIN_DHT, LOW);
  delay(2);
  digitalWrite(PIN_DHT, HIGH);
  delayMicroseconds(30);
  pinMode(PIN_DHT, INPUT_PULLUP);

  noInterrupts();

  uint32_t t0 = (uint32_t)esp_timer_get_time();
  while (digitalRead(PIN_DHT) == HIGH) {
    if ((uint32_t)esp_timer_get_time() - t0 > 120) { interrupts(); return false; }
  }
  t0 = (uint32_t)esp_timer_get_time();
  while (digitalRead(PIN_DHT) == LOW) {
    if ((uint32_t)esp_timer_get_time() - t0 > 120) { interrupts(); return false; }
  }
  t0 = (uint32_t)esp_timer_get_time();
  while (digitalRead(PIN_DHT) == HIGH) {
    if ((uint32_t)esp_timer_get_time() - t0 > 120) { interrupts(); return false; }
  }

  for (uint8_t i = 0; i < 40; i++) {
    t0 = (uint32_t)esp_timer_get_time();
    while (digitalRead(PIN_DHT) == LOW) {
      if ((uint32_t)esp_timer_get_time() - t0 > 100) { interrupts(); return false; }
    }
    t0 = (uint32_t)esp_timer_get_time();
    while (digitalRead(PIN_DHT) == HIGH) {
      if ((uint32_t)esp_timer_get_time() - t0 > 150) { interrupts(); return false; }
    }
    uint32_t w = (uint32_t)esp_timer_get_time() - t0;
    data[i >> 3] <<= 1;
    if (w > 45) data[i >> 3] |= 1;      // 0 = ~27us, 1 = ~70us
  }

  interrupts();

  uint8_t sum = (uint8_t)(data[0] + data[1] + data[2] + data[3]);
  if (sum != data[4]) return false;

  hOut = ((uint16_t)data[0] << 8 | data[1]) * 0.1f;

  int16_t raw = (int16_t)((((uint16_t)(data[2] & 0x7F)) << 8) | data[3]);
  tOut = raw * 0.1f;
  if (data[2] & 0x80) tOut = -tOut;

  return true;
}

void dhtTick() {
  if ((uint32_t)(millis() - lastDhtMs) < 2500) return;
  lastDhtMs = millis();

  float t, h;
  if (dhtRead(t, h)) {
    tempC  = t;
    humPct = h;
  }
}

/* ============================================================
   LEVEL AIR (float switch)
   ============================================================ */
bool readFloat(int pin) {
  static bool stable[2] = {false, false};
  static uint32_t last[2] = {0, 0};
  int idx = (pin == PIN_FLOAT_WARN) ? 1 : 0;
  bool raw = (digitalRead(pin) == HIGH);   // NC terbuka = air rendah
  if (raw != stable[idx] && (uint32_t)(millis() - last[idx]) > 300) {
    stable[idx] = raw;
    last[idx]  = millis();
  }
  return stable[idx];
}

uint8_t tankPct() {
  if (usedSec >= TANK_FULL_SEC) return 0;
  return (uint8_t)(100UL - (usedSec * 100UL / TANK_FULL_SEC));
}

void updateWater() {
  waterLowStable = readFloat(PIN_FLOAT);

  if (HAS_WARN_FLOAT) {
    waterWarnStable = readFloat(PIN_FLOAT_WARN) || waterLowStable;
  } else {
    // tanpa sensor kedua: kuning = estimasi sisa < 25 %
    waterWarnStable = waterLowStable || (usedSec >= (TANK_FULL_SEC * 3UL / 4UL));
  }

  digitalWrite(PIN_LED_R, waterLowStable ? HIGH : LOW);
  digitalWrite(PIN_LED_Y, (!waterLowStable && waterWarnStable) ? HIGH : LOW);

  if (waterLowStable) stopPumpCycle();   // pompa mati, siklus berhenti
}

void buzzerTick() {
  uint32_t now = millis();
  if (!waterLowStable) {
    digitalWrite(PIN_BUZZER, LOW);
    buzzerOn     = false;
    buzzerNextMs = now;
    return;
  }
  if ((int32_t)(now - buzzerNextMs) >= 0) {
    buzzerOn = !buzzerOn;
    digitalWrite(PIN_BUZZER, buzzerOn ? HIGH : LOW);
    buzzerNextMs = now + (buzzerOn ? 150 : 1850);
  }
}

/* ============================================================
   WAKTU
   ============================================================ */
void startNTP() {
  configTzTime(TZ_WIB, "pool.ntp.org", "time.google.com", "id.pool.ntp.org");
  ntpStarted = true;
}

void timeTick() {
  time_t now = time(nullptr);
  if (now > 1600000000) {
    if (!timeSynced) timeSynced = true;
    if ((uint32_t)(millis() - lastEpochSave) > 300000UL) {
      lastEpochSave = millis();
      prefs.putULong("epoch", (uint32_t)now);
    }
  }
}

/* ============================================================
   RIWAYAT
   ============================================================ */
void addLog(time_t t, float tp, float hm, uint32_t dur, uint8_t pct) {
  LogEntry &e = logs[logHead];
  e.t    = t;
  e.temp = tp;
  e.hum  = hm;
  e.dur  = (uint16_t)dur;
  e.pct  = pct;

  logHead = (logHead + 1) % LOG_MAX;
  if (logCount < LOG_MAX) logCount++;

  File f = LittleFS.open(LOG_FILE, "a");
  if (!f) return;
  if (f.size() > 200000) {
    f.close();
    LittleFS.remove(LOG_FILE);
    f = LittleFS.open(LOG_FILE, "a");
  }
  if (f) {
    f.printf("%ld,%.1f,%.1f,%u,%u\n",
             (long)t,
             isnan(e.temp) ? 0.0f : e.temp,
             isnan(e.hum)  ? 0.0f : e.hum,
             (unsigned)e.dur,
             (unsigned)e.pct);
    f.close();
  }
}

/* ============================================================
   WIFI
   ============================================================ */
void startAP() {
  uint16_t id = (uint16_t)(ESP.getEfuseMac() & 0xFFFF);
  char b[24];
  snprintf(b, sizeof(b), "SprayBot-%04X", (unsigned)id);
  apSsid = b;

  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apSsid.c_str(), AP_PASS);
  delay(150);
  dns.start(53, "*", WiFi.softAPIP());

  Serial.print("Hotspot : ");
  Serial.println(apSsid);
  Serial.print("Buka    : http://");
  Serial.println(WiFi.softAPIP());
}

void staTick() {
  if (staSsid.length() == 0) return;

  if (WiFi.status() == WL_CONNECTED) {
    if (!ntpStarted) startNTP();
    return;
  }

  if (!staTrying && (uint32_t)(millis() - staLastTry) > 30000UL) {
    Serial.println("Mencoba connect ke WiFi tersimpan...");
    WiFi.begin(staSsid.c_str(), prefs.getString("pass", "").c_str());
    staTrying  = true;
    staStartMs = millis();
    staLastTry = millis();
    return;
  }

  if (staTrying && (uint32_t)(millis() - staStartMs) > 20000UL) {
    WiFi.disconnect(false, false);
    staTrying = false;
    Serial.println("Gagal connect, tetap di mode hotspot.");
  }
}

/* ============================================================
   HANDLER WEB
   ============================================================ */
void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", PAGE_HTML);
}

String f1(float v) {
  if (isnan(v)) return String("null");
  return String(v, 1);
}

void handleStatus() {
  int32_t left = 0;
  if (pumpOn) {
    int32_t ms = (int32_t)(pumpEndMs - millis());
    left = ms > 0 ? (ms + 999) / 1000 : 0;
  }

  uint8_t pct = maxSteps ? (uint8_t)((curPos * 100L) / (long)maxSteps) : 0;
  time_t now  = time(nullptr);

  String j = "{";
  j += "\"temp\":"    + f1(tempC);
  j += ",\"hum\":"    + f1(humPct);
  j += ",\"pos\":"    + String((long)curPos);
  j += ",\"pct\":"    + String((int)pct);
  j += ",\"max\":"    + String((unsigned long)maxSteps);
  j += ",\"minStepUs\":" + String((unsigned long)MOTOR_MIN_US);
  j += ",\"moving\":" + String(moving ? "true" : "false");
  j += ",\"dir\":"    + String((int)dir);
  j += ",\"mode\":"   + String((int)mode);
  j += ",\"pump\":"   + String(pumpOn ? "true" : "false");
  j += ",\"left\":"   + String((long)left);
  j += ",\"spUp\":"   + String((unsigned long)speedUp);
  j += ",\"spDown\":" + String((unsigned long)speedDown);
  j += ",\"pumpSec\":"+ String((unsigned long)pumpSec);
  j += ",\"upMs\":"   + String((unsigned long)upMs);
  j += ",\"downMs\":" + String((unsigned long)downMs);
  j += ",\"effUpMs\":"   + String((unsigned long)effectiveMs(upMs));
  j += ",\"effDownMs\":" + String((unsigned long)effectiveMs(downMs));
  j += ",\"dwellMs\":"+ String((unsigned long)dwellMs);
  j += ",\"pumpOnMs\":" + String((unsigned long)pumpOnMs);
  j += ",\"pumpOffMs\":"+ String((unsigned long)pumpOffMs);
  j += ",\"passes\":" + String((unsigned)passes);
  j += ",\"rowActiveMs\":" + String((unsigned long)rowActiveMs);
  j += ",\"rowGapMs\":"    + String((unsigned long)rowGapMs);
  j += ",\"rows\":"        + String((unsigned)rows);
  j += ",\"rowMode\":"     + String(rowMode ? "true" : "false");
  j += ",\"rowPhase\":"    + String((int)rowPhase);
  j += ",\"water\":"       + String(waterLowStable ? "true" : "false");
  j += ",\"waterWarn\":"   + String(waterWarnStable ? "true" : "false");
  j += ",\"usedSec\":"     + String((unsigned long)usedSec);
  j += ",\"tankPct\":"     + String((int)tankPct());
  j += ",\"limTop\":"      + String(digitalRead(PIN_LIM_TOP) == LOW ? "true" : "false");
  j += ",\"limBot\":"      + String(digitalRead(PIN_LIM_BOT) == LOW ? "true" : "false");
  j += ",\"motorOn\":"    + String(motorEnabled ? "true" : "false");
  j += ",\"fw\":\"" + String(FW_VER) + "\"";
  int32_t spinLeft = 0;
  int spinPct = 0;
  if (spinOn) {
    int32_t r = (int32_t)(spinEndMs - millis());
    if (r < 0) r = 0;
    spinLeft = (r + 999) / 1000;
    spinPct  = spinTotalMs ? (int)(100UL - (100UL * (uint32_t)r) / spinTotalMs) : 0;
    if (spinPct < 0) spinPct = 0;
    if (spinPct > 100) spinPct = 100;
  }
  j += ",\"spin\":"     + String(spinOn ? "true" : "false");
  j += ",\"spinLeft\":" + String((long)spinLeft);
  j += ",\"spinPct\":"  + String(spinPct);
  j += ",\"ip\":\""   + WiFi.localIP().toString() + "\"";
  j += ",\"ap\":\""   + jsonEsc(apSsid) + "\"";
  j += ",\"ssid\":\"" + jsonEsc(staSsid) + "\"";
  j += ",\"sta\":"    + String(WiFi.status() == WL_CONNECTED ? "true" : "false");
  j += ",\"epoch\":"  + String((long)now);
  j += ",\"tsync\":"  + String(timeSynced ? "true" : "false");
  j += ",\"time\":\"" + (now > 1600000000 ? fmtTime(now, "%d/%m %H:%M:%S") : String("--")) + "\"";
  j += "}";
  server.send(200, "application/json", j);
}

void handleJog() {
  String d = server.arg("d");

  if (d == "stop") {
    stopMotor();
    if (mode == MODE_JOG || mode == MODE_HOME || mode == MODE_SPIN) mode = MODE_IDLE;
    server.send(200, "application/json", "{\"ok\":true}");
    return;
  }

  if (mode == MODE_SWEEP) {
    server.send(200, "application/json", "{\"ok\":false,\"msg\":\"sedang running\"}");
    return;
  }

  spinOn = false;                 // jog manual membatalkan putar berdurasi
  if (d == "up") {
    mode = MODE_JOG;
    jogStartMs = millis();
    startMove((long)maxSteps, spsToInterval(speedUp));
  } else if (d == "down") {
    mode = MODE_JOG;
    jogStartMs = millis();
    startMove(0, spsToInterval(speedDown));
  }
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleSpeed() {
  if (server.hasArg("up")) {
    int v = server.arg("up").toInt();
    if (v >= 100 && v <= (int)MOTOR_MAX_SPS) speedUp = v;
  }
  if (server.hasArg("down")) {
    int v = server.arg("down").toInt();
    if (v >= 100 && v <= (int)MOTOR_MAX_SPS) speedDown = v;
  }
  saveSettings();
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleHome() {
  if (mode == MODE_SWEEP) { server.send(409, "application/json", "{\"ok\":false}"); return; }
  spinOn      = false;
  mode        = MODE_HOME;
  jogStartMs  = millis();           // dipakai untuk timeout homing
  targetPos   = -1000000L;          // sentinel: turun sampai limit bawah
  dir         = -1;
  stepIntervalUs = spsToInterval(speedDown / 2);   // pelan saat homing
  digitalWrite(PIN_DIR, LOW);       // dir turun
  lastStepUs  = micros();
  moving      = true;
  lastMoveMs  = millis();
  motorEnable(true);
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleSetMax() {
  if (curPos < 100) {
    server.send(400, "application/json", "{\"ok\":false,\"msg\":\"posisi terlalu rendah\"}");
    return;
  }
  maxSteps = (uint32_t)curPos;
  saveSettings();
  server.send(200, "application/json", "{\"ok\":true,\"max\":" + String((unsigned long)maxSteps) + "}");
}

void handlePump() {
  if (waterLowStable) {
    server.send(409, "application/json", "{\"ok\":false,\"msg\":\"air rendah\"}");
    return;
  }
  int s = server.arg("sec").toInt();
  if (s < 1)   s = 1;
  if (s > 600) s = 600;
  pumpSec = s;
  saveSettings();
  startPump((uint32_t)s);
  server.send(200, "application/json", "{\"ok\":true,\"sec\":" + String(s) + "}");
}

void handlePumpOff() {
  stopPump();
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleRun() {
  if (waterLowStable) {
    server.send(409, "application/json", "{\"ok\":false,\"msg\":\"air rendah\"}");
    return;
  }
  uint8_t startPct = maxSteps ? (uint8_t)((curPos * 100L) / (long)maxSteps) : 0;

  spinOn     = false;
  mode       = MODE_SWEEP;
  sweepPhase = 1;
  sweepNext  = 0;
  passDone   = 0;
  rowMode    = false;
  rowPhase   = 0;
  rowDone    = 0;

  startPumpCycle();
  startMove((long)maxSteps, intervalForDuration(upMs));

  uint32_t totalSec = ((upMs + downMs + 2UL * dwellMs) * (uint32_t)passes) / 1000UL;
  if (totalSec > 65000UL) totalSec = 65000UL;
  addLog(time(nullptr), tempC, humPct, totalSec, startPct);

  server.send(200, "application/json", "{\"ok\":true}");
}

void handleTiming() {
  // durasi naik/turun: 0,5 detik .. 9600 detik (160 menit)
  if (server.hasArg("up")) {
    float v = server.arg("up").toFloat();
    if (v >= 0.5f && v <= 9600.0f) upMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("down")) {
    float v = server.arg("down").toFloat();
    if (v >= 0.5f && v <= 9600.0f) downMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("dwell")) {
    float v = server.arg("dwell").toFloat();
    if (v >= 0.0f && v <= 300.0f) dwellMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("on")) {
    float v = server.arg("on").toFloat();
    if (v >= 0.2f && v <= 3600.0f) pumpOnMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("off")) {
    float v = server.arg("off").toFloat();
    if (v >= 0.0f && v <= 3600.0f) pumpOffMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("passes")) {
    int v = server.arg("passes").toInt();
    if (v >= 1 && v <= 99) passes = (uint8_t)v;
  }
  if (server.hasArg("active")) {
    float v = server.arg("active").toFloat();
    if (v >= 0.5f && v <= 3600.0f) rowActiveMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("gap")) {
    float v = server.arg("gap").toFloat();
    if (v >= 0.0f && v <= 3600.0f) rowGapMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("rows")) {
    int v = server.arg("rows").toInt();
    if (v >= 0 && v <= 999) rows = (uint16_t)v;
  }
  saveSettings();
  // balas dengan durasi efektif: kalau permintaan lebih cepat dari kemampuan
  // motor, firmware membulatkan -- UI perlu tahu supaya bisa memperingatkan
  server.send(200, "application/json",
    "{\"ok\":true,\"upMs\":" + String((unsigned long)upMs) +
    ",\"downMs\":"   + String((unsigned long)downMs) +
    ",\"effUpMs\":"  + String((unsigned long)effectiveMs(upMs)) +
    ",\"effDownMs\":" + String((unsigned long)effectiveMs(downMs)) +
    ",\"maxSteps\":"  + String((unsigned long)maxSteps) + "}");
}

// /api/spin?sec=90&dir=up|down&sps=1200   -> putar selama 90 detik
// /api/spin?stop=1                        -> stop
void handleSpin() {
  if (server.hasArg("stop")) {
    spinOn = false;
    stopMotor();
    if (mode == MODE_SPIN) mode = MODE_IDLE;
    server.send(200, "application/json", "{\"ok\":true,\"stop\":true}");
    return;
  }
  if (mode == MODE_SWEEP || rowMode) {
    server.send(409, "application/json", "{\"ok\":false,\"msg\":\"sedang running\"}");
    return;
  }
  float sec = server.hasArg("sec") ? server.arg("sec").toFloat() : 10.0f;
  if (sec < 0.5f)    sec = 0.5f;
  if (sec > 7200.0f) sec = 7200.0f;        // 2 jam
  uint8_t d  = (server.arg("dir") == "down") ? 0 : 1;
  uint32_t sps = server.hasArg("sps") ? (uint32_t)server.arg("sps").toInt() : 0;
  if (sps < 50 || sps > MOTOR_MAX_SPS) sps = d ? speedUp : speedDown;
  startSpin(d, (uint32_t)(sec * 1000.0f), sps);
  server.send(200, "application/json",
    "{\"ok\":true,\"sec\":" + String(sec, 1) + ",\"dir\":\"" + String(d ? "up" : "down") + "\"}");
}

void handleStop() {
  stopMotor();
  stopPumpCycle();
  mode       = MODE_IDLE;
  sweepPhase = 0;
  sweepNext  = 0;
  passDone   = 0;
  rowMode    = false;
  rowPhase   = 0;
  rowDone    = 0;
  spinOn     = false;
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleRowStart() {
  if (waterLowStable) {
    server.send(409, "application/json", "{\"ok\":false,\"msg\":\"air rendah\"}");
    return;
  }
  rowMode  = true;
  rowPhase = 1;
  rowDone  = 0;
  rowEndMs = millis() + rowActiveMs;

  mode       = MODE_SWEEP;
  sweepPhase = 1;
  sweepNext  = 0;
  passDone   = 0;

  startPumpCycle();
  startMove((long)maxSteps, intervalForDuration(upMs));

  server.send(200, "application/json", "{\"ok\":true}");
}

void handleLogs() {
  String j = "[";
  for (uint8_t i = 0; i < logCount; i++) {
    uint8_t idx = (uint8_t)((logHead + LOG_MAX - 1 - i) % LOG_MAX);
    LogEntry &e = logs[idx];
    if (i) j += ",";
    j += "{\"d\":\""  + fmtTime(e.t, "%d/%m/%Y") + "\"";
    j += ",\"t\":\""  + fmtTime(e.t, "%H:%M:%S") + "\"";
    j += ",\"dur\":"  + String((unsigned)e.dur);
    j += ",\"temp\":" + String(isnan(e.temp) ? 0.0f : e.temp, 1);
    j += ",\"hum\":"  + String(isnan(e.hum)  ? 0.0f : e.hum, 1);
    j += ",\"pct\":"  + String((unsigned)e.pct);
    j += "}";
  }
  j += "]";
  server.send(200, "application/json", j);
}

void handleWifi() {
  String s = server.arg("ssid");
  String p = server.arg("pass");
  if (s.length() == 0) {
    server.send(400, "application/json", "{\"ok\":false}");
    return;
  }
  prefs.putString("ssid", s);
  prefs.putString("pass", p);
  server.send(200, "application/json", "{\"ok\":true}");
  delay(400);
  ESP.restart();
}

void handleForget() {
  prefs.remove("ssid");
  prefs.remove("pass");
  server.send(200, "application/json", "{\"ok\":true}");
  delay(400);
  ESP.restart();
}

void handleTime() {
  long e = server.arg("epoch").toInt();
  if (e > 1600000000L) {
    struct timeval tv = { (time_t)e, 0 };
    settimeofday(&tv, nullptr);
    timeSynced = true;
    prefs.putULong("epoch", (uint32_t)e);
    server.send(200, "application/json", "{\"ok\":true}");
  } else {
    server.send(400, "application/json", "{\"ok\":false}");
  }
}

void handleCal() {
  if (server.hasArg("max")) {
    long m = server.arg("max").toInt();
    if (m >= 100 && m <= 2000000L) { maxSteps = (uint32_t)m; saveSettings(); }
  }
  server.send(200, "application/json", "{\"ok\":true,\"max\":" + String((unsigned long)maxSteps) + "}");
}

void handleStep() {
  // tes driver/motor: gerak n step ke arah d, kecepatan sps step/detik.
  // contoh: /api/step?n=800&d=1&sps=800  -> naik 800 step
  //         /api/step?stop=1              -> stop
  if (server.hasArg("stop")) {
    stopMotor();
    mode = MODE_IDLE;
    server.send(200, "application/json", "{\"ok\":true,\"stop\":true}");
    return;
  }
  if (mode == MODE_SWEEP || rowMode) {
    server.send(409, "application/json", "{\"ok\":false,\"msg\":\"sedang running\"}");
    return;
  }
  long n = server.hasArg("n") ? server.arg("n").toInt() : 400;
  if (n < 1) n = 1;
  if (n > 200000L) n = 200000L;
  int d = server.hasArg("d") ? server.arg("d").toInt() : 1;
  uint32_t sps = server.hasArg("sps") ? (uint32_t)server.arg("sps").toInt() : 800;
  if (sps < 50) sps = 50;
  if (sps > MOTOR_MAX_SPS) sps = MOTOR_MAX_SPS;

  long target = curPos + (d >= 0 ? n : -n);
  if (target < 0) target = 0;
  if (target > (long)maxSteps) target = (long)maxSteps;
  if (target == curPos) {
    server.send(409, "application/json", "{\"ok\":false,\"msg\":\"sudah di ujung\"}");
    return;
  }

  spinOn     = false;
  mode       = MODE_JOG;
  jogStartMs = millis();
  startMove(target, spsToInterval(sps));
  server.send(200, "application/json",
    "{\"ok\":true,\"from\":" + String(curPos) + ",\"to\":" + String(target) +
    ",\"sps\":" + String((unsigned long)sps) + "}");
}

void handleTank() {
  if (server.hasArg("reset")) {
    usedSec = 0;
    prefs.putUInt("usedSec", 0);
  }
  server.send(200, "application/json",
    "{\"ok\":true,\"usedSec\":" + String((unsigned long)usedSec) +
    ",\"pct\":" + String((int)tankPct()) + "}");
}

/* ============================================================
   SETUP
   ============================================================ */
void setup() {
  Serial.begin(115200);
  delay(400);

  pinMode(PIN_STEP, OUTPUT);
  pinMode(PIN_DIR, OUTPUT);
  pinMode(PIN_EN, OUTPUT);
  pinMode(PIN_PUMP, OUTPUT);
  pinMode(PIN_LIM_TOP, INPUT_PULLUP);
  pinMode(PIN_LIM_BOT, INPUT_PULLUP);
  pinMode(PIN_FLOAT, INPUT_PULLUP);
  if (HAS_WARN_FLOAT) pinMode(PIN_FLOAT_WARN, INPUT_PULLUP);
  pinMode(PIN_LED_Y, OUTPUT);
  pinMode(PIN_LED_R, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

#if MOTOR_USE_EN
  digitalWrite(PIN_EN, EN_LEVEL_OFF);   // driver OFF dulu
  motorEnabled = false;
#else
  digitalWrite(PIN_EN, LOW);            // ENA tidak dipakai (TB6600 selalu aktif)
  motorEnabled = true;                  // status motorOn = driver aktif
#endif
  digitalWrite(PIN_STEP, LOW);
  digitalWrite(PIN_DIR, LOW);
  digitalWrite(PIN_PUMP, LOW);
  digitalWrite(PIN_LED_Y, LOW);
  digitalWrite(PIN_LED_R, LOW);
  digitalWrite(PIN_BUZZER, LOW);

  loadSettings();

  if (!LittleFS.begin(true)) Serial.println("LittleFS gagal!");

  setenv("TZ", TZ_WIB, 1);
  tzset();

  WiFi.setHostname("spraybot");
  startAP();

  if (staSsid.length() > 0) {
    WiFi.begin(staSsid.c_str(), prefs.getString("pass", "").c_str());
    staTrying  = true;
    staStartMs = millis();
    staLastTry = millis();
  }

  if (MDNS.begin("spraybot")) {
    MDNS.addService("http", "tcp", 80);
    Serial.println("mDNS: http://spraybot.local");
  }

  server.on("/",             handleRoot);
  server.on("/api/status",   handleStatus);
  server.on("/api/jog",      handleJog);
  server.on("/api/speed",    handleSpeed);
  server.on("/api/home",     handleHome);
  server.on("/api/setmax",   handleSetMax);
  server.on("/api/pump",     handlePump);
  server.on("/api/pump/off", handlePumpOff);
  server.on("/api/run",      handleRun);
  server.on("/api/row",      handleRowStart);
  server.on("/api/stop",     handleStop);
  server.on("/api/logs",     handleLogs);
  server.on("/api/wifi",     handleWifi);
  server.on("/api/forget",   handleForget);
  server.on("/api/time",     handleTime);
  server.on("/api/cal",      handleCal);
  server.on("/api/timing",   handleTiming);
  server.on("/api/step",     handleStep);
  server.on("/api/spin",     handleSpin);
  server.on("/api/tank",     handleTank);

  // captive portal: semua URL asing diarahkan ke dashboard
  server.onNotFound([]() {
    String uri = server.uri();
    if (uri.startsWith("/api/")) {
      server.send(404, "application/json", "{\"error\":\"not found\"}");
    } else {
      server.sendHeader("Location", "http://192.168.4.1/", true);
      server.send(302, "text/plain", "");
    }
  });

  server.begin();

  // OTA: update firmware lewat WiFi tanpa kabel
  ArduinoOTA.setHostname("spraybot");
  ArduinoOTA.setPassword("spraybot123");
  ArduinoOTA.begin();

  Serial.println("SprayBot siap.");
  Serial.println("Buka http://192.168.4.1 (mode hotspot)");
}

/* ============================================================
   LOOP
   ============================================================ */
void loop() {
  ArduinoOTA.handle();
  dns.processNextRequest();
  server.handleClient();

  motionTick();

  // lanjutkan sweep setelah jeda ujung (kecuali sedang fase jeda lahan)
  if (mode == MODE_SWEEP && !moving && sweepNext &&
      !(rowMode && rowPhase == 2) &&
      (int32_t)(millis() - sweepWaitMs) >= 0) {
    uint8_t n = sweepNext;
    sweepNext = 0;
    if (n == 1) startMove((long)maxSteps, intervalForDuration(upMs));
    else        startMove(0, intervalForDuration(downMs));
  }

  // putar berdurasi: berhenti tepat saat waktunya habis
  if (spinOn && (int32_t)(millis() - spinEndMs) >= 0) {
    spinOn = false;
    stopMotor();
    if (mode == MODE_SPIN) mode = MODE_IDLE;
  }

  updateWater();
  pumpTick();
  buzzerTick();

  // mode lahan: bergantian aktif (semprot+gerak) <-> jeda (mati+diam)
  if (rowMode && rowPhase && (int32_t)(millis() - rowEndMs) >= 0) {
    if (rowPhase == 1) {
      stopPumpCycle();
      stopMotor();
      sweepNext = 0;
      rowPhase  = 2;
      rowEndMs  = millis() + rowGapMs;
    } else {
      rowDone++;
      if (rows > 0 && rowDone >= rows) {
        rowMode    = false;
        rowPhase   = 0;
        mode       = MODE_IDLE;
        sweepPhase = 0;
        sweepNext  = 0;
      } else {
        rowPhase = 1;
        rowEndMs = millis() + rowActiveMs;
        startPumpCycle();
        if (!moving) {
          if (sweepPhase == 2)
            startMove(0, intervalForDuration(downMs));
          else
            startMove((long)maxSteps, intervalForDuration(upMs));
        }
      }
    }
  }

  dhtTick();
  staTick();
  timeTick();

  // jog otomatis berhenti kalau ketahan > 180 detik (langkah penuh bisa 40 detik)
  if (mode == MODE_JOG && moving && (uint32_t)(millis() - jogStartMs) > 180000UL) {
    stopMotor();
    mode = MODE_IDLE;
  }

  // pengaman: homing tidak boleh jalan terus kalau limit switch tidak ada.
  // batas = waktu tempuh penuh + 15 detik
  uint32_t homeLimitMs = (uint32_t)((uint64_t)maxSteps * stepIntervalUs / 1000ULL) + 15000UL;
  if (mode == MODE_HOME && moving && (uint32_t)(millis() - jogStartMs) > homeLimitMs) {
    stopMotor();
    curPos = 0;
    mode = MODE_IDLE;
    Serial.println("Homing timeout - cek limit switch bawah!");
  }
}
