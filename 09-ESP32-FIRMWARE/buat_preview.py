#!/usr/bin/env python3
"""buat_preview.py — bikin file HTML yang bisa dibuka langsung di browser HP.

Tujuannya: kamu bisa melihat tampilan dashboard (desain + tema + palet)
TANPA harus upload firmware dulu. Datanya palsu, hanya untuk melihat rupa.

Hasil: dist/preview-dashboard.html
"""
import json
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent
SRC = ROOT / "dist" / "spraybot" / "spraybot.ino"
OUT = ROOT / "dist" / "preview-dashboard.html"

STATUS = {
    "temp": 29.4, "hum": 63, "pos": 12000, "pct": 25, "max": 48000,
    "minStepUs": 150, "moving": False, "dir": 1, "mode": 0, "pump": False,
    "left": 0, "spUp": 1200, "spDown": 1500, "pumpSec": 10,
    "upMs": 40000, "downMs": 38000, "effUpMs": 40000, "effDownMs": 38000,
    "dwellMs": 400, "pumpOnMs": 5000, "pumpOffMs": 2000, "passes": 1,
    "rowActiveMs": 30000, "rowGapMs": 10000, "rows": 2, "rowMode": False,
    "rowPhase": 0, "water": False, "waterWarn": True, "usedSec": 4200,
    "tankPct": 12, "limTop": False, "limBot": False, "motorOn": True,
    "ip": "192.168.4.1", "ap": "SprayBot-A1B2", "ssid": "", "sta": False,
    "epoch": 1766000000, "tsync": True, "time": "17/12 09:20:00",
}

LOG = [
    {"d": "17/12/2026", "t": "09:10:22", "dur": 96, "temp": 29.4, "hum": 63, "pct": 40},
    {"d": "16/12/2026", "t": "16:02:10", "dur": 74, "temp": 30.1, "hum": 58, "pct": 55},
    {"d": "16/12/2026", "t": "15:41:03", "dur": 120, "temp": 30.8, "hum": 56, "pct": 68},
]

MOCK = f"""
<script>
/* ---------- MODE PREVIEW: data palsu, hanya untuk melihat tampilan ---------- */
(function () {{
  if (location.protocol !== 'file:') return;
  var STATUS = {json.dumps(STATUS)};
  var LOGS   = {json.dumps(LOG)};
  window.fetch = function (url) {{
    var body = String(url).indexOf('/api/logs') >= 0 ? LOGS : STATUS;
    if (String(url).indexOf('/api/') < 0) body = {{ ok: true }};
    return Promise.resolve({{ json: function () {{ return Promise.resolve(body); }} }});
  }};
  var bar = document.createElement('div');
  bar.textContent = 'PREVIEW — data contoh, bukan dari alat';
  bar.style.cssText = 'position:fixed;left:0;right:0;top:0;z-index:999;background:#0f172a;color:#fff;' +
                      'font:700 11px/1 system-ui;letter-spacing:.4px;text-align:center;padding:7px';
  document.body.appendChild(bar);
  document.body.style.paddingTop = '26px';
  if (typeof refresh === 'function') refresh();
  if (typeof loadLogs === 'function') loadLogs();
  setTimeout(function () {{ if (typeof refresh === 'function') refresh(); }}, 300);
}})();
</script>
"""


def main() -> int:
    src = SRC.read_text(encoding="utf-8")
    a = src.index("<!doctype html>")
    b = src.index(")HTML\"", a)
    html = src[a:b]
    if "</body>" not in html:
        raise SystemExit("struktur HTML tidak dikenal")
    html = html.replace("</body>", MOCK + "</body>", 1)
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(html, encoding="utf-8")
    print(f"OK  ->  {OUT}  ({len(html)} karakter)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
