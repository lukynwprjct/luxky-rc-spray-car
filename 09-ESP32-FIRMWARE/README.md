# SprayBot — ESP32 Controller

Kontrol motor spray mobil: stepper naik/turun, pompa, sensor DHT22, semua lewat
halaman web. ESP32 bikin hotspot sendiri, jadi bisa dipakai di lokasi mana pun
tanpa perlu WiFi router.

```
~/esp32/spraybot/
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
| Stepper naik/turun | Durasi naik & turun diatur dalam **detik** (0,5–600 s), bukan step/s |
| Kalibrasi | `Home` (cari titik nol) + `Set Max` + durasi naik/turun/jeda disimpan di NVS |
| Pompa | Relay, siklus **nyala X detik / mati Y detik** bisa diatur |
| RUN | Pompa + stepper jalan bersamaan, jumlah bolak-balik bisa diatur |
| Mode Lahan | Aktif (semprot + nozzle gerak) ↔ jeda (pompa mati + nozzle diam), durasi per fase diatur |
| DHT22 | Suhu & kelembapan tampil realtime |
| Level air | Float switch NC: pompa mati otomatis, LED merah + buzzer saat kritis |
| Riwayat | Tanggal, jam, durasi, suhu, kelembapan, tinggi — tersimpan di flash |
| Jam | NTP otomatis kalau ada internet, atau sinkron dari jam HP |

---

## 2. Wiring

### Stepper (driver A4988 / DRV8825)

| Driver | ESP32 |
|---|---|
| STEP | GPIO26 |
| DIR | GPIO27 |
| EN | GPIO25 |
| GND (logic) | GND |
| VDD | 3V3 |
| VMOT | +12V/24V adaptor |
| GND (motor) | GND adaptor |

Tambahkan **kapasitor 100 µF** antara VMOT dan GND dekat driver.
Atur **Vref** driver sesuai arus motor (mis. NEMA17 1.5A → Vref ≈ 0.75V untuk A4988
dengan Rs=0.1Ω). Jangan colok/lepas motor saat daya nyala.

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
| VCC | VIN / 5V |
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
| Float switch (NC) | GPIO18 → GND |
| Float switch 15% (opsional) | GPIO19 → GND, set `HAS_WARN_FLOAT 1` |
| LED kuning | GPIO21 → 220Ω → LED → GND |
| LED merah | GPIO22 → 220Ω → LED → GND |
| Buzzer aktif | GPIO23 → GND |

`INPUT_PULLUP`: air cukup = LOW, air kritis = HIGH. Pompa mati otomatis saat kritis,
LED merah nyala, buzzer beep. Pompa boleh nyala lagi setelah air di atas batas.

> ⚠️ Sisi 220V relay/contactor **jangan disentuh** kalau belum paham listrik.
> Pakai relay yang ratingnya di atas arus pompa, dan beri grounding.

---

## 3. Upload

1. Arduino IDE → **Preferences** → Additional Board Manager URLs:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. **Boards Manager** → install `esp32 by Espressif Systems`
3. Pilih board **ESP32 Dev Module**, upload speed **921600**
4. Upload `spraybot.ino`

> **Tidak perlu library tambahan.** Sensor DHT22 dibaca langsung (bit-bang),
> jadi tidak butuh library Adafruit.

Buka Serial Monitor 115200 untuk melihat IP.

---

## 4. Cara pakai di lapangan

1. Nyalakan alat. HP cari WiFi **`SprayBot-XXXX`** → password `spraybot123`.
2. Buka browser → `http://192.168.4.1`.
3. (Opsional) Di **Pengaturan WiFi**, isi SSID + password WiFi lokasi. Simpan →
   ESP32 restart, sekarang bisa diakses lewat WiFi lokasi juga.
4. **Kalibrasi pertama kali:**
   - Tekan **Home** → stepper turun sampai menyentuh limit bawah, posisi jadi 0.
   - Tahan **▲ Naik** sampai tinggi maksimum yang diinginkan.
   - Tekan **Set Max di sini** → tinggi itu jadi 100%.
5. Isi **durasi naik penuh** dan **durasi turun penuh** (detik). Ini yang dipakai saat RUN,
   bukan step/detik. Contoh: naik 15 s, turun 12 s.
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

---

## 5. API (buat integrasi)

```
GET /api/status
GET /api/jog?d=up|down|stop
GET /api/speed?up=1200&down=1500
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
GET /api/cal?max=4000
GET /api/timing?up=15&down=12&dwell=0.4&on=5&off=2&passes=1&active=30&gap=10&rows=0
GET /api/row
```

Contoh dari Termux:

```bash
curl "http://192.168.4.1/api/status"
curl "http://192.168.4.1/api/run"
curl "http://192.168.4.1/api/stop"
```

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
| Motor tidak gerak, cuma getar | Vref driver kurang, atau kabel motor salah urutan |
| Motor gerak tapi arah kebalik | Tukar `PIN_DIR` HIGH/LOW, atau balik 2 kabel motor |
| Home tidak berhenti | Limit switch tidak terbaca — cek wiring, harus LOW saat ditekan |
| Suhu/kelembapan `--` | DHT22 salah pin / butuh pull-up 10k / kabel terlalu panjang |
| Pompa nyala terus | Relay aktif LOW — ganti `digitalWrite` jadi terbalik |
| Tidak bisa buka 192.168.4.1 | HP balik ke data seluler — matikan data, atau lupa jaringan lama |
| Jam salah | Tekan **Sinkron jam dari HP**, atau sambungkan ke WiFi berinternet |
| Air RENDAH padahal penuh | float switch kebalik / kabel putus | cek continuity, balik posisi pelampung |
| Pompa mati sendiri | float switch membaca kritis | isi air, cek kontak, cek debounce |

---

## 8. Catatan teknis

- Gerak stepper **non-blocking**, jadi web tetap responsif saat motor jalan.
- Kecepatan maksimal aman tergantung motor; mulai dari 800–1500 step/s.
- Riwayat disimpan di `/log.csv` (LittleFS) dan dirotasi kalau lewat 200 KB.
- Setelan (kecepatan, durasi, max step, WiFi) disimpan di NVS, tahan restart.
- Belum ada: sensor level air, sensor arus, OTA update, kontrol multi-unit.
