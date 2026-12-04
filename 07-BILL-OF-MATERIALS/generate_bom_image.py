#!/usr/bin/env python3
"""
generate_bom_image.py
Bikin lembar katalog komponen (PNG) dari bom.csv.
Ikon digambar manual (bukan foto), jadi tidak butuh internet.

Pakai:  python3 generate_bom_image.py
Hasil:  bom-komponen.png
"""

import csv, math, os
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
CSV_PATH = os.path.join(HERE, "bom.csv")
OUT_PATH = os.path.join(HERE, "bom-komponen.png")

FONT_DIR = "/data/data/com.termux/files/usr/share/fonts/TTF"
F_REG = os.path.join(FONT_DIR, "DejaVuSans.ttf")
F_BOLD = os.path.join(FONT_DIR, "DejaVuSans-Bold.ttf")

S = 2                      # supersample
W = 1400
COLS = 4
MARGIN = 44
GAP = 18
CARD_W = (W - 2 * MARGIN - (COLS - 1) * GAP) // COLS
CARD_H = 208
HEADER_H = 196
FOOTER_H = 78

BG = (238, 242, 246)
CARD = (255, 255, 255)
INK = (15, 23, 42)
MUTED = (100, 116, 139)
LINE = (226, 232, 240)
ACCENT = (22, 163, 74)
ACCENT2 = (37, 99, 235)
AMBER = (217, 119, 6)

CAT_COLOR = {
    "kontrol": (37, 99, 235),
    "mekanik": (100, 116, 139),
    "cair": (6, 148, 162),
    "daya": (217, 119, 6),
    "sensor": (22, 163, 74),
}

# nomor BOM -> (kategori, ikon)
META = {
    1:  ("kontrol", "esp32"),
    2:  ("kontrol", "driver"),
    3:  ("mekanik", "motor"),
    4:  ("mekanik", "sprocket"),
    5:  ("mekanik", "sprocket2"),
    6:  ("mekanik", "chain"),
    7:  ("mekanik", "rail"),
    8:  ("mekanik", "tube"),
    9:  ("mekanik", "plate"),
    10: ("cair",    "tank"),
    11: ("cair",    "pump"),
    12: ("cair",    "filter"),
    13: ("cair",    "gauge"),
    14: ("cair",    "valve"),
    15: ("cair",    "nozzle"),
    16: ("kontrol", "limit"),
    17: ("sensor",  "ultrasonic"),
    18: ("daya",    "battery"),
    19: ("daya",    "buck"),
    20: ("daya",    "relay"),
    21: ("daya",    "relay"),
    22: ("daya",    "fuse"),
    23: ("daya",    "estop"),
    24: ("daya",    "terminal"),
    25: ("daya",    "cable"),
    26: ("cair",    "hose"),
    27: ("mekanik", "bracket"),
    28: ("mekanik", "bearing"),
    29: ("sensor",  "float"),
    30: ("sensor",  "led"),
    31: ("sensor",  "resistor"),
    32: ("sensor",  "buzzer"),
}

CAT_LABEL = {
    "kontrol": "KONTROL",
    "mekanik": "MEKANIK",
    "cair": "CAIRAN",
    "daya": "DAYA",
    "sensor": "SENSOR",
}


def font(size, bold=False):
    return ImageFont.truetype(F_BOLD if bold else F_REG, size * S)


def rupiah(v):
    return "{:,}".format(v).replace(",", ".")


def wrap(d, text, f, maxw):
    words, lines, cur = text.split(), [], ""
    for w in words:
        t = (cur + " " + w).strip()
        if d.textlength(t, font=f) <= maxw:
            cur = t
        else:
            if cur:
                lines.append(cur)
            cur = w
    if cur:
        lines.append(cur)
    return lines


