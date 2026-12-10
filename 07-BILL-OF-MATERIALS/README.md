# Bill of Materials (BOM)

| File | Isi |
|---|---|
| `bom.csv` | sumber data — 31 item, grand total **Rp 2.329.000** |
| `bom.md` | ringkasan + opsi penghematan + catatan beli |
| `bom-komponen.png` | katalog visual (dibuat dari `bom.csv`) |
| `daftar_belanja.docx` | **dokumen RAB siap cetak/edit di Word** |
| `daftar_belanja.pdf` | versi PDF, 3 halaman A4 |
| `daftar_belanja.html` | versi HTML (bisa dibuka Word) |
| `make_rab.py` | generator HTML + PDF dari `bom.csv` |
| `make_rab_docx.py` | generator `.docx` tanpa library tambahan |

## Cara generate ulang

```bash
python3 make_rab.py        # -> daftar_belanja.html
python3 -c "from weasyprint import HTML; HTML(filename='daftar_belanja.html').render().write_pdf('daftar_belanja.pdf')"
python3 make_rab_docx.py   # -> daftar_belanja.docx
python3 generate_bom_image.py
```

Setelah mengubah `bom.csv`, jalankan ketiga perintah di atas lalu
`python3 ../08-DOKUMENTASI/laporan/build_laporan.py` supaya tabel BOM di
laporan ikut berubah.

## Catatan harga

Harga = estimasi e-commerce Indonesia (Des 2026), **belum ada pembelian**.
Kolom "Cek Harga" di dokumen mengarah ke pencarian Tokopedia/Shopee, bukan
deep-link produk (link produk sering mati dan harganya berubah).
