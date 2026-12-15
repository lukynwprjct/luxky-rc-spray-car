#!/usr/bin/env python3
"""Kartu: wiring final lengkap ESP32 + TB6600 + motor + PSU.

Sesuai firmware: common cathode, ENA tidak dipakai (driver selalu hidup),
PUL+ -> GPIO26, DIR+ -> GPIO27, PUL-/DIR- -> GND.
Output: cara-pasang-6.svg / .png
"""

import os
import shutil
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
FONT = "DejaVu Sans, Arial, sans-serif"

BIRU = "#2563eb"
HIJAU = "#16a34a"
MERAH = "#dc2626"
ORANYE = "#ea580c"
HITAM = "#111827"
ABU = "#64748b"
UNGU = "#7c3aed"
KUNING_BG = "#fff7e6"


def esc(s):
    return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def text(x, y, s, size=17, weight="normal", fill="#0f172a", anchor="start"):
    return (f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{weight}" '
            f'fill="{fill}" text-anchor="{anchor}">{esc(s)}</text>')


def box(x, y, w, h, fill="#fff", stroke="#cbd5e1", r=12, sw=2):
    return (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" '
            f'fill="{fill}" stroke="{stroke}" stroke-width="{sw}"/>')


def wire(pts, color, w=4):
    d = " ".join(f"{x},{y}" for x, y in pts)
    return (f'<polyline points="{d}" fill="none" stroke="{color}" '
            f'stroke-width="{w}" stroke-linejoin="round" stroke-linecap="round"/>')


def halo(pts, w=12):
    return wire(pts, "#f8fafc", w)


def dot(x, y, color, r=6):
    return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{color}"/>'


