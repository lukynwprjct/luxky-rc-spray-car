# Diagram Wiring

Pin di bawah **sama persis dengan firmware** `09-ESP32-FIRMWARE/spraybot.ino`.

## 1. Peta pin

| Fungsi | GPIO | Mode | Catatan |
|---|---|---|---|
| A4988 STEP | 26 | output | pulsa langkah |
| A4988 DIR | 27 | output | arah putar |
| A4988 EN | 25 | output | aktif LOW |
| (cadangan) | 14 | — | bebas, tidak dipakai |
| Limit atas | 32 | INPUT_PULLUP | NO ke GND, tekan = LOW |
| Limit bawah | 33 | INPUT_PULLUP | NO ke GND, tekan = LOW |
| Relay pompa | 13 | output | aktif HIGH |
| DHT22 | 4 | input | pull-up 10k ke 3V3 |
| Float switch | 18 | INPUT_PULLUP | NC, HIGH = air kritis |
| Float switch kedua (opsional) | 19 | INPUT_PULLUP | set `HAS_WARN_FLOAT 1` |
| LED kuning | 21 | output | 220Ω ke GND |
| LED merah | 22 | output | 220Ω ke GND |
| Buzzer aktif | 23 | output | beep saat air kritis |

Jangan pakai GPIO 6–11 (flash), 0/2/12/15 (strapping saat boot), 34–39 (input-only, tanpa pull-up internal).

## 2. Motor NEMA 17 4401 + driver A4988

```
                  A4988                     NEMA 17 4401
ESP32 26 ──────── STEP
ESP32 27 ──────── DIR
ESP32 25 ──────── EN  (aktif LOW)
ESP32 3V3 ─────── VDD
ESP32 GND ─────── GND (logika)
                  VMOT ────── +12V baterai
                  GND  ────── GND baterai
                  ┌── 100µF / 25V ──┐   (antara VMOT dan GND, dekat modul)
                  1A ── kumparan A (1–3 Ω)
                  1B ── kumparan A
                  2A ── kumparan B
                  2B ── kumparan B
                  MS1 ── HIGH
                  MS2 ── HIGH
                  MS3 ── LOW        (mikrostep 1/8)
                  RESET ── SLEEP ── HIGH
```

- **Vref wajib disetel**: `Vref = I × 0,4` (Rsense 0,05 Ω). 1,7 A → 0,68 V.
  Mulai dari **0,50 V** (±1,25 A), naikkan hanya bila motor slip.
- **Kapasitor 100 µF** antara VMOT dan GND wajib ada — tanpa ini driver sering mati saat motor start.
- **Heatsink** wajib. A4988 tanpa pendingin pada 1,7 A akan overheat.
- Urutan kabel motor: cari pasangan dengan multimeter (kontinu ±1–3 Ω). Satu pasangan ke
  1A/1B, pasangan lain ke 2A/2B. Kalau arah terbalik, tukar salah satu pasangan.
- Motor **tidak boleh dicabut/dicolok saat daya menyala** — driver langsung rusak.
- Firmware: 1 pulsa = 1 langkah (1/8 mikrostep = 1600 step/putaran), pin EN dimatikan
  otomatis 0,9 detik setelah motor berhenti supaya tidak panas.


## 2b. Driver opto TB6600-style (modul DC 9–42 V)

Modul hitam bertuliskan *Microstep Driver* dengan terminal **ENA± / DIR± / PUL±**.
Tidak ada potensiometer — arus dan mikrostep disetel lewat DIP switch.



### Wiring final (berlaku sekarang)

`cara-pasang-6.png` = acuan tunggal, sesuai firmware (`EN_LEVEL_ON HIGH`,
common cathode, ENA tidak dipakai):

| Terminal driver | Sambung ke |
|---|---|
| PUL+ | GPIO26 |
| DIR+ | GPIO27 |
| PUL− dan DIR− | GND ESP32 (disatukan) |
| ENA+, ENA− | kosong |
| VCC | +14,5 V PSU (12–24 V) |
| GND | − PSU |
| A+ / A− | satu kumparan motor |
| B+ / B− | kumparan motor lainnya |

Gambar `cara-pasang-1..3` adalah versi LAMA (common anode, memakai ENA dan
pin 5V) — jangan dipakai lagi.

### Gambar panduan (untuk pemula)

| File | Isi |
|---|---|
| `cara-pasang-1.png` | kabel dari ESP32 + power supply ke driver (lubang 1–6, 11, 12) |
| `cara-pasang-2.png` | 4 kabel motor ke driver (lubang 7–10) |
| `cara-pasang-3.png` | urutan sekrup blok hijau, dari atas ke bawah |

Buat ulang dengan `python3 buat_gambar_wiring.py`.

### DIP mikrostep (S1 S2 S3)

| Mikrostep | Pulse/rev | S1 | S2 | S3 |
|---|---|---|---|---|
| 1 | 200 | ON | OFF | ON |
| 2A | 400 | ON | ON | OFF |
| 2B | 400 | OFF | ON | ON |
| 4 | 800 | OFF | OFF | ON |
| **8** | **1600** | **ON** | **OFF** | **OFF** |
| 16 | 3200 | OFF | ON | OFF |
| 32 | 6400 | OFF | OFF | OFF |

