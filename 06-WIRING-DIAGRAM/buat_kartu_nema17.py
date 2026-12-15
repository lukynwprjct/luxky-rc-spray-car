#!/usr/bin/env python3
"""Kartu: memasang motor NEMA 17 (42HS40) ke driver TB6600.

Output: cara-pasang-5.svg / .png
"""

import os
import shutil
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
FONT = "DejaVu Sans, Arial, sans-serif"

HIJAU = "#16a34a"
BIRU = "#2563eb"
MERAH = "#dc2626"
HITAM = "#111827"
UNGU = "#7c3aed"


def esc(s):
    return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def text(x, y, s, size=18, weight="normal", fill="#0f172a", anchor="start"):
    return (f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{weight}" '
            f'fill="{fill}" text-anchor="{anchor}">{esc(s)}</text>')


def box(x, y, w, h, fill="#fff", stroke="#cbd5e1", r=10, sw=2):
    return (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" '
            f'fill="{fill}" stroke="{stroke}" stroke-width="{sw}"/>')


def chip(x, y, w, h, label, color, size=19, fill="#fff"):
    return (box(x, y, w, h, fill, color, 9, 2.5)
            + text(x + w / 2, y + h / 2 + size * 0.35, label, size, "bold",
                   "#0f172a", "middle"))


def arrow(x1, x2, y, color):
    return (f'<line x1="{x1}" y1="{y}" x2="{x2-16}" y2="{y}" stroke="{color}" '
            f'stroke-width="3.5" stroke-linecap="round"/>'
            f'<polygon points="{x2},{y} {x2-17},{y-8} {x2-17},{y+8}" fill="{color}"/>')


def badge(cx, cy, n, color, r=16):
    return (f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="{color}"/>'
            + text(cx, cy + 5, str(n), 15, "bold", "#fff", "middle"))


