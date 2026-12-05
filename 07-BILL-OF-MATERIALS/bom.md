# BOM — LUXKY RC Spray Car (5 L)

Sumber data: `bom.csv`. Semua harga **ESTIMASI** pasar Indonesia, cek ulang saat beli.

> **Ini daftar rencana belanja, bukan barang yang sudah dibeli.** Belum ada pembelian tercatat.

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
| Subtotal komponen | Rp 2.183.000 |
| Alat (kalau belum punya) | ± Rp 400.000 |
| **Total** | **± Rp 2.583.000** |

## Penghematan / opsi
| Ganti | Dari | Ke | Hemat |
|---|---|---|---|
| Motor | Geared 5V + ULN2003 | NEMA17 60mm 1Nm + A4988 (kalau slip) | + ± Rp 240.000 |
| Rangka | Besi hollow | Aluminium hollow | ± Rp 50.000 + 1.2 kg |
| Baterai | 12V 5Ah | 12V 3Ah (uji pendek) | ± Rp 100.000 + 0.6 kg |
| Tangki | 5 L | 3 L untuk prototipe | ± Rp 30.000 + 2 kg |
| Sensor | JSN-SR04T | HC-SR04 + housing (tidak waterproof) | ± Rp 50.000 |

## Catatan beli
- **ULN2003** diberi 5 V (bukan 12 V). Motor 5V geared, 4 kabel.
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
