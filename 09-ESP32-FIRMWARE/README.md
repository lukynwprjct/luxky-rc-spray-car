# SprayBot — ESP32 Controller

Kontrol motor spray mobil: stepper naik/turun, pompa, sensor DHT22, semua lewat
halaman web. ESP32 bikin hotspot sendiri, jadi bisa dipakai di lokasi mana pun
tanpa perlu WiFi router.

```
09-ESP32-FIRMWARE/
├── spraybot.ino         <- sketch utama
├── web_ui.h             <- halaman dashboard (HTML/CSS/JS)
├── build.py             <- gabungkan jadi 1 file (untuk ArduinoDroid)
├── buat_preview.py      <- bikin preview HTML untuk dilihat di browser
├── dist/spraybot/       <- hasil gabungan, siap upload
├── dist/preview-dashboard.html  <- tampilan saja, data contoh
├── ARDUINOIDROID.md     <- panduan upload dari HP
└── README.md
```

---

## 1. Fitur

| Fitur | Keterangan |
|---|---|
| Hotspot sendiri | SSID `SprayBot-XXXX`, password `spraybot123`, buka `192.168.4.1` |
| Config WiFi dari web | Simpan SSID/password, ESP32 restart & connect otomatis |
| Stepper naik/turun | NEMA 23 + TB6600 (STEP/DIR), 1/8 microstep, durasi dalam **detik** |
| Kalibrasi | `Home` (cari titik nol) + `Set Max` + durasi naik/turun/jeda disimpan di NVS |
| Pompa | Relay, siklus **nyala X detik / mati Y detik** bisa diatur |
| RUN | Pompa + stepper jalan bersamaan, jumlah bolak-balik bisa diatur |
| Mode Lahan | Aktif (semprot + nozzle gerak) ↔ jeda (pompa mati + nozzle diam) |
| DHT22 | Suhu & kelembapan tampil realtime |
| Level air | Float switch NC: pompa mati otomatis, LED merah + buzzer |
| Estimasi tangki | Persentase dari lama pompa menyala, LED kuning saat sisa ≤ 25 % |
| Riwayat | Tanggal, jam, durasi, suhu, kelembapan, tinggi — tersimpan di flash |
| Jam | NTP otomatis kalau ada internet, atau sinkron dari jam HP |

---

## 2. Wiring

### Motor NEMA 23 + driver TB6600 (wiring final `cara-pasang-6`)

| TB6600 | ESP32 / daya | Keterangan |
|---|---|---|
| PUL+ | GPIO26 | pulsa langkah |
| DIR+ | GPIO27 | arah putar |
| PUL− dan DIR− | GND ESP32 | disatukan (common cathode) |
| ENA+ dan ENA− | **kosong** | driver selalu aktif |
| VCC | +12–24 V PSU/baterai (9–42 V) | jangan 5 V; 24 V lebih baik untuk torsi NEMA 23 |
| GND | − PSU | ground bersama ESP32 |
| A+ / A− | kumparan A | cek pasangan dengan multimeter |
| B+ / B− | kumparan B | cek pasangan dengan multimeter |

**DIP switch (6 saklar):**

- **Microstep S1–S3:** `OFF ON OFF` = 1/8 step = **1600 pulse/rev** (umum pada
  modul TB6600/TB67S109). Cek tabel di badan modul karena urutan bisa beda batch;
  kalau berbeda, ikuti tabel modul. Kalau microstep diubah, ubah `MM_PER_STEP` di
  `web_ui.h` dan kalibrasi ulang `Set Max`.
- **Arus S4–S6:** pakai baris **3,0 A** (NEMA 23 57DNH ±3 A; umumnya `OFF ON OFF`
  di tabel modul — cocokkan dengan tulisan di badan modul). Jangan mulai dari
  1,0/1,5 A: motor NEMA 23 hanya akan getar atau diam. TB6600 maksimal 3,5 A
  kontinu, jadi jangan pakai motor di atas itu.
- Tidak ada potensiometer/Vref; arus dan microstep hanya dari DIP.

**Yang perlu diingat:**

1. Firmware memakai `MOTOR_USE_EN 0` karena ENA tidak disambung. GPIO25 dibiarkan
   LOW. Driver tetap aktif saat diam (TB6600 umumnya mengurangi arus otomatis
   saat tidak ada pulsa), sehingga carriage vertikal tidak kehilangan torsi tahan.
