---
judul: Modul Penyemprot Tanaman Otomatis untuk Mobil RC
subjudul: Laporan Proyek Perancangan Alat
penyusun: [Nama Penyusun]
nis: [NIS]
kelas: [Kelas / Jurusan]
guru: [Nama Guru Pembimbing]
sekolah: SMK Negeri 1 [Nama Kota]
tahun: 2026
---

# HALAMAN PENGESAHAN

Laporan proyek dengan judul **"Modul Penyemprot Tanaman Otomatis untuk Mobil RC"** ini telah disusun dan diperiksa sebagai salah satu syarat penyelesaian tugas proyek.

| | |
|---|---|
| Disusun oleh | : ......................................... |
| NIS | : ......................................... |
| Kelas / Jurusan | : ......................................... |

<br>

| Jabatan | Nama | Tanda Tangan |
|---|---|---|
| Guru Pembimbing | ......................................... | ......................... |
| Kepala Program Keahlian | ......................................... | ......................... |
| Kepala Sekolah | ......................................... | ......................... |

<br>

Mengetahui,
Kepala SMK Negeri 1 [Nama Kota]

<br><br><br>

.........................................

<!--pagebreak-->

# KATA PENGANTAR

Puji syukur penulis panjatkan kepada Tuhan Yang Maha Esa karena atas rahmat-Nya laporan proyek **"Modul Penyemprot Tanaman Otomatis untuk Mobil RC"** dapat diselesaikan.

Proyek ini berawal dari kebutuhan penyemprotan tanaman pada lahan yang memiliki jarak tanam tidak beraturan. Penyemprotan manual membutuhkan waktu lama, tenaga besar, dan hasilnya kurang merata. Modul ini dirancang sebagai alat tambahan (*add-on*) yang dipasang pada mobil RC yang sudah ada, sehingga tidak perlu membuat kendaraan baru.

Laporan ini memuat latar belakang, landasan teori, perancangan mekanik dan elektronik, daftar bahan, analisis kelayakan, serta rencana pengujian. Penulis menyadari laporan ini masih jauh dari sempurna. Oleh karena itu, kritik dan saran yang membangun sangat diharapkan.

Penulis mengucapkan terima kasih kepada guru pembimbing, pihak sekolah, serta teman-teman yang telah membantu proses perancangan alat ini.

[Nama Kota], .................. 2026

Penyusun

<!--pagebreak-->

# DAFTAR ISI

<!--toc-->

<!--pagebreak-->

# BAB I PENDAHULUAN

## 1.1 Latar Belakang

Penyemprotan tanaman merupakan pekerjaan rutin di bidang pertanian dan perkebunan. Pada lahan dengan jarak tanam tidak beraturan, penyemprotan manual membutuhkan banyak waktu dan tenaga. Petani juga harus berjalan bolak-balik sambil membawa tangki semprot yang berat.

Mobil RC (radio control) merupakan kendaraan yang mudah dikendalikan dan sudah banyak digunakan untuk proyek robotika. Dengan menambahkan modul penyemprot, mobil RC dapat dimanfaatkan sebagai kendaraan penyemprot jarak jauh. Operator cukup mengendalikan mobil dari jarak aman, sehingga tidak perlu berjalan di antara tanaman.

Berdasarkan hal tersebut, penulis merancang **modul penyemprot tanaman otomatis** yang dipasang di bagian belakang mobil RC. Modul ini memiliki dua kepala semprot yang bergerak naik-turun secara berlawanan arah untuk menyesuaikan tinggi tanaman, serta dapat dikalibrasi langsung melalui halaman web tanpa mengubah program.

## 1.2 Rumusan Masalah

1. Bagaimana merancang modul penyemprot yang dapat dipasang dan dilepas pada mobil RC tanpa merusak mobil aslinya?
2. Bagaimana menggerakkan dua kepala semprot naik-turun secara berlawanan arah dengan satu motor stepper?
3. Bagaimana mengatur waktu naik, waktu turun, dan waktu pompa melalui halaman web?
4. Bagaimana menghentikan pompa secara otomatis ketika air hampir habis?

## 1.3 Tujuan

1. Membuat modul penyemprot tanaman yang bersifat *bolt-on* pada mobil RC.
2. Membuat mekanisme dua *carriage* (kereta) yang bergerak berlawanan arah menggunakan satu stepper dan sabuk.
3. Membuat antarmuka web pada ESP32 untuk kalibrasi durasi gerak dan durasi pompa.
4. Menambahkan pengaman level air agar pompa tidak menyala saat tangki kosong.

