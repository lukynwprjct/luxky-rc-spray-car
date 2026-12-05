# SprayBot — ESP32 Controller

Kontrol motor spray mobil: stepper naik/turun, pompa, sensor DHT22, semua lewat
halaman web. ESP32 bikin hotspot sendiri, jadi bisa dipakai di lokasi mana pun
tanpa perlu WiFi router.

```
09-ESP32-FIRMWARE/
├── spraybot.ino         <- sketch utama
├── web_ui.h             <- halaman dashboard (HTML/CSS/JS)
├── build.py             <- gabungkan jadi 1 file (untuk ArduinoDroid)
├── dist/spraybot/       <- hasil gabungan, siap upload
├── ARDUINOIDROID.md     <- panduan upload dari HP
└── README.md
```

---

## 1. Fitur

| Fitur | Keterangan |
|---|---|
| Hotspot sendiri | SSID `SprayBot-XXXX`, password `spraybot123`, buka `192.168.4.1` |
| Config WiFi dari web | Simpan SSID/password, ESP32 restart & connect otomatis |
| Stepper naik/turun | ULN2003 + motor 5 V geared, durasi dalam **detik** (0,5–600 s) |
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

### Stepper 5 V geared + ULN2003

| ULN2003 | ESP32 | Kabel motor |
|---|---|---|
| IN1 | GPIO26 | biru |
| IN2 | GPIO27 | pink |
| IN3 | GPIO25 | kuning |
| IN4 | GPIO14 | oranye |
| COM / + | **5 V** (buck) | — |
| GND | GND | — |

- Motor **5 V**, bukan 12 V. Board ULN2003 diberi 5 V dari buck converter.
- Jumper board ULN2003 harus **ON**.
- Firmware memakai half-step 8 fase, lalu melepas coil setelah 0,9 detik diam.
- Jangan cabut/colok motor saat daya nyala.

Parameter motor:

| Item | Nilai |
|---|---|
| Steps per putaran output | 512 (32 step × 1/16 gearing) |
| Pulley GT2 20T | 40 mm per putaran |
| Langkah 1200 mm | ±30 putaran = ±15.360 step |
| Kecepatan aman | ≤ 500 step/detik (interval ≥ 2000 µs) |
| Waktu tempuh penuh | ±30 detik (tergantung beban) |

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
tangki 5 L ÷ pompa 3 L/menit = 6000 detik. Setelah isi ulang, tekan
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

> Motor 5 V geared ini **pelan dan torsinya kecil**. Kedua carriage harus
> benar-benar seimbang. Kalau tidak seimbang, motor kehilangan langkah dan posisi
> meleset — limit switch tetap menyelamatkan, tapi kalibrasi jadi tidak akurat.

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
GET /api/cal?max=16000
GET /api/timing?up=30&down=28&dwell=0.4&on=5&off=2&passes=1&active=30&gap=10&rows=0
GET /api/row
GET /api/tank?reset=1
GET /api/coil?n=0..7        (tes 1 fase, 5 detik)
GET /api/coil?off=1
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
mentah limit switch), `coilOn` / `coilPhase` (kondisi coil ULN2003).

Untuk mendiagnosis motor tanpa multimeter: panggil `/api/coil?n=0` sampai `n=7`
satu per satu. Motor harus bergerak sedikit tiap fase. Kalau tidak, masalah di
wiring/board, bukan firmware.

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
| Motor diam, cuma getar | kabel motor urutan salah, atau tegangan kurang dari 5 V |
| Motor berputar tapi tidak mengangkat | carriage tidak seimbang / belt terlalu kencang — motor 5 V stall |
| Motor gerak tapi arah kebalik | tukar IN1↔IN4, atau ubah arah di `startMove` |
| Motor sangat lambat | normal untuk geared 5 V; naikkan durasi, jangan paksa kecepatan |
| ULN2003 panas | board diberi 12 V — harus 5 V |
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
