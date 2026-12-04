#!/usr/bin/env python3
"""
generate_svg.py — gambar teknik LUXKY RC Spray Car.

Menghasilkan 4 SVG lalu mengubahnya menjadi PNG (butuh rsvg-convert).
Semua ukuran = ESTIMASI. Ganti PARAM setelah mobil diukur.

Jalankan:  python3 generate_svg.py
"""

import math
import os
import shutil
import subprocess

OUT = os.path.dirname(os.path.abspath(__file__))

# ---------------- PARAMETER (ESTIMASI, mm) ----------------
P = dict(
    car_len=1150, car_w=680, chassis_z=250,
    frame_w=420, frame_len=520, tube=20, plate=3,
    tower_h=1600, travel=1200, gap=90, pillar=40,
    tank_l=200, tank_w=150, tank_h=200,
    pump_d=90, carriage_w=110, carriage_d=70, carriage_h=45,
)

INK = "#111827"
MUT = "#6b7280"
DIM = "#dc2626"
ACC = "#2563eb"
GRN = "#16a34a"
ORG = "#d97706"
BROWN = "#b45309"
PANEL = "#f8fafc"
PANEL_LINE = "#cbd5e1"
FONT = "DejaVu Sans, Arial, sans-serif"


def esc(s):
    return str(s).replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def text(x, y, s, size=15, fill=INK, anchor="start", weight="normal", rotate=None):
    tr = f" transform='rotate({rotate} {x} {y})'" if rotate is not None else ""
    return (f"<text x='{x:.1f}' y='{y:.1f}' font-family='{FONT}' font-size='{size}' "
            f"fill='{fill}' text-anchor='{anchor}' font-weight='{weight}'{tr}>{esc(s)}</text>")


def rect(x, y, w, h, fill="none", stroke=INK, sw=2, dash=None, op=1, rx=0):
    d = f" stroke-dasharray='{dash}'" if dash else ""
    return (f"<rect x='{x:.1f}' y='{y:.1f}' width='{w:.1f}' height='{h:.1f}' rx='{rx}' "
            f"fill='{fill}' stroke='{stroke}' stroke-width='{sw}' opacity='{op}'{d}/>")


def line(x1, y1, x2, y2, stroke=INK, sw=2, dash=None):
    d = f" stroke-dasharray='{dash}'" if dash else ""
    return (f"<line x1='{x1:.1f}' y1='{y1:.1f}' x2='{x2:.1f}' y2='{y2:.1f}' "
            f"stroke='{stroke}' stroke-width='{sw}'{d}/>")


def circle(cx, cy, r, fill="none", stroke=INK, sw=2):
    return (f"<circle cx='{cx:.1f}' cy='{cy:.1f}' r='{r:.1f}' fill='{fill}' "
            f"stroke='{stroke}' stroke-width='{sw}'/>")


def poly(points, fill=INK, stroke="none", sw=1):
    pts = " ".join(f"{x:.1f},{y:.1f}" for x, y in points)
    return f"<polygon points='{pts}' fill='{fill}' stroke='{stroke}' stroke-width='{sw}'/>"


def arrow_head(x, y, ang_deg, color=DIM, size=10):
    a = math.radians(ang_deg)
    p1 = (x - size * math.cos(a - 0.34), y - size * math.sin(a - 0.34))
    p2 = (x - size * math.cos(a + 0.34), y - size * math.sin(a + 0.34))
    return poly([(x, y), p1, p2], color)


def dim_h(x1, x2, y, label, size=14):
    """dimensi horizontal, label di atas garis"""
    mid = (x1 + x2) / 2
    return (line(x1, y, x2, y, DIM, 1.2) +
            arrow_head(x1, y, 180) + arrow_head(x2, y, 0) +
            line(x1, y - 7, x1, y + 7, DIM, 1) + line(x2, y - 7, x2, y + 7, DIM, 1) +
            rect(mid - len(label) * 4 - 6, y - 25, len(label) * 8 + 12, 19, "#ffffff", "none", 0, rx=3) +
            text(mid, y - 10, label, size, DIM, "middle"))


