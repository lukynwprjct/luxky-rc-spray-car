#!/usr/bin/env python3
"""
Generator gambar teknik SVG — LUXKY RC Spray Car.
Tanpa dependency. Jalankan: python3 generate_svg.py

SEMUA UKURAN = ESTIMASI. Ganti PARAM di bawah setelah mobil diukur.
"""
import os

OUT = os.path.dirname(os.path.abspath(__file__))

# ---------------- PARAMETER (ESTIMASI) ----------------
P = dict(
    car_len=1150, car_w=680, chassis_z=250,
    frame_w=420, frame_len=520, tube=20, plate=3,
    tower_h=1600, travel=1200, gap=90, pillar=40,
    tank_l=200, tank_w=150, tank_h=200, tank_y=90,
    pump_d=90, carriage_w=110, carriage_d=70, carriage_h=45,
)

FONT = "font-family='monospace' font-size='16'"
INK = "#111827"
DIM = "#dc2626"
MUT = "#6b7280"
ACC = "#2563eb"


def esc(s):
    return str(s).replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def text(x, y, s, size=16, fill=INK, anchor="start", weight="normal"):
    return (f"<text x='{x}' y='{y}' font-family='monospace' font-size='{size}' "
            f"fill='{fill}' text-anchor='{anchor}' font-weight='{weight}'>{esc(s)}</text>")


def rect(x, y, w, h, fill="none", stroke=INK, sw=2, dash=None, op=1):
    d = f" stroke-dasharray='{dash}'" if dash else ""
    return (f"<rect x='{x}' y='{y}' width='{w}' height='{h}' fill='{fill}' "
            f"stroke='{stroke}' stroke-width='{sw}' opacity='{op}'{d}/>")


def line(x1, y1, x2, y2, stroke=INK, sw=2, dash=None):
    d = f" stroke-dasharray='{dash}'" if dash else ""
    return (f"<line x1='{x1}' y1='{y1}' x2='{x2}' y2='{y2}' stroke='{stroke}' "
            f"stroke-width='{sw}'{d}/>")


def circle(cx, cy, r, fill="none", stroke=INK, sw=2):
    return (f"<circle cx='{cx}' cy='{cy}' r='{r}' fill='{fill}' "
            f"stroke='{stroke}' stroke-width='{sw}'/>")


def arrow(x, y, ang):
    # panah kecil, ang derajat
    import math
    a = math.radians(ang)
    L = 9
    x1 = x - L * math.cos(a - 0.35)
    y1 = y - L * math.sin(a - 0.35)
    x2 = x - L * math.cos(a + 0.35)
    y2 = y - L * math.sin(a + 0.35)
    return f"<polygon points='{x},{y} {x1},{y1} {x2},{y2}' fill='{DIM}'/>"


def dim_h(x1, x2, y, label, off=0):
    """dimensi horizontal di atas objek"""
    return (line(x1, y, x2, y, DIM, 1.2) + arrow(x1, y, 180) + arrow(x2, y, 0) +
            line(x1, y - 6, x1, y + 6, DIM, 1) + line(x2, y - 6, x2, y + 6, DIM, 1) +
            text((x1 + x2) / 2, y - 8 + off, label, 15, DIM, "middle"))


def dim_v(x, y1, y2, label, side=1):
    """dimensi vertikal, label diputar"""
    mid = (y1 + y2) / 2
    return (line(x, y1, x, y2, DIM, 1.2) + arrow(x, y1, 90) + arrow(x, y2, -90) +
            line(x - 6, y1, x + 6, y1, DIM, 1) + line(x - 6, y2, x + 6, y2, DIM, 1) +
            f"<text x='{x - 8}' y='{mid}' font-family='monospace' font-size='15' "
            f"fill='{DIM}' text-anchor='middle' "
            f"transform='rotate(-90 {x - 8} {mid})'>{esc(label)}</text>")


def title_block(w, h, title, sub=""):
    return (rect(20, h - 90, w - 40, 70, "none", INK, 2) +
            text(35, h - 60, title, 20, INK, "start", "bold") +
            text(35, h - 36, sub, 14, MUT) +
            text(w - 35, h - 36, "LUXKY RC SPRAY CAR", 14, MUT, "end"))


def svg(w, h, body):
    return (f"<svg xmlns='http://www.w3.org/2000/svg' width='{w}' height='{h}' "
            f"viewBox='0 0 {w} {h}'>"
            f"<rect width='{w}' height='{h}' fill='#ffffff'/>"
            + body + "</svg>")