## 1.4 Manfaat

| Untuk | Manfaat |
|---|---|
| Siswa | Melatih perancangan mekanik, elektronik, dan pemrograman dalam satu proyek |
| Sekolah | Menambah alat peraga untuk pembelajaran robotika dan otomasi |
| Petani / pengguna | Mengurangi tenaga dan waktu penyemprotan pada lahan dengan jarak tanam tidak beraturan |

## 1.5 Batasan Masalah

1. Modul dipasang pada mobil RC yang sudah ada, bukan membuat mobil baru.
2. Kapasitas tangki dibatasi **5 liter** agar beban mobil masih aman.
3. Tinggi tanaman yang dilayani **1–1,5 meter**.
4. Kontrol dilakukan melalui **hotspot WiFi ESP32**, tanpa aplikasi Android khusus.
5. Cairan yang diuji adalah **air**; penggunaan pestisida dilakukan terpisah dengan alat pelindung diri.

<!--pagebreak-->

# BAB II LANDASAN TEORI

## 2.1 Mobil RC

Mobil RC adalah kendaraan mainan berukuran kecil yang dikendalikan menggunakan gelombang radio. Pada proyek ini mobil RC hanya berfungsi sebagai penggerak dan pengarah, sedangkan modul semprot merupakan alat tambahan yang dipasang di belakang.

## 2.2 Motor Stepper dan Driver

Motor stepper adalah motor listrik yang berputar dalam langkah-langkah kecil (step) yang tetap. Karena posisinya dapat dihitung, motor ini cocok untuk gerakan naik-turun yang presisi.

| Bagian | Fungsi |
|---|---|
| Motor stepper | Mengubah pulsa listrik menjadi putaran bertahap |
| Driver (A4988) | Menguatkan sinyal STEP/DIR ESP32 menjadi arus kumparan motor (hingga 2 A) |
| Sinyal STEP | Satu pulsa = satu langkah; frekuensi pulsa menentukan kecepatan |
| Sinyal DIR | Menentukan arah putaran (naik atau turun) |
| Sinyal EN | Menghidupkan/mematikan driver agar motor tidak panas saat diam |
| Mikrostep 1/8 | 1600 langkah per putaran sehingga gerakan lebih halus |
| Pulley GT2 20T | 40 mm gerak linier per putaran (40 langkah/mm) |

Pada proyek ini motor stepper memutar *pulley* GT2 yang menarik sabuk (*belt*). Sabuk dihubungkan ke dua carriage sehingga ketika satu carriage naik, carriage lainnya turun.

## 2.3 ESP32

ESP32 adalah mikrokontroler dengan WiFi dan Bluetooth bawaan. ESP32 digunakan sebagai otak sistem karena dapat:

1. Membaca tombol dan sensor.
2. Mengendalikan motor stepper dan relay.
3. Menjalankan server web sehingga pengaturan dapat diubah dari HP.
4. Menyimpan pengaturan di memori NVS agar tidak hilang saat listrik mati.

## 2.4 Pompa Diaphragm dan Solenoid Valve

Pompa diaphragm 12 V digunakan untuk mengalirkan cairan dari tangki ke nozzle. Pompa jenis ini tahan terhadap cairan yang mengandung partikel kecil dan tidak memerlukan *priming*.

*Solenoid valve* tipe **NC (normally closed)** dipakai sebagai katup. Saat listrik mati, katup otomatis menutup sehingga cairan tidak menetes.

## 2.5 Sensor Level Air

Sensor level air yang dipakai adalah **float switch** (pelampung). Prinsip kerjanya sederhana: pelampung naik-turun menggerakkan kontak di dalam tabung. Kontak ini dibaca ESP32 sebagai sinyal "air cukup" atau "air habis".

Kelebihan float switch adalah murah, tidak perlu kalibrasi, dan tidak terpengaruh warna cairan. Kekurangannya hanya dapat membaca satu titik ketinggian, bukan persentase.

## 2.6 Limit Switch

Limit switch adalah tombol mikro yang ditekan oleh bagian mekanik yang bergerak. Pada proyek ini limit switch dipasang di ujung atas dan ujung bawah lintasan. Fungsinya sebagai **batas pengaman**: jika sabuk selip atau kalibrasi durasi terlalu panjang, motor tetap berhenti.

<!--pagebreak-->

# BAB III PERANCANGAN

## 3.1 Gambaran Umum Sistem

![Diagram blok sistem](diagram-blok.png)