def dim_v(x, y1, y2, label, size=14):
    """dimensi vertikal, label diputar 90 derajat"""
    mid = (y1 + y2) / 2
    return (line(x, y1, x, y2, DIM, 1.2) +
            arrow_head(x, y1, 90) + arrow_head(x, y2, -90) +
            line(x - 7, y1, x + 7, y1, DIM, 1) + line(x - 7, y2, x + 7, y2, DIM, 1) +
            text(x - 8, mid, label, size, DIM, "middle", rotate=-90))


def header(b, title, sub):
    b.append(text(50, 46, title, 23, INK, "start", "bold"))
    b.append(text(50, 72, sub, 13, MUT))


def title_block(b, w, h, title, sub):
    y = h - 92
    b.append(rect(30, y, w - 60, 62, "#ffffff", INK, 1.6, rx=4))
    b.append(text(48, y + 30, title, 17, INK, "start", "bold"))
    b.append(text(48, y + 50, sub, 12, MUT))
    b.append(text(w - 48, y + 50, "LUXKY RC SPRAY CAR", 12, MUT, "end"))


def panel(b, x, y, w, h, title, rows, note=None):
    b.append(rect(x, y, w, h, PANEL, PANEL_LINE, 1.4, rx=10))
    b.append(text(x + 18, y + 28, title, 14, INK, "start", "bold"))
    b.append(line(x + 18, y + 40, x + w - 18, y + 40, PANEL_LINE, 1))
    ty = y + 64
    for r in rows:
        if not r[:1].isdigit():
            b.append(circle(x + 26, ty - 5, 3, ACC))
            b.append(text(x + 38, ty, r, 12.5, "#334155"))
        else:
            b.append(text(x + 22, ty, r, 12.5, "#334155"))
        ty += 24
    if note:
        b.append(text(x + 18, y + h - 18, note, 11.5, MUT))


def svg(w, h, body):
    return (f"<svg xmlns='http://www.w3.org/2000/svg' width='{w}' height='{h}' "
            f"viewBox='0 0 {w} {h}'>"
            f"<rect width='{w}' height='{h}' fill='#ffffff'/>"
            + "".join(body) + "</svg>")


def save(name, content):
    path = os.path.join(OUT, name)
    with open(path, "w", encoding="utf-8") as f:
        f.write(content)
    print("SVG ", name)
    png = path[:-4] + ".png"
    if shutil.which("rsvg-convert"):
        subprocess.run(["rsvg-convert", "-w", "1600", path, "-o", png], check=True)
        print("PNG ", os.path.basename(png))
    else:
        print("     (rsvg-convert tidak ada, PNG dilewati)")


