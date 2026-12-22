# Diagram Wiring

Pin di bawah **sama persis dengan firmware** `09-ESP32-FIRMWARE/spraybot.ino`.

## 1. Peta pin

| Fungsi | GPIO | Mode | Catatan |
|---|---|---|---|
| TB6600 PUL+ (STEP) | 26 | output | pulsa langkah |
| TB6600 DIR+ | 27 | output | arah putar |
| TB6600 ENA (EN) | 25 | output | tidak dipakai; ENA+/ENA− kosong |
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

## 2. Motor NEMA 23 + driver TB6600

Acuan gambar: **`cara-pasang-6.png`** (wiring final, common cathode) dan
**`cara-pasang-4.png`** (setelan DIP + urutan tes).

| Terminal TB6600 | Sambung ke | Keterangan |
|---|---|---|
| PUL+ | GPIO26 | pulsa langkah dari ESP32 |
| DIR+ | GPIO27 | arah putar |
| PUL− dan DIR− | GND ESP32 (disatukan) | common cathode |
| ENA+, ENA− | **kosong** | driver selalu aktif |
| VCC | +12–24 V PSU/baterai (9–42 V) | jangan 5 V |
| GND | − PSU | ground bersama ESP32 |
| A+ / A− | satu kumparan motor | cek pasangan dengan multimeter |
| B+ / B− | kumparan motor lainnya | cek pasangan dengan multimeter |

- Tidak ada potensiometer/Vref. Arus dan microstep diatur lewat 6 DIP switch.
- **Jangan cabut/colok kabel motor saat daya nyala** — driver bisa rusak.
- Firmware memakai `MOTOR_USE_EN 0`: ENA tidak disambung, GPIO25 dibiarkan LOW,
  driver tetap aktif saat diam supaya carriage vertikal tidak turun sendiri.
- Gambar `cara-pasang-1..3` adalah versi LAMA (common anode, memakai ENA dan
  pin 5V) — jangan dipakai lagi. `cara-pasang-5` adalah kartu NEMA 17 lama.

### DIP microstep (S1 S2 S3)

Tabel umum modul TB6600/TB67S109 (cocokkan dengan tabel di badan modul):

| Microstep | Pulse/rev | S1 | S2 | S3 |
|---|---|---|---|---|
| 1 | 200 | ON | ON | OFF |
| 2/A | 400 | ON | OFF | ON |
| 2/B | 400 | OFF | ON | ON |
| 4 | 800 | ON | OFF | OFF |
| **8** | **1600** | **OFF** | **ON** | **OFF** |
| 16 | 3200 | OFF | OFF | ON |
| 32 | 6400 | OFF | OFF | OFF |
| NC | — | ON | ON | ON |

Pakai **1/8 (1600 pulse/rev)** supaya sama dengan firmware: 40 step/mm,
1200 mm = 48.000 step. Kalau tabel di modul berbeda, ikuti tabel modul; kalau
microstep diubah, ubah `MM_PER_STEP` di `web_ui.h` dan lakukan `Set Max` ulang.

### DIP arus (S4 S5 S6)

Tabel umum modul TB6600 (urutan bisa beda antar batch — **ikuti tabel di badan
modul**):

| Arus | Peak | S4 | S5 | S6 |
|---|---|---|---|---|
| 1,0 A | 1,2 A | ON | OFF | ON |
| 1,5 A | 1,7 A | ON | ON | OFF |
| 2,0 A | 2,2 A | ON | OFF | OFF |
| 2,5 A | 2,7 A | OFF | ON | ON |
| **3,0 A (NEMA 23)** | **3,2 A** | **OFF** | **ON** | **OFF** |
| 3,5 A | 4,0 A | OFF | OFF | OFF |

NEMA 23 (mis. 57DNH 3 A) perlu baris **3,0 A**. Kalau masih di 1,0/1,5 A motor
hanya getar atau diam. Jangan melebihi rating motor dan maksimum TB6600 (3,5 A
kontinu). Ubah DIP hanya saat daya mati.

### Catatan sinyal 3,3 V

GPIO ESP32 mengeluarkan 3,3 V. Sebagian besar opto TB6600 masih terbaca, tetapi
kalau langkah hilang di kecepatan tinggi tambahkan level shifter 3,3 V → 5 V
atau pakai wiring common anode 5 V lama. Jangan beri 5 V langsung ke GPIO ESP32.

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
              ├── TB6600 VCC/GND ── NEMA 23 (3,0 A setting DIP)
              └── Buck 12V→5V ── ESP32 (5V/VIN)
GND semua titik disatukan (star ground).
Dioda flyback di pompa & solenoid.
Kapasitor 1000 µF di rail 12V dekat pompa.
```

- TB6600 menerima **9–42 V**. Untuk NEMA 23, 24 V memberi torsi kecepatan
  lebih baik; kalau memakai suplai motor terpisah 24 V, GND-nya tetap disatukan
  dengan GND ESP32 dan baterai.
- Aki 12 V 5 Ah bisa dipakai untuk uji singkat, tetapi tarikan motor 3 A + pompa
  bisa membuat tegangan turun. Pastikan sumber daya mampu ≥ 4–5 A puncak.
- Pasang kapasitor elektrolit 470–1000 µF dekat terminal VCC/GND TB6600.

Tanpa fuse, arus hubung singkat bisa membakar kabel. Kalau mau proteksi tanpa holder:
pasang **fuse blade 10 A** langsung di kabel positif baterai, crimp, dibungkus heat shrink.

## 7. E-Stop (opsional, belum di firmware)

- Tombol NC: satu sisi ke GND, satu ke GPIO34 + pull-up eksternal 10 kΩ ke 3V3.
- Versi hardware lebih aman: E-Stop memutus coil relay pompa dan solenoid.

## 8. Cek sebelum nyala

1. Polaritas baterai/PSU.
2. TB6600: VCC = 12–24 V (bukan 5 V), GND motor & ESP32 disatukan; PUL+ = GPIO26,
   DIR+ = GPIO27, PUL−/DIR− = GND; ENA+/ENA− kosong.
3. DIP S1–S3 = `OFF ON OFF` (1/8 microstep) dan S4–S6 = baris 3,0 A sesuai
   tabel di badan modul. Ubah DIP hanya saat daya mati.
4. Kabel motor A+/A− dan B+/B− terpasang benar sebelum daya dinyalakan.
5. Tidak ada kabel motor/pompa yang pendek.
6. Uji pakai air, bukan pestisida.