Sistem terdiri dari tiga bagian:

1. **Mekanik** — rangka, tangki, dua pilar, sabuk, dua carriage, dan nozzle.
2. **Elektrik** — baterai 12 V, buck converter, ESP32, driver A4988, relay, pompa, dan solenoid.
3. **Perangkat lunak** — firmware ESP32 dan halaman web untuk kalibrasi.

## 3.2 Spesifikasi Alat

| Parameter | Nilai |
|---|---|
| Tinggi tanaman | 1–1,5 m |
| Kapasitas tangki | 5 L |
| Berat mobil RC | < 5 kg |
| Berat modul (estimasi) | ± 14,4 kg termasuk air |
| Motor penggerak | NEMA 17 tipe 4401, 12 V 1,7 A (0,42 Nm) + driver A4988 |
| Mekanisme | 2 pilar, sabuk, 2 carriage berlawanan arah |
| Kontrol | ESP32, web melalui hotspot WiFi |
| Daya | Baterai 12 V 5 Ah |
| Pengaman | Limit switch atas/bawah, float switch (E-stop: rencana, belum di firmware) |

## 3.3 Perancangan Mekanik

![Tampak atas rangka](../../04-GAMBAR-TEKNIK/frame_top.png)

![Tampak samping rangka](../../04-GAMBAR-TEKNIK/frame_side.png)

![Detail mekanisme: belt + 2 carriage](../../04-GAMBAR-TEKNIK/mechanism.png)

![Exploded view](../../04-GAMBAR-TEKNIK/exploded.png)

Prinsip kerja mekanisme:

1. Satu motor stepper berada di tengah rangka.
2. Motor memutar pulley penggerak di bawah; pulley idler di atas membalik arah sabuk.
3. Sabuk dihubungkan ke dua carriage.
4. Ketika carriage kanan turun, carriage kiri naik. Sebaliknya.
5. Kedua carriage dibuat **sama berat** agar saling menyeimbangkan sehingga tidak jatuh saat listrik mati.

Rangka dibuat dari hollow aluminium agar ringan. Modul diikat ke **chassis logam** mobil menggunakan baut M6 dan plat distribusi beban, bukan ke bodi plastik.

## 3.4 Perancangan Elektrik

### 3.4.1 Peta Pin ESP32

| Fungsi | GPIO | Keterangan |
|---|---|---|
| A4988 STEP | 26 | pulsa langkah |
| A4988 DIR | 27 | arah putar |
| A4988 EN | 25 | aktif LOW (driver hidup) |
| A4988 MS1/MS2/MS3 | jumper | H/H/L = mikrostep 1/8 |
| Limit atas | 32 | INPUT_PULLUP |
| Limit bawah | 33 | INPUT_PULLUP |
| Relay pompa | 13 | aktif HIGH |
| DHT22 | 4 | suhu dan kelembapan |
| Float switch | 18 | NC, HIGH = air kritis |
| LED kuning | 21 | indikator level |
| LED merah | 22 | indikator kritis |
| Buzzer | 23 | alarm air rendah |

### 3.4.2 Skema Daya

```text
Baterai 12V ──┬── relay ── pompa 12V
              ├── relay ── solenoid NC
              ├── A4988 VMOT + kapasitor 100uF ── NEMA 17
              └── buck 12V→5V ── ESP32 ── STEP/DIR/EN ── A4988
```

Semua titik GND disatukan (*star ground*). Dioda flyback dipasang paralel terbalik pada pompa dan solenoid untuk menahan tegangan kejut saat dimatikan.

### 3.4.3 Pengaman Level Air

```text
GPIO18 ──── float switch (NC) ──── GND
```

- Air cukup: kontak tertutup, GPIO18 membaca LOW.
- Air kritis: kontak terbuka, GPIO18 membaca HIGH.
- Firmware mematikan pompa dan membunyikan buzzer.
- Sebagai pengaman tambahan, float switch dapat dipasang seri dengan kumparan relay, sehingga pompa tetap mati walaupun program *hang*.

## 3.5 Perancangan Perangkat Lunak

### 3.5.1 Fitur Firmware

| Fitur | Keterangan |
|---|---|
| Mode manual | Tombol naik, turun, home, dan set maksimum |
| Kalibrasi durasi | Durasi naik, turun, dan jeda diatur dalam detik |
| Siklus pompa | Pompa nyala X detik, mati Y detik |
| Mode RUN | Pompa dan stepper berjalan bersamaan |
| Mode Lahan | Fase aktif (semprot + gerak) bergantian dengan fase jeda (pompa mati, nozzle diam) |
| Penyimpanan | Semua pengaturan disimpan di NVS, tidak hilang saat restart |
| Pengaman | Limit switch, float switch, tombol STOP |

