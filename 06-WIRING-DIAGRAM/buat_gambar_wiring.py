#!/usr/bin/env python3
"""Gambar panduan wiring driver TB6600 (blok 12 lubang) untuk pemula -> SVG + PNG.

Output:
    cara-pasang-1.svg/png   -> kabel sinyal + daya (lubang 1-6, 11, 12)
    cara-pasang-2.svg/png   -> kabel motor (lubang 7-10)

Blok driver digambar persis 12 lubang berurutan dari atas ke bawah,
supaya bisa dicocokkan langsung dengan modul fisik.
"""

import os
import shutil
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
FONT = "DejaVu Sans, Arial, sans-serif"

HIJAU = "#16a34a"
KUNING = "#f59e0b"
UNGU = "#7c3aed"
BIRU = "#2563eb"
MERAH = "#dc2626"
HITAM = "#111827"

# urutan terminal blok driver, dari lubang paling atas
TERMINAL = [
    ("ENA-", HIJAU),
    ("ENA+", KUNING),
    ("DIR-", UNGU),
    ("DIR+", KUNING),
    ("PUL-", BIRU),
    ("PUL+", KUNING),
    ("B-", MERAH),
    ("B+", BIRU),
    ("A-", HITAM),
    ("A+", HIJAU),
    ("GND", HITAM),
    ("VCC", MERAH),
]


def esc(s):
    return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def text(x, y, s, size=18, weight="normal", fill="#0f172a", anchor="start"):
    return (f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{weight}" '
            f'fill="{fill}" text-anchor="{anchor}">{esc(s)}</text>')


def box(x, y, w, h, fill="#ffffff", stroke="#cbd5e1", r=10, sw=2):
    return (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" '
            f'fill="{fill}" stroke="{stroke}" stroke-width="{sw}"/>')


def badge(cx, cy, n, warna, r=17):
    return (f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="{warna}"/>'
            + text(cx, cy + 6, str(n), 16, "bold", "#ffffff", "middle"))


def wire(x1, x2, y, warna, dashed=False, w=4):
    dash = ' stroke-dasharray="10 7"' if dashed else ""
    return (f'<line x1="{x1}" y1="{y}" x2="{x2 - 16}" y2="{y}" stroke="{warna}" '
            f'stroke-width="{w}" stroke-linecap="round"{dash}/>'
            f'<polygon points="{x2},{y} {x2-18},{y-9} {x2-18},{y+9}" fill="{warna}"/>')


# ------------------------------------------------------------------ kerangka
BLOCK_X = 830
BLOCK_Y = 262
ROW_H = 56
HOLE_W = 400
HOLE_H = 46


def blok_driver(p, aktif):
    """Gambar kotak driver + 12 lubang. aktif = nomor lubang yang dipakai."""
    tinggi = 16 + 12 * ROW_H
    p.append(box(BLOCK_X - 22, BLOCK_Y - 22, HOLE_W + 44, tinggi + 44,
                 "#ffffff", "#334155", 14, 3))
    p.append(text(BLOCK_X + HOLE_W / 2, BLOCK_Y - 2,
                  "BLOK 12 LUBANG DI DRIVER", 17, "bold", "#334155", "middle"))
    for i, (label, warna) in enumerate(TERMINAL, start=1):
        y = BLOCK_Y + 12 + (i - 1) * ROW_H
        nyala = i in aktif
        p.append(box(BLOCK_X, y, HOLE_W, HOLE_H,
                     "#ffffff" if nyala else "#f1f5f9",
                     warna if nyala else "#cbd5e1", 8, 3 if nyala else 1.5))
        p.append(badge(BLOCK_X + 30, y + HOLE_H / 2, i,
                       warna if nyala else "#cbd5e1"))
        p.append(text(BLOCK_X + 62, y + HOLE_H / 2 + 8, label, 22, "bold",
                      "#0f172a" if nyala else "#94a3b8"))
        if not nyala:
            p.append(text(BLOCK_X + HOLE_W - 18, y + HOLE_H / 2 + 6,
                          "tidak dipakai di gambar ini", 14, "normal",
                          "#94a3b8", "end"))