def save(name, content):
    path = os.path.join(OUT, name)
    with open(path, "w", encoding="utf-8") as f:
        f.write(content)
    print("OK", path)


# ============================================================
# 1. TAMPANG ATAS RANGKA
# ============================================================
def frame_top():
    W, H = 1000, 760
    ox, oy = 120, 110          # origin gambar
    fw, fl = P["frame_w"], P["frame_len"]
    s = 0.75                   # skala tampilan

    b = []
    b.append(text(40, 50, "TAMPANG ATAS — RANGKA MODULAR", 24, INK, "start", "bold"))
    b.append(text(40, 78, "skala tampilan 0.75 · satuan mm · ESTIMASI", 14, MUT))

    # body mobil (garis putus)
    cw, cl = P["car_w"] * s, P["car_len"] * s
    b.append(rect(ox + fw * s / 2 - cw / 2, oy + fl * s / 2 - cl / 2, cw, cl,
                  "none", MUT, 1.5, "10 6"))
    b.append(text(ox + fw * s / 2 - cw / 2 + 8, oy + fl * s / 2 - cl / 2 + 20,
                  "BODI MOBIL (tidak diubah)", 13, MUT))

    # rangka
    b.append(rect(ox, oy, fw * s, fl * s, "none", INK, 3))
    # rail kiri kanan
    t = P["tube"] * s
    b.append(rect(ox, oy, t, fl * s, "#e5e7eb", INK, 1.5))
    b.append(rect(ox + fw * s - t, oy, t, fl * s, "#e5e7eb", INK, 1.5))
    # cross member
    for fy in [0, 1 / 3, 2 / 3, 1]:
        y = oy + fl * s * fy
        b.append(rect(ox, y - t / 2, fw * s, t, "#f3f4f6", INK, 1))

    # tangki
    tx = ox + (fw / 2 - P["tank_l"] / 2) * s
    ty = oy + (fl / 2 + P["tank_y"] - P["tank_w"] / 2) * s
    b.append(rect(tx, ty, P["tank_l"] * s, P["tank_w"] * s, "#dbeafe", ACC, 2))
    b.append(text(tx + P["tank_l"] * s / 2, ty + P["tank_w"] * s / 2,
                  "TANGKI 5L", 14, ACC, "middle"))

    # pompa
    px = ox + (fw - 90 - P["pump_d"] / 2) * s
    py = oy + (P["pump_d"] / 2 + 30) * s
    b.append(circle(px, py, P["pump_d"] * s / 2, "#fef3c7", "#d97706", 2))
    b.append(text(px, py + 5, "PUMP", 13, "#d97706", "middle"))

    # base tower (belakang)
    bw = (P["gap"] + 140) * s
    b.append(rect(ox + fw * s / 2 - bw / 2, oy + 20 * s, bw, 140 * s,
                  "#dcfce7", "#16a34a", 2))
    b.append(text(ox + fw * s / 2, oy + 100 * s, "TOWER", 13, "#16a34a", "middle"))

    # titik baut
    for fx in [0, fw]:
        for fy in [60, fl - 60]:
            b.append(circle(ox + fx * s, oy + fy * s, 4, DIM))

    # dimensi
    b.append(dim_h(ox, ox + fw * s, oy - 30, f"{fw}"))
    b.append(dim_v(ox - 30, oy, oy + fl * s, f"{fl}"))
    b.append(dim_h(ox, ox + fw * s, oy + fl * s + 50, f"lebar rangka {fw}"))
    b.append(text(40, H - 120, "4 titik baut M6 ke chassis (plat distribusi).", 14, MUT))
    b.append(title_block(W, H, "GAMBAR TEKNIK — RANGKA", "tampang atas"))
    save("frame_top.svg", svg(W, H, "".join(b)))


