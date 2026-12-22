/* ============================================================
   TEST MOTOR - paling kecil, tanpa library apa pun
   ------------------------------------------------------------
   Tujuan: membuktikan motor bisa berputar halus SEBELUM
   memakai firmware besar (spraybot.ino).

   Tidak ada WiFi, tidak ada halaman web, tidak ada DHT.
   Hanya STEP / DIR / EN. Jadi kalau file ini MASIH error,
   masalahnya di board/port Arduino, bukan di kode.

   Board : ESP32 Dev Module
   Upload: tombol Upload biasa (tidak perlu Huge APP)
   Serial Monitor: 115200

   Motor : NEMA 23 + driver TB6600 (common cathode, ENA tidak dipakai)
   Gerakan: 5 detik naik -> diam 2 detik -> 5 detik turun -> ulang
   Kecepatan: 800 langkah/detik, 1/8 microstep = 0,5 putaran/detik
   ============================================================ */

#define PIN_STEP 26   // -> TB6600 PUL+
#define PIN_DIR  27   // -> TB6600 DIR+
#define PIN_EN   25   // ENA tidak disambung pada wiring final

#define EN_ON     LOW    // common cathode: LOW = driver hidup (ENA+ ke GPIO25)
#define EN_OFF    HIGH   // kalau ENA tidak dipakai, GPIO25 tetap LOW dan aman

#define SPS        800UL        // langkah per detik
#define STEP_US    (1000000UL / SPS)   // 1250 us per langkah
#define PULSE_US   20UL         // lebar pulsa STEP (TB6600 opto butuh >= 5 us)
#define RUN_MS     5000UL      // lama putar satu arah
#define JEDA_MS    2000UL      // diam antar arah

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("TEST MOTOR - ESP32 + driver STEP/DIR");
  Serial.println("STEP=GPIO26  DIR=GPIO27  EN=GPIO25");
  Serial.print("Kecepatan: ");
  Serial.print(SPS);
  Serial.println(" langkah/detik");

  pinMode(PIN_STEP, OUTPUT);
  pinMode(PIN_DIR,  OUTPUT);
  pinMode(PIN_EN,   OUTPUT);
  digitalWrite(PIN_EN, EN_ON);      // driver aktif
  digitalWrite(PIN_STEP, LOW);
  digitalWrite(PIN_DIR, HIGH);
}

void putar(uint32_t lamaMs, boolean keAtas) {
  digitalWrite(PIN_DIR, keAtas ? HIGH : LOW);
  delayMicroseconds(20);            // DIR harus stabil sebelum pulsa pertama

  Serial.print("putar ");
  Serial.print(keAtas ? "NAIK" : "TURUN");
  Serial.print(" selama ");
  Serial.print(lamaMs / 1000);
  Serial.println(" detik");

  uint32_t mulai = millis();
  uint32_t langkah = 0;
  while (millis() - mulai < lamaMs) {
    digitalWrite(PIN_STEP, HIGH);
    delayMicroseconds(PULSE_US);
    digitalWrite(PIN_STEP, LOW);

    // sisa waktu interval, jangan pakai delay() penuh supaya tetap presisi
    uint32_t sisa = STEP_US - PULSE_US;
    if (sisa > 2) delayMicroseconds(sisa - 2);

    langkah++;
    if ((langkah % 400) == 0) {     // tiap 0,5 putaran cetak titik
      Serial.print('.');
    }
  }
  Serial.println();
}

void loop() {
  putar(RUN_MS, true);              // naik
  delay(JEDA_MS);
  putar(RUN_MS, false);             // turun
  delay(JEDA_MS);
}