def kepala(p, w, judul, sub):
    p.append(f'<rect width="100%" height="100%" fill="#f6f8fb"/>')
    p.append(text(44, 56, judul, 30, "bold", "#0f172a"))
    p.append(text(44, 90, sub, 18, "normal", "#475569"))


def catatan(p, x, y, w, teks, warna_bg="#fff7ed", warna_garis="#fdba74",
            warna_teks="#7c2d12"):
    p.append(box(x, y, w, 26 + 30 * len(teks), warna_bg, warna_garis, 12, 2))
    for k, t in enumerate(teks):
        p.append(text(x + 24, y + 34 + 30 * k, t, 17, "normal", warna_teks))


def simpan(nama, svg):
    path = os.path.join(HERE, nama + ".svg")
    with open(path, "w", encoding="utf-8") as f:
        f.write(svg)
    print("SVG ->", path)
    png = path[:-4] + ".png"
    if shutil.which("rsvg-convert"):
        subprocess.run(["rsvg-convert", "-w", "1700", path, "-o", png], check=True)
        print("PNG ->", png)


# ------------------------------------------------------------------ gambar 1
def gambar1():
    w, h = 1340, 1150
    p = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" '
         f'viewBox="0 0 {w} {h}" font-family="{FONT}">']
    kepala(p, w, "GAMBAR 1 — kabel dari ESP32 + power supply",
           "Setiap baris = satu kabel. Angka = nomor lubang di driver, "
           "dihitung dari lubang PALING ATAS.")

    # kiri: sumber kabel ; kanan: nomor lubang
    baris = [
        (1, "ESP32  D25", "kabel ke ENA-", HIJAU, False),
        (2, "ESP32  5V", "kabel ke ENA+", KUNING, False),
        (3, "ESP32  D27", "kabel ke DIR-", UNGU, False),
        (4, "ESP32  5V", "kabel ke DIR+", KUNING, False),
        (5, "ESP32  D26", "kabel ke PUL-", BIRU, False),
        (6, "ESP32  5V", "kabel ke PUL+", KUNING, False),
        (11, "PSU  kutub −", "kabel ke GND", HITAM, False),
        (12, "PSU  +12V", "kabel ke VCC", MERAH, False),
    ]
    aktif = {b[0] for b in baris}

    p.append(box(44, 118, 400, 96, "#eef2ff", "#6366f1", 12, 2))
    p.append(text(64, 150, "ESP32 = otak", 19, "bold", "#312e81"))
    p.append(text(64, 178, "D25 / D26 / D27 + pin 5V + GND", 16, "normal", "#3730a3"))
    p.append(text(64, 202, "pin 5V dipakai 3x (PUL+, DIR+, ENA+)", 15, "normal", "#4338ca"))

    for nomor, kiri, kanan, warna, dashed in baris:
        y = BLOCK_Y + 12 + (nomor - 1) * ROW_H + HOLE_H / 2
        p.append(box(44, y - 22, 330, 44, "#ffffff", warna, 9, 2.5))
        p.append(text(209, y + 8, kiri, 20, "bold", "#0f172a", "middle"))
        p.append(wire(384, BLOCK_X - 24, y, warna, dashed))
        p.append(text(600, y - 10, kanan, 14, "normal", warna, "middle"))

    blok_driver(p, aktif)

    catatan(p, 44, BLOCK_Y + 12 + 12 * ROW_H + 26, 1180, [
        "Lubang 7, 8, 9, 10 sengaja dilewati — itu tempat kabel MOTOR (lihat GAMBAR 2).",
        "Warna garis di gambar hanya penanda (oranye = 5V, merah = 12V, hitam = ground). "
        "Kabel aslinya bebas warna apa saja.",
        "PENTING: VCC (lubang 12) = 12 VOLT. Bukan 5 volt. Kalau 5V masuk ke VCC, driver tidak hidup.",
    ])

    p.append("</svg>")
    simpan("cara-pasang-1", "".join(p))


