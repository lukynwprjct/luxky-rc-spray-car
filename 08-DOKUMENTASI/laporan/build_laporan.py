#!/usr/bin/env python3
"""
build_laporan.py
Ubah LAPORAN.md menjadi laporan.html siap cetak A4.

Pakai:  python3 build_laporan.py
Hasil:  laporan.html

Cara jadi PDF di HP:
  Buka laporan.html di Chrome -> titik tiga -> Cetak -> Simpan sebagai PDF
"""

import os
import re
import csv
import html
import base64
import mimetypes

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "LAPORAN.md")
OUT = os.path.join(HERE, "laporan.html")


# ---------- front matter ----------
def parse_front_matter(text):
    meta = {}
    body = text
    if text.startswith("---"):
        end = text.find("\n---", 3)
        if end != -1:
            block = text[3:end].strip("\n")
            for line in block.splitlines():
                if ":" in line:
                    k, v = line.split(":", 1)
                    meta[k.strip()] = v.strip()
            body = text[end + 4:]
    return meta, body.lstrip("\n")


# ---------- inline ----------
def inline(s):
    s = html.escape(s, quote=False)
    # lindungi kode inline
    codes = []

    def keep_code(m):
        codes.append(m.group(1))
        return f"\x00{len(codes)-1}\x00"

    s = re.sub(r"`([^`]+)`", keep_code, s)
    s = re.sub(r"\*\*([^*]+)\*\*", r"<strong>\1</strong>", s)
    s = re.sub(r"!\[([^\]]*)\]\(([^)]+)\)", r'<img src="\2" alt="\1">', s)
    s = re.sub(r"\[([^\]]+)\]\(([^)]+)\)", r'<a href="\2">\1</a>', s)

    def restore(m):
        return "<code>" + codes[int(m.group(1))] + "</code>"

    s = re.sub(r"\x00(\d+)\x00", restore, s)
    return s


def slug(s):
    s = s.lower()
    s = re.sub(r"[^a-z0-9]+", "-", s)
    return s.strip("-") or "bagian"


# ---------- parser ----------
def parse(md):
    lines = md.split("\n")
    out = []
    toc = []
    i = 0
    n = len(lines)
    in_code = False
    in_list = None  # 'ul' | 'ol'
    chapter_open = False

    def close_list():
        nonlocal in_list
        if in_list:
            out.append(f"</{in_list}>")
            in_list = None

    while i < n:
        line = lines[i]
        stripped = line.strip()

        # code fence
        if stripped.startswith("```"):
            if not in_code:
                close_list()
                in_code = True
                out.append("<pre>")
            else:
                in_code = False
                out.append("</pre>")
            i += 1
            continue
        if in_code:
            out.append(html.escape(line))
            i += 1
            continue

        # page break
        if stripped == "<!--pagebreak-->":
            close_list()
            out.append('<div class="pb"></div>')
            i += 1
            continue

        # tabel BOM otomatis
        if stripped == "<!--bomtable-->":
            close_list()
            out.append(bom_table())
            i += 1
            continue

        # toc marker
        if stripped == "<!--toc-->":
            close_list()
            out.append("@@TOC@@")
            i += 1
            continue

        # blank
        if not stripped:
            close_list()
            i += 1
            continue

        # raw <br>
        if re.fullmatch(r"(<br\s*/?>\s*)+", stripped, re.I):
            close_list()
            out.append(stripped)
            i += 1
            continue

        # heading
        m = re.match(r"^(#{1,3})\s+(.*)$", stripped)
        if m:
            close_list()
            level = len(m.group(1))
            text = m.group(2).strip()
            anchor = slug(text)
            if level == 1:
                out.append(f'<h1 id="{anchor}">{inline(text)}</h1>')
                toc.append((1, text, anchor))
            elif level == 2:
                out.append(f'<h2 id="{anchor}">{inline(text)}</h2>')
                toc.append((2, text, anchor))
            else:
                out.append(f'<h3 id="{anchor}">{inline(text)}</h3>')
            i += 1
            continue

        # hr
        if re.fullmatch(r"-{3,}|\*{3,}", stripped):
            close_list()
            out.append("<hr>")
            i += 1
            continue

        # table
        if stripped.startswith("|"):
            close_list()
            rows = []
            while i < n and lines[i].strip().startswith("|"):
                rows.append(lines[i].strip())
                i += 1
            out.append(render_table(rows))
            continue

        # list
        m_ul = re.match(r"^[-*]\s+(.*)$", stripped)
        m_ol = re.match(r"^\d+\.\s+(.*)$", stripped)
        if m_ul or m_ol:
            want = "ul" if m_ul else "ol"
            if in_list != want:
                close_list()
                out.append(f"<{want}>")
                in_list = want
            content = (m_ul or m_ol).group(1)
            out.append(f"<li>{inline(content)}</li>")
            i += 1
            continue

        # gambar berdiri sendiri
        mimg = re.match(r"^!\[([^\]]*)\]\(([^)]+)\)$", stripped)
        if mimg:
            close_list()
            alt, src = mimg.group(1), mimg.group(2)
            cap = f"<figcaption>{inline(alt)}</figcaption>" if alt else ""
            cls = "wide" if "katalog" in alt.lower() else ""
            out.append(f'<figure class="{cls}"><img src="{html.escape(src)}" alt="{html.escape(alt)}">{cap}</figure>')
            i += 1
            continue

        # paragraf
        close_list()
        out.append(f"<p>{inline(stripped)}</p>")
        i += 1

    close_list()
    return out, toc


