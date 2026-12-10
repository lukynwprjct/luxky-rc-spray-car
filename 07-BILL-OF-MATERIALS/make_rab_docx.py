#!/usr/bin/env python3
"""Buat RAB dalam format Word (.docx) dari bom.csv — tanpa library tambahan.

Pakai:
    python3 make_rab_docx.py

Hasil: daftar_belanja.docx

.docx hanyalah arsip ZIP berisi XML OOXML minimal (document.xml + styles.xml +
rels). File ini ditulis langsung supaya tidak butuh python-docx/lxml.
"""

import csv
import os
import urllib.parse
import zipfile
from datetime import date
from xml.sax.saxutils import escape

SUMBER = "bom.csv"
KELUARAN = "daftar_belanja.docx"

CM = 567  # 1 cm = 567 twips
HALF_PT = 2  # 1 pt = 2 half-points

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

JUDUL = ["No", "Nama Barang", "Spesifikasi", "Qty", "Sat.",
         "Harga Satuan", "Jumlah", "Cek Harga"]
LEBAR_CM = [1.0, 3.2, 3.9, 1.0, 1.3, 2.4, 2.4, 2.6]

FONT = "Times New Roman"

r_id_counter = [10]
HYPERLINKS = []  # (rId, url)


def rupiah(n):
    return "Rp " + f"{int(n):,}".replace(",", ".")


# ---------------------------------------------------------------- primitives
def rpr(bold=False, size=9, color=None, underline=False, italic=False):
    out = [f'<w:rFonts w:ascii="{FONT}" w:hAnsi="{FONT}" w:cs="{FONT}"/>']
    if bold:
        out.append("<w:b/>")
    if italic:
        out.append("<w:i/>")
    if color:
        out.append(f'<w:color w:val="{color}"/>')
    out.append(f'<w:sz w:val="{int(size*HALF_PT)}"/>')
    out.append(f'<w:szCs w:val="{int(size*HALF_PT)}"/>')
    if underline:
        out.append('<w:u w:val="single"/>')
    return "<w:rPr>" + "".join(out) + "</w:rPr>"


def run(text, bold=False, size=9, color=None, underline=False):
    return (f"<w:r>{rpr(bold, size, color, underline)}"
            f'<w:t xml:space="preserve">{escape(str(text))}</w:t></w:r>')


def hyperlink_run(url, text):
    rid = f"rIdHyper{len(HYPERLINKS) + 1}"
    HYPERLINKS.append((rid, url))
    return (f'<w:hyperlink r:id="{rid}" w:history="1">'
            f'<w:r>{rpr(size=8, color="0645AD", underline=True)}'
            f'<w:t xml:space="preserve">{escape(text)}</w:t></w:r></w:hyperlink>')


def para(runs="", align=None, before=0, after=0, line=1.0,
         left=None, hanging=None, keep_next=False):
    pr = []
    if keep_next:
        pr.append("<w:keepNext/>")
    pr.append(f'<w:spacing w:before="{before}" w:after="{after}" '
              f'w:line="{int(240*line)}" w:lineRule="auto"/>')
    if left is not None:
        ind = f'<w:ind w:left="{left}"'
        if hanging:
            ind += f' w:hanging="{hanging}"'
        pr.append(ind + "/>")
    if align:
        pr.append(f'<w:jc w:val="{align}"/>')
    return f"<w:p><w:pPr>{''.join(pr)}</w:pPr>{runs}</w:p>"


def cell(content, width_cm, fill=None, span=None, valign="center", border=True):
    tcpr = [f'<w:tcW w:w="{int(width_cm*CM)}" w:type="dxa"/>']
    if span:
        tcpr.append(f'<w:gridSpan w:val="{span}"/>')
    if not border:
        tcpr.append("<w:tcBorders>"
                    '<w:top w:val="nil"/><w:left w:val="nil"/>'
                    '<w:bottom w:val="nil"/><w:right w:val="nil"/>'
                    "</w:tcBorders>")
    if fill:
        tcpr.append(f'<w:shd w:val="clear" w:color="auto" w:fill="{fill}"/>')
    tcpr.append(f'<w:vAlign w:val="{valign}"/>')
    return f"<w:tc><w:tcPr>{''.join(tcpr)}</w:tcPr>{content}</w:tc>"