# ---------------- ikon ----------------
def icon(d, kind, x, y, w, h, col):
    """Gambar ikon sederhana dalam kotak (x,y,w,h)."""
    cx, cy = x + w / 2, y + h / 2
    lw = max(2, int(2.2 * S))

    def rr(a, b, c, dd, r=6, fill=None, outline=col):
        d.rounded_rectangle([a, b, c, dd], radius=r, fill=fill, outline=outline, width=lw)

    if kind == "esp32":
        rr(x + w * .12, y + h * .18, x + w * .88, y + h * .82, 6, (30, 58, 138))
        for i in range(6):
            px = x + w * .18 + i * w * .12
            d.rectangle([px, y + h * .10, px + w * .05, y + h * .18], fill=(212, 175, 55))
            d.rectangle([px, y + h * .82, px + w * .05, y + h * .90], fill=(212, 175, 55))
        rr(x + w * .34, y + h * .34, x + w * .66, y + h * .62, 3, (120, 130, 145))
    elif kind == "driver":
        rr(x + w * .16, y + h * .24, x + w * .84, y + h * .76, 5, (200, 205, 212))
        for i in range(5):
            yy = y + h * .30 + i * h * .09
            d.line([x + w * .22, yy, x + w * .78, yy], fill=(150, 158, 170), width=lw)
        for i in range(3):
            d.ellipse([x + w * (.30 + i * .18), y + h * .62, x + w * (.38 + i * .18), y + h * .70], fill=(90, 98, 110))
    elif kind == "motor":
        rr(x + w * .18, y + h * .18, x + w * .82, y + h * .82, 4, (70, 78, 90))
        d.ellipse([x + w * .34, y + h * .34, x + w * .66, y + h * .66], outline=(190, 196, 205), width=lw)
        d.ellipse([x + w * .46, y + h * .46, x + w * .54, y + h * .54], fill=(190, 196, 205))
        d.line([cx, y + h * .10, cx, y + h * .18], fill=col, width=lw * 2)
    elif kind == "sprocket":
        r = min(w, h) * .34
        pts = []
        for i in range(24):
            a = math.pi * 2 * i / 24
            rad = r * (1.14 if i % 2 == 0 else .96)
            pts.append((cx + rad * math.cos(a), cy + rad * math.sin(a)))
        d.polygon(pts, fill=(170, 176, 186), outline=col)
        d.ellipse([cx - r * .34, cy - r * .34, cx + r * .34, cy + r * .34], fill=BG, outline=col, width=lw)
    elif kind == "sprocket2":
        for k in (0, 1):
            ccx = x + w * (.33 + k * .34)
            r = min(w, h) * .22
            pts = []
            for i in range(20):
                a = math.pi * 2 * i / 20
                rad = r * (1.14 if i % 2 == 0 else .96)
                pts.append((ccx + rad * math.cos(a), cy + rad * math.sin(a)))
            d.polygon(pts, fill=(170, 176, 186), outline=col)
            d.ellipse([ccx - r * .32, cy - r * .32, ccx + r * .32, cy + r * .32], fill=BG, outline=col, width=lw)
    elif kind == "chain":
        n = 6
        for i in range(n):
            px = x + w * .14 + i * (w * .72 / (n - 1))
            d.ellipse([px - w * .045, cy - h * .16, px + w * .045, cy + h * .16], outline=col, width=lw)
    elif kind == "rail":
        rr(x + w * .10, cy - h * .11, x + w * .90, cy + h * .11, 4, (200, 205, 212))
        for i in range(5):
            px = x + w * .18 + i * w * .16
            d.ellipse([px - w * .022, cy - h * .022, px + w * .022, cy + h * .022], fill=col)
    elif kind == "tube":
        rr(x + w * .22, y + h * .26, x + w * .78, y + h * .74, 3, None)
        rr(x + w * .32, y + h * .38, x + w * .68, y + h * .62, 2, (220, 226, 234), col)
    elif kind == "plate":
        d.polygon([(x + w * .14, y + h * .42), (x + w * .58, y + h * .28),
                   (x + w * .86, y + h * .44), (x + w * .42, y + h * .60)], fill=(200, 205, 212), outline=col)
        for k in range(3):
            px = x + w * (.30 + k * .18)
            d.ellipse([px, y + h * .44, px + w * .035, y + h * .49], fill=BG, outline=col)
    elif kind == "tank":
        rr(x + w * .28, y + h * .20, x + w * .72, y + h * .80, 8, (232, 246, 250))
        d.rectangle([x + w * .30, y + h * .48, x + w * .70, y + h * .78], fill=(120, 200, 230))
        d.line([x + w * .28, y + h * .48, x + w * .72, y + h * .48], fill=(40, 140, 180), width=lw)
        d.rectangle([x + w * .44, y + h * .14, x + w * .56, y + h * .20], fill=(180, 186, 196), outline=col)
    elif kind == "pump":
        rr(x + w * .22, y + h * .34, x + w * .66, y + h * .74, 8, (210, 216, 224))
        d.ellipse([x + w * .34, y + h * .44, x + w * .54, y + h * .64], outline=col, width=lw)
        d.line([x + w * .66, cy, x + w * .84, cy], fill=col, width=lw * 2)
        d.line([cx, y + h * .74, cx, y + h * .88], fill=col, width=lw * 2)
    elif kind == "filter":
        rr(x + w * .40, y + h * .20, x + w * .60, y + h * .80, 10, (225, 240, 245))
        for i in range(4):
            yy = y + h * .30 + i * h * .12
            d.line([x + w * .43, yy, x + w * .57, yy], fill=(120, 190, 210), width=lw)
        d.line([x + w * .50, y + h * .10, x + w * .50, y + h * .20], fill=col, width=lw * 2)
        d.line([x + w * .50, y + h * .80, x + w * .50, y + h * .90], fill=col, width=lw * 2)
    elif kind == "gauge":
        d.ellipse([x + w * .24, y + h * .14, x + w * .64, y + h * .54], fill=(250, 250, 250), outline=col, width=lw)
        d.line([cx - w * .06, cy - h * .12, cx + w * .10, cy - h * .24], fill=(200, 30, 30), width=lw * 2)
        d.line([cx - w * .02, y + h * .54, cx - w * .02, y + h * .74], fill=col, width=lw * 2)
        rr(x + w * .28, y + h * .70, x + w * .62, y + h * .86, 4, (200, 205, 212))
    elif kind == "valve":
        rr(x + w * .18, y + h * .40, x + w * .82, y + h * .60, 4, (200, 170, 90))
        d.rectangle([cx - w * .07, y + h * .18, cx + w * .07, y + h * .40], fill=(170, 176, 186), outline=col)
        d.line([cx, y + h * .18, cx, y + h * .10], fill=col, width=lw * 2)
    elif kind == "nozzle":
        d.polygon([(x + w * .34, y + h * .26), (x + w * .66, y + h * .26),
                   (x + w * .58, y + h * .58), (x + w * .42, y + h * .58)], fill=(200, 170, 90), outline=col)
        for i in range(5):
            a = -0.9 + i * 0.45
            d.line([cx, y + h * .60, cx + math.sin(a) * w * .22, y + h * .60 + math.cos(a) * h * .24],
                   fill=(70, 160, 200), width=lw)
    elif kind == "limit":
        rr(x + w * .22, y + h * .44, x + w * .70, y + h * .72, 4, (60, 66, 78))
        d.line([x + w * .70, y + h * .56, x + w * .84, y + h * .40], fill=(200, 205, 212), width=lw * 2)
        d.ellipse([x + w * .82, y + h * .34, x + w * .88, y + h * .42], fill=(200, 30, 30))
    elif kind == "ultrasonic":
        rr(x + w * .20, y + h * .34, x + w * .80, y + h * .66, 6, (30, 58, 138))
        for k in (0, 1):
            ccx = x + w * (.36 + k * .28)
            d.ellipse([ccx - w * .09, cy - h * .10, ccx + w * .09, cy + h * .10], fill=(190, 196, 205), outline=col, width=lw)
    elif kind == "battery":
        rr(x + w * .20, y + h * .34, x + w * .80, y + h * .70, 4, (40, 44, 52))
        d.rectangle([x + w * .80, y + h * .44, x + w * .85, y + h * .60], fill=(200, 205, 212))
        d.text((x + w * .28, y + h * .44), "12V", font=font(9, True), fill=(240, 240, 240))
    elif kind == "buck":
        rr(x + w * .22, y + h * .36, x + w * .78, y + h * .64, 3, (16, 120, 80))
        d.ellipse([x + w * .30, y + h * .42, x + w * .46, y + h * .58], fill=(60, 66, 78))
        d.rectangle([x + w * .52, y + h * .44, x + w * .68, y + h * .56], fill=(60, 66, 78))
    elif kind == "relay":
        rr(x + w * .24, y + h * .30, x + w * .76, y + h * .72, 4, (30, 90, 200))
        d.rectangle([x + w * .30, y + h * .38, x + w * .52, y + h * .62], fill=(60, 120, 220), outline=(20, 60, 140))
        d.ellipse([x + w * .58, y + h * .44, x + w * .70, y + h * .56], fill=(240, 200, 40))
    elif kind == "fuse":
        rr(x + w * .26, cy - h * .10, x + w * .74, cy + h * .10, 8, (240, 240, 240))
        d.line([x + w * .34, cy, x + w * .66, cy], fill=(200, 30, 30), width=lw)
        d.rectangle([x + w * .18, cy - h * .12, x + w * .28, cy + h * .12], fill=(200, 205, 212), outline=col)
        d.rectangle([x + w * .72, cy - h * .12, x + w * .82, cy + h * .12], fill=(200, 205, 212), outline=col)
    elif kind == "estop":
        d.ellipse([cx - w * .26, cy - h * .22, cx + w * .26, cy + h * .22], fill=(220, 38, 38), outline=(150, 20, 20), width=lw)
        d.ellipse([cx - w * .18, cy - h * .14, cx + w * .06, cy + h * .02], fill=(255, 120, 120))
        d.rectangle([cx - w * .30, cy + h * .18, cx + w * .30, cy + h * .30], fill=(40, 44, 52))
    elif kind == "terminal":
        for i in range(4):
            px = x + w * .18 + i * w * .16
            d.rectangle([px, y + h * .38, px + w * .13, y + h * .62], fill=(30, 90, 200), outline=col)
            d.ellipse([px + w * .04, y + h * .47, px + w * .09, y + h * .53], fill=(220, 226, 234))
    elif kind == "cable":
        d.arc([x + w * .14, y + h * .28, x + w * .50, y + h * .72], 90, 270, fill=(200, 30, 30), width=lw * 2)
        d.arc([x + w * .50, y + h * .28, x + w * .86, y + h * .72], 270, 90, fill=(200, 30, 30), width=lw * 2)
    elif kind == "hose":
        pts = [(x + w * .14, y + h * .66), (x + w * .34, y + h * .40),
               (x + w * .56, y + h * .66), (x + w * .86, y + h * .38)]
        d.line(pts, fill=(70, 160, 200), width=lw * 3, joint="curve")
    elif kind == "bracket":
        d.line([x + w * .30, y + h * .24, x + w * .30, y + h * .70], fill=(150, 158, 170), width=lw * 4)
        d.line([x + w * .30, y + h * .70, x + w * .74, y + h * .70], fill=(150, 158, 170), width=lw * 4)
        for p in [(x + w * .38, y + h * .34), (x + w * .62, y + h * .62)]:
            d.ellipse([p[0], p[1], p[0] + w * .07, p[1] + h * .08], fill=BG, outline=col, width=lw)
    elif kind == "bearing":
        d.ellipse([cx - w * .22, cy - h * .22, cx + w * .22, cy + h * .22], outline=(150, 158, 170), width=lw * 3)
        d.ellipse([cx - w * .10, cy - h * .10, cx + w * .10, cy + h * .10], fill=BG, outline=col, width=lw)
        for i in range(8):
            a = math.pi * 2 * i / 8
            px, py = cx + math.cos(a) * w * .16, cy + math.sin(a) * h * .16
            d.ellipse([px - w * .022, py - h * .022, px + w * .022, py + h * .022], fill=(180, 186, 196))
    elif kind == "float":
        d.line([cx, y + h * .14, cx, y + h * .84], fill=(150, 158, 170), width=lw * 2)
        d.ellipse([cx - w * .11, cy - h * .06, cx + w * .11, cy + h * .16], fill=(240, 180, 60), outline=col, width=lw)
        d.line([x + w * .20, cy + h * .22, x + w * .80, cy + h * .22], fill=(70, 160, 200), width=lw)
        d.line([cx, y + h * .14, cx + w * .18, y + h * .10], fill=(200, 30, 30), width=lw * 2)
    elif kind == "led":
        for k in (0, 1):
            ccx = x + w * (.34 + k * .32)
            c = (240, 190, 30) if k == 0 else (220, 38, 38)
            d.ellipse([ccx - w * .11, cy - h * .16, ccx + w * .11, cy + h * .10], fill=c, outline=col, width=lw)
            d.rectangle([ccx - w * .11, cy + h * .08, ccx + w * .11, cy + h * .14], fill=(200, 205, 212))
            d.line([ccx - w * .04, cy + h * .14, ccx - w * .04, cy + h * .26], fill=col, width=lw)
            d.line([ccx + w * .04, cy + h * .14, ccx + w * .04, cy + h * .26], fill=col, width=lw)
    elif kind == "resistor":
        rr(x + w * .24, cy - h * .10, x + w * .76, cy + h * .10, 6, (225, 205, 170))
        for i, c in enumerate([(140, 90, 50), (200, 30, 30), (240, 190, 30)]):
            px = x + w * (.34 + i * .10)
            d.rectangle([px, cy - h * .10, px + w * .04, cy + h * .10], fill=c)
        d.line([x + w * .14, cy, x + w * .24, cy], fill=(150, 158, 170), width=lw * 2)
        d.line([x + w * .76, cy, x + w * .86, cy], fill=(150, 158, 170), width=lw * 2)
    elif kind == "buzzer":
        d.ellipse([cx - w * .22, cy - h * .22, cx + w * .22, cy + h * .22], fill=(40, 44, 52), outline=col, width=lw)
        d.ellipse([cx - w * .06, cy - h * .06, cx + w * .06, cy + h * .06], fill=BG)
        for k in (-1, 0, 1):
            d.arc([cx - w * .34, cy - h * .34, cx + w * .34, cy + h * .34],
                  -40 + k * 12, 40 + k * 12, fill=col, width=lw)