### 3.5.2 Kalibrasi Durasi

Firmware tidak memakai satuan *step per detik* agar pengguna tidak perlu menghitung. Pengguna cukup mengisi **durasi penuh** dalam detik. Firmware menghitung interval antar-step secara otomatis:

```text
interval (µs) = (durasi_ms × 1000) / jumlah_step_maksimum
```

Nilai interval dibatasi antara 150 µs dan 200.000 µs agar motor tidak kehilangan langkah.

### 3.5.3 API Web

| Endpoint | Fungsi |
|---|---|
| `/api/status` | Data posisi, pompa, air, suhu |
| `/api/run` | Mulai mode RUN |
| `/api/row` | Mulai mode lahan |
| `/api/stop` | Hentikan semua |
| `/api/timing` | Simpan kalibrasi durasi |
| `/api/pump` | Tes pompa manual |
| `/api/cal` | Simpan posisi maksimum |
| `/api/wifi` | Simpan SSID dan password |

### 3.5.4 Mode Lahan

Mode ini dibuat karena lahan memiliki jarak tanam tidak beraturan.

| Fase | Pompa | Stepper | Diatur oleh |
|---|---|---|---|
| Aktif | siklus nyala/mati | naik-turun terus | durasi aktif (detik) |
| Jeda | mati | diam | durasi jeda (detik) |

Jumlah baris dapat diisi, atau diisi `0` agar berjalan terus sampai tombol STOP ditekan.

<!--pagebreak-->

# BAB IV BILL OF MATERIALS DAN ANGGARAN

## 4.1 Daftar Komponen

![Katalog komponen](../../07-BILL-OF-MATERIALS/bom-komponen.png)

## 4.2 Rincian Biaya

| Kelompok | Jumlah item | Estimasi |
|---|---|---|
| Elektronik dan kontrol | 6 | Rp 335.000 |
| Mekanik dan penggerak | 8 | Rp 680.000 |
| Cairan dan semprot | 7 | Rp 680.000 |
| Daya dan keamanan | 3 | Rp 330.000 |
| Sensor | 6 | Rp 158.000 |
| **Subtotal komponen** | **30** | **Rp 2.183.000** |
| Alat (jika belum punya) | — | ± Rp 400.000 |
| **Total** | | **± Rp 2.583.000** |

Rincian lengkap ada pada `07-BILL-OF-MATERIALS/bom.csv`. Harga bersifat estimasi dan dapat berubah.

## 4.3 Analisis Kelayakan Beban

### 4.3.1 Berat Total

| Komponen | Massa (kg) |
|---|---|
| Air 5 L | 5,0 |
| Tangki dan fitting | 0,6 |
| Rangka dan plat | 2,5 |
| Tower, guide, sabuk, pulley | 1,8 |
| Carriage, nozzle, selang | 0,8 |
| Pompa | 0,9 |
| Baterai 12 V 5 Ah | 1,5 |
| Box elektronik | 0,7 |
| Bracket dan baut | 0,6 |
| **Total modul** | **± 14,4** |
| Mobil RC | < 5 |
| **Total berjalan** | **± 19,4** |

Rasio beban terhadap mobil sekitar **4 : 1**. Ini sangat berat untuk mobil RC di bawah 5 kg, sehingga pengujian wajib bertahap: mulai dari 1 liter, lalu 2 liter, baru 5 liter. Jika mobil tidak mampu menariknya, tangki harus diperkecil atau mobil diganti skala lebih besar.

### 4.3.2 Risiko Terguling

Dengan tinggi titik berat 0,45 m dan lebar track 0,30 m:

```text
a_tip = g × (track / 2) / h_cog
a_tip = 9,81 × 0,15 / 0,45 = 3,27 m/s² ≈ 0,33 g
```

Grip ban di rumput sekitar 0,5 g, artinya mobil dapat terguling sebelum ban selip saat berbelok tajam. Karena itu:

1. Tangki diletakkan serendah mungkin.
2. Tower diturunkan saat transportasi.
3. Kecepatan dibatasi saat menyemprot.
4. Track roda diperlebar bila memungkinkan.

### 4.3.3 Torsi Pengangkat