def tabel(rows_xml, widths_cm, borders=True):
    total = int(sum(widths_cm) * CM)
    b = ('<w:tblBorders>'
         '<w:top w:val="single" w:sz="4" w:color="555555"/>'
         '<w:left w:val="single" w:sz="4" w:color="555555"/>'
         '<w:bottom w:val="single" w:sz="4" w:color="555555"/>'
         '<w:right w:val="single" w:sz="4" w:color="555555"/>'
         '<w:insideH w:val="single" w:sz="4" w:color="555555"/>'
         '<w:insideV w:val="single" w:sz="4" w:color="555555"/>'
         "</w:tblBorders>") if borders else (
        '<w:tblBorders>'
        '<w:top w:val="nil"/><w:left w:val="nil"/><w:bottom w:val="nil"/>'
        '<w:right w:val="nil"/><w:insideH w:val="nil"/><w:insideV w:val="nil"/>'
        "</w:tblBorders>")
    grid = "".join(f'<w:gridCol w:w="{int(w*CM)}"/>' for w in widths_cm)
    return ("<w:tbl><w:tblPr>"
            f'<w:tblW w:w="{total}" w:type="dxa"/>'
            '<w:jc w:val="center"/>'
            f"{b}"
            '<w:tblLayout w:type="fixed"/>'
            '<w:tblCellMar>'
            '<w:top w:w="20" w:type="dxa"/><w:left w:w="60" w:type="dxa"/>'
            '<w:bottom w:w="20" w:type="dxa"/><w:right w:w="60" w:type="dxa"/>'
            "</w:tblCellMar>"
            "</w:tblPr>"
            f"<w:tblGrid>{grid}</w:tblGrid>"
            f"{rows_xml}</w:tbl>")


def row(cells_xml, header=False, cant_split=True):
    pr = ""
    if cant_split:
        pr += "<w:cantSplit/>"
    if header:
        pr += "<w:tblHeader/>"
    pr = f"<w:trPr>{pr}</w:trPr>" if pr else ""
    return f"<w:tr>{pr}{''.join(cells_xml)}</w:tr>"


# ---------------------------------------------------------------- content
def baca_bom():
    with open(SUMBER, newline="", encoding="utf-8") as f:
        return [r for r in csv.DictReader(f) if r["no"].isdigit()]


def link_pencarian(nama, spesifikasi):
    kata = f"{nama} {spesifikasi}".replace(" - ", " ").strip()
    q = urllib.parse.quote(kata)
    return (f"https://www.tokopedia.com/search?q={q}",
            f"https://shopee.co.id/search?keyword={q}")


def tabel_kategori(items):
    rows = [row([cell(para(run(t, bold=True, size=9), align="center"),
                      w, fill="E9EEF3")
                 for t, w in zip(JUDUL, LEBAR_CM)], header=True)]

    subtotal = 0
    for r in items:
        subtotal += int(r["total"])
        satuan = r["material"] if r["material"] not in ("-", "") else "unit"
        tok, shop = link_pencarian(r["nama"], r["spesifikasi"])
        nilai = [r["no"], r["nama"], r["spesifikasi"], r["jumlah"], satuan,
                 rupiah(r["estimasi_harga"]), rupiah(r["total"])]
        cells = []
        for i, (v, w) in enumerate(zip(nilai, LEBAR_CM)):
            align = "center" if i in (0, 3, 4) else ("right" if i in (5, 6) else None)
            cells.append(cell(para(run(v, size=9), align=align), w))
        tautan = (para(hyperlink_run(tok, "Tokopedia") + "<w:r><w:br/></w:r>" +
                       hyperlink_run(shop, "Shopee"), align="center"))
        cells.append(cell(tautan, LEBAR_CM[7]))
        rows.append(row(cells))

    sub = [cell(para(run(f"Subtotal {KATEGORI_JUDUL}", bold=True), align="right"),
                sum(LEBAR_CM[:6]), span=6, fill="F4F5F7"),
           cell(para(run(rupiah(subtotal), bold=True), align="right"),
                LEBAR_CM[6], fill="F4F5F7"),
           cell(para(), LEBAR_CM[7], fill="F4F5F7")]
    rows.append(row(sub))
    return tabel("".join(rows), LEBAR_CM), subtotal