2. Kalau memakai A4988/DRV8825 atau menyambung ENA TB6600 (`ENA+` → GPIO25,
   `ENA−` → GND), set `MOTOR_USE_EN 1` di firmware. Polaritas default sudah
   `EN_LEVEL_ON LOW`, `EN_LEVEL_OFF HIGH` (aktif LOW).
3. **Jangan cabut/colok kabel motor saat daya nyala** — driver bisa rusak.
4. Kabel sinyal 3,3 V dari ESP32 umumnya cukup untuk opto TB6600. Kalau langkah
   sering hilang di kecepatan tinggi, tambahkan level shifter 3,3 V → 5 V atau
   pakai wiring common anode 5 V lama.
5. NEMA 23 3 A + pompa + ESP32 butuh suplai dengan cadangan arus cukup (≥ 4–5 A
   puncak). Kalau memakai aki 12 V 5 Ah, pantau tegangan saat motor start; suplai
   motor 24 V terpisah (GND disatukan) memberi torsi jauh lebih baik di kecepatan.

Parameter motor:

| Item | Nilai |
|---|---|
| Motor | NEMA 23 (57 mm), 1,8°/step, 200 step/putaran (mis. 57DNH 3 A) |
| Langkah per putaran (1/8) | 1600 |
| Pulley GT2 20T | 40 mm per putaran |
| Resolusi | 40 langkah/mm (0,025 mm) |
| Langkah 1200 mm | ±48.000 step |
| Kecepatan maksimum firmware | **4.000 step/detik** (interval ≥ 250 µs) |
| Waktu tempuh penuh minimum | 12 detik untuk 48.000 step |
| Waktu tempuh default | ±40 detik naik (±1.200 step/detik) |
| Driver saat idle | tetap aktif (ENA kosong; 0,9 s auto-off hanya jika `MOTOR_USE_EN 1`) |

Urutan kabel motor: identifikasi dengan multimeter — dua kabel yang saling
berhubungan (hambatan kumparan NEMA 23 biasanya ±1 Ω) adalah satu kumparan.
Pasang pasangan itu ke A+/A− dan pasangan lainnya ke B+/B−. Kalau arah putar
terbalik, tukar salah satu pasangan atau balik polaritas.

> Masih memakai A4988/DRV8825? Set `MOTOR_USE_EN 1` (EN aktif LOW), sambungkan
> EN ke GPIO25, dan setel Vref = I_target × 0,4 (1,7 A → 0,68 V). Firmware tetap
> jalan, tetapi batas kecepatan 4.000 step/detik dan dokumentasi utama di sini
> adalah untuk NEMA 23 + TB6600.

### Limit switch (2 buah, NO)

| Switch | ESP32 |
|---|---|
| Atas | GPIO32 → GND |
| Bawah | GPIO33 → GND |

Pakai `INPUT_PULLUP`, jadi tidak perlu resistor. Tekan = LOW.
**Wajib dipasang** — dipakai untuk titik nol dan pengaman.

### Relay pompa

| Relay | ESP32 |
|---|---|
| IN | GPIO13 |
| VCC | 5V |
| GND | GND |

### DHT22

| DHT22 | ESP32 |
|---|---|
| VCC | 3V3 |
| DATA | GPIO4 (tambah resistor 10k ke 3V3) |
| GND | GND |

### Float switch + LED + buzzer

| Komponen | ESP32 |
|---|---|
| Float switch (NC, reed vertikal) | GPIO18 → GND |
| Float switch kedua (opsional) | GPIO19 → GND, set `HAS_WARN_FLOAT 1` |
| LED kuning | GPIO21 → 220Ω → LED → GND |
| LED merah | GPIO22 → 220Ω → LED → GND |
| Buzzer aktif | GPIO23 → GND |

`INPUT_PULLUP`: air cukup = LOW, air kritis = HIGH. Pompa mati otomatis saat kritis,
LED merah nyala, buzzer beep. Pompa boleh nyala lagi setelah air di atas batas.

Satu float switch saja sudah cukup. LED kuning menyala dari **estimasi pemakaian**:
tangki 5 L ÷ pompa 3 L/menit = 100 detik. Setelah isi ulang, tekan
**"Tangki diisi penuh"** di dashboard.

> ⚠️ Relay 220 V **jangan disentuh** kalau belum paham listrik. Modul ini pakai
> pompa DC 12 V, bukan 220 V.

---

## 3. Upload

1. Arduino IDE → **Preferences** → Additional Board Manager URLs:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. **Boards Manager** → install `esp32 by Espressif Systems`
3. Pilih board **ESP32 Dev Module**, upload speed **921600**
4. Upload salah satu:
   - `dist/spraybot/spraybot.ino` (sudah satu file, tanpa `web_ui.h`), atau
   - `spraybot.ino` + `web_ui.h` di folder yang sama

