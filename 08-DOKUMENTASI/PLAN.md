# LUXKY Spray Module — Rencana Proyek (v2)

> **Dokumen historis.** Angka di sini (TB6600, NEMA, rantai, fuse, 3 L) sudah
> diganti. Acuan terbaru: `README.md`, `07-BILL-OF-MATERIALS/bom.csv`,
> `06-WIRING-DIAGRAM/wiring.md`, dan `08-DOKUMENTASI/laporan/laporan.pdf`.

Kolaborasi: SIJA SMK 11 (elektronik, firmware, web) + Agribisnis SMK 1 (agronomi, kalibrasi, uji lapangan)

> **Perubahan v2:** mobil RC sudah jadi dan sudah bisa di-remote. Proyek sekarang **hanya modul semprot** yang dipasang ke mobil tersebut. Item body, rangka, roda, motor drive, dan RC transmitter dihapus dari BOM.

---

## 1. Tujuan

Modul semprot untuk mobil RC yang sudah ada: tangki + pompa + solenoid + dua nozzle yang bergerak berlawanan arah (kanan naik / kiri turun) lewat satu stepper + belt. Kalibrasi dan WiFi dikonfigurasi lewat halaman web ESP32, bukan hardcode.

### Kriteria sukses (MVP)
1. Modul terpasang kokoh di mobil, tidak mengganggu gerak.
2. Pompa + solenoid menyala/mati terkendali.
3. Nozzle bergerak penuh atas↔bawah tanpa mentok.
4. Semprot menyala selama traverse penuh (waktu terkalibrasi).
5. Parameter kalibrasi diubah lewat web, tersimpan setelah reboot.
6. ESP32 scan WiFi, simpan SSID/password, connect, tetap sediakan hotspot cadangan.
7. E-Stop memutus pompa + solenoid + gerak nozzle.
8. Uji lapangan pakai air berhasil + video demo.

### Non-goals
- Navigasi otomatis / GPS / line follower.
- Cloud dashboard, aplikasi native.
- Deteksi penyakit tanaman / computer vision.
- Modifikasi besar pada mobil yang sudah jadi.

---

## 2. Integrasi ke mobil (wajib diukur dulu)

| Hal | Yang perlu dicek | Kenapa |
|-----|------------------|--------|
| Tegangan baterai mobil | 7.4V (2S) / 11.1V (3S) / 12V SLA | menentukan pompa & buck |
| Kapasitas arus | BMS / ESC rating | pompa 2A + solenoid 0.8A nambah beban |
| Ruang muat | panjang × lebar × tinggi | ukuran tangki & tower nozzle |
| Payload | berat maksimal aman | 1L air = 1kg; jangan overload |
| Kontrol semprot | — | **diputuskan: full web ESP32** |
| Titik pasang | lubang/bracket yang ada | hindari bor bodi |

**Aturan berat:** total modul (tangki penuh + mekanik + elektronik) ≤ 30% berat mobil. Kalau tidak, pakai tangki 1–2L atau pasang tangki terpisah di belakang.

### Keputusan terkonfirmasi
- Baterai mobil: **12V SLA** → tap langsung lewat fuse, buck 5V untuk ESP32.
- Kontrol semprot: **full web ESP32** → HP connect hotspot, tombol di browser. Tidak baca PWM receiver, tidak perlu common ground ke receiver.
- Tangki: **3 L** → 3 kg air.

### Cek beban & berat (wajib sebelum beli)
- Modul elektronik + mekanik ≈ 1,5–2 kg.
- Air 3 L = 3 kg.
- **Total ≈ 4,5–5 kg** di atas mobil. Cek: suspensi tidak mentok, motor tidak panas, ESC tidak cut-off.
- Kalau overload: isi 1,5–2 L saat uji, atau pindahkan tangki ke posisi serendah mungkin (di atas chassis, bukan di tower).
- Tangki diberi **baffle** (sekat) supaya air tidak bergoyang saat mobil belok/mengerem.

