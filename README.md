# LUXKY RC Spray Car

Modul penyemprot tanaman untuk mobil RC yang sudah ada. Mobil asli tidak diubah; modul dipasang di belakang dengan rangka modular yang bisa dibongkar.

## Keputusan desain (terkonfirmasi)
| Parameter | Nilai |
|---|---|
| Tinggi tanaman | 1–1,5 m |
| Berat mobil RC | < 5 kg |
| Tangki | **5 L (5 kg air)** |
| Mekanisme | 2 pilar sejajar, belt GT2, 2 carriage berlawanan arah (1 stepper di tengah) |
| Motor | NEMA 23 57 mm ±3 A + driver TB6600 (1/8 microstep, maks 4.000 step/detik) |
| Kontrol | ESP32, web UI (hotspot + WiFi), mode lahan |
| Baterai | 12V |

> **Revisi hardware NEMA 23 + TB6600:** firmware v5.1, `09-ESP32-FIRMWARE/README.md`,
> `06-WIRING-DIAGRAM/wiring.md`, dan `08-DOKUMENTASI/assembly.md` sudah disesuaikan.
> Dokumen analisis lama (`07-BILL-OF-MATERIALS/bom.*`, `08-DOKUMENTASI/feasibility.md`,
> `08-DOKUMENTASI/laporan/`) masih memakai angka NEMA 17 4401 + A4988 sebagai
> perbandingan/biaya dan perlu diperbarui terpisah untuk pembelian NEMA 23 + TB6600.

## Status
- [x] Struktur proyek
- [x] Analisis kelayakan beban
- [x] BOM + RAB siap cetak (31 item, Rp 2.329.000)
- [x] CAD parametrik (OpenSCAD)
- [x] Gambar teknik SVG (sudah digenerate)
- [x] Diagram wiring
- [x] Firmware ESP32 (timing, pompa siklus, mode lahan)
- [x] Dokumentasi perakitan
- [ ] Ukuran aktual mobil (menunggu pengukuran)
- [ ] Render/STL final (butuh OpenSCAD di PC)
- [x] Sensor level air (float switch + LED + buzzer)
- [x] Estimasi persentase air (waktu pompa) + float switch
- [ ] Persentase level air presisi (load cell)

## Struktur
```
LUXKY-RC-SPRAY-CAR/
├── 01-REFERENSI/          foto & brief
├── 02-RENDER-3D/          hasil render OpenSCAD (kosong, generate di PC)
├── 03-EXPLODED-VIEW/      exploded view (generate di PC)
├── 04-GAMBAR-TEKNIK/      SVG teknik + generator
├── 05-CAD-SOURCE/         luxky_spray_car.scad (parametrik)
├── 06-WIRING-DIAGRAM/     wiring.md
├── 07-BILL-OF-MATERIALS/  bom.csv + RAB (.docx/.pdf) + katalog komponen
├── 08-DOKUMENTASI/        feasibility.md, assembly.md, laporan/ (PDF laporan sekolah)
└── 09-ESP32-FIRMWARE/     firmware ESP32 + panduan upload
```

## Quick start CAD
1. Install OpenSCAD di PC (bukan Termux).
2. Buka `05-CAD-SOURCE/luxky_spray_car.scad`.
3. Edit blok `PARAMETER` sesuai ukuran mobil hasil ukur.
4. F6 render → export STL / PNG.

## Quick start gambar teknik
```bash
cd 04-GAMBAR-TEKNIK
python3 generate_svg.py
```
Menghasilkan `frame_top`, `frame_side`, `mechanism`, `exploded` dalam format `.svg` dan `.png`.

## Keamanan (repo public)
- Password hotspot default di firmware: `spraybot123`. **Ganti sebelum dipakai di lapangan.**
- Password OTA default juga `spraybot123`. Ganti di `spraybot.ino`.
- Jangan commit `.env`, `secrets.h`, token, atau kredensial WiFi. Sudah masuk `.gitignore`.
- Repo ini tidak memuat data sesi WhatsApp atau API key.

## Peringatan
- Semua ukuran di CAD masih **ESTIMASI**. Jangan potong besi sebelum mengukur mobil.
- 5 L air + rangka ± 8–12 kg di mobil < 5 kg. Uji beban bertahap, mulai 2 L.
- Tower 1,5 m membuat titik berat tinggi. Turunkan tower saat transportasi, jalan pelan saat menyemprot.
- Uji pakai air dulu. Pestisida: APD lengkap, area terbuka, angin tenang.