> **Tidak perlu library tambahan.** Sensor DHT22 dibaca langsung (bit-bang),
> jadi tidak butuh library Adafruit.

Buka Serial Monitor 115200 untuk melihat IP.

Kalau mengubah `spraybot.ino` atau `web_ui.h`, jalankan dulu:

```bash
python3 build.py
```

Mau lihat tampilannya tanpa upload? Jalankan `python3 buat_preview.py`, lalu buka
`dist/preview-dashboard.html` di browser. Isinya data contoh (ada bar hitam
"PREVIEW" di atas), jadi aman untuk mencoba tema dan palet.

> **Kalau Arduino IDE bilang "Sketch too big"**: pilih
> *Tools → Partition Scheme → Huge APP (3MB No OTA/1MB SPIFFS)*. Halaman web
> ikut masuk ke dalam chip, jadi ukurannya perlu ruang.

---

## 3b. Halaman web

Satu file, tanpa build step, langsung dilayani ESP32. Lima tab:

| Tab | Isi |
|---|---|
| **Dashboard** | gauge tinggi nozzle, 4 tile (air, pompa, suhu, lembap), donut tangki 5 L, riwayat |
| **Kontrol** | naik/turun/stop, pilihan langkah 1–100 mm, slider kecepatan, tes pompa |
| **Kalibrasi** | durasi naik/turun/jeda, pompa on/off, pass, Home, Set Max |
| **Lahan** | fase aktif/jeda/jumlah baris |
| **Setelan** | tema terang/gelap, 4 palet, WiFi, jam, tentang |

Tema dan palet disimpan di HP (localStorage), bukan di ESP32.

---

## 4. Cara pakai di lapangan

1. Nyalakan alat. HP cari WiFi **`SprayBot-XXXX`** → password `spraybot123`.
2. Buka browser → `http://192.168.4.1`.
3. (Opsional) Di **Pengaturan WiFi**, isi SSID + password WiFi lokasi. Simpan →
   ESP32 restart, sekarang bisa diakses lewat WiFi lokasi juga.
4. **Kalibrasi pertama kali** (wajib, karena step per mm beda tiap rakitan):
   - Tekan **Home** → motor turun sampai menyentuh limit bawah, posisi jadi 0.
   - Tahan **▲ Naik** sampai tinggi maksimum yang diinginkan.
   - Tekan **Set Max di sini** → tinggi itu jadi 100 %.
5. Isi **durasi naik penuh** dan **durasi turun penuh** (detik). Ini yang dipakai saat RUN,
   bukan step/detik. Contoh untuk 1,2 m: naik **35 s**, turun **32 s**.
6. Isi **jeda di ujung** (detik) supaya motor berhenti sebentar sebelum balik arah.
7. Isi **pompa nyala** / **pompa mati** (detik) dan **jumlah bolak-balik**.
8. Tekan **Simpan kalibrasi** → masuk NVS, tahan restart.
9. Tekan **JALANKAN** → pompa siklus nyala/mati + stepper naik-turun sesuai durasi.
10. **Mode Lahan**: isi durasi aktif (ada tanaman) dan jeda (tanpa tanaman), lalu
    **Mulai Mode Lahan**. Pompa + nozzle mati otomatis saat jeda, nyala lagi saat aktif.
11. **STOP SEMUA** kapan saja untuk menghentikan keduanya.

### Cara kalibrasi durasi
1. Tekan **Home** → posisi nol di bawah.
2. Isi durasi naik kira-kira, tekan **▲ Naik** (jog) atau RUN.
3. Kalau nozzle belum sampai atas, tambah durasi naik. Kalau mentok terlalu cepat,
   kurangi. Limit switch tetap menghentikan motor sebagai pengaman.
4. Ulangi untuk durasi turun.
5. Simpan. Tidak perlu upload ulang firmware.

Riwayat otomatis tercatat setiap kali menekan JALANKAN.

> NEMA 23 sudah kuat, tetapi tetap usahakan kedua carriage seimbang supaya arus
> kecil dan driver tidak panas. Kalau motor kehilangan langkah, cek DIP arus
> TB6600 (harus baris 3 A), turunkan kecepatan jog, atau naikkan tegangan suplai
> motor ke 24 V. Limit switch tetap menghentikan motor sebagai pengaman, tetapi
> kalibrasi bisa meleset.

---

## 5. API (buat integrasi)

