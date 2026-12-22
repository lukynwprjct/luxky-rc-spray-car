# Urutan Perakitan

Ukuran final menunggu pengukuran mobil. Jangan potong besi sebelum parameter di `05-CAD-SOURCE/luxky_spray_car.scad` diisi.

## 0. Persiapan
- Ukur mobil: panjang, lebar, tinggi chassis, wheelbase, track, titik baut.
- Timbang mobil + baterai.
- Tandai area yang tidak boleh dibor (bodi plastik).
- Siapkan alat: bor, gerinda, kunci L, multimeter, solder.

## 1. Rangka utama
1. Potong hollow sesuai CAD.
2. Las/baut rangka persegi.
3. Pasang plat dudukan tangki, pompa, dan tower.
4. Cek diagonal rangka (harus sama) supaya tidak miring.
5. Cat/anti-karat.

## 2. Pasang rangka ke mobil
1. Gunakan 4 titik baut ke **chassis logam**, bukan bodi plastik.
2. Tambah plat distribusi beban di bawah mur.
3. Baut M6 + ring + lock nut.
4. Cek rangka tidak goyang; goyang = tambah brace.
5. Pastikan bodi mobil masih bisa dilepas.

## 3. Dua pilar
1. Pasang Pilar 2 (tetap) tegak lurus.
2. Pasang linear guide sejajar Pilar 2.
3. Pasang Pilar 1 (bergerak) di carriage guide.
4. Cek Pilar 1 naik-turun tanpa macet di seluruh langkah.
5. Setel kesejajaran guide — ini penyebab utama macet.

## 4. Belt GT2 + pulley
1. Pasang pulley penggerak di poros motor.
2. Pasang pulley idler di atas + bearing 608ZZ.
3. Pasang belt GT2 6 mm, sambungkan ujungnya.
4. Setel tensioner: cukup kencang, jangan sampai bearing berdengung.
5. Pastikan jalur belt tidak bergesekan dengan rangka.

## 5. Stepper NEMA 23 + TB6600
1. Pasang motor NEMA 23 (flange 57 mm) di dudukan dengan **4 baut M5/M6**,
   jarak baut **47,14 mm** dan pilot **38,1 mm**. Jangan pakai pola NEMA 17
   (31 mm, baut M3) — motor tidak akan masuk. Plat dudukan CAD perlu dilengkapi
   lubang pola NEMA 23.
2. Perhatikan diameter poros NEMA 23 (umumnya 6,35 mm / 8 mm). Pilih pulley GT2
   20T dengan bore sesuai poros atau pakai coupler; pulley bore 5 mm milik BOM
   NEMA 17 tidak akan pas.
3. Pasang driver TB6600: VCC 12–24 V, PUL+ = GPIO26, DIR+ = GPIO27,
   PUL−/DIR− = GND, ENA+/ENA− = kosong. Set DIP S1–S3 = `OFF ON OFF` (1/8) dan
   S4–S6 = baris **3,0 A** sesuai tabel di badan modul. Lihat
   `06-WIRING-DIAGRAM/wiring.md`.
4. Tes putar pelan tanpa beban.
5. Cek arah: perintah naik harus menaikkan Pilar 1; kalau kebalik, tukar salah
   satu pasangan kabel motor (A+↔A− atau B+↔B−).

## 6. Carriage + nozzle
1. Pasang carriage ke guide.
2. Pasang nozzle di dudukan, arah semprot menghadap tanaman.
3. Sambung selang fleksibel dengan slack cukup.
4. Pasang limit switch atas & bawah, cek terbaca.
5. Pasang pengunci anti-jatuh / rem.

## 7. Tangki + pompa
1. Pasang tangki serendah mungkin, ikat ke plat.
2. Pasang pompa + filter di bawah tangki.
3. Pasang regulator + gauge + solenoid.
4. Sambung selang: tangki → filter → pompa → regulator → solenoid → nozzle.
5. Isi air, cek bocor sebelum listrik.

## 8. Elektronik
1. Pasang box elektronik jauh dari air.
2. Pasang ESP32, TB6600, buck, relay, terminal. Pastikan suplai mampu
   ≥ 4–5 A puncak (NEMA 23 3 A + pompa).
3. Ikuti `06-WIRING-DIAGRAM/wiring.md`.
4. Pasang E-Stop di tempat mudah dijangkau.
5. Rapikan kabel, beri label.

## 9. Firmware ESP32
1. Copy `09-ESP32-FIRMWARE/` ke ArduinoDroid/Arduino IDE.
2. Upload `spraybot.ino` (atau `dist/spraybot/spraybot.ino`).
3. Buka hotspot `SprayBot-XXXX`, password default `spraybot123`.
4. Buka `192.168.4.1`.
5. Kalibrasi Home, Set Max, durasi naik/turun, pompa, mode lahan.
6. Ganti password hotspot sebelum dipakai di lapangan.

## 10. Pengujian & kalibrasi
1. Tes tanpa air: stepper naik/turun, limit switch, E-Stop.
2. Tes pompa dengan air di wadah.
3. Ukur debit pompa (ml/menit) pakai gelas ukur.
4. Uji beban bertahap: 1L → 2L → 5L.
5. Uji lapangan pelan, tower rendah dulu.
6. Catat durasi dan hasil di log.

## Checklist keselamatan
- [ ] TB6600: VCC 12–24 V, PUL+/DIR+ ke GPIO26/27, PUL−/DIR− ke GND, ENA kosong,
      DIP 1/8 (`OFF ON OFF`) dan arus 3,0 A sesuai tabel modul
- [ ] Motor NEMA 23 terpasang dengan pola baut 47,14 mm dan pulley bore sesuai poros
- [ ] E-Stop berfungsi
- [ ] Tidak ada kabel terbuka
- [ ] Selang tidak bocor
- [ ] Beban roda tidak mentok
- [ ] Tower diturunkan saat transport
- [ ] APD saat pakai pestisida
- [ ] Uji air sebelum pestisida
