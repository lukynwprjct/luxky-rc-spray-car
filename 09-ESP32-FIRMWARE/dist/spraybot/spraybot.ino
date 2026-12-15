/* ============================================================
   SprayBot - ESP32 Controller
   ------------------------------------------------------------
   Fitur:
   - ESP32 jadi hotspot sendiri (mode AP) -> buka 192.168.4.1
   - Bisa atur WiFi tujuan dari halaman web (pindah lokasi)
   - Stepper naik/turun, kecepatan naik & turun diatur terpisah
   - Pompa via relay, durasi bisa diatur
   - Tombol RUN: pompa + stepper jalan bersamaan
   - Sensor DHT22 (suhu & kelembapan)
   - Riwayat penyemprotan dengan tanggal & jam
   ------------------------------------------------------------
   Board : ESP32 DevKit (WROOM-32)
   Library: "DHT sensor library" by Adafruit
   ============================================================ */

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <time.h>
#include <sys/time.h>
#include "esp_timer.h"
/* ============================================================
   web_ui.h  -  Halaman dashboard SprayBot (PROGMEM)
   ============================================================ */

static const char PAGE_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="id">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<meta name="theme-color" content="#eef2f6">
<title>SprayBot</title>
<style>
:root{
  --bg:#eef2f6; --card:#ffffff; --ink:#0f172a; --muted:#64748b;
  --line:#e4eaf1; --green:#16a34a; --green2:#22c55e; --glow:#dcfce7;
  --red:#dc2626; --amber:#d97706; --blue:#2563eb;
  --sh:0 1px 2px rgba(15,23,42,.06),0 6px 18px -8px rgba(15,23,42,.12);
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;padding:0}
body{
  background:var(--bg); color:var(--ink);
  font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;
  font-size:14px; line-height:1.45;
  padding:14px 14px 40px;
}
.app{max-width:460px;margin:0 auto;display:flex;flex-direction:column;gap:12px}