def split_row(row):
    row = row.strip()
    if row.startswith("|"):
        row = row[1:]
    if row.endswith("|"):
        row = row[:-1]
    return [c.strip() for c in row.split("|")]


def render_table(rows):
    if len(rows) < 2:
        return ""
    sep = rows[1]
    if not re.fullmatch(r"\|?[\s:|-]+\|?", sep):
        # bukan tabel valid, kembalikan sebagai paragraf
        return "".join(f"<p>{inline(r)}</p>" for r in rows)

    head = split_row(rows[0])
    body = [split_row(r) for r in rows[2:]]
    html_parts = ['<table>']
    if any(h for h in head):
        html_parts.append("<thead><tr>")
        for h in head:
            html_parts.append(f"<th>{inline(h)}</th>")
        html_parts.append("</tr></thead>")
    html_parts.append("<tbody>")
    for r in body:
        html_parts.append("<tr>")
        for c in r:
            html_parts.append(f"<td>{inline(c)}</td>")
        html_parts.append("</tr>")
    html_parts.append("</tbody></table>")
    return "".join(html_parts)


def bom_table():
    path = os.path.join(HERE, "..", "..", "07-BILL-OF-MATERIALS", "bom.csv")
    if not os.path.exists(path):
        return "<p>(bom.csv tidak ditemukan)</p>"
    with open(path, newline="", encoding="utf-8") as f:
        rows = [r for r in csv.DictReader(f) if r.get("no")]
    total = 0
    parts = ['<table><thead><tr>',
             '<th>No</th><th>Nama komponen</th><th>Jml</th><th>Spesifikasi</th><th>Harga</th>',
             '</tr></thead><tbody>']
    for r in rows:
        harga = int(r["estimasi_harga"] or 0)
        total += harga
        parts.append(
            f'<tr><td>{r["no"]}</td><td>{inline(r["nama"])}</td><td>{r["jumlah"]}</td>'
            f'<td>{inline(r["spesifikasi"])}</td><td style="text-align:right">Rp {harga:,}</td></tr>'.replace(",", ".")
        )
    parts.append(
        f'<tr><td colspan="4" style="text-align:right"><strong>Total</strong></td>'
        f'<td style="text-align:right"><strong>Rp {total:,}</strong></td></tr>'.replace(",", ".")
    )
    parts.append("</tbody></table>")
    return "".join(parts)


