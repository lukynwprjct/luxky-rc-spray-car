#!/usr/bin/env python3
"""Buat dokumen RAB (Rancangan Anggaran Biaya) HTML dari bom.csv.

Pakai:
    python3 make_rab.py

Hasil: daftar_belanja.html  (buka di Word -> Save As .docx, atau print ke PDF)
"""
import csv
import html
import urllib.parse
from datetime import date

SUMBER = "bom.csv"
KELUARAN = "daftar_belanja.html"

KATEGORI = [
    ("A. Elektronik, Kontrol & Daya", [
        "ESP32 DevKit", "Driver A4988", "Terminal block", "Kabel + konektor",
        "Buck converter", "Relay pompa", "Relay solenoid", "Baterai",
        "Emergency stop", "Kapasitor elektrolit",
    ]),
    ("B. Mekanik & Penggerak", [
        "Motor NEMA 17 4401", "Pulley GT2 20T", "Belt GT2", "Bearing 608ZZ",
        "Linear rail", "Hollow", "Plat", "Bracket + baut",
    ]),
    ("C. Sistem Cairan & Semprot", [
        "Tangki air", "Pompa diaphragm", "Filter air", "Regulator + gauge",
        "Solenoid valve", "Nozzle sprayer", "Selang + fitting", "Float switch",
    ]),
    ("D. Sensor & Pengaman", [
        "Limit switch", "Sensor jarak", "LED 5mm", "Resistor", "Buzzer",
    ]),
]


def esc(x):
    return html.escape(str(x))


def link_pencarian(nama, spesifikasi):
    kata = f"{nama} {spesifikasi}".replace(" - ", " ").strip()
    q = urllib.parse.quote(kata)
    return (f"https://www.tokopedia.com/search?q={q}",
            f"https://shopee.co.id/search?keyword={q}")


def baca_bom():
    with open(SUMBER, newline="", encoding="utf-8") as f:
        return [r for r in csv.DictReader(f) if r["no"].isdigit()]


def rupiah(n):
    return "Rp&nbsp;" + f"{int(n):,}".replace(",", ".")


