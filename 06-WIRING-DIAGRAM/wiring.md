# Diagram Wiring

Pin di bawah **sama persis dengan firmware** `09-ESP32-FIRMWARE/spraybot.ino`.

## 1. Peta pin

| Fungsi | GPIO | Mode | Catatan |
|---|---|---|---|
| ULN2003 IN1 | 26 | output | kabel biru motor |
| ULN2003 IN2 | 27 | output | kabel pink motor |
| ULN2003 IN3 | 25 | output | kabel kuning motor |
| ULN2003 IN4 | 14 | output | kabel oranye motor |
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

## 2. Stepper + ULN2003

```
              ULN2003                Motor 5V geared
ESP32 26 ──── IN1 ────────────────── biru
ESP32 27 ──── IN2 ────────────────── pink
ESP32 25 ──── IN3 ────────────────── kuning
ESP32 14 ──── IN4 ────────────────── oranye
              COM / + ────── +5V buck
              −  ─────────── GND
```

- Board ULN2003 diberi **5 V** dari buck converter, bukan 12 V. Motor 5 V akan panas dan cepat rusak kalau 12 V.
- Jumper ON/OFF di board harus **ON**.
- Urutan kabel motor mengikuti urutan IN1–IN4. Kalau arah putar terbalik, tukar posisi IN1↔IN4 atau ubah `dir` di firmware.
- Motor **tidak boleh dicabut/dicolok saat daya menyala** — ULN2003 bisa rusak.
- Firmware memakai **half-step 8 fase** dan melepas coil setelah 0,9 detik diam, supaya driver tidak panas.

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
tangki 5 L ÷ 3 L/menit = 100 menit = 6000 detik.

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
              └── Buck 12V→5V ──┬── ESP32 (5V/VIN)
                                  └── ULN2003 (5V)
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
2. ULN2003 diberi 5 V (bukan 12 V).
3. Kabel motor terpasang sebelum daya dinyalakan.
4. Tidak ada kabel motor/pompa yang pendek.
5. Uji pakai air, bukan pestisida.