def build_toc(toc):
    parts = ['<nav class="toc"><ul>']
    for level, text, anchor in toc:
        if text.upper().startswith("DAFTAR ISI"):
            continue
        cls = "lvl1" if level == 1 else "lvl2"
        parts.append(f'<li class="{cls}"><a href="#{anchor}">{html.escape(text)}</a></li>')
    parts.append("</ul></nav>")
    return "".join(parts)


CSS = """
:root { --ink:#111; --muted:#555; }
* { box-sizing: border-box; }
html, body { margin:0; padding:0; }
body {
  background:#e9edf2; color:var(--ink);
  font-family: "Times New Roman", Times, serif;
  font-size: 12pt; line-height: 1.55;
}
.sheet {
  background:#fff; max-width: 210mm; margin: 10mm auto; padding: 22mm 20mm 20mm 25mm;
  box-shadow: 0 2px 12px rgba(0,0,0,.15);
}
h1, h2, h3 { font-family: "Times New Roman", Times, serif; color:#000; }
h1 {
  font-size: 15pt; text-align:center; text-transform: uppercase;
  margin: 0 0 14pt 0; padding-bottom: 6pt; border-bottom: 2px solid #000;
  page-break-after: avoid;
}
h2 { font-size: 13pt; margin: 16pt 0 6pt; page-break-after: avoid; }
h3 { font-size: 12pt; margin: 12pt 0 4pt; page-break-after: avoid; }
p { margin: 0 0 8pt; text-align: justify; }
ul, ol { margin: 0 0 8pt 0; padding-left: 22pt; }
li { margin-bottom: 3pt; }
table { width:100%; border-collapse: collapse; margin: 8pt 0 12pt; font-size: 10.5pt; page-break-inside: auto; }
th, td { border: 1px solid #333; padding: 4pt 6pt; vertical-align: top; }
th { background: #f0f2f5; font-weight: bold; text-align: left; }
tr { page-break-inside: avoid; }
img { display:block; max-width:100%; max-height: 108mm; margin: 4pt auto 2pt; page-break-inside: avoid; }
figure { margin: 10pt 0 14pt; text-align:center; page-break-inside: avoid; }
figure.wide img { max-height: 212mm; }
figcaption { font-size:10pt; color:#444; font-style:italic; margin-top:2pt; }
pre { background:#f6f7f9; border:1px solid #ccd; padding:8pt; font-size:9.5pt;
      white-space:pre-wrap; font-family: "DejaVu Sans Mono", monospace; page-break-inside: avoid; }
code { font-family: "DejaVu Sans Mono", monospace; font-size: 10pt; background:#f1f3f6; padding:0 2px; }
a { color:#0b4f9c; text-decoration:none; }
hr { border:0; border-top:1px solid #999; margin: 12pt 0; }
.pb { page-break-after: always; height:0; }
.toc ul { list-style:none; padding-left:0; font-size:10.5pt; }
.toc li { margin: 0.6pt 0; }
.toc li.lvl1 { font-weight:bold; margin-top:3.5pt; }
.toc li.lvl2 { padding-left: 18pt; font-weight:normal; }
.toc a { color:#111; }
.toc a::after { content: " " leader('.') " " target-counter(attr(href), page); }
.cover { text-align:center; page-break-after: always; }
.cover .sp { height: 42mm; }
.cover .kicker { font-size:12pt; letter-spacing:2px; text-transform:uppercase; }
.cover h1.ct { border:0; font-size:22pt; text-transform:uppercase; page-break-before:avoid;
               margin: 6mm 0 3mm; line-height:1.25; }
.cover .sub { font-size:13pt; color:#222; margin-bottom: 18mm; }
.cover .logo { width:38mm; height:38mm; border:2px dashed #bbb; border-radius:50%;
               margin: 0 auto 10mm; display:flex; align-items:center; justify-content:center;
               font-size:9pt; color:#888; flex-direction:column; gap:2px; }
.cover .ident { width: 75%; margin: 0 auto; text-align:left; font-size:12pt; }
.cover .ident div { display:flex; }
.cover .ident span.k { width: 40mm; }
.cover .ident span.v { font-weight:bold; }
.cover .school { margin-top: 20mm; font-size:15pt; font-weight:bold; text-transform:uppercase; }
.cover .year { font-size:13pt; margin-top:2mm; }
@media print {
  body { background:#fff; }
  .sheet { box-shadow:none; margin:0; max-width:none; padding:0; }
  @page {
    size: A4; margin: 20mm 18mm 18mm 25mm;
    @bottom-center { content: counter(page); font-family: "Times New Roman", serif; font-size: 10pt; color: #444; }
  }
  @page:first { @bottom-center { content: none; } }
}
"""


