# Upload lewat ArduinoDroid (Android)

Panduan ini untuk kondisi: **ESP32 dicolok ke HP pakai kabel USB-C**, tanpa laptop.

---

## ⚠️ Baca dulu: 2 hal yang sering bikin gagal

### 1. Kabel C-to-C sering tidak terbaca

Banyak board ESP32 murah (yang pakai chip **CH340**) tidak punya resistor CC di
port USB-C-nya. Akibatnya kabel **USB-C ke USB-C tidak dikenali** — HP cuma ngecas,
tidak muncul dialog USB.

Cara tes cepat:
- Colok kabel → lihat notifikasi Android. Kalau **tidak ada** notifikasi
  "USB device connected" / "Perangkat USB terhubung", berarti belum terdeteksi.
- Kalau begitu: pakai kabel **USB-A ke USB-C** + adaptor OTG, atau kabel
  **C ke C yang ada chip** (kabel bawaan HP biasanya bagus).
- Board dengan **CP2102** biasanya aman di kabel C-to-C.

### 2. Termux tidak bisa dipakai untuk flash

Android tidak memberi akses port serial ke aplikasi biasa (`/dev/bus/usb`
permission denied). Jadi upload **harus** lewat aplikasi yang punya izin USB host,
yaitu ArduinoDroid. Ini bukan soal bisa/tidak bisa diakali — memang tidak ada
jalurnya dari Termux tanpa root.

---

## Langkah upload

### 1. Install ArduinoDroid

- Play Store → cari **ArduinoDroid** (by Anton Smirnov)
- Beri izin **penyimpanan** saat diminta

### 2. Salin file sketch

File yang dipakai: **`dist/spraybot/spraybot.ino`** (sudah satu file, tanpa library
tambahan).

- Buka file manager → buat folder `ArduinoDroid/spraybot/`
- Copy `spraybot.ino` ke folder itu

> Nama folder **harus sama** dengan nama file (`spraybot`), ini syarat Arduino.

### 3. Tambahkan board ESP32

1. Di ArduinoDroid → menu **⋮ → Board list → Add board** (atau *Boards manager*)
2. Isi URL:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
3. Pilih **esp32 by Espressif Systems** → Install
   (download ± 200 MB, butuh internet stabil, sabar)
4. Setelah selesai, pilih board: **ESP32 Dev Module**

### 4. Compile

- Buka `spraybot.ino` → tombol **Compile** (ikon ✓ / hammer)
- Kalau berhasil muncul `Sketch uses ... bytes`, lanjut upload
- Kalau error, screenshot bagian merahnya

### 5. Upload

1. Colok ESP32 ke HP (pakai OTG kalau perlu)
2. Android akan minta izin **"Izinkan ArduinoDroid mengakses perangkat USB?"** → **Izinkan**
3. Pilih port yang muncul (biasanya `/dev/bus/usb/...` atau `ttyUSB0`)
4. Tombol **Upload** (ikon panah)

Kalau board tidak masuk mode boot: **tahan tombol BOOT** di board, tekan **EN/RST**
sekali, lepas BOOT, lalu upload lagi.

### 6. Cek hasil

- Buka WiFi HP → cari **`SprayBot-XXXX`** → password `spraybot123`
- Browser → `http://192.168.4.1`

---

## Troubleshooting

| Gejala | Solusi |
|---|---|
| Tidak ada dialog izin USB | Kabel C-to-C tidak didukung → ganti kabel/adaptor OTG |
| "No serial port found" | Coba cabut-colok, ganti kabel, pastikan OTG aktif di setting HP |
| Gagal install board ESP32 | Internet putus / storage penuh. Coba ulang, atau pakai WiFi stabil |
| `Compile error: ArduinoOTA.h not found` | Core ESP32 belum ter-install benar → install ulang |
| Upload stuck di `Connecting...` | Tahan BOOT + tekan RST, lalu upload |
| Upload sukses tapi WiFi tidak muncul | Cek Serial Monitor 115200, atau tekan RST sekali |

---

## Kalau ArduinoDroid tetap gagal

Jujur: ArduinoDroid sudah lama tidak diupdate dan bisa rewel di Android 12+.
Urutan alternatif dari yang paling gampang:

1. **Pinjam laptop sekali** → Arduino IDE → upload → setelah itu update firmware
   berikutnya bisa **OTA lewat WiFi** (sudah aktif di sketch ini, password
   `spraybot123`).
2. **Minta toko/teknisi** flash file `.ino` ini (cuma butuh 1x).
3. Coba aplikasi lain yang mendukung USB serial + esptool di Android
   (hasil bervariasi tergantung HP).

Setelah firmware pertama masuk, semua update selanjutnya **tidak perlu kabel**:

```
Arduino IDE (PC) → Tools → Port → spraybot at 192.168.4.1
```

atau lewat jaringan yang sama: `spraybot.local`.
