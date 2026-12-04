#!/usr/bin/env python3
"""
Gabungkan spraybot.ino + web_ui.h menjadi SATU file .ino.
Hasilnya dipakai untuk ArduinoDroid (atau upload manual).

Jalankan:  python3 build.py
Output   :  dist/spraybot/spraybot.ino
"""
import os

BASE = os.path.dirname(os.path.abspath(__file__))

with open(os.path.join(BASE, "spraybot.ino"), encoding="utf-8") as f:
    main = f.read()

with open(os.path.join(BASE, "web_ui.h"), encoding="utf-8") as f:
    ui = f.read()

if '#include "web_ui.h"' not in main:
    raise SystemExit('ERROR: baris #include "web_ui.h" tidak ditemukan')

merged = main.replace('#include "web_ui.h"', ui.strip() + "\n")

outdir = os.path.join(BASE, "dist", "spraybot")
os.makedirs(outdir, exist_ok=True)
outpath = os.path.join(outdir, "spraybot.ino")

with open(outpath, "w", encoding="utf-8") as f:
    f.write(merged)

lines = merged.count("\n") + 1
print(f"OK  ->  {outpath}")
print(f"    {lines} baris, {len(merged)} karakter")