### Skema daya (12V SLA)
```
Baterai 12V SLA ─ fuse 10A ─┬─ TB6600 (V+ GND)
                            ├─ Relay pompa ─ Pompa
                            ├─ Relay solenoid ─ Solenoid
                            └─ Buck 12→5V ─ ESP32 5V
```
Tidak perlu baterai terpisah. Ground semua titik disatukan (star ground).

---

## 3. BOM (khusus modul semprot, estimasi)

| # | Item | Spesifikasi | Qty | Estimasi | Catatan |
|---|------|-------------|-----|----------|---------|
| 1 | ESP32 DevKit | Type-C | 1 | Rp 75.000 | beli 2 (spare) |
| 2 | Driver stepper | TB6600 | 1 | Rp 110.000 | set arus sesuai motor |
| 3 | Stepper motor | NEMA17 17HS4401 (1.7A) | 1 | Rp 135.000 | |
| 4 | Coupler + bracket | 5–8mm fleksibel | 1 | Rp 40.000 | |
| 5 | Lead screw | T8 200–300mm + nut + bearing | 1 | Rp 75.000 | sesuaikan tinggi |
| 6 | Linear guide | 2× rod 8mm + 4× LM8UU | 1 set | Rp 60.000 | alternatif MGN12 |
| 7 | Belt + pulley | GT2 20T + belt | 1 set | Rp 50.000 | V-belt slip → hindari |
| 8 | Pompa air | DC 12V diaphragm | 1 | Rp 110.000 | cek debit & tekanan |
| 9 | Nozzle sprayer | adjustable | 2 | Rp 80.000 | kiri & kanan |
| 10 | Solenoid valve | 12V DC | 1 | Rp 75.000 | |
| 11 | Pressure regulator | 0–8 bar | 1 | Rp 65.000 | |
| 12 | Filter air | inline | 1 | Rp 25.000 | |
| 13 | Tangki air | 3 L + fitting + baffle | 1 | Rp 70.000 | 3kg air, cek payload |
| 14 | Relay module | 2 channel 5V | 1 | Rp 25.000 | atau MOSFET |
| 15 | DC-DC buck | 12V→5V 3A | 1 | Rp 30.000 | |
| 16 | Fuse holder + fuse | 10A | 1 | Rp 20.000 | |
| 17 | Emergency stop | NC, tombol | 1 | Rp 30.000 | |
| 18 | Limit/home switch | micro/hall | 3 | Rp 25.000 | |
| 19 | Kabel + connector | AWG18/22, JST, heatshrink | 1 set | Rp 50.000 | |
| 20 | Saklar utama | rocker 10A | 1 | Rp 15.000 | |
| 21 | Dioda flyback | 1N5408 | 4 | Rp 5.000 | pompa & solenoid |
| 22 | Bracket mounting | aluminium/siku | 1 set | Rp 50.000 | pasang ke mobil |
| 23 | Tombol fisik semprot | momentary, cadangan | 1 | Rp 15.000 | kalau WiFi putus |
| | **Total** | | | **± Rp 1.230.000** | tanpa alat |

### Alat (kalau belum punya)
Solder + timah ±Rp 100k, multimeter ±Rp 100k, bor ±Rp 150k, tang crimp ±Rp 50k.

### Opsional
- Baterai 12V terpisah (kalau mobil 2S): ±Rp 150–250k.
- Booster 7.4→12V: ±Rp 80–150k.
- OLED 0.96" untuk tampil IP/status: ±Rp 40k.

---

## 4. Power budget modul

| Beban | Tegangan | Arus | Daya |
|-------|----------|------|------|
| ESP32 | 5V | 0.3A | 1.5W |
| Stepper | 12V | 1.5A | 18W |
| Pompa | 12V | 2.0A | 24W |
| Solenoid | 12V | 0.8A | 9.6W |
| **Total modul** | | **± 4.6A** | **± 53W** |

- Fuse modul 7.5–10A.
- Buck 5V khusus ESP32, jangan dari jalur motor.
- Tambah kapasitor 1000µF di rail 12V dekat pompa untuk redam lonjakan start.
- Ground bintang, kabel pompa tebal.