def build_body(rows):
    body = []
    body.append(para(run("RANCANGAN ANGGARAN BIAYA (RAB)", bold=True, size=14),
                     align="center", after=20))
    body.append(para(run("MODUL PENYEMPROT TANAMAN OTOMATIS UNTUK MOBIL RC",
                         bold=True, size=12), align="center", after=120))

    info = [
        ("Proyek", "LUXKY RC Spray Car \u2014 modul semprot modular, dudukan belakang"),
        ("Sekolah", "SMK Negeri 1"),
        ("Tahun", str(date.today().year)),
        ("Tanggal penyusunan", date.today().strftime("%d %B %Y")),
        ("Status", "Rencana (belum ada pembelian)"),
        ("Mata uang", "Rupiah (IDR)"),
    ]
    for k, v in info:
        body.append(para(run(f"{k} : {v}", size=9.5), align="center", after=10))

    body.append(para(align="center", after=120))

    intro = ("Tujuan dokumen. RAB ini disusun agar pengajuan dana ke sekolah dapat "
             "diperiksa baris per baris. Setiap komponen mencantumkan jumlah, "
             "spesifikasi, harga satuan, subtotal, dan tautan pencarian ke marketplace "
             "publik (Tokopedia dan Shopee) sehingga harga dapat diverifikasi ulang oleh "
             "siapa pun. Harga diambil dari kisaran harga e-commerce Indonesia pada "
             "Desember 2026 untuk barang baru, bukan barang bekas.")
    body.append(para(run(intro, size=9.5), align="both", after=80, line=1.15))

    grand = 0
    rekap = []
    terpakai = set()
    for judul, daftar in KATEGORI:
        items = [r for r in rows if r["nama"] in daftar]
        if not items:
            continue
        for r in items:
            terpakai.add(r["nama"])
        global KATEGORI_JUDUL
        KATEGORI_JUDUL = judul
        t, sub = tabel_kategori(items)
        body.append(para(run(judul, bold=True, size=11), before=200, after=60,
                         keep_next=True))
        body.append(t)
        grand += sub
        rekap.append((judul, len(items), sub))

    sisa = [r for r in rows if r["nama"] not in terpakai]
    if sisa:
        body.append(para(run("E. Lain-lain", bold=True, size=11),
                         before=200, after=60, keep_next=True))
        KATEGORI_JUDUL = "E. Lain-lain"
        t, sub = tabel_kategori(sisa)
        body.append(t)
        grand += sub
        rekap.append(("E. Lain-lain", len(sisa), sub))

    # rekap
    body.append(para(run("Rekapitulasi", bold=True, size=11), before=260, after=60,
                     keep_next=True))
    wr = [7.5, 3.0, 5.0]
    rr = [row([cell(para(run("Kategori", bold=True), align="center"), wr[0],
                     fill="E9EEF3"),
               cell(para(run("Jumlah item", bold=True), align="center"), wr[1],
                    fill="E9EEF3"),
               cell(para(run("Subtotal", bold=True), align="center"), wr[2],
                    fill="E9EEF3")], header=True)]
    for judul, n, sub in rekap:
        rr.append(row([cell(para(run(judul)), wr[0]),
                       cell(para(run(n), align="center"), wr[1]),
                       cell(para(run(rupiah(sub)), align="right"), wr[2])]))
    rr.append(row([cell(para(run("GRAND TOTAL", bold=True, size=10)), wr[0],
                        fill="DDE5EE"),
                   cell(para(run(len(rows), bold=True, size=10), align="center"),
                        wr[1], fill="DDE5EE"),
                   cell(para(run(rupiah(grand), bold=True, size=10), align="right"),
                        wr[2], fill="DDE5EE")]))
    body.append(tabel("".join(rr), wr))

    # catatan teknis
    body.append(para(run("Catatan teknis (penting untuk pembelian)", bold=True, size=10.5),
                     before=260, after=60, keep_next=True))
    catatan = [
        ("Motor stepper.", "NEMA 17 tipe 4401, 12 V, 1,7 A per fasa, torsi \u00b10,42 Nm, "
         "flensa 42 mm. Menggantikan motor geared 5 V pada rancangan awal karena torsi dan "
         "kecepatannya lebih pasti untuk mengangkat dua nozzle pada rel 1,2 m."),
        ("Driver.", "A4988 (modul STEP/DIR, mampu 2 A dengan heatsink). Batas arus wajib "
         "disetel lewat potensiometer: Vref = I \u00d7 0,4 (modul Rsense 0,05 \u03a9). "
         "Untuk 1,7 A \u2192 Vref \u2248 0,68 V; mulailah dari 0,5 V (\u00b11,25 A) dan "
         "naikkan perlahan hanya bila motor slip. Tanpa penyetelan ini motor dan driver "
         "akan cepat panas."),
        ("Mikrostep.", "MS1=H, MS2=H, MS3=L (1/8) \u2192 1600 step/putaran \u2192 "
         "40 step/mm dengan pulley GT2 20T. Langkah penuh 1200 mm \u2248 48.000 step."),
        ("Kapasitor.", "100 \u00b5F wajib dipasang antara VMOT dan GND, sedekat mungkin "
         "dengan modul driver, untuk meredam lonjakan tegangan saat motor mulai berputar."),
        ("Daya.", "Saat bergerak motor menarik \u00b11,2\u20131,7 A, pompa \u00b11\u20131,8 A, "
         "ESP32 dan relay \u00b10,3 A (\u22483\u20134,5 A total pada 12 V). Baterai SLA 5 Ah "
         "cukup untuk \u00b145\u201360 menit pemakaian efektif; bila pemakaian di lapangan "
         "lebih lama, disarankan menaikkan kapasitas ke 12 V 7 Ah (selisih \u00b1Rp 70.000, "
         "belum termasuk dalam RAB ini)."),
        ("Belum termasuk.", "Ongkos kirim, biaya machining/las rangka, kabel USB, dan "
         "cadangan minimal 1 buah A4988 sebagai suku cadang."),
    ]
    for i, (awal, isi) in enumerate(catatan, 1):
        body.append(para(run(f"{i}. {awal} ", bold=True, size=9.5) +
                         run(isi, size=9.5),
                         align="both", after=40, line=1.1, left=454, hanging=454))

    body.append(para(
        run("Pernyataan transparansi. Seluruh harga adalah estimasi pasar dan belum "
            "melalui pembelian. Tautan yang disediakan adalah halaman pencarian kata kunci "
            "agar tim pembelian dapat memilih toko dengan harga terbaik dan bergaransi. "
            "Perbedaan harga antara RAB dan nota pembelian wajib dilampirkan alasannya "
            "(mis. stok kosong, ongkir, atau kenaikan harga). Dokumen ini dibuat agar tidak "
            "timbul dugaan penyesuaian harga dalam pengadaan barang sekolah.", size=9.5),
        align="both", before=160, after=60, line=1.15))

    # tanda tangan
    body.append(para(after=240))
    ttd = ["Mengetahui,\nKepala Program Keahlian", "Diperiksa,\nGuru Pembimbing",
           "Disusun oleh,\nSiswa Penyusun"]
    w = [5.9, 5.9, 5.9]
    sel = []
    for i, teks in enumerate(ttd):
        bagian = teks.split("\n")
        isi = para(run(bagian[0], size=10), align="center")
        isi += para(run(bagian[1], size=10), align="center", after=240)
        isi += para(run("(...................................)", size=10),
                    align="center")
        sel.append(cell(isi, w[i], border=False))
    body.append(tabel("".join([row(sel)]), w, borders=False))
    body.append(para())   # paragraf penutup wajib setelah tabel

    return "".join(body)


