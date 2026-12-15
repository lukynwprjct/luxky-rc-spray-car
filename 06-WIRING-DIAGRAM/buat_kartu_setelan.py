#!/usr/bin/env python3
"""Kartu setelan final TB6600: wiring common cathode + posisi DIP.

Output: cara-pasang-4.svg / .png
"""

import os
import shutil
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
FONT = "DejaVu Sans, Arial, sans-serif"

BIRU = "#2563eb"
UNGU = "#7c3aed"
MERAH = "#dc2626"
HITAM = "#111827"
HIJAU = "#16a34a"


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
    w, h = 1420, 1040
    p = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" '
         f'viewBox="0 0 {w} {h}" font-family="{FONT}">']
    p.append('<rect width="100%" height="100%" fill="#f6f8fb"/>')
    p.append(text(40, 54, "SETELAN FINAL — lakukan berurutan", 30, "bold"))
    p.append(text(40, 86, "Matikan PSU dulu. Kerjakan A, lalu B, lalu C.", 18,
                  "normal", "#475569"))

    # ---------------- A. DIP
    ax, ay = 40, 120
    p.append(text(ax, ay + 22, "A.  ATUR DIP SWITCH", 22, "bold", "#0f172a"))

    bx, by, bw, bh = ax + 20, ay + 50, 620, 250
    p.append(box(bx, by, bw, bh, "#b91c1c", "#7f1d1d", 12, 3))
    posisi = ["OFF", "ON", "OFF", "OFF", "ON", "OFF"]
    for i, st in enumerate(posisi):
        cx = bx + 62 + i * 92
        # slot
        p.append(box(cx, by + 34, 46, 110, "#7f1d1d", "#5b1414", 6, 2))
        # tuas: ON = di bawah (dekat tulisan ON), OFF = di atas
        ty = by + 96 if st == "ON" else by + 40
        p.append(box(cx + 5, ty, 36, 48, "#f8fafc", "#e2e8f0", 4, 1.5))
        p.append(text(cx + 23, by + 172, st, 17, "bold",
                      "#ffffff" if st == "ON" else "#fecaca", "middle"))
        p.append(text(cx + 23, by + 16, str(i + 1), 17, "bold", "#ffffff", "middle"))
    p.append(text(bx + bw - 14, by + bh - 12, "ON ↓", 18, "bold", "#ffffff", "end"))

    p.append(text(bx + 20, by + bh + 34, "Switch 1-3  =  1/8 mikrostep  (1600 langkah/putaran)",
                  18, "bold", "#1e3a8a"))
    p.append(text(bx + 20, by + bh + 64, "Switch 4-6  =  3,0 A  (cukup untuk motor 4 A)",
                  18, "bold", "#1e3a8a"))

    # ---------------- B. wiring
    lx = 740
    p.append(text(lx, ay + 22, "B.  PINDAHKAN 4 KABEL SINYAL", 22, "bold", "#0f172a"))
    p.append(text(lx, ay + 48, "Sekarang: PUL+/DIR+ ke 5V, PUL−/DIR− ke GPIO", 15,
                  "normal", "#64748b"))
    p.append(text(lx, ay + 70, "Ganti jadi: PUL+/DIR+ ke GPIO, PUL−/DIR− ke GND", 15,
                  "bold", "#166534"))

    baris = [
        ("ESP32  D26", "PUL+", 6, BIRU),
        ("GND", "PUL−", 5, HITAM),
        ("ESP32  D27", "DIR+", 4, UNGU),
        ("GND", "DIR−", 3, HITAM),
        ("PSU  +12V", "VCC", 12, MERAH),
        ("PSU  −  +  ESP32 GND", "GND", 11, HITAM),
    ]
    y = ay + 96
    for kiri, kanan, nomor, color in baris:
        p.append(chip(lx, y, 300, 46, kiri, color, 17))
        p.append(arrow(lx + 306, lx + 420, y + 23, color))
        p.append(chip(lx + 430, y, 160, 46, kanan, color, 19))
        p.append(badge(lx + 610, y + 23, nomor, color))
        y += 58

    p.append(box(lx, y + 6, 620, 62, "#fef2f2", "#fca5a5", 10, 2))
    p.append(text(lx + 18, y + 32, "Lubang 1 & 2 (ENA)  →  KOSONGKAN. Jangan disambung.",
                  17, "bold", "#991b1b"))
    p.append(text(lx + 18, y + 56, "Lubang 7-10 (A/B)  →  jangan diubah, sudah benar.",
                  17, "normal", "#991b1b"))

    # ---------------- C. tes
    cy = 760
    p.append(text(40, cy, "C.  NYALAKAN & TES", 22, "bold", "#0f172a"))
    p.append(box(40, cy + 22, 1340, 190, "#ffffff", "#cbd5e1", 12, 2))
    langkah = [
        "1.  Nyalakan PSU.",
        "2.  Putar poros pakai tangan  →  harus BERAT (terkunci). Kalau ringan, komponen B belum benar.",
        "3.  Buka di browser:   http://192.168.4.1/api/step?n=1600&d=1&sps=800",
        "4.  Poros harus berputar 1 putaran penuh (±2 detik), halus, tanpa getar.",
    ]
    for i, t in enumerate(langkah):
        p.append(text(64, cy + 60 + i * 38, t, 18, "normal", "#0f172a"))

    p.append("</svg>")
    path = os.path.join(HERE, "cara-pasang-4.svg")
    open(path, "w", encoding="utf-8").write("".join(p))
    print("SVG ->", path)
    if shutil.which("rsvg-convert"):
        subprocess.run(["rsvg-convert", "-w", "1700", path, "-o",
                        path[:-4] + ".png"], check=True)
        print("PNG ->", path[:-4] + ".png")


if __name__ == "__main__":
    main()
