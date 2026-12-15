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