def main():
    w, h = 1420, 1400
    p = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" '
         f'viewBox="0 0 {w} {h}" font-family="{FONT}">']
    p.append('<rect width="100%" height="100%" fill="#f6f8fb"/>')
    p.append(text(40, 54, "PASANG MOTOR NEMA 17 (42HS40) KE DRIVER TB6600", 28, "bold"))
    p.append(text(40, 88, "Motor belum diketahui pasangan kumparannya — "
                          "kerjakan langkah 1 dan 2 dulu.", 18, "normal", "#475569"))

    # ---------- Langkah 1
    y1 = 130
    p.append(badge(60, y1 + 18, 1, BIRU, 18))
    p.append(text(92, y1 + 26, "POTONG KONEKTOR PUTIH, KUPAS UJUNG KABEL", 21, "bold"))
    p.append(box(48, y1 + 46, 620, 150, "#ffffff", "#cbd5e1", 12, 2))
    # gambar 4 kabel
    warna_kabel = [BIRU, HIJAU, MERAH, HITAM]
    for i, c in enumerate(warna_kabel):
        x = 80 + i * 34
        p.append(f'<line x1="{x}" y1="{y1+70}" x2="{x}" y2="{y1+150}" '
                 f'stroke="{c}" stroke-width="7" stroke-linecap="round"/>')
        p.append(f'<line x1="{x}" y1="{y1+150}" x2="{x}" y2="{y1+172}" '
                 f'stroke="#9ca3af" stroke-width="7" stroke-linecap="round"/>')
    p.append(text(240, y1 + 96, "konektor JST dipotong;", 17, "normal", "#334155"))
    p.append(text(240, y1 + 122, "tiap kabel dikupas 8 mm", 17, "bold", "#334155"))
    p.append(text(240, y1 + 148, "sampai tembaga mengkilap", 17, "normal", "#334155"))
    p.append(text(240, y1 + 178, "Putar ujungnya rapi, jangan ada serat menyilang.",
                  15, "normal", "#64748b"))

    # ---------- Langkah 2
    y2 = y1 + 226
    p.append(badge(60, y2 + 18, 2, UNGU, 18))
    p.append(text(92, y2 + 26, "CARI PASANGAN KUMPARAN (TANPA MULTIMETER)", 21, "bold"))
    p.append(box(48, y2 + 46, 620, 176, "#ffffff", "#cbd5e1", 12, 2))
    p.append(text(76, y2 + 78, "Puntir 2 kabel jadi satu  →  putar poros pakai tangan.",
                  17, "normal", "#0f172a"))
    p.append(text(76, y2 + 112, "Terasa BERAT / menggigit  =  itu satu kumparan.", 17,
                  "bold", "#166534"))
    p.append(text(76, y2 + 146, "Masih ringan            =  bukan pasangan.", 17,
                  "normal", "#991b1b"))
    p.append(text(76, y2 + 184, "Ulangi sampai dapat 2 pasangan. Sisanya otomatis "
                                "pasangan kedua.", 15, "normal", "#64748b"))

    # ---------- Langkah 3
    y3 = y2 + 252
    p.append(badge(60, y3 + 18, 3, HIJAU, 18))
    p.append(text(92, y3 + 26, "MASUKKAN KE DRIVER", 21, "bold"))

    baris = [
        ("Pasangan 1 — kabel pertama", "A+", 10, HIJAU),
        ("Pasangan 1 — kabel kedua", "A−", 9, HITAM),
        ("Pasangan 2 — kabel pertama", "B+", 8, BIRU),
        ("Pasangan 2 — kabel kedua", "B−", 7, MERAH),
    ]
    yy = y3 + 50
    for kiri, kanan, nomor, color in baris:
        p.append(chip(76, yy, 330, 46, kiri, color, 16))
        p.append(arrow(412, 540, yy + 23, color))
        p.append(chip(550, yy, 150, 46, kanan, color, 20))
        p.append(badge(730, yy + 23, nomor, color))
        yy += 58

    # ---------- kolom kanan: blok driver
    bx, by, bw, rh, ch = 830, y3 - 20, 220, 34, 28
    bh = 12 * rh + 14
    p.append(box(bx - 14, by, bw + 28, bh + 12, "#15803d", "#166534", 14, 2))
    nama = ["ENA-", "ENA+", "DIR-", "DIR+", "PUL-", "PUL+",
            "B-", "B+", "A-", "A+", "GND", "VCC"]
    pakai = {7: MERAH, 8: BIRU, 9: HITAM, 10: HIJAU}
    for i, nm in enumerate(nama, start=1):
        cy = by + 7 + (i - 1) * rh + rh / 2
        nyala = i in pakai
        p.append(f'<circle cx="{bx+38}" cy="{cy}" r="{ch/2}" '
                 f'fill="{"#d1d5db" if nyala else "#166534"}" '
                 f'stroke="{"#6b7280" if nyala else "#14532d"}" stroke-width="2"/>')
        p.append(text(bx + 78, cy + 8, nm, 19, "bold",
                      "#ffffff" if nyala else "#86efac"))
        p.append(badge(bx + bw + 26, cy, i, pakai.get(i, "#4d7c0f"), 15))

    p.append(text(bx + bw / 2, by - 32, "BLOK 12 LUBANG", 16, "bold",
                  "#334155", "middle"))
    p.append(text(bx + bw / 2, by - 10, "lubang 7-10 untuk motor", 14, "normal",
                  "#64748b", "middle"))

    # ---------- Langkah 4: DIP
    y4 = 1110
    p.append(badge(60, y4 + 18, 4, MERAH, 18))
    p.append(text(92, y4 + 26, "SETEL DIP", 21, "bold"))
    dx, dy, dw, dh = 80, y4 + 46, 560, 150
    p.append(box(dx, dy, dw, dh, "#b91c1c", "#7f1d1d", 12, 3))
    posisi = ["OFF", "ON", "OFF", "ON", "OFF", "ON"]
    for i, st in enumerate(posisi):
        cx = dx + 58 + i * 84
        p.append(box(cx, dy + 24, 42, 82, "#7f1d1d", "#5b1414", 6, 2))
        ty = dy + 60 if st == "ON" else dy + 28
        p.append(box(cx + 5, ty, 32, 42, "#f8fafc", "#e2e8f0", 4, 1.5))
        p.append(text(cx + 21, dy + 126, st, 15, "bold",
                      "#ffffff" if st == "ON" else "#fecaca", "middle"))
        p.append(text(cx + 21, dy + 14, str(i + 1), 15, "bold", "#ffffff", "middle"))

    p.append(text(680, dy + 44, "Switch 1-3  =  1/8 mikrostep (1600/putaran)", 18,
                  "bold", "#1e3a8a"))
    p.append(text(680, dy + 76, "Switch 4-6  =  1,0 A  (aman untuk motor 0,9 A)", 18,
                  "bold", "#1e3a8a"))
    p.append(text(680, dy + 112, "Kalau nanti kurang tenaga, naikkan ke", 16,
                  "normal", "#475569"))
    p.append(text(680, dy + 138, "S4 ON, S5 ON, S6 OFF  =  1,5 A", 16, "bold",
                  "#475569"))

    p.append("</svg>")
    path = os.path.join(HERE, "cara-pasang-5.svg")
    open(path, "w", encoding="utf-8").write("".join(p))
    print("SVG ->", path)
    if shutil.which("rsvg-convert"):
        subprocess.run(["rsvg-convert", "-w", "1700", path, "-o",
                        path[:-4] + ".png"], check=True)
        print("PNG ->", path[:-4] + ".png")


if __name__ == "__main__":
    main()