### Estimasi pemakaian air (3 L)
Anggap pompa diaphragm 12V ± 2 L/menit:
```
3 L / 2 L/menit ≈ 1,5 menit semprot kontinu
1 pass (travel 300mm, speed 40mm/s) ≈ 7,5 detik
→ ± 12 pass per tangki penuh
```
Debit pompa **wajib diukur**, bukan diasumsikan: nyalakan pompa 1 menit ke gelas ukur, catat ml. Masukkan ke param `pump_flow_ml_min` di web. Dari situ web hitung dosis per luas/ tanaman.

### Dosis (isi tim Agribisnis)
- `dose_ml_per_m2` atau `dose_ml_per_tanaman`
- `spray_width_m` (lebar semprot nozzle)
- Web hitung: `passes_needed = total_ml / (flow * pass_time)`.

---

## 5. Wiring (ringkas)

### Pin map
| Fungsi | GPIO |
|--------|------|
| Stepper STEP / DIR / ENA | 25 / 26 / 27 |
| Relay pompa | 16 |
| Relay solenoid | 17 |
| E-Stop (NC) | 18 (interrupt) |
| Limit atas / bawah / home | 19 / 21 / 22 |
| Tombol fisik semprot | 23 (input pullup) |

> **Full web**: tidak ada pin RC. Semprot & nozzle dikontrol dari browser HP. Tombol fisik GPIO23 hanya cadangan kalau WiFi putus — tekan = toggle pompa, tapi tetap tunduk ke E-Stop.

### Daya
```
Baterai mobil ─ fuse ─┬─ TB6600 (V+ GND)
                      ├─ Relay pompa ─ Pompa
                      ├─ Relay solenoid ─ Solenoid
                      └─ Buck 12→5V ─ ESP32 5V
GND semua titik disatukan. Dioda flyback di pompa & solenoid.
```

### Catatan
- ESP32 tidak drive stepper langsung — wajib TB6600.
- TB6600: microstep 8/16, arus = rating motor (1.7A).
- Pompa/solenoid inductive → flyback diode wajib.
- E-Stop NC: rangkaian putus = semua mati (fail-safe).

---

## 6. Firmware & web

### Modul
```
firmware/
  src/main.cpp          // boot, state machine
  src/wifi_portal.cpp   // AP+STA, scan, connect, NVS
  src/calibration.cpp   // param NVS, jog, home, cycle
  src/motor.cpp         // stepper, limit, estop
  src/web.cpp           // HTTP server, API
  data/index.html       // UI kalibrasi + wifi
```

### Parameter kalibrasi (NVS)
| Param | Arti |
|-------|------|
| `steps_per_rev` | step/rev (200 × microstep) |
| `pulley_teeth`, `belt_pitch_mm` | geometri belt |
| `travel_mm` | jarak atas↔bawah |
| `speed_mm_s` | kecepatan gerak |
| `invert_dir` | balik arah |
| `dwell_top_ms`, `dwell_bottom_ms` | jeda ujung |
| `spray_lead_ms`, `spray_lag_ms` | timing semprot |
| `home_offset_mm` | offset home |
| `pump_flow_ml_min` | debit pompa hasil ukur |
| `spray_width_m` | lebar semprot |
| `dose_ml_per_m2` | dosis dari Agribisnis |

Turunan: `steps_per_mm`, `steps_travel`, `travel_time`, `spray_on_ms`.

### API
```
GET  /api/config
POST /api/config
POST /api/jog      {dir,steps}
POST /api/home
POST /api/test     {mode:"cycle"|"spray"}
POST /api/estop
GET  /api/status
GET  /api/wifi/scan
POST /api/wifi/connect {ssid,pass}
POST /api/wifi/forget
GET  /api/wifi/status
```

### Web UI
- **Kalibrasi**: form param + Jog Up/Down + Set Top/Bottom + Test Cycle + Save.
- **WiFi**: Scan, pilih SSID, password, Connect, Forget, Restart.
- **Status**: state, posisi, IP, RSSI, error.
- Hotspot `LUXKY-CAR`, ganti password default sebelum lapangan.

### State machine
`BOOT → IDLE → HOMING → CALIBRATION → MANUAL → CYCLE → FAULT`

