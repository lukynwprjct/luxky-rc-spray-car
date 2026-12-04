#!/usr/bin/env python3
"""Diagram blok sistem -> diagram-blok.svg"""

import os
import shutil
import subprocess

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "diagram-blok.svg")

W, H = 1200, 760

BOX = [
    # id, x, y, w, h, judul, sub, warna
    ("hp",     40,  40, 200, 78, "HP / Laptop", "browser", "#2563eb"),
    ("esp",   330,  40, 250, 78, "ESP32", "web server + kontrol", "#0f766e"),
    ("bat",    40, 210, 200, 78, "Baterai 12V SLA", "5 Ah", "#b45309"),
    ("fuse",  300, 210, 150, 78, "Fuse 10A", "proteksi", "#b45309"),
    ("buck",  510, 210, 150, 78, "Buck 12V-5V", "3 A", "#b45309"),
    ("driver", 330, 350, 250, 78, "TB6600", "driver stepper", "#4f46e5"),
    ("motor",  640, 350, 220, 78, "Stepper NEMA", "penggerak belt", "#4f46e5"),
    ("belt",   920, 350, 230, 78, "Belt + 2 Carriage", "nozzle naik/turun", "#4f46e5"),
    ("relay",  330, 500, 200, 78, "Relay pompa", "12V", "#0891b2"),
    ("pump",   590, 500, 200, 78, "Pompa diaphragm", "12V 3 L/min", "#0891b2"),
    ("nozzle", 850, 500, 300, 78, "Solenoid + Nozzle", "2 kepala semprot", "#0891b2"),
    ("float",  640, 650, 220, 78, "Float switch", "cut-off level air", "#16a34a"),
    ("limit",  920, 650, 230, 78, "Limit switch x2", "batas atas / bawah", "#16a34a"),
]

EDGES = [
    # dari, ke, label, dashed
    ("hp", "esp", "WiFi", True),
    ("bat", "fuse", "", False),
    ("fuse", "buck", "12V", False),
    ("buck", "esp", "5V", False),
    ("esp", "driver", "STEP/DIR", False),
    ("driver", "motor", "4 kabel", False),
    ("motor", "belt", "putar", False),
    ("esp", "relay", "GPIO13", False),
    ("relay", "pump", "12V", False),
    ("pump", "nozzle", "selang", False),
    ("float", "esp", "GPIO18", False),
    ("limit", "esp", "GPIO32/33", False),
]

B = {b[0]: b for b in BOX}


def edge_path(a, b):
    ax, ay, aw, ah = B[a][1], B[a][2], B[a][3], B[a][4]
    bx, by, bw, bh = B[b][1], B[b][2], B[b][3], B[b][4]
    acx, acy = ax + aw / 2, ay + ah / 2
    bcx, bcy = bx + bw / 2, by + bh / 2

    # pilih sisi keluar/masuk berdasarkan arah dominan
    if abs(bcx - acx) > abs(bcy - acy):
        if bcx > acx:
            p1, p2 = (ax + aw, acy), (bx, bcy)
        else:
            p1, p2 = (ax, acy), (bx + bw, bcy)
    else:
        if bcy > acy:
            p1, p2 = (acx, ay + ah), (bcx, by)
        else:
            p1, p2 = (acx, ay), (bcx, by + bh)
    mx = (p1[0] + p2[0]) / 2
    return f"M {p1[0]},{p1[1]} L {mx},{p1[1]} L {mx},{p2[1]} L {p2[0]},{p2[1]}", ((p1[0] + p2[0]) / 2, (p1[1] + p2[1]) / 2)


def main():
    p = []
    p.append(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" font-family="DejaVu Sans, Arial, sans-serif">')
    p.append(f'<rect width="{W}" height="{H}" fill="#eef2f6"/>')
    p.append(f'<text x="40" y="24" font-size="13" fill="#64748b">Diagram blok — LUXKY RC Spray Car</text>')

    # edges dulu supaya di bawah kotak
    for a, b, label, dashed in EDGES:
        d, mid = edge_path(a, b)
        dash = ' stroke-dasharray="6 5"' if dashed else ""
        p.append(f'<path d="{d}" fill="none" stroke="#94a3b8" stroke-width="2"{dash}/>')
        if label:
            tw = len(label) * 6.4 + 10
            p.append(f'<rect x="{mid[0]-tw/2:.1f}" y="{mid[1]-11}" width="{tw:.1f}" height="20" rx="4" fill="#eef2f6"/>')
            p.append(f'<text x="{mid[0]:.1f}" y="{mid[1]+3}" font-size="11" fill="#475569" text-anchor="middle">{label}</text>')

    for bid, x, y, w, h, title, sub, col in BOX:
        p.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="10" fill="#ffffff" stroke="{col}" stroke-width="2"/>')
        p.append(f'<rect x="{x}" y="{y}" width="6" height="{h}" rx="3" fill="{col}"/>')
        p.append(f'<text x="{x+w/2:.0f}" y="{y+h/2-2}" font-size="15" font-weight="bold" fill="#0f172a" text-anchor="middle">{title}</text>')
        p.append(f'<text x="{x+w/2:.0f}" y="{y+h/2+16}" font-size="11" fill="#64748b" text-anchor="middle">{sub}</text>')

    p.append(f'<text x="40" y="{H-16}" font-size="11" fill="#64748b">Garis putus-putus = WiFi. Garis penuh = kabel/daya/sinyal.</text>')
    p.append("</svg>")

    with open(OUT, "w", encoding="utf-8") as f:
        f.write("\n".join(p))
    print("SVG ->", OUT)
    png = OUT[:-4] + ".png"
    if shutil.which("rsvg-convert"):
        subprocess.run(["rsvg-convert", "-w", "1600", OUT, "-o", png], check=True)
        print("PNG ->", png)
    else:
        print("(rsvg-convert tidak ada, PNG dilewati)")


if __name__ == "__main__":
    main()
