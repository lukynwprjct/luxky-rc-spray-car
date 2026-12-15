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
| Stepper naik/turun | NEMA 17 4401 + A4988 (STEP/DIR), durasi dalam **detik** (0,5–600 s) |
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

### Motor NEMA 17 4401 + driver A4988

| A4988 | ESP32 | Keterangan |
|---|---|---|
| STEP | GPIO26 | pulsa langkah |
| DIR | GPIO27 | arah putar |
| EN | GPIO25 | aktif **LOW** |
| VDD | 3V3 | logika driver (3,0–5,5 V, aman untuk ESP32) |
| GND | GND | ground bersama |
| VMOT | **12 V** baterai | daya motor |
| GND (sebelah VMOT) | GND | ground daya |
| 1A / 1B / 2A / 2B | motor | pasangan kumparan, jangan tertukar |
| MS1 / MS2 / MS3 | H / H / L | jumper fisik = mikrostep 1/8 |
| RESET + SLEEP | disambung | keduanya ke 5 V/3V3, jangan dibiarkan lepas |

Wajib:

1. **Kapasitor 100 µF / 25 V** antara VMOT dan GND, sedekat mungkin dengan modul.
   Tanpa ini driver bisa mati saat motor mulai berputar.
2. **Setel Vref** sebelum motor dipakai:
   ```text
   Vref = I_target × 0,4      (modul Rsense 0,05 Ω)
   1,7 A -> 0,68 V            1,25 A -> 0,50 V
   ```
   Mulai dari **0,50 V** (±1,25 A). Naikkan hanya kalau motor kehilangan langkah.
   Ukur di pin Vref dengan multimeter, potensiometer diputar pelan.
3. **Heatsink** terpasang, kipas kecil lebih baik. A4988 tanpa heatsink pada 1,7 A
   akan kepanasan dan mati sendiri.
4. **Jangan cabut/colok kabel motor saat daya nyala** — driver langsung rusak.

Parameter motor:

| Item | Nilai |
|---|---|
| Motor | NEMA 17 tipe 4401, 12 V, 1,7 A/fasa, 0,42 Nm |
| Langkah per putaran (1/8) | 1600 |
| Pulley GT2 20T | 40 mm per putaran |
| Resolusi | 40 langkah/mm (0,025 mm) |
| Langkah 1200 mm | ±48.000 step |
| Kecepatan maksimum firmware | 6.666 step/detik (interval ≥ 150 µs) |
| Waktu tempuh penuh | ±40 detik pada 1.200 step/detik |
| Driver mati otomatis | 0,9 detik setelah berhenti (pin EN HIGH) |

Urutan kabel motor: identifikasi dengan multimeter — dua kabel yang saling
berhubungan (ada hambatan ±1–3 Ω) adalah satu kumparan. Pasang pasangan itu ke
1A/1B dan pasangan lainnya ke 2A/2B. Kalau arah putar terbalik, tukar salah satu
pasangan atau balik polaritas.


### Alternatif: driver opto TB6600-style (DC 9–42 V)

Kalau memakai modul *Microstep Driver* dengan terminal ENA±/DIR±/PUL±:

| Driver | ESP32 |
|---|---|
| PUL+ / DIR+ / ENA+ | 5 V (satu titik) |
| PUL− | GPIO26 |
| DIR− | GPIO27 |
| ENA− | GPIO25 |
| VCC / GND | 5 V / GND |
| V+ / V− | 12 V |

- DIP: S1 ON, S2 OFF, S3 OFF (= 1/8, 1600 pulse/rev) dan S4 ON, S5 ON, S6 OFF (1,5 A).
- Tidak ada Vref; arus diatur DIP, bukan potensiometer.
- `EN_LEVEL_ON` di firmware default **HIGH** untuk driver opto. Untuk A4988 ganti jadi LOW.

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

> Motor NEMA 17 sudah kuat, tetapi tetap usahakan kedua carriage seimbang supaya
> arus kecil dan driver tidak panas. Kalau motor kehilangan langkah, naikkan Vref
> sedikit atau turunkan kecepatan jog. Limit switch tetap menghentikan motor
> sebagai pengaman, tetapi kalibrasi bisa meleset.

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
mentah limit switch), `motorOn` (driver A4988 sedang aktif).

Untuk mendiagnosis motor tanpa multimeter, panggil `/api/step?n=200&d=1`
(naik 200 step) lalu `/api/step?n=200&d=-1` (turun 200 step). Motor harus
berputar halus. Kalau bergetar tapi tidak berputar, biasanya urutan kabel
kumparan salah. Kalau sama sekali diam, cek Vref, EN, dan kapasitor VMOT.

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
| Motor diam, cuma getar | urutan kabel kumparan salah — pasangkan 1A/1B dan 2A/2B sesuai multimeter |
| Motor tidak bergerak sama sekali | EN tidak terhubung, Vref = 0, atau VMOT tanpa 12 V |
| Motor berputar tapi tidak mengangkat | belt terlalu kencang / carriage tidak seimbang; naikkan Vref ke 0,6 V |
| Motor gerak tapi arah kebalik | tukar salah satu pasangan kabel motor, atau balik `PIN_DIR` |
| Motor kehilangan langkah saat mulai | turunkan kecepatan jog, pastikan kapasitor 100 µF terpasang |
| A4988 sangat panas / mati sendiri | Vref terlalu tinggi — turunkan ke 0,5 V dan pasang heatsink |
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