# ============================================================
# 2. TAMPANG SAMPING
# ============================================================
def frame_side():
    W, H = 1100, 900
    ox, oy = 130, 720          # origin di tanah, y ke atas (kita balik)
    s = 0.42

    def Y(z):
        return oy - z * s

    b = []
    b.append(text(40, 45, "TAMPANG SAMPING — TINGGI & LANGKAH", 24, INK, "start", "bold"))
    b.append(text(40, 72, "skala 0.42 · satuan mm · ESTIMASI", 14, MUT))

    # tanah
    b.append(line(ox - 30, oy, ox + 760, oy, MUT, 1.5, "8 5"))
    b.append(text(ox + 760, oy + 22, "tanah", 13, MUT, "end"))

    # chassis
    cz = P["chassis_z"]
    b.append(rect(ox, Y(cz), P["car_len"] * s, cz * s, "none", MUT, 1.5, "8 5"))
    b.append(text(ox + 8, Y(cz) - 8, "chassis mobil (ESTIMASI)", 13, MUT))

    # rangka
    b.append(rect(ox + 120, Y(cz + P["tube"]), P["frame_len"] * s, P["tube"] * s,
                  "#e5e7eb", INK, 2))

    # tangki
    tz = cz + P["tube"] + P["plate"]
    b.append(rect(ox + 120 + (P["frame_len"] - P["tank_l"]) / 2 * s, Y(tz + P["tank_h"]),
                  P["tank_l"] * s, P["tank_h"] * s, "#dbeafe", ACC, 2))
    b.append(text(ox + 120 + P["frame_len"] / 2 * s, Y(tz + P["tank_h"] / 2),
                  "5L", 14, ACC, "middle"))

    # tower
    tx = ox + 120 + (P["frame_len"] / 2 - 70) * s
    top = cz + P["tube"] + P["plate"] + P["tower_h"]
    b.append(rect(tx, Y(top), 40 * s, P["tower_h"] * s, "#dcfce7", "#16a34a", 2))

    # carriage range
    c0 = top - P["travel"]
    b.append(rect(tx - 60 * s, Y(top), 60 * s, P["travel"] * s, "none", ACC, 1.2, "6 5"))
    b.append(text(tx - 66 * s, Y(top) + 4, "langkah", 12, ACC, "end"))
    b.append(text(tx - 66 * s, Y(c0) + 4, f"{P['travel']}", 12, ACC, "end"))

    # nozzle di atas & bawah
    for z in [top - 20, c0 + 20]:
        b.append(line(tx - 8, Y(z), tx - 70, Y(z), INK, 3))
        b.append(circle(tx - 74, Y(z), 6, "#fca5a5", INK, 1))

    # dimensi
    b.append(dim_v(ox + 40, Y(cz), Y(top), f"total {P['chassis_z'] + P['tower_h']}"))
    b.append(dim_v(ox + 90, Y(top), Y(c0), f"travel {P['travel']}"))
    b.append(dim_h(ox + 120, ox + 120 + P["frame_len"] * s,
                   Y(cz + P["tube"]) + 40, f"rangka {P['frame_len']}"))

    b.append(text(40, H - 120,
                  "Tower 1.6 m: turunkan saat transportasi. Jalan pelan saat menyemprot.",
                  14, MUT))
    b.append(title_block(W, H, "GAMBAR TEKNIK — SAMPING", "tinggi total & langkah"))
    save("frame_side.svg", svg(W, H, "".join(b)))