def main():
    rows = baca_bom()
    nama_terpakai = set()
    out = []
    out.append(f"""<!DOCTYPE html>
<html lang="id"><head><meta charset="utf-8">
<title>RAB - Modul Penyemprot Tanaman Otomatis Mobil RC</title>
<style>
@page {{ size: A4; margin: 15mm 12mm; }}
body {{ font-family: "Times New Roman", Times, serif; font-size: 11.5pt; color:#000; margin:0 auto; max-width:190mm; }}
h1 {{ text-align:center; font-size:15pt; line-height:1.3; margin:0 0 2mm 0; }}
h2 {{ font-size:12.5pt; border-bottom:1pt solid #000; padding-bottom:1mm; margin:9mm 0 3mm 0; page-break-after:avoid; }}
table {{ border-collapse:collapse; width:100%; font-size:9.5pt; }}
th, td {{ border:0.5pt solid #555; padding:1.6mm 1.2mm; vertical-align:top; text-align:left; }}
th {{ background:#e9eef3; text-align:center; font-size:9.5pt; }}
tr {{ page-break-inside: avoid; }}
td.kanan, td.tengah {{ white-space:nowrap; }}
tr.total td {{ font-weight:bold; background:#f4f5f7; }}
tr.gtotal td {{ font-weight:bold; background:#dde5ee; border-top:1.5pt solid #000; font-size:10.5pt; }}
.kanan {{ text-align:right; }}
.tengah {{ text-align:center; }}
a {{ color:#0645ad; text-decoration:none; font-size:8.5pt; }}
.sub {{ text-align:center; font-size:9.5pt; margin:0 0 5mm 0; line-height:1.5; }}
.dis {{ font-size:9pt; color:#222; margin-top:5mm; text-align:justify; line-height:1.45; }}
.dis b {{ color:#000; }}
.sigtable {{ margin-top:8mm; width:100%; page-break-inside:avoid; }}
.sigtable td {{ border:none; padding:0 3mm; width:33%; text-align:center; font-size:10pt; line-height:1.5; }}
.garis {{ border-top:0.8pt solid #000; margin:14mm 6mm 1mm 6mm; }}
.rekap td, .rekap th {{ font-size:10pt; }}
</style></head><body>

<h1>RANCANGAN ANGGARAN BIAYA (RAB)<br>MODUL PENYEMPROT TANAMAN OTOMATIS<br>UNTUK MOBIL RC</h1>
<p class="sub">
Proyek : LUXKY RC Spray Car &mdash; Modul semprot modular, dudukan belakang<br>
Sekolah : SMK Negeri 1 &nbsp;|&nbsp; Tahun : {date.today().year}<br>
Tanggal penyusunan : {date.today().strftime('%d %B %Y')} &nbsp;|&nbsp; Status : <b>Rencana (belum ada pembelian)</b><br>
Mata uang : Rupiah (IDR)
</p>

<p class="dis">
<b>Tujuan dokumen.</b> RAB ini disusun agar pengajuan dana ke sekolah dapat diperiksa baris per baris.
Setiap komponen mencantumkan jumlah, spesifikasi, harga satuan, subtotal, dan <b>tautan pencarian</b> ke
marketplace publik (Tokopedia dan Shopee) sehingga harga dapat diverifikasi ulang oleh siapa pun.
Harga diambil dari kisaran harga e-commerce Indonesia pada Desember 2026 untuk barang baru, bukan barang bekas.
</p>
""")

    grand = 0
    rekap = []
    for judul, daftar in KATEGORI:
        items = [r for r in rows if r["nama"] in daftar]
        if not items:
            continue
        for r in items:
            nama_terpakai.add(r["nama"])
        subtotal = sum(int(r["total"]) for r in items)
        grand += subtotal
        rekap.append((judul, len(items), subtotal))

        out.append(f"<h2>{esc(judul)}</h2>")
        out.append("<table><tr>"
                   "<th style='width:5%'>No</th><th style='width:22%'>Nama Barang</th>"
                   "<th style='width:22%'>Spesifikasi</th><th style='width:5%'>Qty</th>"
                   "<th style='width:7%'>Sat.</th><th style='width:14%'>Harga Satuan</th>"
                   "<th style='width:14%'>Jumlah</th><th style='width:11%'>Cek Harga</th></tr>")
        for r in items:
            tok, shop = link_pencarian(r["nama"], r["spesifikasi"])
            satuan = r["material"] if r["material"] not in ("-", "") else "unit"
            out.append(
                "<tr>"
                f"<td class='tengah'>{r['no']}</td>"
                f"<td>{esc(r['nama'])}</td>"
                f"<td>{esc(r['spesifikasi'])}</td>"
                f"<td class='tengah'>{r['jumlah']}</td>"
                f"<td class='tengah'>{esc(satuan)}</td>"
                f"<td class='kanan'>{rupiah(r['estimasi_harga'])}</td>"
                f"<td class='kanan'>{rupiah(r['total'])}</td>"
                f"<td class='tengah'><a href='{tok}' target='_blank'>Tokopedia</a><br>"
                f"<a href='{shop}' target='_blank'>Shopee</a></td>"
                "</tr>")
        out.append(f"<tr class='total'><td colspan='6' class='kanan'>Subtotal {esc(judul)}</td>"
                   f"<td class='kanan'>{rupiah(subtotal)}</td><td></td></tr></table>")

    sisa = [r for r in rows if r["nama"] not in nama_terpakai]
    if sisa:
        sub = sum(int(r["total"]) for r in sisa)
        grand += sub
        out.append("<h2>E. Lain-lain</h2><table>")
        for r in sisa:
            out.append(f"<tr><td>{r['no']}</td><td>{esc(r['nama'])}</td>"
                       f"<td>{esc(r['spesifikasi'])}</td><td class='tengah'>{r['jumlah']}</td>"
                       f"<td class='kanan'>{rupiah(r['estimasi_harga'])}</td>"
                       f"<td class='kanan'>{rupiah(r['total'])}</td></tr>")
        out.append(f"<tr class='total'><td colspan='5' class='kanan'>Subtotal lain-lain</td>"
                   f"<td class='kanan'>{rupiah(sub)}</td></tr></table>")

    out.append("<h2>Rekapitulasi</h2><table class='rekap'>"
               "<tr><th>Kategori</th><th>Jumlah item</th><th>Subtotal</th></tr>")
    for judul, n, sub in rekap:
        out.append(f"<tr><td>{esc(judul)}</td><td class='tengah'>{n}</td>"
                   f"<td class='kanan'>{rupiah(sub)}</td></tr>")
    out.append(f"<tr class='gtotal'><td>GRAND TOTAL</td><td class='tengah'>{len(rows)}</td>"
               f"<td class='kanan'>{rupiah(grand)}</td></tr></table>")

    out.append(f"""
<p class="dis"><b>Catatan teknis (penting untuk pembelian).</b></p>
<ol class="dis">
<li><b>Motor stepper.</b> NEMA 17 tipe 4401, 12 V, <b>1,7 A per fasa</b>, torsi ±0,42 Nm,
flensa 42 mm. Motor ini menggantikan motor geared 5 V pada rancangan awal karena torsi dan
kecepatannya lebih pasti untuk mengangkat dua nozzle pada rel 1,2 m.</li>

<li><b>Driver.</b> A4988 (modul STEP/DIR, mampu 2 A dengan heatsink). Batas arus wajib disetel
lewat potensiometer: <b>Vref = I &times; 0,4</b> (modul Rsense 0,05 &Omega;).
Untuk 1,7 A &rarr; Vref &asymp; 0,68 V; mulailah dari <b>0,5 V</b> (±1,25 A) dan naikkan
perlahan hanya bila motor slip. Tanpa penyetelan ini motor dan driver akan cepat panas.</li>

<li><b>Mikrostep.</b> MS1=H, MS2=H, MS3=L (1/8) &rarr; 1600 step/putaran &rarr; 40 step/mm
dengan pulley GT2 20T. Langkah penuh 1200 mm &asymp; 48.000 step.</li>

<li><b>Kapasitor 100 &micro;F</b> wajib dipasang di antara VMOT dan GND, sedekat mungkin dengan
modul driver, untuk meredam lonjakan tegangan saat motor mulai berputar.</li>

<li><b>Daya.</b> Saat bergerak motor menarik ±1,2&ndash;1,7 A, pompa ±1 A, ESP32 &amp; relay ±0,4 A
(&asymp;3 A total pada 12 V). Baterai SLA 5 Ah cukup untuk ±45&ndash;60 menit pemakaian efektif;
bila pemakaian di lapangan lebih lama, disarankan menaikkan kapasitas ke <b>12 V 7 Ah</b>
(selisih harga ±Rp 70.000, belum termasuk dalam RAB ini).</li>

<li><b>Belum termasuk.</b> Ongkos kirim, biaya machining/las rangka, kabel USB, dan cadangan
(minimal 1 buah A4988 sebagai suku cadang).</li>
</ol>

<p class="dis"><b>Pernyataan transparansi.</b> Seluruh harga adalah estimasi pasar dan
<b>belum melalui pembelian</b>. Tautan yang disediakan adalah halaman pencarian kata kunci agar
tim pembelian dapat memilih toko dengan harga terbaik dan bergaransi. Perbedaan harga antara
RAB dan nota pembelian wajib dilampirkan alasannya (mis. stok kosong, ongkir, atau kenaikan harga).
Dokumen ini dibuat agar tidak timbul dugaan penyesuaian harga dalam pengadaan barang sekolah.</p>

<table class="sigtable"><tr>
  <td>Mengetahui,<br>Kepala Program Keahlian<div class="garis"></div>(...................................)</td>
  <td>Diperiksa,<br>Guru Pembimbing<div class="garis"></div>(...................................)</td>
  <td>Disusun oleh,<br>Siswa Penyusun<div class="garis"></div>(...................................)</td>
</tr></table>
</body></html>
""")

    with open(KELUARAN, "w", encoding="utf-8") as f:
        f.write("".join(out))
    print(f"OK -> {KELUARAN}  ({len(rows)} item, grand total {rupiah(grand)})")


if __name__ == "__main__":
    main()