# ============================================================
# 1. TAMPANG ATAS
# ============================================================
def frame_top():
    W, H = 1200, 850
    s = 0.50
    cx, cy = 430, 430

    fw, fl = P["frame_w"] * s, P["frame_len"] * s
    car_w, car_l = P["car_w"] * s, P["car_len"] * s

    fx, fy = cx - fw / 2, cy - fl / 2
    kx, ky = cx - car_w / 2, cy - car_l / 2

    b = []
    header(b, "TAMPANG ATAS — RANGKA MODULAR",
           "skala tampilan 0,50 · satuan mm · semua ukuran ESTIMASI")

    # bodi mobil (konteks, tidak diubah)
    b.append(rect(kx, ky, car_w, car_l, "none", MUT, 1.4, "9 6", rx=18))
    b.append(text(kx + 10, ky + 22, "BODI MOBIL (tidak diubah)", 12, MUT))

    # rangka
    b.append(rect(fx, fy, fw, fl, "#ffffff", INK, 2.6, rx=3))

    t = P["tube"] * s
    b.append(rect(fx, fy, t, fl, "#e5e7eb", INK, 1.2))
    b.append(rect(fx + fw - t, fy, t, fl, "#e5e7eb", INK, 1.2))
    for k in (0, 1 / 3, 2 / 3, 1):
        y = fy + fl * k
        b.append(rect(fx, y - t / 2, fw, t, "#f3f4f6", INK, 1))

    # base tower (belakang)
    bw = (P["gap"] + 150) * s
    bh = 130 * s
    b.append(rect(cx - bw / 2, fy + 18 * s, bw, bh, "#dcfce7", GRN, 1.6, rx=4))
    b.append(text(cx, fy + 18 * s + bh / 2 + 5, "BASE TOWER", 12, GRN, "middle", "bold"))

    # tangki
    tw, th = P["tank_l"] * s, P["tank_w"] * s
    tx = cx - tw / 2
    ty = fy + fl * 0.46
    b.append(rect(tx, ty, tw, th, "#dbeafe", ACC, 1.6, rx=4))
    b.append(text(cx, ty + th / 2 + 5, "TANGKI 5 L", 13, ACC, "middle", "bold"))

    # pompa
    pr = P["pump_d"] * s / 2
    px, py = fx + 30 * s + pr, fy + fl - 30 * s - pr
    b.append(circle(px, py, pr, "#fef3c7", ORG, 1.6))
    b.append(text(px, py + 4, "PUMP", 10.5, ORG, "middle", "bold"))

    # titik baut
    for bx in (fx + 14, fx + fw - 14):
        for by in (fy + 14, fy + fl - 14):
            b.append(circle(bx, by, 3.6, DIM))

    # dimensi
    b.append(dim_h(fx, fx + fw, fy + fl + 34, "420"))
    b.append(dim_v(fx - 32, fy, fy + fl, "520"))

    panel(b, 660, 150, 480, 300, "KETERANGAN",
          ["Rangka hollow aluminium 20 × 20 mm",
           "Tangki 5 L diletakkan serendah mungkin",
           "Pompa + filter di sudut belakang",
           "Base tower di ujung belakang",
           "4 titik baut M6 ke chassis logam",
           "Plat distribusi beban di bawah mur"],
          "Bodi plastik tidak menahan beban modul.")

    title_block(b, W, H, "GAMBAR TEKNIK — RANGKA", "tampang atas")
    save("frame_top.svg", svg(W, H, b))


# ============================================================
# 2. TAMPANG SAMPING
# ============================================================
def frame_side():
    W, H = 1200, 850
    s = 0.30
    ground = 720
    x0 = 150

    def Y(z):
        return ground - z * s

    car_len = P["car_len"] * s
    cz = P["chassis_z"]
    frame_top_z = cz + P["tube"] + P["plate"]
    tower_top_z = frame_top_z + P["tower_h"]
    travel_top_z = tower_top_z - 40
    travel_bot_z = travel_top_z - P["travel"]

    b = []
    header(b, "TAMPANG SAMPING — TINGGI & LANGKAH",
           "skala 0,30 · satuan mm · semua ukuran ESTIMASI")

    # tanah
    b.append(line(x0 - 40, ground, x0 + car_len + 40, ground, MUT, 1.4, "8 5"))
    b.append(text(x0 + car_len + 40, ground + 20, "tanah", 11.5, MUT, "end"))

    # chassis
    b.append(rect(x0, Y(cz), car_len, cz * s, "none", MUT, 1.4, "8 5", rx=8))
    b.append(text(x0 + 12, ground - 12, "chassis mobil (ESTIMASI)", 11.5, MUT))

    # rangka
    frame_x = x0 + 60
    b.append(rect(frame_x, Y(frame_top_z), P["frame_len"] * s, P["tube"] * s,
                  "#e5e7eb", INK, 1.4))

    # tangki
    tw = P["tank_l"] * s
    th = P["tank_h"] * s
    tx = frame_x + 20
    ty = Y(frame_top_z) - th
    b.append(rect(tx, ty, tw, th, "#dbeafe", ACC, 1.6, rx=4))
    b.append(text(tx + tw / 2, ty + th / 2 + 4, "5 L", 12, ACC, "middle", "bold"))

    # tower
    tower_x = frame_x + P["frame_len"] * s - 60
    tw2 = 34
    b.append(rect(tower_x, Y(tower_top_z), tw2, P["tower_h"] * s, "#dcfce7", GRN, 1.6))

    # carriage + nozzle (atas dan bawah)
    for z, lab in ((travel_top_z, "nozzle atas"), (travel_bot_z, "nozzle bawah")):
        y = Y(z)
        b.append(rect(tower_x - 46, y - 12, 46, 24, "#dbeafe", ACC, 1.2, rx=3))
        b.append(line(tower_x - 46, y, tower_x - 78, y, INK, 2.2))
        b.append(circle(tower_x - 82, y, 5, "#fca5a5", INK, 1))
        b.append(text(tower_x - 90, y - 8, lab, 10.5, ACC, "end"))

    # dimensi
    b.append(dim_v(x0 - 30, ground, Y(tower_top_z), "1870"))
    b.append(dim_v(tower_x + 70, Y(travel_top_z), Y(travel_bot_z), "1200"))
    b.append(dim_h(frame_x, frame_x + P["frame_len"] * s, Y(frame_top_z) + 34, "520"))

    panel(b, 660, 150, 480, 300, "KETERANGAN",
          ["Tinggi total ± 1870 mm dari tanah",
           "Langkah nozzle 1200 mm",
           "Tower 1600 mm, diturunkan saat transport",
           "Tangki 5 L di atas chassis",
           "Jalan pelan saat tower naik"],
          "Risiko terguling naik saat tower tinggi.")

    title_block(b, W, H, "GAMBAR TEKNIK — SAMPING", "tinggi total & langkah")
    save("frame_side.svg", svg(W, H, b))