### Fail-safe (wajib)
- **WiFi/heartbeat putus > 2 detik saat `CYCLE`** → pompa OFF, solenoid OFF, stepper stop. Jangan lanjut buta.
- **E-Stop** → `FAULT`, semua output OFF, stepper disable.
- **Limit switch mentok** → stepper stop, `FAULT` kalau arah masih dipaksa.
- **Brownout** (tegangan drop) → ESP32 reset, semua relay default OFF (pakai relay active-high yang mati saat boot).
- **Boot** → semua output OFF sampai state `IDLE` siap.

---

## 7. Fase build + gate (10–11 hari)

| Gate | Hari | Deliverable | DoD (bukti) |
|------|------|-------------|-------------|
| G0 | 1 | Ukur mobil + BOM final + foto part | Tegangan, ruang, payload tercatat |
| G1 | 2–3 | Mekanik nozzle + stepper di rig terpisah | Video nozzle naik/turun penuh |
| G2 | 4 | Pompa + solenoid nyala | Video semprot air |
| G3 | 5–6 | ESP32 web config + kalibrasi NVS + fail-safe | Ubah param, reboot nilai tetap, cabut WiFi → pompa mati |
| G4 | 7 | Pasang modul ke mobil + daya | Modul kokoh, mobil tetap jalan, total berat terukur |
| G5 | 8–9 | Uji lapangan air | Log kalibrasi + video |
| G6 | 10 | Demo + dokumentasi | Video demo 2 menit + docs |
| Buffer | 11 | Fix | — |

**Aturan gate:** tidak ada fitur baru sebelum gate saat ini lulus. Tiap gate demo 2 menit ke guru/tim.

---

## 8. Anti-mangkrak

1. **DoD per gate** — bukan "hampir jadi".
2. **Demo 2 menit tiap gate** — rekam ke `docs/demo/`.
3. **Satu PIC per modul** — elektronik, firmware, mekanik, agronomi.
4. **Standup 15 menit harian**.
5. **Beli spare** ESP32 + TB6600 + fuse.
6. **Dokumentasi sambil jalan** — foto wiring tiap perubahan.
7. **Freeze scope** — ide baru ke `docs/IDE-BACKLOG.md`.
8. **Hard deadline** — kalau molor, potong fitur, bukan tanggal.

---

## 9. Risiko

| Risiko | Dampak | Mitigasi |
|--------|--------|----------|
| WiFi putus saat semprot | pompa terus nyala / nozzle diam | heartbeat 2 detik → pompa off, stepper stop |
| Berat modul berlebih | mobil tidak bertenaga | tangki 3L diisi 1,5–2L saat uji, timbang total |
| V-belt slip | posisi drift | GT2 / home switch |
| Stepper skip | nozzle mentok | limit switch + arus driver benar |
| Pompa start → drop tegangan | ESP32 reset | buck terpisah, kapasitor, kabel tebal |
| Solenoid spike | ESP32 mati | flyback diode, relay terpisah |
| Tangki bergoyang saat belok | air tumpah / mobil oleng | baffle + isi maks 80% |
| WiFi 5GHz tidak muncul | bingung | dokumentasi: ESP32 hanya 2.4GHz |
| Password hotspot bocor | orang lain ubah config | ganti default, dokumentasikan |

---

## 10. Peran

- **SIJA**: wiring, firmware ESP32, web UI, power, debugging.
- **Agribisnis**: tinggi nozzle per tanaman, debit (ml/menit), lebar semprot, dosis, protokol uji, APD/safety.
- **Bersama**: uji lapangan, kalibrasi, demo.

---

## 11. Yang perlu difoto sebelum skema final

1. Baterai mobil (label tegangan + kapasitas + konektor).
2. ESC / BMS (label arus) + titik tap 12V yang aman.
3. Suspensi + tinggi chassis (cek beban 5 kg).
4. Ruang di atas mobil untuk tangki + tower nozzle.
5. Titik pasang / lubang yang tersedia.
6. Wiring mobil yang sudah ada (biar tidak bentrok).
7. Stepper + TB6600 + pompa + solenoid kalau sudah dibeli.