Kedua carriage dibuat sama berat, sehingga motor hanya melawan gesekan dan
ketidakseimbangan, bukan seluruh berat carriage. Dengan asumsi gaya perlu
5–10 N dan jari-jari pulley GT2 20T = 6,4 mm:

```text
T = F × r = 10 × 0,0064 = 0,064 Nm
```

Motor NEMA 17 tipe 4401 memiliki torsi tahan (holding torque) sekitar 0,42 Nm.
Dengan pulley yang sama, gaya angkat yang tersedia:

```text
F = T / r = 0,42 / 0,0064 ≈ 65 N  (≈ 6,6 kg)
```

| Motor | Torsi | Gaya angkat di pulley 20T | Keterangan |
|---|---|---|---|
| Geared 5 V 1/16 | ± 0,04–0,08 Nm | ± 6–12 N | margin tipis, tidak dipakai |
| **NEMA 17 4401 1,7 A** | **± 0,42 Nm** | **± 65 N** | **dipakai, driver A4988** |
| NEMA 17 48 mm 0,55 Nm | ± 0,55 Nm | ± 86 N | alternatif lebih kuat |
| NEMA 23 | 1,2–3 Nm | ± 190–470 N | berlebihan, berat |

Kesimpulan: NEMA 17 4401 dipilih karena torsi 0,42 Nm memberikan cadangan
lebih dari 5× terhadap kebutuhan (± 12 N untuk dua carriage dan nozzle), dengan
berat motor hanya ± 0,35 kg. Arus driver disetel pada Vref 0,5–0,68 V
(± 1,25–1,7 A); pada 1,25 A torsi masih ± 0,31 Nm (± 48 N), tetap jauh di atas
kebutuhan. Rancangan awal memakai geared stepper 5 V, tetapi margin torsinya
terlalu tipis sehingga diganti sebelum pembelian.

### 4.3.4 Kekuatan Rangka

Hollow 20×20×1,2 mm, bentang 400 mm, beban 150 N:

```text
M = P·L/8 = 7,5 Nm
σ = M·c/I = 14 MPa
SF = 235/14 ≈ 16 (statis)
```

Dengan percepatan 3 g, tegangan menjadi ± 42 MPa dan *safety factor* turun menjadi ± 5,6. Rangka masih aman. Titik lemah justru ada pada **bracket ke bodi plastik**, sehingga pemasangan wajib menggunakan plat distribusi beban.

### 4.3.5 Daya

| Beban | Arus 12 V |
|---|---|
| Pompa diaphragm | 1,2–1,8 A |
| Motor stepper NEMA 17 (saat bergerak) | 1,2–1,7 A |
| Motor stepper (diam, EN mati) | 0 A |
| Solenoid | 0,8 A |
| ESP32, relay, dan sensor | 0,3 A |
| **Arus puncak** | **± 4,5 A** |

Driver A4988 wajib disetel pada Vref 0,5–0,68 V agar arus motor tidak melebihi
1,7 A. Tanpa penyetelan, driver menarik arus penuh dan cepat panas. Saat motor
diam lebih dari 0,9 detik, firmware mematikan pin EN sehingga konsumsi turun
mendekati nol.

Tanpa fuse, arus hubung singkat tidak dibatasi. Baterai 12 V 5 Ah secara teori
bertahan ± 1,5 jam pada beban rata-rata 3,3 A, tetapi pemakaian campuran dan
penuaan baterai membuat angka nyata sekitar 45–60 menit. Untuk pemakaian lebih
lama disarankan baterai 12 V 7 Ah.

<!--pagebreak-->

# BAB V HASIL DAN PEMBAHASAN

## 5.1 Status Pengembangan

| Bagian | Status |
|---|---|
| Perancangan mekanik (CAD) | Selesai, masih memakai ukuran estimasi |
| Gambar teknik | Selesai (4 gambar PNG + SVG) |
| Analisis kelayakan | Selesai |
| Daftar bahan dan anggaran | Selesai |
| Diagram wiring | Selesai |
| Firmware ESP32 | Selesai (kalibrasi, mode lahan, pengaman air) |
| Halaman web | Selesai (status, kalibrasi, mode lahan) |
| Perakitan fisik | Belum dilakukan |
| Pengujian lapangan | Belum dilakukan |

## 5.2 Rencana Pengujian

