#!/usr/bin/env python3
"""Diagram blok sistem -> diagram-blok.svg (+ PNG).

Tata letak grid 3 kolom x 5 baris, jalur kabel dibuat manual supaya tidak
menabrak kotak.
"""

import os
import shutil
import subprocess

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "diagram-blok.svg")

W, H = 1200, 760
C1, C2, C3 = 60, 430, 800
BW, BH = 280, 78
R1, R2, R3, R4, R5 = 60, 200, 340, 480, 620


def box(col, row, title, sub, color):
    return (col, row, title, sub, color)


BOXES = [
    box(C1, R1, "HP / Laptop", "browser", "#2563eb"),
    box(C2, R1, "ESP32", "web server + kontrol", "#0f766e"),
    box(C1, R2, "Baterai 12V SLA", "5 Ah", "#b45309"),
    box(C2, R2, "A4988", "driver STEP/DIR", "#4f46e5"),
    box(C3, R2, "NEMA 17 4401", "12 V · 1,7 A · 1/8", "#4f46e5"),
    box(C1, R3, "Buck 12V-5V", "3 A", "#b45309"),
    box(C2, R3, "Relay pompa", "12V", "#0891b2"),
    box(C3, R3, "Belt GT2 + 2 carriage", "nozzle naik / turun", "#4f46e5"),
    box(C2, R4, "Pompa diaphragm", "12V 3 L/min", "#0891b2"),
    box(C3, R4, "Solenoid + nozzle", "2 kepala semprot", "#0891b2"),
    box(C1, R5, "Float switch", "cut-off + estimasi %", "#16a34a"),
    box(C3, R5, "Limit switch x2", "batas atas / bawah", "#16a34a"),
]

# (path, warna, dashed, label, posisi label)
EDGES = [
    (f"M340,99 L430,99", "#94a3b8", True, "WiFi", (385, 88)),

    (f"M200,278 L200,340", "#94a3b8", False, "12V", (208, 313)),

    (f"M340,379 L390,379 L390,99 L430,99", "#94a3b8", False, "5V", (398, 450)),

    (f"M570,138 L570,200", "#94a3b8", False, "STEP/DIR/EN", (578, 175)),

    (f"M710,239 L800,239", "#94a3b8", False, "4 kabel", (755, 228)),

    (f"M940,278 L940,340", "#94a3b8", False, "putar", (948, 313)),

    (f"M710,99 L740,99 L740,379 L710,379", "#94a3b8", False, "GPIO13", (748, 330)),

    (f"M570,418 L570,480", "#94a3b8", False, "12V", (578, 455)),

    (f"M710,519 L800,519", "#94a3b8", False, "selang", (755, 508)),

    (f"M340,659 L380,659 L380,120 L430,120", "#94a3b8", False, "GPIO18", (380, 560)),

    (f"M1080,659 L1120,659 L1120,110 L710,110", "#94a3b8", False, "GPIO32/33", (1120, 500)),
]


def main():
    p = []
    p.append(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" '
             f'viewBox="0 0 {W} {H}" font-family="DejaVu Sans, Arial, sans-serif">')
    p.append(f'<rect width="{W}" height="{H}" fill="#eef2f6"/>')
    p.append('<text x="40" y="26" font-size="13" fill="#64748b">'
             'Diagram blok — LUXKY RC Spray Car</text>')

    for d, col, dashed, label, (lx, ly) in EDGES:
        dash = ' stroke-dasharray="6 5"' if dashed else ""
        p.append(f'<path d="{d}" fill="none" stroke="{col}" stroke-width="2"{dash}/>')
        if label:
            tw = len(label) * 6.6 + 12
            p.append(f'<rect x="{lx - tw/2:.1f}" y="{ly - 12}" width="{tw:.1f}" '
                     f'height="19" rx="4" fill="#eef2f6"/>')
            p.append(f'<text x="{lx:.1f}" y="{ly + 2}" font-size="11" fill="#475569" '
                     f'text-anchor="middle">{label}</text>')

    for x, y, title, sub, col in BOXES:
        p.append(f'<rect x="{x}" y="{y}" width="{BW}" height="{BH}" rx="10" '
                 f'fill="#ffffff" stroke="{col}" stroke-width="2"/>')
        p.append(f'<rect x="{x}" y="{y}" width="6" height="{BH}" rx="3" fill="{col}"/>')
        p.append(f'<text x="{x+BW/2:.0f}" y="{y+BH/2-2}" font-size="15" '
                 f'font-weight="bold" fill="#0f172a" text-anchor="middle">{title}</text>')
        p.append(f'<text x="{x+BW/2:.0f}" y="{y+BH/2+16}" font-size="11" '
                 f'fill="#64748b" text-anchor="middle">{sub}</text>')

    p.append(f'<text x="40" y="{H-18}" font-size="11" fill="#64748b">'
             'Garis putus-putus = WiFi. Garis penuh = kabel / daya / sinyal.</text>')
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