def cover(meta):
    judul = html.escape(meta.get("judul", "Laporan Proyek"))
    sub = html.escape(meta.get("subjudul", ""))
    penyusun = html.escape(meta.get("penyusun", "[Nama Penyusun]"))
    nis = html.escape(meta.get("nis", "[NIS]"))
    kelas = html.escape(meta.get("kelas", "[Kelas]"))
    guru = html.escape(meta.get("guru", "[Guru Pembimbing]"))
    sekolah = html.escape(meta.get("sekolah", "[Nama Sekolah]"))
    tahun = html.escape(meta.get("tahun", "2026"))

    return f"""
<section class="cover">
  <div class="sp"></div>
  <div class="kicker">Laporan Proyek</div>
  <div class="logo"><span>LOGO</span><span>SEKOLAH</span></div>
  <h1 class="ct">{judul}</h1>
  <div class="sub">{sub}</div>
  <div class="ident">
    <div><span class="k">Disusun oleh</span><span class="v">: {penyusun}</span></div>
    <div><span class="k">NIS</span><span class="v">: {nis}</span></div>
    <div><span class="k">Kelas / Jurusan</span><span class="v">: {kelas}</span></div>
    <div><span class="k">Guru Pembimbing</span><span class="v">: {guru}</span></div>
  </div>
  <div class="school">{sekolah}</div>
  <div class="year">{tahun}</div>
</section>
"""


def embed_images(doc):
    """Tanam gambar sebagai data URI supaya HTML tetap jalan walau dipindah."""
    def repl(m):
        src = m.group(1)
        if src.startswith("data:") or src.startswith("http"):
            return m.group(0)
        path = os.path.normpath(os.path.join(HERE, src))
        if not os.path.exists(path):
            print("  gambar tidak ditemukan:", path)
            return m.group(0)
        mime = mimetypes.guess_type(path)[0] or "image/png"
        with open(path, "rb") as f:
            b64 = base64.b64encode(f.read()).decode("ascii")
        return f'src="data:{mime};base64,{b64}"'
    return re.sub(r'src="([^"]+)"', repl, doc)


def make_pdf(html_path, pdf_path):
    try:
        from weasyprint import HTML
    except Exception:
        print("PDF dilewati (weasyprint tidak terpasang)")
        return
    try:
        HTML(filename=html_path).write_pdf(pdf_path)
        print("PDF ->", pdf_path)
    except Exception as e:
        print("PDF gagal:", e)


def main():
    with open(SRC, encoding="utf-8") as f:
        text = f.read()

    meta, body = parse_front_matter(text)
    parts, toc = parse(body)
    content = "\n".join(parts).replace("@@TOC@@", build_toc(toc))

    doc = f"""<!doctype html>
<html lang="id">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>{html.escape(meta.get('judul','Laporan'))}</title>
<style>{CSS}</style>
</head>
<body>
<div class="sheet">
{cover(meta)}
{content}
</div>
</body>
</html>
"""
    doc = embed_images(doc)
    with open(OUT, "w", encoding="utf-8") as f:
        f.write(doc)
    print("OK ->", OUT, f"({len(doc)//1024} KB, {len(toc)} entri daftar isi)")
    make_pdf(OUT, OUT[:-5] + ".pdf")


if __name__ == "__main__":
    main()