DOC_HEADER = (
    '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
    '<w:document xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main" '
    'xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships">'
    "<w:body>"
)

DOC_FOOTER = (
    '<w:sectPr>'
    '<w:pgSz w:w="11906" w:h="16838"/>'
    '<w:pgMar w:top="850" w:right="907" w:bottom="850" w:left="907" '
    'w:header="454" w:footer="454" w:gutter="0"/>'
    '<w:cols w:space="708"/>'
    '<w:docGrid w:linePitch="360"/>'
    "</w:sectPr></w:body></w:document>"
)

STYLES = (
    '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
    '<w:styles xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main">'
    "<w:docDefaults><w:rPrDefault><w:rPr>"
    f'<w:rFonts w:ascii="{FONT}" w:hAnsi="{FONT}" w:eastAsia="{FONT}" w:cs="{FONT}"/>'
    '<w:sz w:val="20"/><w:szCs w:val="20"/><w:lang w:val="id-ID"/>'
    "</w:rPr></w:rPrDefault>"
    '<w:pPrDefault><w:pPr><w:spacing w:after="0" w:line="240" w:lineRule="auto"/>'
    "</w:pPr></w:pPrDefault></w:docDefaults>"
    '<w:style w:type="paragraph" w:default="1" w:styleId="Normal">'
    '<w:name w:val="Normal"/><w:qFormat/><w:pPr><w:spacing w:after="0"/></w:pPr>'
    "</w:style></w:styles>"
)