# ------------------------------------------------------------------ gambar 2
def gambar2():
    w, h = 1340, 1080
    p = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" '
         f'viewBox="0 0 {w} {h}" font-family="{FONT}">']
    kepala(p, w, "GAMBAR 2 — 4 kabel motor ke driver",
           "Pasangan sudah diukur pakai multimeter. Masukkan sesuai warna ini.")

    baris = [
        (7, "kabel MERAH", "B−", MERAH),
        (8, "kabel BIRU", "B+", BIRU),
        (9, "kabel HITAM", "A−", HITAM),
        (10, "kabel HIJAU", "A+", HIJAU),
    ]
    aktif = {b[0] for b in baris}

    for nomor, kiri, kanan, warna in baris:
        y = BLOCK_Y + 12 + (nomor - 1) * ROW_H + HOLE_H / 2
        p.append(box(44, y - 22, 330, 44, "#ffffff", warna, 9, 2.5))
        p.append(text(209, y + 8, kiri, 20, "bold", "#0f172a", "middle"))
        p.append(wire(384, BLOCK_X - 24, y, warna))
        p.append(text(600, y - 10, kanan, 14, "normal", warna, "middle"))

    blok_driver(p, aktif)

    catatan(p, 44, BLOCK_Y + 12 + 12 * ROW_H + 26, 1180, [
        "MERAH + BIRU = satu pasangan (kumparan B). HITAM + HIJAU = pasangan lain (kumparan A).",
        "Jangan menyilang antar-pasangan. Kalau nanti putaran terbalik: tukar MERAH dengan BIRU saja.",
    ], "#eff6ff", "#93c5fd", "#1e3a8a")

    p.append("</svg>")
    simpan("cara-pasang-2", "".join(p))



# ------------------------------------------------------------------ gambar 3
def gambar3():
    """Bentuk fisik blok: 12 sekrup, supaya tidak salah ujung."""
    w, h = 1200, 900
    p = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" '
         f'viewBox="0 0 {w} {h}" font-family="{FONT}">']
    kepala(p, w, "GAMBAR 3 — urutan sekrup di blok hijau",
           "Cocokkan dengan tulisan yang tercetak di badan modulmu.")

    bx, by, bw, rh, ch = 470, 160, 240, 42, 34
    bh = 12 * rh + 16
    p.append(box(bx - 12, by, bw + 24, bh + 12, "#15803d", "#166534", 14, 2))
    for i, (label, warna) in enumerate(TERMINAL, start=1):
        cy = by + 8 + (i - 1) * rh + rh / 2
        p.append(f'<circle cx="{bx + 50}" cy="{cy}" r="{ch/2}" fill="#d1d5db" '
                 f'stroke="#6b7280" stroke-width="2"/>')
        p.append(f'<line x1="{bx + 50 - 9}" y1="{cy}" x2="{bx + 50 + 9}" y2="{cy}" '
                 f'stroke="#374151" stroke-width="3"/>')
        p.append(text(bx + 95, cy + 8, label, 22, "bold", "#ffffff"))
        p.append(badge(390, cy, i, warna, 17))

    p.append(text(bx + bw / 2, by - 22, "↑ PALING ATAS = lubang 1 (ENA−)", 19,
                  "bold", "#b91c1c", "middle"))
    p.append(text(bx + bw / 2, by + bh + 46, "↓ PALING BAWAH = lubang 12 (VCC = 12V)", 19,
                  "bold", "#b91c1c", "middle"))

    catatan(p, 60, by + bh + 84, 1080, [
        "Kalau urutan tulisan di modulmu terbalik (VCC di atas), cukup balik cara membacanya.",
        "Lubang 1–6 (ENA/DIR/PUL) ukurannya sama. Lubang 7–10 untuk kabel motor 4 warna.",
        "Sebelum mencolok: putar sekrup berlawanan jarum jam dulu, baru masukkan kawat ±8 mm, lalu kencangkan.",
    ])
    p.append("</svg>")
    simpan("cara-pasang-3", "".join(p))


if __name__ == "__main__":
    gambar1()
    gambar2()
    gambar3()