| No | Pengujian | Alat ukur | Kriteria berhasil | Hasil |
|---|---|---|---|---|
| 1 | Gerak naik dan turun | penggaris | mencapai atas dan bawah tanpa macet | — |
| 2 | Limit switch | multimeter | motor berhenti saat ditekan | — |
| 3 | Kalibrasi durasi | stopwatch | selisih < 0,5 detik dari setelan | — |
| 4 | Debit pompa | gelas ukur | debit stabil, tidak ada gelembung | — |
| 5 | Uji beban bertahap | timbangan | rangka tidak bengkok, roda tidak mentok | — |
| 6 | Float switch | air | pompa mati saat air kritis | — |
| 7 | Uji jalan | — | mobil dapat berjalan dan menyemprot | — |

## 5.3 Pembahasan

Perancangan ini menunjukkan bahwa modul penyemprot dapat dibuat sebagai alat tambahan tanpa mengubah mobil RC. Penggunaan satu stepper dengan sabuk membuat mekanisme lebih sederhana dibanding dua motor terpisah, karena kedua carriage otomatis bergerak berlawanan arah.

Kalibrasi berbasis waktu membuat pengguna tidak perlu memahami satuan step. Perubahan durasi dapat dilakukan langsung dari halaman web dan disimpan di memori ESP32, sehingga program tidak perlu di-upload ulang.

Kendala utama yang masih dihadapi adalah **ukuran mobil RC belum diukur secara pasti**. Semua ukuran pada gambar CAD masih berupa estimasi. Selain itu, firmware belum dikompilasi dan diuji pada perangkat keras karena keterbatasan alat pengembangan.

## 5.4 Kendala

1. Ukuran asli mobil RC belum diukur.
2. Firmware belum diuji pada alat sebenarnya.
3. Render 3D dan file STL belum dibuat karena membutuhkan komputer dengan aplikasi OpenSCAD.
4. Persentase level air masih berupa estimasi dari lama pompa menyala, bukan pengukuran langsung; sensor yang dipakai baru float switch.

<!--pagebreak-->

# BAB VI PENUTUP

## 6.1 Kesimpulan

1. Modul penyemprot tanaman untuk mobil RC telah dirancang secara mekanik, elektrik, dan perangkat lunak.
2. Mekanisme dua carriage berlawanan arah dapat digerakkan dengan satu motor stepper melalui sabuk.
3. Kalibrasi durasi naik, durasi turun, dan durasi pompa dapat dilakukan melalui halaman web dan tersimpan permanen di ESP32.
4. Pengaman level air menggunakan float switch dapat mematikan pompa secara otomatis saat air hampir habis.
5. Berdasarkan perhitungan, tangki 5 liter masih layak secara struktur, tetapi memerlukan pemasangan ke chassis logam dan pengujian beban bertahap.

## 6.2 Saran

1. Lakukan pengukuran mobil RC sebelum memotong bahan.
2. Uji alat dengan air terlebih dahulu sebelum menggunakan pestisida.
3. Tambahkan sensor persentase level air (load cell atau sensor ultrasonik) agar sisa air dapat dipantau.
4. Tambahkan tombol *emergency stop* yang memutus daya motor dan pompa.
5. Dokumentasikan setiap pengujian dalam bentuk foto dan video.

<!--pagebreak-->

# DAFTAR PUSTAKA

1. Espressif Systems. *ESP32 Series Datasheet*. https://www.espressif.com
2. Arduino. *Arduino Language Reference*. https://www.arduino.cc/reference
3. Allegro MicroSystems. *A4988 DMOS Microstepping Driver Datasheet*.
4. StepperOnline. *NEMA 17 Bipolar Stepper Motor 42×42 mm, 1,7 A*. https://www.omc-stepperonline.com
4. Dokumentasi proyek LUXKY RC Spray Car. https://github.com/lukynwprjct/luxky-rc-spray-car

<!--pagebreak-->

# LAMPIRAN

## Lampiran A — Daftar Bahan Lengkap

<!--bomtable-->

## Lampiran B — Berkas Proyek

1. Kode sumber firmware: `09-ESP32-FIRMWARE/spraybot.ino`
2. Halaman web: `09-ESP32-FIRMWARE/web_ui.h`
3. CAD parametrik: `05-CAD-SOURCE/luxky_spray_car.scad`
4. Gambar teknik: `04-GAMBAR-TEKNIK/`
5. Daftar bahan: `07-BILL-OF-MATERIALS/bom.csv`
6. Analisis kelayakan: `08-DOKUMENTASI/feasibility.md`
7. Dokumentasi perakitan: `08-DOKUMENTASI/assembly.md`
8. Repositori daring: https://github.com/lukynwprjct/luxky-rc-spray-car