/* ---------- header ---------- */
header{display:flex;align-items:center;justify-content:space-between;gap:10px;padding:2px 2px 4px}
.brand{display:flex;align-items:center;gap:10px;min-width:0}
.logo{
  width:40px;height:40px;border-radius:13px;flex:0 0 auto;
  background:linear-gradient(145deg,var(--green2),#0d9488);
  color:#fff;font-weight:700;font-size:15px;letter-spacing:.5px;
  display:grid;place-items:center;box-shadow:0 6px 14px -6px rgba(22,163,74,.7)
}
h1{font-size:16px;margin:0;font-weight:650;letter-spacing:-.2px}
.sub{font-size:11px;color:var(--muted);margin:1px 0 0;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;max-width:190px}
.pill{
  font-size:11.5px;font-weight:600;color:#0f172a;background:#fff;border:1px solid var(--line);
  padding:7px 11px;border-radius:999px;box-shadow:var(--sh);white-space:nowrap;font-variant-numeric:tabular-nums
}
.pill .dot{display:inline-block;width:7px;height:7px;border-radius:50%;background:#94a3b8;margin-right:6px;vertical-align:1px}
.pill.on .dot{background:var(--green2);box-shadow:0 0 0 3px rgba(34,197,94,.18)}

/* ---------- card ---------- */
.card{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:14px;box-shadow:var(--sh)}
.cardhead{display:flex;align-items:center;justify-content:space-between;gap:8px;margin-bottom:12px}
.cardhead h2{font-size:13px;margin:0;font-weight:650;letter-spacing:-.1px}
.badge{font-size:10.5px;font-weight:600;padding:3px 8px;border-radius:999px;background:#f1f5f9;color:var(--muted);text-transform:uppercase;letter-spacing:.4px}
.badge.act{background:var(--glow);color:#15803d}

/* ---------- stat grid ---------- */
.grid{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.stat{padding:12px 13px}
.lbl{font-size:11px;color:var(--muted);font-weight:500;display:block;margin-bottom:4px}
.val{display:flex;align-items:baseline;gap:3px}
.val b{font-size:24px;font-weight:700;letter-spacing:-.8px;font-variant-numeric:tabular-nums}
.val i{font-style:normal;font-size:12px;color:var(--muted);font-weight:500}
.bar{height:5px;border-radius:99px;background:#eef2f6;margin-top:9px;overflow:hidden}
.bar span{display:block;height:100%;width:0;border-radius:99px;background:linear-gradient(90deg,#4ade80,var(--green));transition:width .35s ease}
.bar.b2 span{background:linear-gradient(90deg,#60a5fa,#2563eb)}
.bar.b3 span{background:linear-gradient(90deg,#fbbf24,#d97706)}
.hint{font-size:11px;color:var(--muted);margin-top:6px}
/* toast: umpan balik instan supaya tombol terasa "nyaut" */
#toast{position:fixed;left:50%;bottom:22px;transform:translate(-50%,24px);
  background:#0f172a;color:#fff;font-size:13px;font-weight:500;
  padding:11px 16px;border-radius:12px;box-shadow:0 10px 30px -8px rgba(15,23,42,.55);
  opacity:0;pointer-events:none;transition:opacity .18s,transform .18s;
  max-width:88vw;text-align:center;z-index:99}
#toast.on{opacity:.96;transform:translate(-50%,0)}
#toast.warn{background:#b45309}
#toast.err{background:#b91c1c}
.mono{font-variant-numeric:tabular-nums}

/* ---------- gauge ---------- */
.gaugeTrack{position:relative;height:14px;border-radius:99px;background:#eef2f6;overflow:hidden;margin-bottom:8px}
.gaugeFill{height:100%;width:0;border-radius:99px;background:linear-gradient(90deg,#34d399,var(--green));transition:width .3s ease}
.gaugeMeta{display:flex;justify-content:space-between;font-size:11.5px;color:var(--muted);margin-bottom:12px}
.gaugeMeta b{color:var(--ink);font-size:13px}

/* ---------- buttons ---------- */
.row3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px}
.row2{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.btn{
  appearance:none;border:1px solid var(--line);background:#fff;color:var(--ink);
  font:inherit;font-weight:600;font-size:13px;padding:11px 10px;border-radius:12px;
  cursor:pointer;transition:transform .08s,background .15s,border-color .15s;
  display:flex;align-items:center;justify-content:center;gap:6px;min-height:44px;touch-action:manipulation
}
.btn:active{transform:scale(.97);background:#f8fafc}
.btn.primary{background:linear-gradient(180deg,var(--green2),var(--green));border-color:#15803d;color:#fff;box-shadow:0 6px 14px -8px rgba(22,163,74,.9)}
.btn.primary:active{background:var(--green)}
.btn.danger{background:#fef2f2;border-color:#fecaca;color:var(--red)}
.btn.danger:active{background:#fee2e2}
.btn.ghost{background:#f8fafc;color:var(--muted);font-weight:500;font-size:12px;min-height:40px}
.btn.big{min-height:52px;font-size:14.5px;border-radius:14px;width:100%}
.btn[disabled]{opacity:.45;pointer-events:none}
.hold{user-select:none;-webkit-user-select:none;touch-action:none}

/* ---------- slider ---------- */
.slider{display:block;margin-top:14px}
.slider>span{display:flex;justify-content:space-between;font-size:11.5px;color:var(--muted);margin-bottom:6px}
.slider b{color:var(--ink);font-variant-numeric:tabular-nums}
input[type=range]{
  -webkit-appearance:none;appearance:none;width:100%;height:26px;background:transparent;margin:0
}
input[type=range]::-webkit-slider-runnable-track{height:6px;border-radius:99px;background:#e8eef5}
input[type=range]::-webkit-slider-thumb{
  -webkit-appearance:none;width:22px;height:22px;border-radius:50%;background:#fff;border:2px solid var(--green);
  margin-top:-8px;box-shadow:0 2px 6px rgba(15,23,42,.2)
}
input[type=range]::-moz-range-track{height:6px;border-radius:99px;background:#e8eef5}
input[type=range]::-moz-range-thumb{width:20px;height:20px;border:2px solid var(--green);border-radius:50%;background:#fff}

/* ---------- field ---------- */
.field{display:block;margin-bottom:10px}
.field>span{display:block;font-size:11.5px;color:var(--muted);margin-bottom:5px}
.field input{
  width:100%;font:inherit;font-size:14px;padding:11px 12px;border-radius:11px;
  border:1px solid var(--line);background:#f8fafc;color:var(--ink);outline:none
}
.field input:focus{border-color:var(--green2);background:#fff;box-shadow:0 0 0 3px rgba(34,197,94,.12)}

/* ---------- chips ---------- */
.chips{display:flex;gap:6px;flex-wrap:wrap;margin:2px 0 12px}
.chips button{
  font:inherit;font-size:12px;font-weight:600;padding:6px 12px;border-radius:999px;
  border:1px solid var(--line);background:#f8fafc;color:var(--muted);cursor:pointer
}
.chips button:active{background:var(--glow);color:#15803d;border-color:#bbf7d0}
.mini{font:inherit;font-size:11.5px;font-weight:600;color:var(--green);background:var(--glow);
      border:1px solid #bbf7d0;border-radius:999px;padding:5px 11px;cursor:pointer}
.mini:active{background:#bbf7d0}

/* ---------- table ---------- */
.tablewrap{overflow-x:auto;margin:0 -4px}
table{width:100%;border-collapse:collapse;font-size:11.5px}
th{text-align:left;color:var(--muted);font-weight:600;padding:6px 4px;border-bottom:1px solid var(--line);white-space:nowrap}
td{padding:8px 4px;border-bottom:1px solid #f1f5f9;white-space:nowrap;font-variant-numeric:tabular-nums}
tbody tr:last-child td{border-bottom:0}
.empty{text-align:center;color:var(--muted);padding:18px 0!important}

/* ---------- run card ---------- */
.run{background:linear-gradient(160deg,#ffffff,#f6fdf8);border-color:#dcfce7}
.run .hint{margin:10px 0 0;text-align:center}
.note{font-size:11px;color:var(--muted);background:#f8fafc;border:1px dashed var(--line);border-radius:10px;padding:9px 11px;margin-top:10px}
footer{text-align:center;font-size:10.5px;color:#94a3b8;padding:6px 0 0}
</style>
</head>
<body>
<div class="app">

  <header>
    <div class="brand">
      <div class="logo">SB</div>
      <div>
        <h1>SprayBot</h1>
        <p class="sub" id="netinfo">menghubungkan…</p>
      </div>
    </div>
    <div class="pill" id="clockPill"><span class="dot"></span><span id="clock">--:--</span></div>
  </header>

  <!-- STATISTIK -->
  <section class="grid">
    <div class="card stat">
      <span class="lbl">Suhu udara</span>
      <div class="val"><b id="temp">--</b><i>°C</i></div>
      <div class="bar"><span id="tempBar"></span></div>
    </div>
    <div class="card stat">
      <span class="lbl">Kelembapan</span>
      <div class="val"><b id="hum">--</b><i>%</i></div>
      <div class="bar b2"><span id="humBar"></span></div>
    </div>
    <div class="card stat">
      <span class="lbl">Posisi stepper</span>
      <div class="val"><b id="pos">0</b><i>%</i></div>
      <div class="bar b3"><span id="posBar"></span></div>
    </div>
    <div class="card stat">
      <span class="lbl">Pompa</span>
      <div class="val"><b id="pumpState" style="font-size:19px">OFF</b></div>
      <div class="hint" id="pumpHint">siap</div>
    </div>
    <div class="card stat">
      <span class="lbl">Air (estimasi)</span>
      <div class="val"><b id="tankPct">100</b><i>%</i></div>
      <div class="bar b2"><span id="tankBar"></span></div>
      <div class="hint" id="waterHint">level aman</div>
      <button class="btn ghost" id="btnTankReset" style="margin-top:8px;width:100%;font-size:12px;padding:6px 8px">Tangki diisi penuh</button>
    </div>
  </section>

  <!-- KONTROL TINGGI -->
  <div class="card">
    <div class="cardhead">
      <h2>Kontrol Tinggi</h2>
      <span class="badge" id="motBadge">idle</span>
    </div>

    <div class="gaugeTrack"><div class="gaugeFill" id="gaugeFill"></div></div>
    <div class="gaugeMeta">
      <span><b id="gaugePct">0%</b></span>
      <span id="gaugeSteps">0 / 0 step</span>
    </div>

    <div class="row3">
      <button class="btn hold" id="btnUp">▲ Naik</button>
      <button class="btn danger" id="btnStop">■ Stop</button>
      <button class="btn hold" id="btnDown">▼ Turun</button>
    </div>

    <label class="field">
      <span>Durasi naik penuh (detik)</span>
      <input type="number" id="upSec" min="0.5" max="600" step="0.5" inputmode="decimal" value="40">
    </label>

    <label class="field">
      <span>Durasi turun penuh (detik)</span>
      <input type="number" id="downSec" min="0.5" max="600" step="0.5" inputmode="decimal" value="38">
    </label>

    <label class="field">
      <span>Jeda di ujung (detik)</span>
      <input type="number" id="dwellSec" min="0" max="30" step="0.1" inputmode="decimal" value="0.4">
    </label>

    <div class="row2" style="margin-top:14px">
      <button class="btn ghost" id="btnHome">⌂ Home (nol)</button>
      <button class="btn ghost" id="btnSetMax">⇧ Set Max di sini</button>
    </div>
  </div>

  <!-- PENYIRAMAN -->
  <div class="card">
    <div class="cardhead"><h2>Penyiraman</h2></div>
    <label class="field">
      <span>Pompa nyala (detik)</span>
      <input type="number" id="pumpOnSec" min="0.2" max="600" step="0.2" inputmode="decimal" value="5">
    </label>
    <label class="field">
      <span>Pompa mati (detik)</span>
      <input type="number" id="pumpOffSec" min="0" max="600" step="0.2" inputmode="decimal" value="2">
    </label>
    <label class="field">
      <span>Jumlah bolak-balik</span>
      <input type="number" id="passes" min="1" max="99" step="1" inputmode="numeric" value="1">
    </label>
    <button class="btn primary" id="btnSaveTiming" style="width:100%;margin-top:6px">Simpan kalibrasi</button>
    <p class="hint" id="timingHint">Naik 40s · turun 38s · pompa 5s/2s · 1 pass</p>

    <div style="height:14px"></div>
    <label class="field">
      <span>Tes pompa manual (detik)</span>
      <input type="number" id="pumpSec" min="1" max="600" inputmode="numeric" value="10">
    </label>
    <div class="chips">
      <button data-s="5">5s</button>
      <button data-s="10">10s</button>
      <button data-s="15">15s</button>
      <button data-s="20">20s</button>
      <button data-s="30">30s</button>
      <button data-s="60">60s</button>
    </div>
    <div class="row2">
      <button class="btn" id="btnPump">Tes Pompa</button>
      <button class="btn ghost" id="btnPumpOff">Matikan</button>
    </div>
  </div>

  <!-- MODE LAHAN -->
  <div class="card">
    <div class="cardhead"><h2>Mode Lahan (baris)</h2><span class="badge" id="rowBadge">off</span></div>
    <p class="hint">Semprot + nozzle gerak selama "aktif", lalu pompa mati + nozzle diam selama "jeda".</p>
    <label class="field">
      <span>Durasi aktif / tanaman (detik)</span>
      <input type="number" id="rowActiveSec" min="0.5" max="3600" step="0.5" inputmode="decimal" value="30">
    </label>
    <label class="field">
      <span>Durasi jeda / tanpa tanaman (detik)</span>
      <input type="number" id="rowGapSec" min="0" max="3600" step="0.5" inputmode="decimal" value="10">
    </label>
    <label class="field">
      <span>Jumlah baris (0 = terus sampai STOP)</span>
      <input type="number" id="rowCount" min="0" max="999" step="1" inputmode="numeric" value="0">
    </label>
    <div class="row2">
      <button class="btn primary" id="btnRowStart">▶ Mulai Mode Lahan</button>
      <button class="btn ghost" id="btnSaveRow">Simpan</button>
    </div>
    <p class="hint" id="rowHint">aktif 30s · jeda 10s · terus</p>
  </div>

  <!-- RUN -->
  <div class="card run">
    <div class="cardhead"><h2>Jalankan</h2><span class="badge" id="runBadge">siap</span></div>
    <button class="btn primary big" id="btnRun">▶ JALANKAN — pompa + stepper</button>
    <div style="height:8px"></div>
    <button class="btn danger big" id="btnStopAll">■ STOP SEMUA</button>
    <p class="hint" id="runHint">Pompa 10 dtk · naik 1200 · turun 1500</p>
  </div>

  <!-- RIWAYAT -->
  <div class="card">
    <div class="cardhead">
      <h2>Riwayat Penyemprotan</h2>
      <button class="mini" id="btnLog">Muat</button>
    </div>
    <div class="tablewrap">
      <table>
        <thead><tr>
          <th>Tanggal</th><th>Jam</th><th>Durasi</th><th>Suhu</th><th>Lembap</th><th>Tinggi</th>
        </tr></thead>
        <tbody id="logBody"><tr><td colspan="6" class="empty">Muat untuk melihat riwayat</td></tr></tbody>
      </table>
    </div>
  </div>

  <!-- PENGATURAN -->
  <div class="card">
    <div class="cardhead"><h2>Pengaturan WiFi</h2><span class="badge" id="staBadge">offline</span></div>
    <form id="wifiForm">
      <label class="field">
        <span>Nama WiFi (SSID)</span>
        <input id="ssid" autocomplete="off" autocapitalize="off" spellcheck="false" placeholder="WiFi rumah / lokasi kerja">
      </label>
      <label class="field">
        <span>Password WiFi</span>
        <input id="pass" type="password" autocomplete="off" placeholder="kosongkan kalau tanpa password">
      </label>
      <button class="btn primary" type="submit" style="width:100%">Simpan &amp; Restart</button>
    </form>
    <div class="row2" style="margin-top:8px">
      <button class="btn ghost" id="btnTime">Sinkron jam dari HP</button>
      <button class="btn ghost" id="btnForget">Lupakan WiFi</button>
    </div>
    <div class="note" id="netNote">Sambungkan HP ke WiFi <b>SprayBot-XXXX</b>, lalu buka 192.168.4.1 untuk mengatur.</div>
  </div>

  <footer>SprayBot · ESP32 · v1.0</footer>
</div>
<div id="toast"></div>

<script>
const $ = id => document.getElementById(id);
let lastLog = 0, busyRun = false;
const dirty = new Set();            // field yang sudah diubah, belum disimpan
document.addEventListener('input', e => {
  const t = e.target;
  if(t && t.tagName === 'INPUT' && t.id) dirty.add(t.id);
});

/* Setiap permintaan dibatasi 5 detik. Dulu, satu permintaan yang menggantung
   (misal ESP32 sibuk menggerakkan motor) membuat seluruh halaman membeku. */
function api(path, ms){
  const lim = ms || 5000;
  const ac  = ('AbortController' in window) ? new AbortController() : null;
  const t   = ac ? setTimeout(() => ac.abort(), lim) : null;
  const opt = {cache:'no-store'};
  if(ac) opt.signal = ac.signal;
  return fetch(path, opt)
    .then(r => r.json())
    .catch(() => null)
    .finally(() => { if(t) clearTimeout(t); });
}

/* cmd(): perintah dari tombol. Selama masih ada perintah berjalan, polling
   status dilewati supaya tidak berebut satu-satunya koneksi ke ESP32
   (dulu inilah yang membuat tombol terasa lambat / tidak nyaut). */
let cmdBusy = 0;
function cmd(path, ms){
  cmdBusy++;
  return api(path, ms || 8000).finally(() => { cmdBusy--; });
}

/* toast singkat: 'ok' | 'warn' | 'err' */
let toastTimer = null;
function toast(msg, kind){
  const el = $('toast');
  if(!el) return;
  el.textContent = msg;
  el.className = 'on' + (kind ? ' ' + kind : '');
  if(toastTimer) clearTimeout(toastTimer);
  toastTimer = setTimeout(() => { el.className = ''; }, 2200);
}
function clamp(v,a,b){ return Math.max(a, Math.min(b, v)); }
function pct(v){ return clamp(v,0,100) + '%'; }

function setBar(id, v){ $(id).style.width = pct(v); }

function applyStatus(s){

  $('temp').textContent = (s.temp === null) ? '--' : s.temp.toFixed(1);
  $('hum').textContent  = (s.hum === null)  ? '--' : Math.round(s.hum);
  $('pos').textContent  = s.pct;

  setBar('tempBar', s.temp === null ? 0 : clamp((s.temp/50)*100, 0, 100));
  setBar('humBar',  s.hum === null ? 0 : s.hum);
  setBar('posBar',  s.pct);
  $('gaugeFill').style.width = pct(s.pct);
  $('gaugePct').textContent = s.pct + '%';
  $('gaugeSteps').textContent = s.pos + ' / ' + s.max + ' step';

  // status gerak
  const badge = $('motBadge');
  if(s.moving){
    badge.textContent = s.dir > 0 ? 'naik' : 'turun';
    badge.className = 'badge act';
  }else{
    badge.textContent = 'idle';
    badge.className = 'badge';
  }

  // pompa
  $('pumpState').textContent = s.pump ? 'ON' : 'OFF';
  $('pumpState').style.color = s.pump ? '#16a34a' : '';
  $('pumpHint').textContent = s.pump ? ('sisa ' + s.left + ' dtk') : 'siap';

  // level air (estimasi dari waktu pompa)
  const low = !!s.water;
  const tp = (s.tankPct === undefined) ? 100 : s.tankPct;
  $('tankPct').textContent = tp;
  $('tankPct').style.color = low ? '#dc2626' : (tp <= 25 ? '#d97706' : '#16a34a');
  const tb = $('tankBar');
  if(tb) tb.style.width = Math.max(0, Math.min(100, tp)) + '%';
  $('waterHint').textContent = low ? 'AIR KRITIS · isi ulang' : (tp <= 25 ? 'sisa sedikit' : 'level aman');

  // badge run
  const rb = $('runBadge');
  const running = s.mode === 3;
  rb.textContent = running ? 'berjalan' : 'siap';
  rb.className = 'badge' + (running ? ' act' : '');

  // waktu
  if(s.epoch > 1600000000){
    const d = new Date(s.epoch * 1000);
    $('clock').textContent = d.toLocaleTimeString('id-ID',{hour:'2-digit',minute:'2-digit'});
    $('clockPill').classList.add('on');
  }else{
    $('clock').textContent = '--:--';
    $('clockPill').classList.remove('on');
  }

  // jaringan
  $('netinfo').textContent = s.sta ? (s.ssid + ' · ' + s.ip) : ('Hotspot ' + s.ap + ' · 192.168.4.1');
  $('staBadge').textContent = s.sta ? 'online' : 'offline';
  $('staBadge').className = 'badge' + (s.sta ? ' act' : '');

  // Sinkron field kalibrasi. Jangan timpa kalau:
  //  - sedang diketik, atau
  //  - sudah diubah tapi belum disimpan (dulu angka "berubah sendiri").
  const setIf = (id, val) => {
    const el = $(id);
    if(!el) return;
    if(document.activeElement === el) return;
    if(dirty.has(id)) return;
    if(String(el.value) !== String(val)) el.value = val;
  };
  setIf('upSec',     +((s.upMs || 40000)/1000).toFixed(1));
  setIf('downSec',   +((s.downMs || 38000)/1000).toFixed(1));
  setIf('dwellSec',  +((s.dwellMs || 400)/1000).toFixed(1));
  setIf('pumpOnSec', +((s.pumpOnMs || 5000)/1000).toFixed(1));
  setIf('pumpOffSec',+((s.pumpOffMs || 2000)/1000).toFixed(1));
  setIf('passes',    s.passes || 1);
  setIf('rowActiveSec', +((s.rowActiveMs || 30000)/1000).toFixed(1));
  setIf('rowGapSec',    +((s.rowGapMs || 10000)/1000).toFixed(1));
  setIf('rowCount',     s.rows || 0);
  if(!window.__pumpInit){ $('pumpSec').value = s.pumpSec; window.__pumpInit = 1; }

  // pakai durasi EFEKTIF (setelah dibatasi kecepatan maksimum motor),
  // supaya angka yang tampil = angka yang benar-benar terjadi
  const sec = ms => (Math.round(ms/100) / 10);
  const efU = s.effUpMs   || s.upMs   || 40000;
  const efD = s.effDownMs || s.downMs || 38000;
  let ket = 'Naik ' + sec(efU) + 's · turun ' + sec(efD) +
            's · pompa ' + sec(s.pumpOnMs||5000) + 's/' + sec(s.pumpOffMs||2000) +
            's · ' + (s.passes||1) + ' pass';
  if(efU > (s.upMs||40000) + 300 || efD > (s.downMs||38000) + 300)
    ket += '  (dibatasi kecepatan motor)';
  $('timingHint').textContent = ket;
  $('runHint').textContent =
    'Naik ' + sec(efU) + 's · turun ' + sec(efD) +
    's · ' + (s.passes||1) + ' pass';
  $('rowHint').textContent =
    'aktif ' + ((s.rowActiveMs||30000)/1000) + 's · jeda ' +
    ((s.rowGapMs||10000)/1000) + 's · ' + ((s.rows||0) === 0 ? 'terus' : (s.rows + ' baris'));

  $('rowBadge').textContent = s.rowMode ? (s.rowPhase === 2 ? 'jeda' : 'aktif') : 'off';
  $('rowBadge').className = 'badge' + (s.rowMode ? ' act' : '');

  $('btnUp').disabled = running;
  $('btnDown').disabled = running;
  $('btnRun').disabled = running || low;
  $('btnPump').disabled = low;
  $('btnRowStart').disabled = low;
}

let refreshing = false;
function refresh(){
  if(refreshing || cmdBusy) return; // jangan berebut koneksi dengan tombol
  refreshing = true;
  api('/api/status')
    .then(s => { if(s) applyStatus(s); })
    .finally(() => { refreshing = false; });
}

/* ---------- jog ----------
   Tap singkat  = gerak 1 langkah kecil (STEP_TAP), pasti dan bisa diulang.
   Tahan        = jalan terus sampai jari dilepas.
   Dulu keduanya langsung mengirim jog+stop bersamaan, sehingga di HP
   perintahnya saling mendahului dan geraknya terasa "tidak sesuai".       */
const STEP_TAP = 400;          // 400 step = 10 mm (40 step/mm)
const HOLD_MS  = 220;          // di bawah ini dianggap tap, bukan tahan

function hold(btn, dir){
  const sign = (dir === 'up') ? 1 : -1;
  let timer = null, active = false;

  const start = e => {
    e.preventDefault();
    btn.style.touchAction = 'none';
    if(btn.setPointerCapture){ try { btn.setPointerCapture(e.pointerId); } catch(_){} }
    active = true;
    timer = setTimeout(() => {
      timer = null;
      if(active) cmd('/api/jog?d=' + dir);
    }, HOLD_MS);
  };

  const end = () => {
    if(!active) return;
    active = false;
    if(timer){                          // tap pendek -> langkah kecil
      clearTimeout(timer);
      timer = null;
      cmd('/api/step?n=' + STEP_TAP + '&d=' + sign + '&sps=800');
    }else{                              // tahan -> berhenti
      cmd('/api/jog?d=stop');
    }
  };

  btn.addEventListener('pointerdown', start);
  btn.addEventListener('pointerup', end);
  btn.addEventListener('pointerleave', end);
  btn.addEventListener('pointercancel', end);
  btn.addEventListener('contextmenu', e => e.preventDefault());
}
hold($('btnUp'), 'up');
hold($('btnDown'), 'down');
$('btnStop').onclick = () => cmd('/api/jog?d=stop');

/* ---------- kalibrasi durasi ---------- */
function saveTiming(){
  const q = 'up=' + ($('upSec').value || 40) +
            '&down=' + ($('downSec').value || 38) +
            '&dwell=' + ($('dwellSec').value || 0.4) +
            '&on=' + ($('pumpOnSec').value || 5) +
            '&off=' + ($('pumpOffSec').value || 2) +
            '&passes=' + ($('passes').value || 1) +
            '&active=' + ($('rowActiveSec').value || 30) +
            '&gap=' + ($('rowGapSec').value || 10) +
            '&rows=' + ($('rowCount').value || 0);
  return cmd('/api/timing?' + q).then(r => { if(r && r.ok) dirty.clear(); return r; });
}

/* Kalau durasi yang diminta lebih cepat dari kemampuan motor, firmware
   membulatkan ke interval minimum. Tanpa pesan ini, angkanya terasa
   "tidak akurat" padahal cuma dibatasi kecepatan maksimum. */
function cekDurasi(r){
  if(!r || !r.ok){ toast('Gagal menyimpan — coba lagi', 'err'); return; }
  const mintaUp = (parseFloat($('upSec').value) || 0) * 1000;
  const mintaDn = (parseFloat($('downSec').value) || 0) * 1000;
  const efUp = r.effUpMs || mintaUp, efDn = r.effDownMs || mintaDn;
  const beda = Math.max(Math.abs(efUp - mintaUp), Math.abs(efDn - mintaDn));
  if(beda > 300){
    toast('Terlalu cepat untuk motor ini — dipakai ' +
          (efUp/1000).toFixed(1) + 's naik / ' + (efDn/1000).toFixed(1) +
          's turun', 'warn');
  }else{
    toast('Kalibrasi disimpan', 'ok');
  }
}
$('btnSaveTiming').onclick = () => saveTiming().then(cekDurasi);
$('btnSaveRow').onclick = () => saveTiming().then(r => { if(r) toast('Kalibrasi lahan disimpan', 'ok'); });

$('btnRowStart').onclick = async () => {
  await saveTiming();
  await cmd('/api/row');
};

/* ---------- kalibrasi ---------- */
$('btnHome').onclick = () => cmd('/api/home');
$('btnSetMax').onclick = () => {
  if(confirm('Jadikan posisi sekarang sebagai tinggi maksimum?')) cmd('/api/setmax');
};

/* ---------- pompa ---------- */
document.querySelectorAll('[data-s]').forEach(b => {
  b.onclick = () => { $('pumpSec').value = b.dataset.s; };
});
$('btnPump').onclick = () => cmd('/api/pump?sec=' + ($('pumpSec').value || 10));
$('btnPumpOff').onclick = () => cmd('/api/pump/off');
$('btnTankReset').onclick = () => cmd('/api/tank?reset=1');

/* ---------- run / stop ---------- */
$('btnRun').onclick = async () => {
  if(busyRun) return;
  busyRun = true;
  $('btnRun').disabled = true;
  await saveTiming();
  const rr = await cmd('/api/run');
  toast(rr && rr.ok ? 'Mulai menyemprot' : 'Tidak bisa mulai', rr && rr.ok ? 'ok' : 'err');
  $('btnRun').disabled = false;
  busyRun = false;
  setTimeout(loadLogs, 800);
};
$('btnStopAll').onclick = () => cmd('/api/stop');

/* ---------- riwayat ---------- */
async function loadLogs(){
  const arr = await api('/api/logs');
  const tb = $('logBody');
  if(!arr || !arr.length){
    tb.innerHTML = '<tr><td colspan="6" class="empty">Belum ada riwayat</td></tr>';
    return;
  }
  tb.innerHTML = arr.map(e =>
    '<tr><td>' + e.d + '</td><td>' + e.t + '</td><td>' + e.dur + 's</td>' +
    '<td>' + e.temp + '°</td><td>' + e.hum + '%</td><td>' + e.pct + '%</td></tr>'
  ).join('');
}
$('btnLog').onclick = loadLogs;

/* ---------- wifi ---------- */
$('wifiForm').addEventListener('submit', async ev => {
  ev.preventDefault();
  const ssid = $('ssid').value.trim();
  if(!ssid){ alert('SSID tidak boleh kosong'); return; }
  const pass = $('pass').value;

  $('netNote').innerHTML = 'Menyimpan… ESP32 restart, lalu sambungkan HP ke WiFi <b>' + ssid + '</b>.';
  $('netNote').style.background = '#f0fdf4';
  $('netNote').style.borderColor = '#bbf7d0';

  cmd('/api/wifi?ssid=' + encodeURIComponent(ssid) + '&pass=' + encodeURIComponent(pass));
});
$('btnForget').onclick = () => {
  if(confirm('Hapus data WiFi tersimpan? ESP32 akan restart.')) cmd('/api/forget');
};
$('btnTime').onclick = () => {
  cmd('/api/time?epoch=' + Math.floor(Date.now()/1000)).then(() => refresh());
};

/* ---------- loop ---------- */
refresh();
setInterval(() => { if(!document.hidden) refresh(); }, 1500);
setInterval(() => { if(Date.now() - lastLog > 8000){ lastLog = Date.now(); loadLogs(); } }, 8000);
</script>
</body>
</html>
)HTML";


/* ---------------- PIN ---------------- */
// Driver A4988 (STEP/DIR). Motor: NEMA 17 4401, 12 V 1.7 A, 200 step/putaran.
// Mikrostep diset lewat jumper fisik di modul: MS1=H, MS2=H, MS3=L -> 1/8.
#define PIN_STEP      26   // pulsa langkah  -> A4988 STEP
#define PIN_DIR       27   // arah putar     -> A4988 DIR
#define PIN_EN        25   // enable driver (STEP/DIR/EN)

/* Polaritas pin EN — beda driver beda arti:
   A4988 / DRV8825 : EN aktif LOW  -> driver hidup saat pin LOW
   TB6600 / opto   : ENA aktif     -> motor DILEPAS, jadi driver hidup saat pin HIGH
   Kalau motor sama sekali tidak berputar padahal LED driver nyala, tukar
   kedua nilai di bawah ini lalu upload ulang. */
#define EN_LEVEL_ON    HIGH    // TB6600/opto. A4988 -> ganti jadi LOW
#define EN_LEVEL_OFF   LOW     // TB6600/opto. A4988 -> ganti jadi HIGH
#define PIN_LIM_TOP   32   // limit switch atas  (NO ke GND)
#define PIN_LIM_BOT   33   // limit switch bawah (NO ke GND)
#define PIN_PUMP      13   // relay pompa
#define PIN_DHT        4   // data DHT22
#define PIN_FLOAT     18   // float switch NC: LOW = air cukup
#define PIN_FLOAT_WARN 19  // float switch 15% (opsional)
#define PIN_LED_Y     21   // LED kuning (15%)
#define PIN_LED_R     22   // LED merah (5%)
#define PIN_BUZZER    23   // buzzer aktif

#define HAS_WARN_FLOAT 0   // 1 = ada sensor float kedua (opsional)

/* Lebar pulsa STEP.
   A4988 / DRV8825 : cukup 2-5 us
   TB6600 / opto  : opto-coupler lambat, 5 us sering TIDAK terbaca
                    -> gejala: motor bergetar/dengung tapi tidak berputar.
   Pakai 20 us: aman untuk semua driver, masih muat di 6.666 step/detik. */
#define STEP_PULSE_US  20UL
// interval tercepat 150 us = 6.666 step/detik (batas aman ESP32 + digitalWrite)
#define MOTOR_MIN_US   150UL
// motor dimatikan (EN HIGH) kalau diam lebih dari ini -> tidak panas, tidak buang arus
#define EN_IDLE_MS     900UL

// kapasitas tangki: 5 L / 3 L per menit = 100 detik pompa penuh
#define TANK_FULL_SEC  100UL

/* ---------------- KONSTANTA ---------------- */
#define AP_PASS        "spraybot123"
#define LOG_MAX        40
#define LOG_FILE       "/log.csv"
#define TZ_WIB         "WIB-7"

/* ---------------- GLOBAL ---------------- */
Preferences prefs;
WebServer   server(80);
DNSServer   dns;

// setting (tersimpan di NVS)
// 1/8 mikrostep + pulley GT2 20T = 1600 step/putaran = 40 step/mm
// 1200 mm langkah penuh -> 48.000 step
uint32_t maxSteps   = 48000;
uint32_t speedUp    = 1200;     // step/detik jog manual naik
uint32_t speedDown  = 1500;     // step/detik jog manual turun
uint32_t pumpSec    = 10;      // durasi tes pompa manual (detik)

// kalibrasi durasi (semua diatur dari web, disimpan NVS)
uint32_t upMs       = 40000;   // durasi naik penuh (ms)
uint32_t downMs     = 38000;   // durasi turun penuh (ms)
uint32_t dwellMs    = 400;     // jeda di ujung atas/bawah (ms)
uint32_t pumpOnMs   = 5000;    // relay pompa nyala (ms)
uint32_t pumpOffMs  = 2000;    // relay pompa mati (ms)
uint8_t  passes     = 1;       // jumlah bolak-balik

// mode lahan: aktif (semprot+gerak) / jeda (mati+diam)
uint32_t rowActiveMs = 30000;  // durasi fase aktif (ms)
uint32_t rowGapMs    = 10000;  // durasi fase jeda (ms)
uint16_t rows        = 0;      // 0 = terus sampai STOP

String   staSsid    = "";
String   apSsid     = "";

// posisi & gerak
long     curPos     = 0;
long     targetPos  = 0;
int8_t   dir        = 0;
bool     moving     = false;
bool     motorEnabled = false;
uint32_t stepIntervalUs = 800;
uint32_t lastStepUs = 0;
uint32_t lastMoveMs = 0;

enum : uint8_t { MODE_IDLE, MODE_JOG, MODE_HOME, MODE_SWEEP };
uint8_t  mode        = MODE_IDLE;
uint8_t  sweepPhase  = 0;      // 1 = naik, 2 = turun
uint32_t jogStartMs  = 0;

// pompa
bool     pumpOn     = false;
uint32_t pumpEndMs  = 0;
bool     pumpCycle  = false;   // mode siklus nyala/mati
uint8_t  pumpPhase  = 0;       // 1 = nyala, 2 = mati
uint32_t pumpNextMs = 0;

// sweep terjadwal
uint8_t  sweepNext   = 0;      // 1 = naik, 2 = turun
uint32_t sweepWaitMs = 0;
uint8_t  passDone    = 0;

// mode lahan
bool     rowMode     = false;
uint8_t  rowPhase    = 0;      // 0 idle, 1 aktif, 2 jeda
uint32_t rowEndMs    = 0;
uint16_t rowDone     = 0;

// sensor
float    tempC      = NAN;
float    humPct     = NAN;
uint32_t lastDhtMs  = 0;

// level air
bool     waterLowStable  = false;
bool     waterWarnStable = false;
uint32_t usedSec         = 0;      // total detik pompa menyala (estimasi tangki)
uint32_t buzzerNextMs    = 0;
bool     buzzerOn        = false;

// waktu & wifi
bool     timeSynced = false;
bool     ntpStarted = false;
bool     staTrying  = false;
uint32_t staStartMs = 0;
uint32_t staLastTry = 0;
uint32_t lastEpochSave = 0;

// riwayat
struct LogEntry { time_t t; float temp; float hum; uint16_t dur; uint8_t pct; };
LogEntry logs[LOG_MAX];
uint8_t  logHead = 0;
uint8_t  logCount = 0;

/* ============================================================
   UTIL
   ============================================================ */
String fmtTime(time_t t, const char* fmt) {
  struct tm ti;
  localtime_r(&t, &ti);
  char b[40];
  strftime(b, sizeof(b), fmt, &ti);
  return String(b);
}

String jsonEsc(const String& s) {
  String o;
  for (uint16_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c == '\n') o += "\\n";
    else o += c;
  }
  return o;
}

uint32_t spsToInterval(uint32_t sps) {
  if (sps < 50)   sps = 50;
  if (sps > 6000) sps = 6000;            // maks 6.666 step/detik (NEMA 17)
  uint32_t us = 1000000UL / sps;
  if (us < MOTOR_MIN_US) us = MOTOR_MIN_US;
  return us;
}

// durasi penuh (ms) -> interval per step (us)
uint32_t intervalForDuration(uint32_t ms) {
  if (maxSteps < 1) return 1000;
  if (ms < 100) ms = 100;
  uint32_t us = (ms * 1000UL) / maxSteps;
  if (us < MOTOR_MIN_US) us = MOTOR_MIN_US;
  if (us > 200000) us = 200000;
  return us;
}

// durasi efektif setelah dibatasi kecepatan maksimum motor
uint32_t effectiveMs(uint32_t ms) {
  if (maxSteps < 1) return ms;
  uint64_t full = (uint64_t)intervalForDuration(ms) * (uint64_t)maxSteps / 1000ULL;
  return (uint32_t)full;
}

/* ============================================================
   SIMPAN / MUAT SETTING
   ============================================================ */
void saveSettings() {
  // key "V2": motor diganti NEMA 17, kalibrasi lama (geared 5V) tidak valid
  prefs.putUInt("maxStepsV2", maxSteps);
  prefs.putUInt("speedUpV2", speedUp);
  prefs.putUInt("speedDownV2", speedDown);
  prefs.putUInt("pumpSec", pumpSec);
  prefs.putUInt("upMsV2", upMs);
  prefs.putUInt("downMsV2", downMs);
  prefs.putUInt("dwellMs", dwellMs);
  prefs.putUInt("pumpOnMs", pumpOnMs);
  prefs.putUInt("pumpOffMs", pumpOffMs);
  prefs.putUChar("passes", passes);
  prefs.putUInt("rowActiveMs", rowActiveMs);
  prefs.putUInt("rowGapMs", rowGapMs);
  prefs.putUShort("rows", rows);
  prefs.putUInt("usedSec", usedSec);
}

void loadSettings() {
  prefs.begin("spraybot", false);
  maxSteps  = prefs.getUInt("maxStepsV2", 48000);
  speedUp   = prefs.getUInt("speedUpV2", 1200);
  speedDown = prefs.getUInt("speedDownV2", 1500);
  pumpSec   = prefs.getUInt("pumpSec", 10);
  upMs      = prefs.getUInt("upMsV2", 40000);
  downMs    = prefs.getUInt("downMsV2", 38000);
  dwellMs   = prefs.getUInt("dwellMs", 400);
  pumpOnMs  = prefs.getUInt("pumpOnMs", 5000);
  pumpOffMs = prefs.getUInt("pumpOffMs", 2000);
  passes    = prefs.getUChar("passes", 1);
  rowActiveMs = prefs.getUInt("rowActiveMs", 30000);
  rowGapMs    = prefs.getUInt("rowGapMs", 10000);
  rows        = prefs.getUShort("rows", 0);
  usedSec     = prefs.getUInt("usedSec", 0);
  staSsid   = prefs.getString("ssid", "");
  if (maxSteps < 100) maxSteps = 100;
  if (passes < 1) passes = 1;
  if (upMs < 100) upMs = 100;
  if (downMs < 100) downMs = 100;

  time_t last = (time_t)prefs.getULong("epoch", 0);
  if (last > 1600000000) {
    struct timeval tv = { last, 0 };
    settimeofday(&tv, nullptr);
  }
}

/* ---------------- forward declaration ---------------- */
void startMove(long target, uint32_t intervalUs);
void onArrive();
void stopPumpCycle();

/* ============================================================
   MOTOR STEPPER (non-blocking, driver A4988 STEP/DIR)
   ============================================================ */
void motorEnable(bool en) {
  if (en == motorEnabled) return;
  motorEnabled = en;
  if (en) {
    digitalWrite(PIN_EN, EN_LEVEL_ON);  // driver hidup
  } else {
    digitalWrite(PIN_EN, EN_LEVEL_OFF); // driver mati = motor bebas, tidak panas
  }
}

void stopMotor() {
  moving = false;
  lastMoveMs = millis();
}

void onArrive() {
  moving = false;
  lastMoveMs = millis();

  if (mode == MODE_SWEEP) {
    if (rowMode) {
      // mode lahan: balik arah terus selama fase aktif
      sweepPhase  = (sweepPhase == 1) ? 2 : 1;
      sweepNext   = sweepPhase;
      sweepWaitMs = millis() + dwellMs;
    } else if (sweepPhase == 1) {
      // selesai naik -> jeda -> turun
      sweepPhase = 2;
      sweepNext  = 2;
      sweepWaitMs = millis() + dwellMs;
    } else {
      // selesai turun
      passDone++;
      if (passDone < passes) {
        sweepPhase  = 1;
        sweepNext   = 1;
        sweepWaitMs = millis() + dwellMs;
      } else {
        sweepPhase = 0;
        sweepNext  = 0;
        mode       = MODE_IDLE;
        stopPumpCycle();
      }
    }
  } else if (mode == MODE_HOME) {
    curPos = 0;
    mode = MODE_IDLE;
  } else if (mode == MODE_JOG) {
    mode = MODE_IDLE;
  }
}

void startMove(long target, uint32_t intervalUs) {
  if (target < 0) target = 0;
  if (target > (long)maxSteps) target = (long)maxSteps;

  targetPos = target;
  if (curPos == targetPos) { onArrive(); return; }

  dir = (targetPos > curPos) ? 1 : -1;

  digitalWrite(PIN_DIR, dir > 0 ? HIGH : LOW);
  stepIntervalUs = intervalUs;
  digitalWrite(PIN_EN, EN_LEVEL_ON);
  motorEnabled   = true;
  lastStepUs     = micros();
  moving         = true;
  lastMoveMs     = millis();
}

void motionTick() {
  if (!moving) {
    if (motorEnabled && (uint32_t)(millis() - lastMoveMs) > EN_IDLE_MS)
      motorEnable(false);
    return;
  }

  bool topHit = (digitalRead(PIN_LIM_TOP) == LOW);
  bool botHit = (digitalRead(PIN_LIM_BOT) == LOW);

  if (dir > 0 && topHit) { curPos = (long)maxSteps; onArrive(); return; }
  if (dir < 0 && botHit) { curPos = 0;             onArrive(); return; }

  uint32_t now = micros();
  if ((uint32_t)(now - lastStepUs) >= stepIntervalUs) {
    lastStepUs += stepIntervalUs;

    // satu pulsa STEP: HIGH -> tunggu 5 us -> LOW
    digitalWrite(PIN_STEP, HIGH);
    delayMicroseconds(STEP_PULSE_US);
    digitalWrite(PIN_STEP, LOW);

    curPos += dir;

    if ((dir > 0 && curPos >= targetPos) || (dir < 0 && curPos <= targetPos)) {
      curPos = targetPos;
      onArrive();
    }
  }
}

/* ============================================================
   POMPA
   ============================================================ */
void startPump(uint32_t sec) {
  if (waterLowStable) return;            // jangan nyala kalau air kritis
  pumpCycle = false;
  pumpPhase = 0;
  digitalWrite(PIN_PUMP, HIGH);
  pumpOn    = true;
  pumpEndMs = millis() + (sec * 1000UL);
}

void stopPump() {
  digitalWrite(PIN_PUMP, LOW);
  pumpOn = false;
}

// siklus nyala/mati sesuai kalibrasi
void startPumpCycle() {
  if (waterLowStable) return;            // fail-safe level air
  pumpCycle = true;
  pumpPhase = 1;
  digitalWrite(PIN_PUMP, HIGH);
  pumpOn      = true;
  pumpNextMs  = millis() + pumpOnMs;
}

void stopPumpCycle() {
  pumpCycle = false;
  pumpPhase = 0;
  stopPump();
}

void pumpTick() {
  // hitung pemakaian air (estimasi dari waktu pompa menyala)
  static uint32_t lastSecMs = 0;
  if (pumpOn) {
    if ((uint32_t)(millis() - lastSecMs) >= 1000) {
      lastSecMs += 1000;
      usedSec++;
      if (usedSec % 60 == 0) prefs.putUInt("usedSec", usedSec);
    }
  } else {
    lastSecMs = millis();
  }

  if (pumpCycle) {
    if ((int32_t)(millis() - pumpNextMs) >= 0) {
      if (pumpPhase == 1) {
        pumpPhase = 2;
        stopPump();
        pumpNextMs = millis() + pumpOffMs;
      } else {
        pumpPhase = 1;
        digitalWrite(PIN_PUMP, HIGH);
        pumpOn     = true;
        pumpNextMs = millis() + pumpOnMs;
      }
    }
    return;
  }
  if (pumpOn && (int32_t)(millis() - pumpEndMs) >= 0) stopPump();
}

/* ============================================================
   SENSOR DHT22 (tanpa library, bit-bang)
   ============================================================ */
bool dhtRead(float &tOut, float &hOut) {
  uint8_t data[5] = {0, 0, 0, 0, 0};

  // start signal
  pinMode(PIN_DHT, OUTPUT);
  digitalWrite(PIN_DHT, LOW);
  delay(2);
  digitalWrite(PIN_DHT, HIGH);
  delayMicroseconds(30);
  pinMode(PIN_DHT, INPUT_PULLUP);

  noInterrupts();

  uint32_t t0 = (uint32_t)esp_timer_get_time();
  while (digitalRead(PIN_DHT) == HIGH) {
    if ((uint32_t)esp_timer_get_time() - t0 > 120) { interrupts(); return false; }
  }
  t0 = (uint32_t)esp_timer_get_time();
  while (digitalRead(PIN_DHT) == LOW) {
    if ((uint32_t)esp_timer_get_time() - t0 > 120) { interrupts(); return false; }
  }
  t0 = (uint32_t)esp_timer_get_time();
  while (digitalRead(PIN_DHT) == HIGH) {
    if ((uint32_t)esp_timer_get_time() - t0 > 120) { interrupts(); return false; }
  }

  for (uint8_t i = 0; i < 40; i++) {
    t0 = (uint32_t)esp_timer_get_time();
    while (digitalRead(PIN_DHT) == LOW) {
      if ((uint32_t)esp_timer_get_time() - t0 > 100) { interrupts(); return false; }
    }
    t0 = (uint32_t)esp_timer_get_time();
    while (digitalRead(PIN_DHT) == HIGH) {
      if ((uint32_t)esp_timer_get_time() - t0 > 150) { interrupts(); return false; }
    }
    uint32_t w = (uint32_t)esp_timer_get_time() - t0;
    data[i >> 3] <<= 1;
    if (w > 45) data[i >> 3] |= 1;      // 0 = ~27us, 1 = ~70us
  }

  interrupts();

  uint8_t sum = (uint8_t)(data[0] + data[1] + data[2] + data[3]);
  if (sum != data[4]) return false;

  hOut = ((uint16_t)data[0] << 8 | data[1]) * 0.1f;

  int16_t raw = (int16_t)((((uint16_t)(data[2] & 0x7F)) << 8) | data[3]);
  tOut = raw * 0.1f;
  if (data[2] & 0x80) tOut = -tOut;

  return true;
}

void dhtTick() {
  if ((uint32_t)(millis() - lastDhtMs) < 2500) return;
  lastDhtMs = millis();

  float t, h;
  if (dhtRead(t, h)) {
    tempC  = t;
    humPct = h;
  }
}

/* ============================================================
   LEVEL AIR (float switch)
   ============================================================ */
bool readFloat(int pin) {
  static bool stable[2] = {false, false};
  static uint32_t last[2] = {0, 0};
  int idx = (pin == PIN_FLOAT_WARN) ? 1 : 0;
  bool raw = (digitalRead(pin) == HIGH);   // NC terbuka = air rendah
  if (raw != stable[idx] && (uint32_t)(millis() - last[idx]) > 300) {
    stable[idx] = raw;
    last[idx]  = millis();
  }
  return stable[idx];
}

uint8_t tankPct() {
  if (usedSec >= TANK_FULL_SEC) return 0;
  return (uint8_t)(100UL - (usedSec * 100UL / TANK_FULL_SEC));
}

void updateWater() {
  waterLowStable = readFloat(PIN_FLOAT);

  if (HAS_WARN_FLOAT) {
    waterWarnStable = readFloat(PIN_FLOAT_WARN) || waterLowStable;
  } else {
    // tanpa sensor kedua: kuning = estimasi sisa < 25 %
    waterWarnStable = waterLowStable || (usedSec >= (TANK_FULL_SEC * 3UL / 4UL));
  }

  digitalWrite(PIN_LED_R, waterLowStable ? HIGH : LOW);
  digitalWrite(PIN_LED_Y, (!waterLowStable && waterWarnStable) ? HIGH : LOW);

  if (waterLowStable) stopPumpCycle();   // pompa mati, siklus berhenti
}

void buzzerTick() {
  uint32_t now = millis();
  if (!waterLowStable) {
    digitalWrite(PIN_BUZZER, LOW);
    buzzerOn     = false;
    buzzerNextMs = now;
    return;
  }
  if ((int32_t)(now - buzzerNextMs) >= 0) {
    buzzerOn = !buzzerOn;
    digitalWrite(PIN_BUZZER, buzzerOn ? HIGH : LOW);
    buzzerNextMs = now + (buzzerOn ? 150 : 1850);
  }
}

/* ============================================================
   WAKTU
   ============================================================ */
void startNTP() {
  configTzTime(TZ_WIB, "pool.ntp.org", "time.google.com", "id.pool.ntp.org");
  ntpStarted = true;
}

void timeTick() {
  time_t now = time(nullptr);
  if (now > 1600000000) {
    if (!timeSynced) timeSynced = true;
    if ((uint32_t)(millis() - lastEpochSave) > 300000UL) {
      lastEpochSave = millis();
      prefs.putULong("epoch", (uint32_t)now);
    }
  }
}

/* ============================================================
   RIWAYAT
   ============================================================ */
void addLog(time_t t, float tp, float hm, uint32_t dur, uint8_t pct) {
  LogEntry &e = logs[logHead];
  e.t    = t;
  e.temp = tp;
  e.hum  = hm;
  e.dur  = (uint16_t)dur;
  e.pct  = pct;

  logHead = (logHead + 1) % LOG_MAX;
  if (logCount < LOG_MAX) logCount++;

  File f = LittleFS.open(LOG_FILE, "a");
  if (!f) return;
  if (f.size() > 200000) {
    f.close();
    LittleFS.remove(LOG_FILE);
    f = LittleFS.open(LOG_FILE, "a");
  }
  if (f) {
    f.printf("%ld,%.1f,%.1f,%u,%u\n",
             (long)t,
             isnan(e.temp) ? 0.0f : e.temp,
             isnan(e.hum)  ? 0.0f : e.hum,
             (unsigned)e.dur,
             (unsigned)e.pct);
    f.close();
  }
}

/* ============================================================
   WIFI
   ============================================================ */
void startAP() {
  uint16_t id = (uint16_t)(ESP.getEfuseMac() & 0xFFFF);
  char b[24];
  snprintf(b, sizeof(b), "SprayBot-%04X", (unsigned)id);
  apSsid = b;

  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apSsid.c_str(), AP_PASS);
  delay(150);
  dns.start(53, "*", WiFi.softAPIP());

  Serial.print("Hotspot : ");
  Serial.println(apSsid);
  Serial.print("Buka    : http://");
  Serial.println(WiFi.softAPIP());
}

void staTick() {
  if (staSsid.length() == 0) return;

  if (WiFi.status() == WL_CONNECTED) {
    if (!ntpStarted) startNTP();
    return;
  }

  if (!staTrying && (uint32_t)(millis() - staLastTry) > 30000UL) {
    Serial.println("Mencoba connect ke WiFi tersimpan…");
    WiFi.begin(staSsid.c_str(), prefs.getString("pass", "").c_str());
    staTrying  = true;
    staStartMs = millis();
    staLastTry = millis();
    return;
  }

  if (staTrying && (uint32_t)(millis() - staStartMs) > 20000UL) {
    WiFi.disconnect(false, false);
    staTrying = false;
    Serial.println("Gagal connect, tetap di mode hotspot.");
  }
}

/* ============================================================
   HANDLER WEB
   ============================================================ */
void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", PAGE_HTML);
}

String f1(float v) {
  if (isnan(v)) return String("null");
  return String(v, 1);
}

void handleStatus() {
  int32_t left = 0;
  if (pumpOn) {
    int32_t ms = (int32_t)(pumpEndMs - millis());
    left = ms > 0 ? (ms + 999) / 1000 : 0;
  }

  uint8_t pct = maxSteps ? (uint8_t)((curPos * 100L) / (long)maxSteps) : 0;
  time_t now  = time(nullptr);

  String j = "{";
  j += "\"temp\":"    + f1(tempC);
  j += ",\"hum\":"    + f1(humPct);
  j += ",\"pos\":"    + String((long)curPos);
  j += ",\"pct\":"    + String((int)pct);
  j += ",\"max\":"    + String((unsigned long)maxSteps);
  j += ",\"moving\":" + String(moving ? "true" : "false");
  j += ",\"dir\":"    + String((int)dir);
  j += ",\"mode\":"   + String((int)mode);
  j += ",\"pump\":"   + String(pumpOn ? "true" : "false");
  j += ",\"left\":"   + String((long)left);
  j += ",\"spUp\":"   + String((unsigned long)speedUp);
  j += ",\"spDown\":" + String((unsigned long)speedDown);
  j += ",\"pumpSec\":"+ String((unsigned long)pumpSec);
  j += ",\"upMs\":"   + String((unsigned long)upMs);
  j += ",\"downMs\":" + String((unsigned long)downMs);
  j += ",\"effUpMs\":"   + String((unsigned long)effectiveMs(upMs));
  j += ",\"effDownMs\":" + String((unsigned long)effectiveMs(downMs));
  j += ",\"dwellMs\":"+ String((unsigned long)dwellMs);
  j += ",\"pumpOnMs\":" + String((unsigned long)pumpOnMs);
  j += ",\"pumpOffMs\":"+ String((unsigned long)pumpOffMs);
  j += ",\"passes\":" + String((unsigned)passes);
  j += ",\"rowActiveMs\":" + String((unsigned long)rowActiveMs);
  j += ",\"rowGapMs\":"    + String((unsigned long)rowGapMs);
  j += ",\"rows\":"        + String((unsigned)rows);
  j += ",\"rowMode\":"     + String(rowMode ? "true" : "false");
  j += ",\"rowPhase\":"    + String((int)rowPhase);
  j += ",\"water\":"       + String(waterLowStable ? "true" : "false");
  j += ",\"waterWarn\":"   + String(waterWarnStable ? "true" : "false");
  j += ",\"usedSec\":"     + String((unsigned long)usedSec);
  j += ",\"tankPct\":"     + String((int)tankPct());
  j += ",\"limTop\":"      + String(digitalRead(PIN_LIM_TOP) == LOW ? "true" : "false");
  j += ",\"limBot\":"      + String(digitalRead(PIN_LIM_BOT) == LOW ? "true" : "false");
  j += ",\"motorOn\":"    + String(motorEnabled ? "true" : "false");
  j += ",\"ip\":\""   + WiFi.localIP().toString() + "\"";
  j += ",\"ap\":\""   + jsonEsc(apSsid) + "\"";
  j += ",\"ssid\":\"" + jsonEsc(staSsid) + "\"";
  j += ",\"sta\":"    + String(WiFi.status() == WL_CONNECTED ? "true" : "false");
  j += ",\"epoch\":"  + String((long)now);
  j += ",\"tsync\":"  + String(timeSynced ? "true" : "false");
  j += ",\"time\":\"" + (now > 1600000000 ? fmtTime(now, "%d/%m %H:%M:%S") : String("--")) + "\"";
  j += "}";
  server.send(200, "application/json", j);
}

void handleJog() {
  String d = server.arg("d");

  if (d == "stop") {
    stopMotor();
    if (mode == MODE_JOG || mode == MODE_HOME) mode = MODE_IDLE;
    server.send(200, "application/json", "{\"ok\":true}");
    return;
  }

  if (mode == MODE_SWEEP) {
    server.send(200, "application/json", "{\"ok\":false,\"msg\":\"sedang running\"}");
    return;
  }

  if (d == "up") {
    mode = MODE_JOG;
    jogStartMs = millis();
    startMove((long)maxSteps, spsToInterval(speedUp));
  } else if (d == "down") {
    mode = MODE_JOG;
    jogStartMs = millis();
    startMove(0, spsToInterval(speedDown));
  }
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleSpeed() {
  if (server.hasArg("up")) {
    int v = server.arg("up").toInt();
    if (v >= 100 && v <= 8000) speedUp = v;
  }
  if (server.hasArg("down")) {
    int v = server.arg("down").toInt();
    if (v >= 100 && v <= 8000) speedDown = v;
  }
  saveSettings();
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleHome() {
  if (mode == MODE_SWEEP) { server.send(409, "application/json", "{\"ok\":false}"); return; }
  mode        = MODE_HOME;
  jogStartMs  = millis();           // dipakai untuk timeout homing
  targetPos   = -1000000L;          // sentinel: turun sampai limit bawah
  dir         = -1;
  stepIntervalUs = spsToInterval(speedDown / 2);   // pelan saat homing
  digitalWrite(PIN_DIR, LOW);       // dir turun
  lastStepUs  = micros();
  moving      = true;
  lastMoveMs  = millis();
  motorEnabled = true;
  digitalWrite(PIN_EN, EN_LEVEL_ON);
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleSetMax() {
  if (curPos < 100) {
    server.send(400, "application/json", "{\"ok\":false,\"msg\":\"posisi terlalu rendah\"}");
    return;
  }
  maxSteps = (uint32_t)curPos;
  saveSettings();
  server.send(200, "application/json", "{\"ok\":true,\"max\":" + String((unsigned long)maxSteps) + "}");
}

void handlePump() {
  if (waterLowStable) {
    server.send(409, "application/json", "{\"ok\":false,\"msg\":\"air rendah\"}");
    return;
  }
  int s = server.arg("sec").toInt();
  if (s < 1)   s = 1;
  if (s > 600) s = 600;
  pumpSec = s;
  saveSettings();
  startPump((uint32_t)s);
  server.send(200, "application/json", "{\"ok\":true,\"sec\":" + String(s) + "}");
}

void handlePumpOff() {
  stopPump();
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleRun() {
  if (waterLowStable) {
    server.send(409, "application/json", "{\"ok\":false,\"msg\":\"air rendah\"}");
    return;
  }
  uint8_t startPct = maxSteps ? (uint8_t)((curPos * 100L) / (long)maxSteps) : 0;

  mode       = MODE_SWEEP;
  sweepPhase = 1;
  sweepNext  = 0;
  passDone   = 0;
  rowMode    = false;
  rowPhase   = 0;
  rowDone    = 0;

  startPumpCycle();
  startMove((long)maxSteps, intervalForDuration(upMs));

  uint32_t totalSec = ((upMs + downMs + 2UL * dwellMs) * (uint32_t)passes) / 1000UL;
  if (totalSec > 65000UL) totalSec = 65000UL;
  addLog(time(nullptr), tempC, humPct, totalSec, startPct);

  server.send(200, "application/json", "{\"ok\":true}");
}

void handleTiming() {
  if (server.hasArg("up")) {
    float v = server.arg("up").toFloat();
    if (v >= 0.5f && v <= 600.0f) upMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("down")) {
    float v = server.arg("down").toFloat();
    if (v >= 0.5f && v <= 600.0f) downMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("dwell")) {
    float v = server.arg("dwell").toFloat();
    if (v >= 0.0f && v <= 30.0f) dwellMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("on")) {
    float v = server.arg("on").toFloat();
    if (v >= 0.2f && v <= 600.0f) pumpOnMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("off")) {
    float v = server.arg("off").toFloat();
    if (v >= 0.0f && v <= 600.0f) pumpOffMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("passes")) {
    int v = server.arg("passes").toInt();
    if (v >= 1 && v <= 99) passes = (uint8_t)v;
  }
  if (server.hasArg("active")) {
    float v = server.arg("active").toFloat();
    if (v >= 0.5f && v <= 3600.0f) rowActiveMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("gap")) {
    float v = server.arg("gap").toFloat();
    if (v >= 0.0f && v <= 3600.0f) rowGapMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("rows")) {
    int v = server.arg("rows").toInt();
    if (v >= 0 && v <= 999) rows = (uint16_t)v;
  }
  saveSettings();
  // balas dengan durasi efektif: kalau permintaan lebih cepat dari kemampuan
  // motor, firmware membulatkan -- UI perlu tahu supaya bisa memperingatkan
  server.send(200, "application/json",
    "{\"ok\":true,\"upMs\":" + String((unsigned long)upMs) +
    ",\"downMs\":"   + String((unsigned long)downMs) +
    ",\"effUpMs\":"  + String((unsigned long)effectiveMs(upMs)) +
    ",\"effDownMs\":" + String((unsigned long)effectiveMs(downMs)) +
    ",\"maxSteps\":"  + String((unsigned long)maxSteps) + "}");
}

void handleStop() {
  stopMotor();
  stopPumpCycle();
  mode       = MODE_IDLE;
  sweepPhase = 0;
  sweepNext  = 0;
  passDone   = 0;
  rowMode    = false;
  rowPhase   = 0;
  rowDone    = 0;
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleRowStart() {
  if (waterLowStable) {
    server.send(409, "application/json", "{\"ok\":false,\"msg\":\"air rendah\"}");
    return;
  }
  rowMode  = true;
  rowPhase = 1;
  rowDone  = 0;
  rowEndMs = millis() + rowActiveMs;

  mode       = MODE_SWEEP;
  sweepPhase = 1;
  sweepNext  = 0;
  passDone   = 0;

  startPumpCycle();
  startMove((long)maxSteps, intervalForDuration(upMs));

  server.send(200, "application/json", "{\"ok\":true}");
}

void handleLogs() {
  String j = "[";
  for (uint8_t i = 0; i < logCount; i++) {
    uint8_t idx = (uint8_t)((logHead + LOG_MAX - 1 - i) % LOG_MAX);
    LogEntry &e = logs[idx];
    if (i) j += ",";
    j += "{\"d\":\""  + fmtTime(e.t, "%d/%m/%Y") + "\"";
    j += ",\"t\":\""  + fmtTime(e.t, "%H:%M:%S") + "\"";
    j += ",\"dur\":"  + String((unsigned)e.dur);
    j += ",\"temp\":" + String(isnan(e.temp) ? 0.0f : e.temp, 1);
    j += ",\"hum\":"  + String(isnan(e.hum)  ? 0.0f : e.hum, 1);
    j += ",\"pct\":"  + String((unsigned)e.pct);
    j += "}";
  }
  j += "]";
  server.send(200, "application/json", j);
}

void handleWifi() {
  String s = server.arg("ssid");
  String p = server.arg("pass");
  if (s.length() == 0) {
    server.send(400, "application/json", "{\"ok\":false}");
    return;
  }
  prefs.putString("ssid", s);
  prefs.putString("pass", p);
  server.send(200, "application/json", "{\"ok\":true}");
  delay(400);
  ESP.restart();
}

void handleForget() {
  prefs.remove("ssid");
  prefs.remove("pass");
  server.send(200, "application/json", "{\"ok\":true}");
  delay(400);
  ESP.restart();
}

void handleTime() {
  long e = server.arg("epoch").toInt();
  if (e > 1600000000L) {
    struct timeval tv = { (time_t)e, 0 };
    settimeofday(&tv, nullptr);
    timeSynced = true;
    prefs.putULong("epoch", (uint32_t)e);
    server.send(200, "application/json", "{\"ok\":true}");
  } else {
    server.send(400, "application/json", "{\"ok\":false}");
  }
}

void handleCal() {
  if (server.hasArg("max")) {
    long m = server.arg("max").toInt();
    if (m >= 100 && m <= 2000000L) { maxSteps = (uint32_t)m; saveSettings(); }
  }
  server.send(200, "application/json", "{\"ok\":true,\"max\":" + String((unsigned long)maxSteps) + "}");
}

void handleStep() {
  // tes driver/motor: gerak n step ke arah d, kecepatan sps step/detik.
  // contoh: /api/step?n=800&d=1&sps=800  -> naik 800 step
  //         /api/step?stop=1              -> stop
  if (server.hasArg("stop")) {
    stopMotor();
    mode = MODE_IDLE;
    server.send(200, "application/json", "{\"ok\":true,\"stop\":true}");
    return;
  }
  if (mode == MODE_SWEEP || rowMode) {
    server.send(409, "application/json", "{\"ok\":false,\"msg\":\"sedang running\"}");
    return;
  }
  long n = server.hasArg("n") ? server.arg("n").toInt() : 400;
  if (n < 1) n = 1;
  if (n > 200000L) n = 200000L;
  int d = server.hasArg("d") ? server.arg("d").toInt() : 1;
  int sps = server.hasArg("sps") ? server.arg("sps").toInt() : 800;

  long target = curPos + (d >= 0 ? n : -n);
  if (target < 0) target = 0;
  if (target > (long)maxSteps) target = (long)maxSteps;
  if (target == curPos) {
    server.send(409, "application/json", "{\"ok\":false,\"msg\":\"sudah di ujung\"}");
    return;
  }

  mode       = MODE_JOG;
  jogStartMs = millis();
  startMove(target, spsToInterval((uint32_t)sps));
  server.send(200, "application/json",
    "{\"ok\":true,\"from\":" + String(curPos) + ",\"to\":" + String(target) +
    ",\"sps\":" + String(sps) + "}");
}

void handleTank() {
  if (server.hasArg("reset")) {
    usedSec = 0;
    prefs.putUInt("usedSec", 0);
  }
  server.send(200, "application/json",
    "{\"ok\":true,\"usedSec\":" + String((unsigned long)usedSec) +
    ",\"pct\":" + String((int)tankPct()) + "}");
}

/* ============================================================
   SETUP
   ============================================================ */
void setup() {
  Serial.begin(115200);
  delay(400);

  pinMode(PIN_STEP, OUTPUT);
  pinMode(PIN_DIR, OUTPUT);
  pinMode(PIN_EN, OUTPUT);
  pinMode(PIN_PUMP, OUTPUT);
  pinMode(PIN_LIM_TOP, INPUT_PULLUP);
  pinMode(PIN_LIM_BOT, INPUT_PULLUP);
  pinMode(PIN_FLOAT, INPUT_PULLUP);
  if (HAS_WARN_FLOAT) pinMode(PIN_FLOAT_WARN, INPUT_PULLUP);
  pinMode(PIN_LED_Y, OUTPUT);
  pinMode(PIN_LED_R, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  digitalWrite(PIN_EN, EN_LEVEL_OFF);   // driver OFF dulu
  digitalWrite(PIN_STEP, LOW);
  digitalWrite(PIN_DIR, LOW);
  digitalWrite(PIN_PUMP, LOW);
  digitalWrite(PIN_LED_Y, LOW);
  digitalWrite(PIN_LED_R, LOW);
  digitalWrite(PIN_BUZZER, LOW);

  loadSettings();

  if (!LittleFS.begin(true)) Serial.println("LittleFS gagal!");

  setenv("TZ", TZ_WIB, 1);
  tzset();

  WiFi.setHostname("spraybot");
  startAP();

  if (staSsid.length() > 0) {
    WiFi.begin(staSsid.c_str(), prefs.getString("pass", "").c_str());
    staTrying  = true;
    staStartMs = millis();
    staLastTry = millis();
  }

  if (MDNS.begin("spraybot")) {
    MDNS.addService("http", "tcp", 80);
    Serial.println("mDNS: http://spraybot.local");
  }

  server.on("/",             handleRoot);
  server.on("/api/status",   handleStatus);
  server.on("/api/jog",      handleJog);
  server.on("/api/speed",    handleSpeed);
  server.on("/api/home",     handleHome);
  server.on("/api/setmax",   handleSetMax);
  server.on("/api/pump",     handlePump);
  server.on("/api/pump/off", handlePumpOff);
  server.on("/api/run",      handleRun);
  server.on("/api/row",      handleRowStart);
  server.on("/api/stop",     handleStop);
  server.on("/api/logs",     handleLogs);
  server.on("/api/wifi",     handleWifi);
  server.on("/api/forget",   handleForget);
  server.on("/api/time",     handleTime);
  server.on("/api/cal",      handleCal);
  server.on("/api/timing",   handleTiming);
  server.on("/api/step",     handleStep);
  server.on("/api/tank",     handleTank);

  // captive portal: semua URL asing diarahkan ke dashboard
  server.onNotFound([]() {
    String uri = server.uri();
    if (uri.startsWith("/api/")) {
      server.send(404, "application/json", "{\"error\":\"not found\"}");
    } else {
      server.sendHeader("Location", "http://192.168.4.1/", true);
      server.send(302, "text/plain", "");
    }
  });

  server.begin();

  // OTA: update firmware lewat WiFi tanpa kabel
  ArduinoOTA.setHostname("spraybot");
  ArduinoOTA.setPassword("spraybot123");
  ArduinoOTA.begin();

  Serial.println("SprayBot siap.");
  Serial.println("Buka http://192.168.4.1 (mode hotspot)");
}

/* ============================================================
   LOOP
   ============================================================ */
void loop() {
  ArduinoOTA.handle();
  dns.processNextRequest();
  server.handleClient();

  motionTick();

  // lanjutkan sweep setelah jeda ujung (kecuali sedang fase jeda lahan)
  if (mode == MODE_SWEEP && !moving && sweepNext &&
      !(rowMode && rowPhase == 2) &&
      (int32_t)(millis() - sweepWaitMs) >= 0) {
    uint8_t n = sweepNext;
    sweepNext = 0;
    if (n == 1) startMove((long)maxSteps, intervalForDuration(upMs));
    else        startMove(0, intervalForDuration(downMs));
  }

  updateWater();
  pumpTick();
  buzzerTick();

  // mode lahan: bergantian aktif (semprot+gerak) <-> jeda (mati+diam)
  if (rowMode && rowPhase && (int32_t)(millis() - rowEndMs) >= 0) {
    if (rowPhase == 1) {
      stopPumpCycle();
      stopMotor();
      sweepNext = 0;
      rowPhase  = 2;
      rowEndMs  = millis() + rowGapMs;
    } else {
      rowDone++;
      if (rows > 0 && rowDone >= rows) {
        rowMode    = false;
        rowPhase   = 0;
        mode       = MODE_IDLE;
        sweepPhase = 0;
        sweepNext  = 0;
      } else {
        rowPhase = 1;
        rowEndMs = millis() + rowActiveMs;
        startPumpCycle();
        if (!moving) {
          if (sweepPhase == 2)
            startMove(0, intervalForDuration(downMs));
          else
            startMove((long)maxSteps, intervalForDuration(upMs));
        }
      }
    }
  }

  dhtTick();
  staTick();
  timeTick();

  // jog otomatis berhenti kalau ketahan > 180 detik (langkah penuh bisa 40 detik)
  if (mode == MODE_JOG && moving && (uint32_t)(millis() - jogStartMs) > 180000UL) {
    stopMotor();
    mode = MODE_IDLE;
  }

  // pengaman: homing tidak boleh jalan terus kalau limit switch tidak ada.
  // batas = waktu tempuh penuh + 15 detik
  uint32_t homeLimitMs = (uint32_t)((uint64_t)maxSteps * stepIntervalUs / 1000ULL) + 15000UL;
  if (mode == MODE_HOME && moving && (uint32_t)(millis() - jogStartMs) > homeLimitMs) {
    stopMotor();
    curPos = 0;
    mode = MODE_IDLE;
    Serial.println("Homing timeout - cek limit switch bawah!");
  }
}
