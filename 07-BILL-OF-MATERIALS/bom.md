# BOM — LUXKY RC Spray Car (5 L)

Sumber data: `bom.csv`. Semua harga **ESTIMASI** pasar Indonesia, cek ulang saat beli.

> **Ini daftar rencana belanja, bukan barang yang sudah dibeli.** Belum ada pembelian tercatat.

> **Catatan revisi:** hardware aktual memakai **NEMA 23 + TB6600**. Baris motor
> (NEMA 17 4401), driver (A4988), dan pulley bore 5 mm di `bom.csv` masih versi
> lama; perlu diganti ke NEMA 23 57 mm 3 A, TB6600, dan pulley/coupler bore sesuai
> poros NEMA 23 (6,35/8 mm) beserta harga terbaru.

## Katalog visual
![Daftar komponen](bom-komponen.png)

Gambar di atas dibuat otomatis dari `bom.csv` (ikon vektor, bukan foto produk).
Regenerate:

```bash
python3 generate_bom_image.py
```

## Total
| | |
|---|---|
| Subtotal komponen (31 item) | Rp 2.329.000 |
| Alat (kalau belum punya) | ± Rp 400.000 |
| **Total** | **± Rp 2.729.000** |

## Penghematan / opsi
| Ganti | Dari | Ke | Hemat |
|---|---|---|---|
| Motor | NEMA 17 4401 1,7A + A4988 | (sudah dipakai, tidak ada opsi lebih murah) | — |
| Rangka | Besi hollow | Aluminium hollow | ± Rp 50.000 + 1.2 kg |
| Baterai | 12V 5Ah | 12V 3Ah (uji pendek) | ± Rp 100.000 + 0.6 kg |
| Tangki | 5 L | 3 L untuk prototipe | ± Rp 30.000 + 2 kg |
| Sensor | JSN-SR04T | HC-SR04 + housing (tidak waterproof) | ± Rp 50.000 |

## Catatan beli
- **A4988** diberi VMOT 12 V + kapasitor 100 µF. Vref disetel 0,5 V (±1,25 A).
- **Solenoid NC**: pilih normally closed supaya mati = aliran tertutup (fail-safe).
- **Pompa**: cek debit aktual (L/min) sebelum hitung dosis. Jangan percaya label.
- **Baterai**: SLA lebih murah/berat; Li-ion 3S lebih ringan tapi butuh BMS.
- **Belt GT2**: pakai lebar 6 mm + pulley 20T. Jangan pakai V-belt (selip).
- **Linear rail**: MGN12 cukup untuk carriage < 2 kg.
- **Baut**: minimal M5, pakai plat distribusi saat menembus chassis.

## Belum termasuk
- Mobil RC (sudah ada).
- Alat: solder, multimeter, bor, tang crimp, kunci L.
- Ongkos bubut/bending plat.
- Pestisida/cairan uji.