# ============================================================
# 3. DETAIL TOWER 2 PILAR
# ============================================================
def tower_detail():
    W, H = 900, 1000
    ox, oy = 450, 880
    s = 0.48

    def Y(z):
        return oy - z * s

    b = []
    b.append(text(40, 45, "DETAIL MEKANISME — 2 PILAR + RANTAI", 24, INK, "start", "bold"))
    b.append(text(40, 72, "Pilar 2 tetap · Pilar 1 bergerak · skala 0.48 · ESTIMASI", 14, MUT))

    gap = P["gap"]
    x1 = ox - gap / 2 * s     # pilar bergerak
    x2 = ox + gap / 2 * s     # pilar tetap
    pw = P["pillar"] * s
    top = P["tower_h"]

    # pilar tetap
    b.append(rect(x2 - pw / 2, Y(top), pw, top * s, "#e5e7eb", INK, 2))
    b.append(text(x2, Y(top) - 10, "PILAR 2 (tetap)", 13, INK, "middle", "bold"))

    # pilar bergerak
    z0, z1 = top / 2 - P["travel"] / 2, top / 2 + P["travel"] / 2
    b.append(rect(x1 - pw / 2, Y(z1), pw, (z1 - z0) * s, "#dcfce7", "#16a34a", 2))
    b.append(text(x1, Y(z1) - 10, "PILAR 1 (gerak)", 13, "#16a34a", "middle", "bold"))

    # rantai
    for dx in [-14, 14]:
        b.append(line(x2 + dx, Y(40), x2 + dx, Y(top - 40), "#b45309", 3))
    # sprocket
    b.append(circle(x2, Y(40), 22 * s, "none", "#b45309", 2))
    b.append(circle(x2, Y(top - 40), 22 * s, "none", "#b45309", 2))
    b.append(text(x2 + 30, Y(40) + 5, "sprocket bawah", 12, "#b45309"))
    b.append(text(x2 + 30, Y(top - 40) + 5, "sprocket atas", 12, "#b45309"))

    # stepper
    b.append(rect(x2 - 30 * s, Y(10), 60 * s, 45 * s, "#fef3c7", "#d97706", 2))
    b.append(text(x2, Y(10) + 18, "NEMA23", 12, "#d97706", "middle"))

    # carriage
    cw, ch = P["carriage_w"] * s, P["carriage_h"] * s
    b.append(rect(x1 - cw / 2, Y(top / 2 + ch / 2 / s), cw, ch, "#dbeafe", ACC, 2))
    b.append(text(x1, Y(top / 2) + 5, "carriage", 12, ACC, "middle"))

    # nozzle
    b.append(line(x1 - cw / 2, Y(top / 2), x1 - cw / 2 - 50, Y(top / 2), INK, 3))
    b.append(circle(x1 - cw / 2 - 54, Y(top / 2), 6, "#fca5a5", INK, 1))
    b.append(text(x1 - cw / 2 - 60, Y(top / 2) - 10, "nozzle", 12, INK, "end"))

    # limit switch
    for z, lab in [(top - 30, "limit atas"), (30, "limit bawah")]:
        b.append(rect(x2 + pw / 2 + 4, Y(z) - 6, 16, 12, "#fecaca", DIM, 1.5))
        b.append(text(x2 + pw / 2 + 26, Y(z) + 4, lab, 12, DIM))

    # guide
    b.append(line(x1 + pw / 2 + 6, Y(top), x1 + pw / 2 + 6, Y(0), ACC, 1.2, "5 4"))
    b.append(text(x1 + pw / 2 + 12, Y(top) + 14, "linear guide", 12, ACC))

    # dimensi
    b.append(dim_v(ox - 190, Y(0), Y(top), f"tower {P['tower_h']}"))
    b.append(dim_v(ox - 140, Y(z1), Y(z0), f"travel {P['travel']}"))
    b.append(dim_h(x1 - pw / 2, x2 + pw / 2, Y(0) + 40, f"gap {P['gap']}"))

    b.append(text(40, H - 120,
                  "Anti-jatuh: ratchet/pin pengunci + rem motor. Rantai tidak menahan beban samping.",
                  13, MUT))
    b.append(title_block(W, H, "GAMBAR TEKNIK — TOWER", "detail 2 pilar"))
    save("tower_detail.svg", svg(W, H, "".join(b)))


# ============================================================
# 4. EXPLODED VIEW (konsep 2D)
# ============================================================
def exploded():
    W, H = 1100, 900
    b = []
    b.append(text(40, 45, "EXPLODED VIEW — KONSEP", 24, INK, "start", "bold"))
    b.append(text(40, 72, "urutan perakitan · bukan gambar teknik final", 14, MUT))

    items = [
        ("1. Rangka utama", 0, "#e5e7eb"),
        ("2. Tower 2 pilar", 1, "#dcfce7"),
        ("3. Carriage + nozzle", 2, "#dbeafe"),
        ("4. Tangki 5L", 3, "#bfdbfe"),
        ("5. Pompa + filter", 4, "#fef3c7"),
        ("6. Box elektronik", 5, "#f3e8ff"),
    ]
    y = 140
    for label, i, col in items:
        off = i * 90
        b.append(rect(220 + off, y + i * 95, 300, 60, col, INK, 2))
        b.append(text(220 + off + 150, y + i * 95 + 36, label, 16, INK, "middle"))
        b.append(line(540 + off, y + i * 95 + 30, 600 + off, y + i * 95 + 30,
                      MUT, 1.2, "6 4"))
        b.append(text(610 + off, y + i * 95 + 34, f"komponen {i+1}", 13, MUT))

    b.append(text(40, H - 120,
                  "Urutan: rangka → tower → carriage → tangki → pompa → elektronik.",
                  14, MUT))
    b.append(title_block(W, H, "EXPLODED VIEW", "konsep perakitan"))
    save("exploded.svg", svg(W, H, "".join(b)))


if __name__ == "__main__":
    frame_top()
    frame_side()
    tower_detail()
    exploded()
    print("Selesai.")