def main():
    with open(CSV_PATH, newline="", encoding="utf-8") as f:
        rows = [r for r in csv.DictReader(f) if r.get("no")]
    items = []
    total = 0
    for r in rows:
        no = int(r["no"])
        price = int(r["estimasi_harga"] or 0)
        total += price
        items.append({
            "no": no,
            "nama": r["nama"],
            "jml": r["jumlah"],
            "spek": r["spesifikasi"],
            "harga": price,
        })

    nrows = math.ceil(len(items) / COLS)
    H = HEADER_H + nrows * (CARD_H + GAP) + FOOTER_H

    img = Image.new("RGB", (W * S, H * S), BG)
    d = ImageDraw.Draw(img)

    f_title = font(34, True)
    f_sub = font(15)
    f_total = font(26, True)
    f_name = font(16, True)
    f_spec = font(12)
    f_price = font(15, True)
    f_tag = font(9, True)
    f_no = font(12, True)

    # header
    d.text((MARGIN * S, 40 * S), "DAFTAR KOMPONEN", font=f_title, fill=INK)
    d.text((MARGIN * S, 86 * S), "LUXKY RC Spray Car — modul penyemprot tanaman", font=f_sub, fill=MUTED)
    d.text((MARGIN * S, 116 * S),
           f"{len(items)} item · estimasi, belum dibeli · harga pasar Indonesia",
           font=f_sub, fill=MUTED)

    badge = f"Rp {rupiah(total)}"
    bw = d.textlength(badge, font=f_total) + 40 * S
    d.rounded_rectangle([(W - MARGIN) * S - bw, 48 * S, (W - MARGIN) * S, 96 * S],
                        radius=10 * S, fill=(220, 252, 231), outline=(134, 239, 172), width=2 * S)
    d.text(((W - MARGIN) * S - bw + 20 * S, 62 * S), badge, font=f_total, fill=(21, 128, 61))

    d.line([MARGIN * S, 162 * S, (W - MARGIN) * S, 162 * S], fill=LINE, width=2 * S)

    # kartu
    for i, it in enumerate(items):
        col = i % COLS
        row = i // COLS
        x = MARGIN + col * (CARD_W + GAP)
        y = HEADER_H + row * (CARD_H + GAP)

        d.rounded_rectangle([x * S, y * S, (x + CARD_W) * S, (y + CARD_H) * S],
                            radius=12 * S, fill=CARD, outline=LINE, width=2 * S)

        cat, kind = META.get(it["no"], ("mekanik", "plate"))
        c = CAT_COLOR[cat]

        # tag kategori
        tag = CAT_LABEL[cat]
        tw = d.textlength(tag, font=f_tag) + 16 * S
        d.rounded_rectangle([(x + 14) * S, (y + 12) * S, (x + 14) * S + tw, (y + 32) * S],
                            radius=8 * S, fill=tuple(int(v * .14 + 255 * .86) for v in c))
        d.text(((x + 22) * S, (y + 16) * S), tag, font=f_tag, fill=c)

        d.text(((x + CARD_W - 34) * S, (y + 12) * S), f"#{it['no']:02d}", font=f_no, fill=MUTED)

        # area ikon
        icon(d, kind, (x + CARD_W * .18) * S, (y + 40) * S, CARD_W * .64 * S, 74 * S, c)

        # nama
        ty = y + 124
        for ln in wrap(d, it["nama"], f_name, (CARD_W - 30) * S)[:2]:
            d.text(((x + 14) * S, ty * S), ln, font=f_name, fill=INK)
            ty += 20

        # spesifikasi
        sy = y + 162
        for ln in wrap(d, it["spek"], f_spec, (CARD_W - 30) * S)[:1]:
            d.text(((x + 14) * S, sy * S), ln, font=f_spec, fill=MUTED)

        # harga
        d.text(((x + 14) * S, (y + CARD_H - 32) * S), f"Rp {rupiah(it['harga'])}", font=f_price, fill=INK)
        q = f"x{it['jml']}"
        qw = d.textlength(q, font=f_spec)
        d.text(((x + CARD_W - 14) * S - qw, (y + CARD_H - 28) * S), q, font=f_spec, fill=MUTED)

    # footer
    fy = H - FOOTER_H + 20
    d.line([MARGIN * S, fy * S, (W - MARGIN) * S, fy * S], fill=LINE, width=2 * S)
    d.text((MARGIN * S, (fy + 18) * S),
           "Harga estimasi marketplace Indonesia, bisa berubah. Belum termasuk ongkir & alat.",
           font=f_spec, fill=MUTED)

    img = img.resize((W, H), Image.LANCZOS)
    img.save(OUT_PATH, "PNG", optimize=True)
    print("OK ->", OUT_PATH, f"{W}x{H}")


if __name__ == "__main__":
    main()
