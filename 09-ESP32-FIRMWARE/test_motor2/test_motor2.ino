/* ============================================================
   TEST MOTOR 2 - DIAGNOSA "cuma gerak sedikit"
   ------------------------------------------------------------
   Sketsa ini memutar motor pelan sekali, lalu makin cepat.
   Tujuannya mencari di kecepatan berapa motor mulai gagal.

   TIDAK ada library, tidak ada WiFi, tidak ada halaman web.

   Board : ESP32 Dev Module
   Serial Monitor : 115200

   TAHAP 1  200 langkah/detik  (0,12 putaran/detik)  - sangat pelan
   TAHAP 2  400 langkah/detik  (0,25 putaran/detik)
   TAHAP 3  800 langkah/detik  (0,50 putaran/detik)
   TAHAP 4 1600 langkah/detik  (1,00 putaran/detik)
   TAHAP 5  400 langkah/detik  arah kebalik

   Motor : NEMA 23 + driver TB6600 (common cathode, ENA tidak dipakai)
   Tiap tahap = 1 putaran penuh (1600 langkah pada 1/8 microstep).
   Serial menampilkan nama tahap sebelum bergerak.
   ============================================================ */

#define PIN_STEP 26   // -> TB6600 PUL+
#define PIN_DIR  27   // -> TB6600 DIR+
#define PIN_EN   25   // ENA tidak disambung pada wiring final

#define EN_ON   LOW            // common cathode: LOW = driver hidup (ENA+ ke GPIO25)
#define PULSE_US 30UL          // lebar pulsa, lebar = aman untuk opto

static const uint16_t STEPS_REV = 1600;   // 1 putaran penuh @ 1/8 mikrostep

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println("=== TEST MOTOR 2 : diagnostik kecepatan ===");
  Serial.println("STEP=26  DIR=27  EN=25   (1/8 mikrostep, 1600 langkah/putaran)");
  Serial.println();

  pinMode(PIN_STEP, OUTPUT);
  pinMode(PIN_DIR,  OUTPUT);
  pinMode(PIN_EN,   OUTPUT);
  digitalWrite(PIN_EN, EN_ON);
  digitalWrite(PIN_STEP, LOW);
  digitalWrite(PIN_DIR, HIGH);
  delay(200);
}

// gerakkan n langkah pada kecepatan sps
// mengembalikan lama waktu sebenarnya (ms)
uint32_t gerak(uint16_t n, uint32_t sps, boolean keAtas) {
  uint32_t interval = 1000000UL / sps;
  if (interval < PULSE_US + 5) interval = PULSE_US + 5;

  digitalWrite(PIN_DIR, keAtas ? HIGH : LOW);
  delayMicroseconds(30);

  uint32_t t0 = micros();
  for (uint16_t i = 0; i < n; i++) {
    digitalWrite(PIN_STEP, HIGH);
    delayMicroseconds(PULSE_US);
    digitalWrite(PIN_STEP, LOW);
    delayMicroseconds(interval - PULSE_US);
  }
  return (micros() - t0) / 1000UL;
}

void tahap(uint16_t sps, boolean keAtas, const char *nama) {
  uint32_t lama = gerak(STEPS_REV, sps, keAtas);
  uint32_t seharusnya = (uint32_t)STEPS_REV * 1000000UL / sps / 1000UL;

  Serial.print(nama);
  Serial.print(" : ");
  Serial.print(sps);
  Serial.print(" langkah/dtk, 1 putaran, perlu ");
  Serial.print(lama);
  Serial.print(" ms (harusnya ");
  Serial.print(seharusnya);
  Serial.println(" ms)");
  delay(800);
}

void loop() {
  Serial.println("--- mulai ---");
  tahap( 200, true,  "TAHAP 1 pelan ");
  tahap( 400, true,  "TAHAP 2       ");
  tahap( 800, true,  "TAHAP 3       ");
  tahap(1600, true,  "TAHAP 4 cepat ");
  tahap( 400, false, "TAHAP 5 balik ");
  Serial.println("--- ulang dari tahap 1 ---");
  Serial.println();
  delay(2000);
}