Pakai **1/8 (1600 pulse/rev)** supaya sama dengan firmware: 40 step/mm,
1200 mm = 48.000 step.

### DIP arus (S4 S5 S6)

| Arus | Peak | S4 | S5 | S6 |
|---|---|---|---|---|
| 1,0 A | 1,2 A | ON | OFF | ON |
| 1,5 A | 1,7 A | ON | ON | OFF |
| 2,0 A | 2,2 A | ON | OFF | OFF |

Cocokkan dengan tabel yang tercetak di badan modul — urutan bisa beda antar batch.

### Wiring common anode 5 V

| Driver | ESP32 / daya |
|---|---|
| PUL+ | **5 V** |
| PUL− | GPIO26 |
| DIR+ | **5 V** |
| DIR− | GPIO27 |
| ENA+ | **5 V** |
| ENA− | GPIO25 |
| VCC | 5 V |
| GND | GND |
| A+ / A− | kumparan A (hasil ukur multimeter) |
| B+ / B− | kumparan B |
| V+ / V− | 12 V baterai / PSU |

- Jangan beri 3,3 V ke PUL+/DIR+/ENA+; opto butuh ±10–15 mA, 5 V lebih andal.
- Dengan common anode, sinyal jadi aktif-LOW. Firmware tetap mengeluarkan
  1 pulsa per step, jadi jumlah langkah tidak berubah.
- Polaritas EN berbeda dari A4988. Firmware punya `EN_LEVEL_ON` (default HIGH
  untuk driver opto; ubah ke LOW untuk A4988).
- Kalau motor diam total padahal LED driver nyala: lepas kabel ENA− dulu
  (driver jadi selalu aktif) untuk memastikan bukan masalah enable.

## 3. Limit switch

```
GPIO32 ──── limit atas (NO) ──── GND
GPIO33 ──── limit bawah (NO) ──── GND
```

`INPUT_PULLUP` internal, tidak perlu resistor. Tekan = LOW.

## 4. Pompa

```
GPIO13 ──── IN relay 5V
relay COM ─ +12V baterai
relay NO  ─ + pompa
pompa −   ─ GND
```

- Modul relay 5 V, bukan relay bare.
- Dioda flyback 1N5408 terpasang paralel terbalik di pompa.
- Pompa 12 V 3 L/min menarik ±1,5 A saat jalan.

## 5. Sensor air

### Float switch (reed vertikal, 1 buah)

```
GPIO18 ──── float switch (NC) ──── GND
```

- `INPUT_PULLUP`: air cukup = LOW, air kritis = HIGH.
- Debounce firmware 300 ms.
- Uji pakai multimeter: pelampung di atas = kontak tersambung, di bawah = terbuka.

### Estimasi persentase

Karena hanya ada satu float switch, persentase dihitung dari **lama pompa menyala**:
tangki 5 L ÷ 3 L/menit = 100 detik pompa penuh.

- Sisa > 25 % → LED kuning mati.
- Sisa ≤ 25 % → LED kuning nyala.
- Float switch aktif (air benar-benar habis) → pompa mati, LED merah, buzzer.

Setelah tangki diisi penuh, tekan **"Tangki diisi penuh"** di halaman web (atau `GET /api/tank?reset=1`) untuk mengembalikan hitungan ke 100 %.

LED & buzzer:

```
GPIO21 ── 220Ω ── LED kuning ── GND
GPIO22 ── 220Ω ── LED merah  ── GND
GPIO23 ── buzzer aktif 5V ── GND
```

Fail-safe hardware (disarankan, tetap bekerja walau ESP32 mati):

```
+5V ── float switch (NC) ── coil relay ── GND
relay COM/NO ── +12V pompa ── pompa ── GND
```

Float switch memutus coil relay, bukan arus pompa.

## 6. Daya

```
Baterai 12V ──┬── Relay pompa ── Pompa 12V
              ├── Relay solenoid ── Solenoid NC 12V
              ├── A4988 VMOT ── NEMA 17 (1,7 A)
              └── Buck 12V→5V ──┬── ESP32 (5V/VIN)
                                  └── VDD A4988 (3V3 juga boleh)
GND semua titik disatukan (star ground).
Dioda flyback di pompa & solenoid.
Kapasitor 1000 µF di rail 12V dekat pompa.
```

Tanpa fuse, arus hubung singkat bisa membakar kabel. Kalau mau proteksi tanpa holder:
pasang **fuse blade 10 A** langsung di kabel positif baterai, crimp, dibungkus heat shrink.

## 7. E-Stop (opsional, belum di firmware)

- Tombol NC: satu sisi ke GND, satu ke GPIO34 + pull-up eksternal 10 kΩ ke 3V3.
- Versi hardware lebih aman: E-Stop memutus coil relay pompa dan solenoid.

## 8. Cek sebelum nyala

1. Polaritas baterai.
2. A4988: VMOT = 12 V, VDD = 3V3, kapasitor 100 µF terpasang, Vref ≈ 0,5 V.
3. Kabel motor terpasang sebelum daya dinyalakan.
4. Tidak ada kabel motor/pompa yang pendek.
5. Uji pakai air, bukan pestisida.
