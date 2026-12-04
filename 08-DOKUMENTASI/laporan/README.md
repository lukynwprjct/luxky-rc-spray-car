# Laporan Proyek (untuk sekolah)

Folder ini berisi laporan siap cetak.

| File | Isi |
|---|---|
| `LAPORAN.md` | Sumber laporan (markdown) |
| `laporan.pdf` | **hasil jadi, 25 halaman A4** |
| `laporan.html` | versi web, gambar sudah ditanam di dalam file |
| `build_laporan.py` | Mengubah `LAPORAN.md` → `laporan.html` |
| `diagram-blok.svg` / `.png` | Diagram blok sistem |
| `generate_blok.py` | Membuat ulang diagram blok |

## 1. Isi identitas dulu

Buka `LAPORAN.md`, bagian paling atas:

```yaml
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
```

Ganti semua teks dalam `[ ]`. Identitas juga muncul di halaman pengesahan —
isi bagian titik-titik di sana.

## 2. Build ulang

```bash
cd 08-DOKUMENTASI/laporan
python3 build_laporan.py
```

## 3. PDF sudah dibuat otomatis

Setiap `python3 build_laporan.py` juga menghasilkan `laporan.pdf` (butuh
`pip install weasyprint`). Nomor halaman dan daftar isi ikut otomatis.

Kalau mau PDF dari HP tanpa library:

## 3b. Jadi PDF (di HP)

1. Buka `laporan.html` di **Chrome**.
2. Titik tiga → **Cetak**.
3. Tujuan: **Simpan sebagai PDF**.
4. Kertas **A4**, margin **Default**, aktifkan **Headers and footers** kalau mau nomor halaman.
5. Simpan.

## 4. Jadi Word (.docx)

1. Buka `laporan.html` di **Google Docs** (File → Open → Upload).
2. Atau buka di Microsoft Word (File → Open → pilih `laporan.html`).
3. Setelah terbuka, **Save as** → `.docx`.
4. Rapikan margin dan font kalau perlu.

## 5. Yang masih harus diisi manual

- [ ] Nama penyusun, NIS, kelas, guru pembimbing, nama sekolah
- [ ] Tanda tangan pada halaman pengesahan
- [ ] Foto alat (setelah dirakit)
- [ ] Hasil pengujian pada tabel 5.2 (kolom "Hasil")
- [ ] Logo sekolah (ganti kotak "LOGO SEKOLAH" di `build_laporan.py`, bagian `cover()`)

## Catatan

- Laporan ini jujur menyebut bahwa **alat belum dirakit dan belum diuji**.
  Isi kolom hasil pengujian setelah alat selesai.
- Jangan mengarang data pengujian. Guru biasanya menanyakan prosesnya.