```
GET /api/status
GET /api/jog?d=up|down|stop
GET /api/speed?up=300&down=350
GET /api/home
GET /api/setmax
GET /api/pump?sec=10
GET /api/pump/off
GET /api/run
GET /api/stop
GET /api/logs
GET /api/wifi?ssid=NAMA&pass=PASSWORD
GET /api/forget
GET /api/time?epoch=1700000000
GET /api/cal?max=48000
GET /api/timing?up=30&down=28&dwell=0.4&on=5&off=2&passes=1&active=30&gap=10&rows=0
GET /api/row
GET /api/tank?reset=1
GET /api/step?n=800&d=1&sps=800   (tes gerak: 800 step naik)
GET /api/step?stop=1
GET /api/spin?sec=90&dir=up|down   (putar terus selama N detik, lalu berhenti)
GET /api/spin?stop=1
```

Contoh dari Termux:

```bash
curl "http://192.168.4.1/api/status"
curl "http://192.168.4.1/api/run"
curl "http://192.168.4.1/api/stop"
curl "http://192.168.4.1/api/tank?reset=1"
```

Field tambahan di `/api/status`: `usedSec` (detik pompa), `tankPct` (sisa %),
`water` (float kritis), `waterWarn` (LED kuning), `limTop` / `limBot` (status
mentah limit switch), `motorOn` (driver TB6600 dianggap aktif; dengan
`MOTOR_USE_EN 0` nilainya selalu `true`).

Untuk mendiagnosis motor tanpa multimeter, panggil `/api/step?n=200&d=1`
(naik 200 step) lalu `/api/step?n=200&d=-1` (turun 200 step). Motor harus
berputar halus. Kalau bergetar tapi tidak berputar, biasanya urutan kabel
kumparan salah atau DIP arus TB6600 masih 1,0/1,5 A. Kalau sama sekali diam,
cek VCC TB6600, DIP microstep/arus, kabel PUL+/DIR+, dan ground bersama.

---

## 6. Update firmware tanpa kabel (OTA)

Setelah firmware pertama masuk, update berikutnya tidak perlu colok USB:

1. ESP32 harus terhubung ke WiFi yang sama dengan komputer.
2. Arduino IDE → **Tools → Port** → pilih `spraybot at 192.168.4.1`
   (atau IP-nya di jaringan lokal).
3. Password OTA: `spraybot123`
4. Upload seperti biasa.

---

## 7. Troubleshooting

| Gejala | Penyebab / solusi |
|---|---|
| Motor diam, cuma getar | urutan kabel kumparan salah, atau DIP arus TB6600 belum 3 A — pasangkan A+/A− dan B+/B− sesuai multimeter |
| Motor tidak bergerak sama sekali | VCC TB6600 belum dapat 12–24 V, PUL+/DIR+ salah pin, ground tidak disatukan, atau DIP microstep di posisi NC |
| Motor berputar tapi tidak mengangkat | belt terlalu kencang / carriage tidak seimbang, arus DIP kurang, atau tegangan suplai motor terlalu rendah |
| Motor gerak tapi arah kebalik | tukar salah satu pasangan kabel motor, atau balik `PIN_DIR` |
| Motor kehilangan langkah saat mulai/cepat | turunkan kecepatan jog, cek arus DIP 3 A, pendekkan kabel motor, atau naikkan suplai motor ke 24 V |
| TB6600 sangat panas / mati sendiri | arus DIP terlalu tinggi untuk motor, ventilasi kurang, atau motor melebihi 3,5 A |
| Home tidak berhenti | Limit switch tidak terbaca — cek wiring, harus LOW saat ditekan |
| Suhu/kelembapan `--` | DHT22 salah pin / butuh pull-up 10k / kabel terlalu panjang |
| Pompa nyala terus | Relay aktif LOW — ganti `digitalWrite` jadi terbalik |
| Tidak bisa buka 192.168.4.1 | HP balik ke data seluler — matikan data, atau lupa jaringan lama |
| Persentase tangki tidak turun | pompa tidak terdeteksi nyala — cek relay dan `pumpOn` di `/api/status` |
| Jam salah | Tekan **Sinkron jam dari HP**, atau sambungkan ke WiFi berinternet |

---

## 8. Catatan pengembangan

- Belum ada: E-Stop di firmware, sensor jarak JSN-SR04T, solenoid otomatis,
  water level load cell.
- `HAS_WARN_FLOAT 1` mengaktifkan float switch kedua di GPIO19 untuk peringatan
  level, menggantikan estimasi waktu.