def main():
    W, H = 1500, 1430
    p = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" '
         f'viewBox="0 0 {W} {H}" font-family="{FONT}">']
    p.append('<rect width="100%" height="100%" fill="#f6f8fb"/>')

    p.append(text(40, 52, "WIRING FINAL — ESP32 + DRIVER TB6600 + MOTOR + PSU",
                  27, "bold"))
    p.append(text(40, 84, "Common cathode. ENA tidak dipasang. "
                          "Cocokkan NAMA terminal dengan tulisan di modulmu.",
                  17, "normal", "#475569"))

    # ---------------- ESP32 ----------------
    ex, ey, er, eb = 40, 150, 370, 735
    p.append(box(ex, ey, er - ex, eb - ey, "#ffffff", "#1e293b", 14, 3))
    p.append(text(ex + 20, ey + 38, "ESP32 DevKit", 21, "bold"))
    p.append(text(ex + 20, ey + 64, "pin yang dipakai", 15, "normal", ABU))

    def esp_pin(y, name, col):
        p.append(box(ex + 18, y - 20, 140, 40, "#fff", col, 8, 2.5))
        p.append(text(ex + 88, y + 6, name, 17, "bold", "#0f172a", "middle"))

    esp_pin(408, "GPIO27", BIRU)
    esp_pin(500, "GPIO26", ORANYE)
    esp_pin(590, "GND", HITAM)

    p.append(text(ex + 20, 646, "GPIO25 → tidak dipakai", 15, "normal", ABU))
    p.append(text(ex + 20, 668, "(lubang ENA biarkan kosong)", 14, "normal",
                  ABU))
    p.append(text(ex + 20, 694, "5V ESP32 → tidak dipakai", 14, "normal", ABU))
    p.append(text(ex + 20, 716, "USB = daya ESP32 saja", 14, "normal", ABU))

    # ---------------- TB6600 ----------------
    tx, ty, tr, tb = 470, 150, 945, 910
    p.append(box(tx, ty, tr - tx, tb - ty, "#f8fafc", "#0f172a", 14, 3))
    p.append(text(tx + 20, ty + 38, "DRIVER TB6600", 21, "bold"))
    p.append(text(tx + 20, ty + 64, "nama terminal sesuai tulisan modul",
                  14, "normal", ABU))

    names = ["ENA−", "ENA+", "DIR−", "DIR+", "PUL−", "PUL+",
             "B−", "B+", "A−", "A+", "GND", "VCC"]
    y0, step = 270, 46
    ys = [y0 + i * step for i in range(12)]
    for i, nm in enumerate(names):
        active = nm in ("DIR−", "DIR+", "PUL−", "PUL+", "A−", "A+",
                        "B−", "B+", "GND", "VCC")
        col = "#0f172a" if active else "#94a3b8"
        p.append(box(540, ys[i] - 18, 400, 36, "#ffffff",
                     "#cbd5e1" if active else "#e2e8f0", 7, 1.8))
        p.append(text(556, ys[i] + 6, str(i + 1), 15, "bold",
                      "#94a3b8" if not active else "#334155"))
        p.append(text(590, ys[i] + 6, nm, 17, "bold", col))

    p.append(text(556, 232, "lubang 1 = paling atas", 13, "normal", ABU))

    # catatan di dalam kotak driver
    p.append(text(556, 834, "ENA− / ENA+ : kosongkan (driver selalu hidup)",
                  14, "bold", MERAH))
    p.append(text(556, 860, "PUL− & DIR− : disatukan ke GND ESP32", 14,
                  "normal", "#334155"))
    p.append(text(556, 886, "VCC = +14,5 V PSU (bukan 5 V) · GND = − PSU",
                  14, "normal", "#334155"))

    # ---------------- kabel ESP32 -> driver ----------------
    # DIR: GPIO27 -> DIR+ (lurus)
    p.append(wire([(er, 408), (540, 408)], BIRU, 4.5))
    p.append(dot(540, 408, BIRU))
    # STEP: GPIO26 -> PUL+ (lurus)
    p.append(wire([(er, 500), (540, 500)], ORANYE, 4.5))
    p.append(dot(540, 500, ORANYE))
    # GND: ke DIR- dan PUL-, pakai halo supaya tidak terlihat nyambung silang
    g1 = [(er, 590), (430, 590), (430, 362), (540, 362)]
    g2 = [(er, 590), (430, 590), (430, 454), (540, 454)]
    p.append(halo(g1, 14))
    p.append(halo(g2, 14))
    p.append(wire(g1, HITAM, 4))
    p.append(wire(g2, HITAM, 4))
    p.append(dot(430, 590, HITAM))
    p.append(dot(540, 362, HITAM))
    p.append(dot(540, 454, HITAM))

    # ---------------- Power supply ----------------
    px, py, pw, ph = 40, 760, 330, 230
    p.append(box(px, py, pw, ph, "#fff", "#b91c1c", 14, 3))
    p.append(text(px + 20, py + 34, "POWER SUPPLY", 19, "bold", "#b91c1c"))
    p.append(text(px + 20, py + 58, "DC 9–42 V", 14, "normal", ABU))
    p.append(box(px + 150, 824 - 18, 140, 36, "#fee2e2", MERAH, 8, 2.5))
    p.append(text(px + 220, 824 + 6, "+ 14,5 V", 16, "bold", "#991b1b", "middle"))
    p.append(box(px + 150, 878 - 18, 140, 36, "#e2e8f0", HITAM, 8, 2.5))
    p.append(text(px + 220, 878 + 6, "− GND", 16, "bold", "#0f172a", "middle"))
    p.append(text(px + 20, py + 170, "Knob arus (CC) putar ke", 14, "normal", ABU))
    p.append(text(px + 20, py + 192, "MAKSIMUM saat uji motor", 14, "bold",
                  "#334155"))

    # VCC row11 y=776, GND row10 y=730
    p.append(wire([(px + 290, 824), (500, 824), (500, 776), (540, 776)],
                  MERAH, 5))
    p.append(dot(540, 776, MERAH))
    p.append(wire([(px + 290, 878), (516, 878), (516, 730), (540, 730)],
                  HITAM, 5))
    p.append(dot(540, 730, HITAM))

    # ---------------- Motor ----------------
    mx, my, mr, mb = 1010, 150, 1460, 760
    p.append(box(mx, my, mr - mx, mb - my, "#ffffff", "#1e293b", 14, 3))
    p.append(text(mx + 20, my + 38, "MOTOR STEPPER", 21, "bold"))
    p.append(text(mx + 20, my + 62, "2 kumparan: A dan B", 15, "normal", ABU))

    p.append(box(mx + 130, my + 84, 180, 160, "#e2e8f0", "#64748b", 12, 2))
    p.append(f'<circle cx="{mx + 220}" cy="{my + 164}" r="46" fill="#f8fafc" '
             f'stroke="#475569" stroke-width="2"/>')
    p.append(text(mx + 220, my + 262, "NEMA 17 / NEMA 23", 13, "normal", ABU,
                  "middle"))

    # terminal motor (sejajar baris driver)
    mrows = [("B−", ys[6], UNGU), ("B+", ys[7], UNGU),
             ("A−", ys[8], HIJAU), ("A+", ys[9], HIJAU)]
    for nm, yy, col in mrows:
        p.append(box(mx + 24, yy - 18, 120, 36, "#fff", col, 8, 2.5))
        p.append(text(mx + 84, yy + 6, nm, 17, "bold", "#0f172a", "middle"))
        p.append(wire([(940, yy), (mx + 24, yy)], col, 4.5))
        p.append(dot(940, yy, col))
        p.append(text(mx + 160, yy + 6,
                      "kumparan B" if nm.startswith("B") else "kumparan A",
                      15, "normal", col))

    p.append(text(mx + 24, 454, "4 kabel motor masuk ke terminal di bawah.", 14, "normal", ABU))
    p.append(text(mx + 24, 476, "Pasangan tiap kumparan diukur dulu", 14, "normal", ABU))
    p.append(text(mx + 24, 498, "dengan multimeter — kotak biru kiri bawah.", 14, "normal", ABU))
    p.append(text(mx + 24, 522, "Warna kabel bebas.", 14, "bold", UNGU))

    # ---------------- DIP switch ----------------
    dx, dy, dw, dh = 470, 950, 475, 420
    p.append(box(dx, dy, dw, dh, KUNING_BG, "#d97706", 14, 2.5))
    p.append(text(dx + 20, dy + 36, "SETELAN DIP SWITCH (6 saklar)",
                  19, "bold", "#92400e"))
    p.append(text(dx + 20, dy + 64, "S1 S2 S3 = mikrostep  1/8  → OFF ON OFF",
                  15, "normal", "#78350f"))

    ry = dy + 112
    p.append(box(dx + 20, ry - 24, dw - 40, 34, "#fde68a", "#d97706", 6, 1.5))
    p.append(text(dx + 34, ry, "Motor", 14, "bold", "#78350f"))
    p.append(text(dx + 230, ry, "S1 S2 S3", 14, "bold", "#78350f"))
    p.append(text(dx + 345, ry, "S4 S5 S6", 14, "bold", "#78350f"))
    ry += 44
    p.append(text(dx + 34, ry, "NEMA 17 42HS40", 15, "bold"))
    p.append(text(dx + 230, ry, "OFF ON OFF", 15, "bold"))
    p.append(text(dx + 345, ry, "ON OFF ON", 15, "bold"))
    ry += 32
    p.append(text(dx + 230, ry, "→ 1,0 A", 14, "normal", "#78350f"))
    ry += 36
    p.append(text(dx + 34, ry, "NEMA 23 57DNH", 15, "bold"))
    p.append(text(dx + 230, ry, "OFF ON OFF", 15, "bold"))
    p.append(text(dx + 345, ry, "OFF ON OFF", 15, "bold"))
    ry += 32
    p.append(text(dx + 230, ry, "→ 3,0 A", 14, "normal", "#78350f"))
    ry += 40
    p.append(text(dx + 20, ry, "1/8 mikrostep = 1600 langkah per putaran.",
                  14, "normal", "#78350f"))
    ry += 30
    p.append(text(dx + 20, ry, "Kalau NEMA 23 dipasang 1,0 A → motor", 15,
                  "bold", "#b91c1c"))
    ry += 24
    p.append(text(dx + 20, ry, "hanya bergerak sedikit. Naikkan arusnya.", 15,
                  "bold", "#b91c1c"))
    ry += 32
    p.append(text(dx + 20, ry, "Ubah DIP hanya saat daya MATI.", 14, "bold",
                  "#78350f"))

    # ---------------- Cek kabel motor ----------------
    nx, ny, nw, nh = 40, 1010, 330, 360
    p.append(box(nx, ny, nw, nh, "#eef2ff", "#4f46e5", 14, 2))
    p.append(text(nx + 20, ny + 34, "CEK KABEL MOTOR", 18, "bold", "#3730a3"))
    p.append(text(nx + 20, ny + 58, "(tanpa daya, pakai ohm)", 14, "normal",
                  "#4338ca"))
    lines = [
        "1. Cabut 4 kabel dari driver.",
        "2. Multimeter ke Ω.",
        "3. Ukur semua 6 kombinasi.",
        "4. Dua angka terkecil =",
        "   satu kumparan:",
        "   ±1 Ω (NEMA 23)",
        "   ±1,5–3 Ω (NEMA 17)",
        "5. Kumparan 1 → A+ / A−",
        "   Kumparan 2 → B+ / B−",
        "6. Putaran terbalik?",
        "   Tukar A+ dengan A−.",
    ]
    ly = ny + 88
    for s in lines:
        p.append(text(nx + 20, ly, s, 15, "normal", "#1e1b4b"))
        ly += 25

    # ---------------- Ringkas ----------------
    p.append(box(1010, 790, 450, 250, "#f0fdf4", "#16a34a", 14, 2))
    p.append(text(1030, 824, "RINGKAS KABEL KE DRIVER", 18, "bold", "#166534"))
    rows2 = [
        ("PUL+", "GPIO26", ORANYE),
        ("DIR+", "GPIO27", BIRU),
        ("PUL− & DIR−", "GND ESP32", HITAM),
        ("VCC", "+14,5 V PSU", MERAH),
        ("GND", "− PSU", HITAM),
        ("ENA+ / ENA−", "kosong", ABU),
    ]
    yy = 860
    for a, b, col in rows2:
        p.append(text(1030, yy, a, 15, "bold", col))
        p.append(text(1170, yy, "→ " + b, 15, "normal", "#0f172a"))
        yy += 29

    # ---------------- Jangan ----------------
    p.append(box(1010, 1060, 450, 310, "#fff1f2", "#be123c", 14, 2))
    p.append(text(1030, 1094, "JANGAN DILAKUKAN", 18, "bold", "#9f1239"))
    bad = [
        "• Jangan pasang/cabut kabel motor",
        "  saat driver diberi daya — driver rusak.",
        "• Jangan masukkan 5 V ke VCC.",
        "  VCC = 12–24 V.",
        "• Jangan sambung ENA ke 5 V / GPIO.",
        "  Biarkan ENA+ dan ENA− kosong.",
        "• Jangan pakai gambar lama",
        "  cara-pasang-1..3 (itu common anode",
        "  dan menyambung ENA).",
    ]
    by = 1128
    for s in bad:
        p.append(text(1030, by, s, 15, "normal", "#881337"))
        by += 27

    p.append("</svg>")
    path = os.path.join(HERE, "cara-pasang-6.svg")
    open(path, "w", encoding="utf-8").write("".join(p))
    print("SVG ->", path)
    if shutil.which("rsvg-convert"):
        subprocess.run(["rsvg-convert", "-w", "1800", path, "-o",
                        path[:-4] + ".png"], check=True)
        print("PNG ->", path[:-4] + ".png")


if __name__ == "__main__":
    main()