# ============================================================
# 3. MEKANISME — 1 STEPPER, BELT, 2 CARRIAGE BERLAWANAN
# ============================================================
def mechanism():
    W, H = 1100, 900
    cx = 400
    top_y, bot_y = 150, 690
    rail_gap = 130
    rail_w = 22

    b = []
    header(b, "MEKANISME — 1 STEPPER, BELT, 2 CARRIAGE",
           "skema, tidak berskala · kiri naik saat kanan turun · ESTIMASI")

    # rail kiri & kanan
    for rx in (cx - rail_gap / 2, cx + rail_gap / 2):
        b.append(rect(rx - rail_w / 2, top_y, rail_w, bot_y - top_y, "#e5e7eb", INK, 1.4, rx=4))

    # belt loop
    bx1, bx2 = cx - 26, cx + 26
    b.append(line(bx1, top_y + 26, bx1, bot_y - 26, BROWN, 3))
    b.append(line(bx2, top_y + 26, bx2, bot_y - 26, BROWN, 3))
    b.append(circle(cx, top_y + 26, 26, "#fff7ed", BROWN, 2.4))
    b.append(circle(cx, bot_y - 26, 26, "#fff7ed", BROWN, 2.4))
    b.append(text(cx + 34, top_y + 30, "pulley atas", 11, BROWN))
    b.append(text(cx + 34, bot_y - 20, "pulley bawah", 11, BROWN))

    # carriage kiri (atas) dan kanan (bawah)
    cw, ch = 74, 34
    left_y = top_y + 140
    right_y = bot_y - 140
    b.append(rect(bx1 - cw / 2, left_y - ch / 2, cw, ch, "#dbeafe", ACC, 1.8, rx=4))
    b.append(text(bx1, left_y + 4, "KIRI", 11, ACC, "middle", "bold"))
    b.append(rect(bx2 - cw / 2, right_y - ch / 2, cw, ch, "#dbeafe", ACC, 1.8, rx=4))
    b.append(text(bx2, right_y + 4, "KANAN", 11, ACC, "middle", "bold"))

    # nozzle
    for px, py, ang in ((bx1 - cw / 2, left_y, 180), (bx2 + cw / 2, right_y, 0)):
        b.append(line(px, py, px + (-58 if ang == 180 else 58), py, INK, 2.2))
        b.append(circle(px + (-62 if ang == 180 else 62), py, 5, "#fca5a5", INK, 1))

    # arah gerak
    b.append(line(bx1 - cw / 2 - 92, left_y + 26, bx1 - cw / 2 - 92, left_y - 26, GRN, 2))
    b.append(arrow_head(bx1 - cw / 2 - 92, left_y - 30, -90, GRN, 9))
    b.append(line(bx2 + cw / 2 + 92, right_y - 26, bx2 + cw / 2 + 92, right_y + 26, GRN, 2))
    b.append(arrow_head(bx2 + cw / 2 + 92, right_y + 30, 90, GRN, 9))
    b.append(text(bx1 - cw / 2 - 100, left_y + 46, "naik", 10.5, GRN, "middle"))
    b.append(text(bx2 + cw / 2 + 100, right_y - 38, "turun", 10.5, GRN, "middle"))

    # stepper di bawah
    b.append(rect(cx - 36, bot_y + 8, 72, 46, "#fef3c7", ORG, 1.6, rx=3))
    b.append(text(cx, bot_y + 36, "STEPPER", 10.5, ORG, "middle", "bold"))

    # limit switch
    for ly, lab in ((top_y - 6, "limit atas"), (bot_y + 6, "limit bawah")):
        b.append(rect(cx + rail_gap / 2 + 16, ly - 6, 16, 12, "#fecaca", DIM, 1.2))
        b.append(text(cx + rail_gap / 2 + 38, ly + 4, lab, 10.5, DIM))

    # dimensi
    b.append(dim_v(cx - rail_gap / 2 - 60, top_y, bot_y, "1200 mm"))
    b.append(text(cx, bot_y + 78, "jarak pilar ± 90 mm", 10.5, MUT, "middle"))

    panel(b, 660, 130, 400, 420, "CARA KERJA",
          ["1 stepper di tengah memutar pulley",
           "Belt menghubungkan kedua carriage",
           "Kiri naik → kanan turun (berlawanan)",
           "Kedua carriage dibuat sama berat",
           "Limit switch atas & bawah = pengaman",
           "Pakai belt GT2, jangan V-belt (selip)",
           "Kalibrasi durasi dari halaman web"],
          "Belt selip → kalibrasi ulang durasi.")

    title_block(b, W, H, "GAMBAR TEKNIK — MEKANISME", "belt + 2 carriage berlawanan arah")
    save("mechanism.svg", svg(W, H, b))


