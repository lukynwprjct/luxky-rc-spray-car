# Diagram Wiring

Dua kolom: **firmware sekarang** (`spraybot.ino`) dan **target** (modul lengkap).

## 1. Pin firmware sekarang
| Fungsi | GPIO | Mode | Catatan |
|---|---|---|---|
| STEP driver | 26 | output | ke TB6600/A4988 STEP |
| DIR driver | 27 | output | arah putar |
| EN driver | 25 | output | aktif LOW |
| Limit atas | 32 | INPUT_PULLUP | NO ke GND, tekan = LOW |
| Limit bawah | 33 | INPUT_PULLUP | NO ke GND, tekan = LOW |
| Relay pompa | 13 | output | aktif HIGH |
| DHT22 | 4 | input | pull-up 10k ke 3V3 |

## 2. Pin target (belum di firmware)
| Fungsi | GPIO | Catatan |
|---|---|---|
| Relay solenoid | 14 | NC, fail-safe |
| E-Stop | 34 | input-only, butuh pull-up eksternal 10k |
| Sensor jarak (JSN-SR04T) | 35 / 2 | trig/echo, atau ToF I2C |
| Float switch 5% | 18 | INPUT_PULLUP, NC ke GND |
| Load cell HX711 DT | 34 | alternatif % air |
| Load cell HX711 SCK | 35 | |
| LED kuning 15% | 21 | resistor 220Ω |
| LED merah 5% | 22 | resistor 220Ω |
| Buzzer | 23 | opsional |

> Jangan pakai GPIO 6–11 (flash), 0/2/12/15 saat boot, dan 34–39 tanpa pull-up eksternal.

## 3. Daya
```
Baterai 12V ─ fuse 10A ─┬─ TB6600 V+ / GND
                        ├─ Relay pompa ─ Pompa 12V
                        ├─ Relay solenoid ─ Solenoid NC 12V
                        └─ Buck 12V→5V ─ ESP32 5V
GND semua titik disatukan (star ground).
Dioda flyback 1N5408 paralel terbalik di pompa & solenoid.
Kapasitor 1000µF di rail 12V dekat pompa.
```

## 4. Driver stepper
- TB6600: set DIP sesuai arus motor (NEMA23 ± 2.8A, NEMA17 ± 1.7A).
- Microstep 8 atau 16.
- Jangan colok/lepas motor saat daya nyala.
- Logic VDD TB6600 dari 5V, bukan 3V3 (cek datasheet modul).

## 5. E-Stop
- Tombol NC, satu sisi ke GND, satu ke GPIO34 + pull-up 10k ke 3V3.
- Perangkat lunak: interrupt → `FAULT`, pompa OFF, solenoid OFF, stepper disable.
- Hardware (lebih aman): E-Stop juga memutus coil relay pompa/solenoid.

## 6. Pompa & solenoid
- Pompa inductive → relay + flyback diode.
- Solenoid **NC** supaya listrik mati = aliran tertutup.
- Relay coil jangan langsung dari GPIO; pakai modul relay 5V.

## 7. Sensor air (opsional, target)
- Load cell 10 kg di bawah tangki + HX711 → persentase.
- Float switch di dasar → pemutus hardware (seri ke coil relay).
- LED: kuning ≤15%, merah ≤5%, pompa OFF ≤5%.
- Histeresis: pompa boleh nyala lagi setelah ≥10%.

## 8. Cek sebelum nyala
1. Polaritas baterai.
2. Fuse terpasang.
3. Tidak ada kabel motor/pompa yang pendek.
4. E-Stop berfungsi memutus output.
5. Uji pakai air, bukan pestisida.