CONTENT_TYPES = (
    '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
    '<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">'
    '<Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
    '<Default Extension="xml" ContentType="application/xml"/>'
    '<Override PartName="/word/document.xml" '
    'ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml"/>'
    '<Override PartName="/word/styles.xml" '
    'ContentType="application/vnd.openxmlformats-officedocument.wordprocessingml.styles+xml"/>'
    '<Override PartName="/docProps/core.xml" '
    'ContentType="application/vnd.openxmlformats-package.core-properties+xml"/>'
    '<Override PartName="/docProps/app.xml" '
    'ContentType="application/vnd.openxmlformats-officedocument.extended-properties+xml"/>'
    "</Types>"
)

ROOT_RELS = (
    '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
    '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'
    '<Relationship Id="rId1" '
    'Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" '
    'Target="word/document.xml"/>'
    '<Relationship Id="rId2" '
    'Type="http://schemas.openxmlformats.org/package/2006/relationships/metadata/core-properties" '
    'Target="docProps/core.xml"/>'
    '<Relationship Id="rId3" '
    'Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/extended-properties" '
    'Target="docProps/app.xml"/>'
    "</Relationships>"
)

CORE = (
    '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
    '<cp:coreProperties '
    'xmlns:cp="http://schemas.openxmlformats.org/package/2006/metadata/core-properties" '
    'xmlns:dc="http://purl.org/dc/elements/1.1/" '
    'xmlns:dcterms="http://purl.org/dc/terms/" '
    'xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance">'
    "<dc:title>RAB Modul Penyemprot Tanaman Otomatis Mobil RC</dc:title>"
    "<dc:creator>LUXKY RC Spray Car</dc:creator>"
    f'<dcterms:created xsi:type="dcterms:W3CDTF">{date.today().isoformat()}T00:00:00Z</dcterms:created>'
    "</cp:coreProperties>"
)

APP = (
    '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
    '<Properties xmlns="http://schemas.openxmlformats.org/officeDocument/2006/extended-properties">'
    "<Application>Microsoft Office Word</Application></Properties>"
)


def build():
    rows = baca_bom()
    body = build_body(rows)
    document = DOC_HEADER + body + DOC_FOOTER

    rels = ['<?xml version="1.0" encoding="UTF-8" standalone="yes"?>',
            '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">',
            '<Relationship Id="rId1" '
            'Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles" '
            'Target="styles.xml"/>']
    for rid, url in HYPERLINKS:
        rels.append(f'<Relationship Id="{rid}" '
                    'Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/hyperlink" '
                    f'Target="{escape(url)}" TargetMode="External"/>')
    rels.append("</Relationships>")

    if os.path.exists(KELUARAN):
        os.remove(KELUARAN)
    with zipfile.ZipFile(KELUARAN, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("[Content_Types].xml", CONTENT_TYPES)
        z.writestr("_rels/.rels", ROOT_RELS)
        z.writestr("docProps/core.xml", CORE)
        z.writestr("docProps/app.xml", APP)
        z.writestr("word/document.xml", document)
        z.writestr("word/styles.xml", STYLES)
        z.writestr("word/_rels/document.xml.rels", "".join(rels))

    total = sum(int(r["total"]) for r in rows)
    print(f"OK -> {KELUARAN}  ({len(rows)} item, grand total {rupiah(total)}, "
          f"{len(HYPERLINKS)} tautan)")


if __name__ == "__main__":
    build()