# ============================================================
# 4. EXPLODED VIEW
# ============================================================
def exploded():
    W, H = 1100, 850
    b = []
    header(b, "EXPLODED VIEW — URUTAN PERAKITAN",
           "konsep 2D, bukan gambar teknik final")

    items = [
        ("1", "Rangka utama", "hollow + plat dudukan", "#e5e7eb"),
        ("2", "Tower 2 pilar", "rail + belt + carriage", "#dcfce7"),
        ("3", "Carriage + nozzle", "2 buah, berlawanan arah", "#dbeafe"),
        ("4", "Tangki 5 L", "di atas plat rangka", "#bfdbfe"),
        ("5", "Pompa + filter", "di sudut belakang", "#fef3c7"),
        ("6", "Box elektronik", "ESP32, driver, relay, fuse", "#f3e8ff"),
    ]

    x0, y0 = 120, 130
    bw, bh = 360, 66
    for i, (no, name, sub, col) in enumerate(items):
        x = x0 + i * 42
        y = y0 + i * 98
        b.append(rect(x, y, bw, bh, col, INK, 1.6, rx=6))
        b.append(circle(x + 26, y + bh / 2, 15, "#ffffff", INK, 1.2))
        b.append(text(x + 26, y + bh / 2 + 5, no, 14, INK, "middle", "bold"))
        b.append(text(x + 52, y + 28, name, 15, INK, "start", "bold"))
        b.append(text(x + 52, y + 48, sub, 11.5, MUT))
        if i < len(items) - 1:
            b.append(line(x + bw / 2, y + bh, x + bw / 2 + 42, y + bh + 32,
                          MUT, 1.2, "6 4"))

    panel(b, 610, 130, 440, 250, "URUTAN PASANG",
          ["1. Rangka ke chassis logam (4 baut M6)",
           "2. Tower + rail + belt",
           "3. Carriage + nozzle",
           "4. Tangki + selang",
           "5. Pompa, filter, regulator",
           "6. Box elektronik + wiring"],
          "Cek limit switch sebelum nyalakan motor.")

    title_block(b, W, H, "EXPLODED VIEW", "urutan perakitan modul")
    save("exploded.svg", svg(W, H, b))


if __name__ == "__main__":
    frame_top()
    frame_side()
    mechanism()
    exploded()
    print("Selesai.")
