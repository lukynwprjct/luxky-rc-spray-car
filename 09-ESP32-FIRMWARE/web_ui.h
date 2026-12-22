/* ============================================================
   web_ui.h  -  Halaman dashboard SprayBot (PROGMEM)

   Desain: diadaptasi dari "Corbel" (Code and Chill) - kartu kaca,
   pill tab, gauge setengah lingkaran, tile berwarna, donut, toast.
   Ditulis ulang jadi HTML/CSS/JS biasa supaya bisa dilayani langsung
   oleh ESP32 tanpa build step, React, atau Tailwind.

   Isi tetap fitur SprayBot: kontrol nozzle, kalibrasi, mode lahan,
   level air, riwayat. Tidak ada data contoh.
   ============================================================ */

static const char PAGE_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="id" data-theme="light" data-pal="pastel">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#e8eef2">
<title>SprayBot</title>
<style>
/* ---------- token: terang ---------- */
:root{
  --bg:#e8eef2; --ink:#14202a; --muted:#56666f; --faint:#7a8790;
  --card:#fbfcfd; --glass:rgba(255,255,255,.66); --glass2:rgba(255,255,255,.86);
  --line:rgba(20,32,42,.10); --line2:rgba(20,32,42,.18); --well:rgba(20,32,42,.055);
  --accent:#2a6f9a; --accent2:#8ec3ea; --accentsoft:#d6e8f5;
  --sky:#bcd9f2; --mint:#a7e1ca; --lemon:#f1e08f; --coral:#f6b4a3;
  --ok:#22735c; --oksoft:#d5eee4; --warn:#8a5a08; --warnsoft:#f6ead2;
  --bad:#b1412a; --badsoft:#f8e1da;
  --sh:0 1px 2px rgba(20,32,42,.05),0 16px 30px -20px rgba(20,32,42,.35);
  --sh2:0 20px 50px -18px rgba(20,40,56,.30);
  --r:20px;
}
/* ---------- token: gelap ---------- */
html[data-theme="dark"]{
  --bg:#0c1216; --ink:#e8eef1; --muted:#a7b3bb; --faint:#8d9aa3;
  --card:#18222a; --glass:rgba(255,255,255,.05); --glass2:rgba(255,255,255,.09);
  --line:rgba(255,255,255,.09); --line2:rgba(255,255,255,.17); --well:rgba(255,255,255,.07);
  --accent:#79b6e3; --accent2:#a9d2f1; --accentsoft:rgba(121,182,227,.16);
  --sky:#1d3448; --mint:#15382e; --lemon:#3a3318; --coral:#3d241e;
  --ok:#6fd3b0; --oksoft:rgba(111,211,176,.14); --warn:#e8bd62; --warnsoft:rgba(232,189,98,.14);
  --bad:#f2937c; --badsoft:rgba(242,147,124,.14);
  --sh:0 1px 0 rgba(255,255,255,.04) inset,0 18px 34px -22px rgba(0,0,0,.85);
  --sh2:0 24px 60px -20px rgba(0,0,0,.85);
}
/* ---------- palet ---------- */
html[data-pal="mono"]{
  --accent:#121212; --accent2:#a3a39e; --accentsoft:#e4e4e1;
  --sky:#e7e7e3; --mint:#f4f4f1; --lemon:#e2e2de; --coral:#d8d8d3;
}
html[data-pal="mono"][data-theme="dark"]{
  --accent:#ededeb; --accent2:#6c6c68; --accentsoft:rgba(255,255,255,.10);
  --sky:#242424; --mint:#1e1e1e; --lemon:#2e2e2a; --coral:#333330;
}
html[data-pal="ocean"]{
  --accent:#173f5f; --accent2:#9fcbef; --accentsoft:#d7e6f2;
  --sky:#9fcbef; --mint:#9fdce0; --lemon:#cfe3f5; --coral:#8fc6d6;
}
html[data-pal="ocean"][data-theme="dark"]{
  --accent:#5fb7e8; --accent2:#9fcbef; --accentsoft:rgba(95,183,232,.15);
  --sky:#173a52; --mint:#12393c; --lemon:#1d3448; --coral:#22404a;
}
html[data-pal="sage"]{
  --accent:#2f6b4f; --accent2:#9ccdb2; --accentsoft:#dcede3;
  --sky:#bfe0c4; --mint:#a9dcc6; --lemon:#ece2a8; --coral:#e9c9a7;
}
html[data-pal="sage"][data-theme="dark"]{
  --accent:#8fd1ad; --accent2:#b9e3c8; --accentsoft:rgba(143,209,173,.15);
  --sky:#1d3a2b; --mint:#153a2c; --lemon:#38341c; --coral:#3b2f22;
}

/* ---------- dasar ---------- */
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;padding:0}
html{background:var(--bg)}
body{
  color:var(--ink); background:transparent;
  font-family:system-ui,-apple-system,"Segoe UI",Roboto,"Helvetica Neue",sans-serif;
  font-size:14px;line-height:1.45;font-weight:500;
  font-variant-numeric:tabular-nums;-webkit-font-smoothing:antialiased;
  padding:0 0 calc(84px + env(safe-area-inset-bottom));
  min-height:100vh; min-height:100dvh;
  overflow-x:hidden;
}
/* mesh lembut di belakang, seperti Corbel */
body::before,body::after{
  content:'';position:fixed;z-index:-1;pointer-events:none;border-radius:50%;filter:blur(70px);
}
body::before{width:60vmax;height:60vmax;left:-20vmax;top:-24vmax;background:radial-gradient(closest-side,var(--sky),transparent 70%);opacity:.85}
body::after{width:70vmax;height:70vmax;right:-26vmax;bottom:-32vmax;background:radial-gradient(closest-side,var(--mint),transparent 70%);opacity:.8}
html[data-theme="dark"] body::before{opacity:.35}
html[data-theme="dark"] body::after{opacity:.28}

.app{width:100%;max-width:480px;margin:0 auto;padding:14px 14px 4px;display:flex;flex-direction:column;gap:12px}

/* ---------- header ---------- */
.top{display:flex;align-items:center;gap:10px;padding:2px 2px 0}
.brand{display:flex;align-items:center;gap:10px;min-width:0;flex:1}
.logo{
  width:40px;height:40px;border-radius:13px;flex:none;display:grid;place-items:center;
  background:linear-gradient(145deg,var(--accent2),var(--accent));
  color:#fff;font-weight:800;font-size:14px;letter-spacing:.5px;
  box-shadow:0 8px 18px -10px rgba(20,60,90,.9)
}
html[data-pal="mono"] .logo{background:linear-gradient(145deg,#3a3a3a,#121212)}
.brandtxt{min-width:0}
.brandtxt b{display:block;font-size:16px;font-weight:700;letter-spacing:-.2px;line-height:1.15}
.brandtxt small{display:block;font-size:11px;color:var(--muted);white-space:nowrap;overflow:hidden;text-overflow:ellipsis;max-width:200px}
.topbtns{display:flex;align-items:center;gap:7px}
.iconbtn{
  width:38px;height:38px;border-radius:50%;border:1px solid var(--line);
  background:var(--glass2);color:var(--ink);font-size:16px;line-height:1;
  display:grid;place-items:center;cursor:pointer;padding:0
}
.iconbtn:active{transform:scale(.94)}
.live{
  display:inline-flex;align-items:center;gap:7px;height:34px;padding:0 13px;border-radius:999px;
  background:var(--mint);color:#14202a;font-size:12.5px;font-weight:700;white-space:nowrap
}
html[data-theme="dark"] .live{background:var(--glass2);color:var(--ink)}
.live i{width:7px;height:7px;border-radius:50%;background:currentColor;box-shadow:0 0 0 0 currentColor;animation:ping 2.2s ease-out infinite}
@keyframes ping{0%{box-shadow:0 0 0 0 currentColor;opacity:.9}70%,100%{box-shadow:0 0 0 7px transparent;opacity:.65}}
.live.run{background:var(--accent);color:#fff}

/* ---------- pill tab ---------- */
.tabs{
  display:flex;gap:4px;padding:4px;border-radius:999px;
  background:var(--glass2);border:1px solid var(--line);box-shadow:var(--sh);
  overflow-x:auto;scrollbar-width:none;-webkit-overflow-scrolling:touch
}
.tabs::-webkit-scrollbar{display:none}
.tabs button{
  flex:1 0 auto;font:inherit;font-size:12.5px;font-weight:650;color:var(--muted);
  background:transparent;border:0;border-radius:999px;padding:9px 13px;cursor:pointer;
  white-space:nowrap;transition:background .2s,color .2s
}
.tabs button.on{background:var(--accent);color:#fff;box-shadow:0 6px 14px -8px rgba(20,60,90,.8)}
html[data-pal="mono"] .tabs button.on{background:#121212;color:#fff}
html[data-theme="dark"] .tabs button.on{color:#0c1216}

/* ---------- halaman ---------- */
.page{display:none;flex-direction:column;gap:12px}
.page.on{display:flex;animation:in .32s cubic-bezier(.16,1,.3,1)}
@keyframes in{from{opacity:0;transform:translateY(8px)}to{opacity:1;transform:none}}

/* ---------- kartu ---------- */
.card{
  background:var(--glass);border:1px solid var(--line);border-radius:var(--r);
  padding:15px;box-shadow:var(--sh);backdrop-filter:blur(10px)
}
.card.solid{background:var(--card)}
.cardhead{display:flex;align-items:center;gap:8px;justify-content:space-between;margin-bottom:12px}
.cardhead h2{font-size:14px;margin:0;font-weight:700;letter-spacing:-.1px}
.cardhead .h2sub{font-size:11.5px;color:var(--muted);font-weight:500;margin-left:auto}
.badge{font-size:10.5px;font-weight:700;padding:4px 9px;border-radius:999px;background:var(--well);color:var(--muted);text-transform:uppercase;letter-spacing:.4px}
.badge.act{background:var(--oksoft);color:var(--ok)}
.badge.warn{background:var(--warnsoft);color:var(--warn)}
.badge.bad{background:var(--badsoft);color:var(--bad)}

/* ---------- hero + gauge ---------- */
.hero{
  background:radial-gradient(120% 140% at 100% 0%,rgba(255,255,255,.26),transparent 62%),
             linear-gradient(150deg,rgba(0,0,0,.06),rgba(0,0,0,.46)),var(--accent);
  color:#f3f7f8;border:0;padding:16px
}
html[data-pal="mono"] .hero{background:linear-gradient(150deg,#1a1a1a,#0b0b0b)}
.hero .cardhead h2{color:#f3f7f8}
.hero .badge{background:rgba(255,255,255,.16);color:#f3f7f8}
.gauge{display:block;width:100%;max-width:300px;margin:2px auto 0;overflow:visible}
.gauge .tickn{transition:opacity .25s}
.gaugeval{display:flex;justify-content:center;align-items:baseline;gap:5px;margin-top:-26px}
.gaugeval b{font-size:40px;font-weight:700;letter-spacing:-1.6px;line-height:1}
.gaugeval small{font-size:15px;opacity:.8;font-weight:600}
.gaugemeta{display:flex;justify-content:space-between;gap:10px;margin-top:10px;font-size:11.5px;opacity:.85}
.gaugemeta b{font-weight:700}

/* ---------- tile ---------- */
.tiles{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.tile{
  border-radius:18px;padding:13px;min-width:0;color:#14202a;
  background:var(--sky);border:1px solid rgba(255,255,255,.35)
}
.tile.mint{background:var(--mint)} .tile.lemon{background:var(--lemon)} .tile.coral{background:var(--coral)}
html[data-theme="dark"] .tile{color:var(--ink);border-color:var(--line)}
.tile .lbl{font-size:11.5px;font-weight:650;opacity:.72;display:flex;gap:5px;align-items:center}
.tile .val{display:flex;align-items:baseline;gap:3px;margin-top:5px}
.tile .val b{font-size:25px;font-weight:700;letter-spacing:-.8px;line-height:1.05}
.tile .val i{font-style:normal;font-size:12px;font-weight:600;opacity:.7}
.tile .hint{font-size:11px;opacity:.65;margin-top:3px}
.tile .mini{height:6px;border-radius:99px;background:rgba(20,32,42,.13);margin-top:9px;overflow:hidden}
.tile .mini span{display:block;height:100%;border-radius:99px;background:rgba(20,32,42,.62);transition:width .4s ease}
html[data-theme="dark"] .tile .mini{background:rgba(255,255,255,.12)}
html[data-theme="dark"] .tile .mini span{background:var(--accent2)}

/* ---------- donut air ---------- */
.water{display:grid;grid-template-columns:104px minmax(0,1fr);gap:14px;align-items:center}
.donut{width:104px;height:104px;display:block}
.donut circle{transition:stroke-dashoffset .5s ease,stroke .3s}
.watertxt b{font-size:30px;font-weight:700;letter-spacing:-1px;line-height:1}
.watertxt small{display:block;font-size:12px;color:var(--muted);margin-top:2px}
.waterbar{height:7px;border-radius:99px;background:var(--well);margin-top:10px;overflow:hidden}
.waterbar span{display:block;height:100%;width:100%;border-radius:99px;background:var(--accent);transition:width .4s,background .3s}
.warnrow{display:flex;gap:6px;margin-top:9px;flex-wrap:wrap}
.tag{font-size:10.5px;font-weight:700;padding:3px 8px;border-radius:999px;background:var(--well);color:var(--muted)}
.tag.on{background:var(--badsoft);color:var(--bad)}

/* ---------- tombol ---------- */
.btn{
  appearance:none;border:1px solid var(--line2);background:var(--glass2);color:var(--ink);
  font:inherit;font-weight:650;font-size:13px;padding:11px 12px;border-radius:14px;
  cursor:pointer;display:inline-flex;align-items:center;justify-content:center;gap:7px;
  min-height:44px;touch-action:manipulation;transition:transform .08s,background .15s,opacity .15s
}
.btn:active{transform:scale(.975)}
.btn.primary{background:var(--accent);border-color:transparent;color:#fff;box-shadow:0 10px 22px -12px rgba(20,60,90,.95)}
html[data-theme="dark"] .btn.primary{color:#0c1216}
.btn.danger{background:var(--badsoft);border-color:transparent;color:var(--bad)}
.btn.ghost{background:transparent;color:var(--muted);font-weight:600}
.btn.big{min-height:52px;font-size:14.5px;border-radius:16px;width:100%}
.btn[disabled]{opacity:.42;pointer-events:none}
.row2{display:grid;grid-template-columns:1fr 1fr;gap:9px}
.row3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:9px}
.hold{user-select:none;-webkit-user-select:none;touch-action:none}

/* ---------- pad gerak ---------- */
.pad{display:grid;grid-template-columns:1fr 1fr;grid-template-areas:"up up" "down stop";gap:9px}
.pad .up{grid-area:up}.pad .down{grid-area:down}.pad .stop{grid-area:stop}
.pad button{
  border:1px solid var(--line2);background:var(--glass2);color:var(--ink);border-radius:18px;
  font:inherit;font-weight:700;cursor:pointer;padding:14px 10px;min-height:70px;
  display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;
  transition:transform .08s,background .15s
}
.pad button:active{transform:scale(.97);background:var(--well)}
.pad button b{font-size:20px;line-height:1}
.pad button small{font-size:11px;font-weight:600;color:var(--muted);letter-spacing:.3px;text-transform:uppercase}
.pad .stop{background:var(--badsoft);color:var(--bad);border-color:transparent}
.pad .stop small{color:var(--bad);opacity:.85}

/* ---------- chip langkah ---------- */
.steps{display:flex;gap:6px;margin-top:11px;flex-wrap:wrap}
.steps button{
  flex:1 1 0;min-width:60px;font:inherit;font-size:12px;font-weight:700;padding:9px 6px;
  border-radius:11px;border:1px solid var(--line2);background:transparent;color:var(--muted);cursor:pointer
}
.steps button.on{background:var(--accent);border-color:transparent;color:#fff}
html[data-theme="dark"] .steps button.on{color:#0c1216}

/* ---------- field ---------- */
.field{display:block;margin-bottom:11px}
.field>span{display:block;font-size:11.5px;font-weight:600;color:var(--muted);margin-bottom:5px}
.field input,.field select{
  width:100%;font:inherit;font-size:14px;font-weight:600;padding:11px 12px;border-radius:12px;
  border:1px solid var(--line2);background:var(--well);color:var(--ink);outline:none;
  appearance:none
}
.field input:focus,.field select:focus{border-color:var(--accent);box-shadow:0 0 0 3px var(--accentsoft)}
.field .unit{position:relative}
.field .unit input{padding-right:52px}
.field .unit i{position:absolute;right:12px;top:50%;transform:translateY(-50%);font-style:normal;font-size:12px;color:var(--faint);font-weight:600}

/* ---------- slider ---------- */
.slider{display:block;margin-top:4px}
.slider>span{display:flex;justify-content:space-between;font-size:11.5px;color:var(--muted);margin-bottom:6px}
.slider b{color:var(--ink);font-weight:700}
input[type=range]{-webkit-appearance:none;appearance:none;width:100%;height:26px;background:transparent;margin:0}
input[type=range]::-webkit-slider-runnable-track{height:6px;border-radius:99px;background:var(--well)}
input[type=range]::-webkit-slider-thumb{
  -webkit-appearance:none;width:22px;height:22px;border-radius:50%;background:var(--card);
  border:2px solid var(--accent);margin-top:-8px;box-shadow:0 2px 6px rgba(15,23,42,.22)
}
input[type=range]::-moz-range-track{height:6px;border-radius:99px;background:var(--well)}
input[type=range]::-moz-range-thumb{width:20px;height:20px;border:2px solid var(--accent);border-radius:50%;background:var(--card)}

/* ---------- catatan ---------- */
.note{
  font-size:11.5px;line-height:1.5;color:var(--muted);background:var(--well);
  border:1px dashed var(--line2);border-radius:12px;padding:10px 12px;margin-top:10px
}
.bar{height:8px;border-radius:99px;background:var(--well);margin-top:11px;overflow:hidden}
.bar span{display:block;height:100%;width:0;border-radius:99px;background:var(--accent);transition:width .3s linear}
.note b{color:var(--ink)}
.hint{font-size:11.5px;color:var(--muted);margin:8px 0 0}

/* ---------- tabel ---------- */
.tablewrap{overflow-x:auto;margin:0 -3px}
table{width:100%;border-collapse:collapse;font-size:11.5px}
th{text-align:left;color:var(--muted);font-weight:700;padding:7px 5px;border-bottom:1px solid var(--line2);white-space:nowrap;font-size:10.5px;text-transform:uppercase;letter-spacing:.4px}
td{padding:9px 5px;border-bottom:1px solid var(--line);white-space:nowrap}
tbody tr:last-child td{border-bottom:0}
.empty{text-align:center;color:var(--muted);padding:20px 0!important}

/* ---------- dock bawah ---------- */
.dock{
  position:fixed;left:0;right:0;bottom:0;z-index:60;
  padding:10px 14px calc(10px + env(safe-area-inset-bottom));
  background:linear-gradient(180deg,transparent,var(--bg) 34%);
  display:flex;justify-content:center;pointer-events:none
}
.dockin{
  pointer-events:auto;width:100%;max-width:452px;display:grid;grid-template-columns:1fr 1fr;gap:9px;
  background:var(--glass2);border:1px solid var(--line);border-radius:18px;padding:8px;
  box-shadow:var(--sh2);backdrop-filter:blur(14px)
}

/* ---------- toast ---------- */
#toast{
  position:fixed;left:50%;bottom:calc(88px + env(safe-area-inset-bottom));transform:translate(-50%,22px);
  background:#0f172a;color:#fff;font-size:13px;font-weight:600;padding:11px 16px;border-radius:13px;
  box-shadow:0 14px 34px -12px rgba(15,23,42,.6);opacity:0;pointer-events:none;
  transition:opacity .2s,transform .2s;max-width:88vw;text-align:center;z-index:99
}
#toast.on{opacity:.97;transform:translate(-50%,0)}
#toast.warn{background:#a16207}
#toast.err{background:#b91c1c}

/* ---------- setelan tampilan ---------- */
.palrow{display:grid;grid-template-columns:repeat(4,1fr);gap:7px}
.palrow button{
  font:inherit;border:1px solid var(--line2);background:transparent;border-radius:13px;
  padding:7px 5px;cursor:pointer;display:flex;flex-direction:column;align-items:center;gap:5px;
  font-size:10.5px;font-weight:700;color:var(--muted)
}
.palrow button.on{border-color:var(--ink);color:var(--ink);background:var(--well)}
.sw{display:grid;grid-template-columns:1fr 1fr;width:28px;height:28px;border-radius:9px;overflow:hidden;box-shadow:inset 0 0 0 1px rgba(0,0,0,.08)}
.sw i{display:block}
footer{text-align:center;font-size:10.5px;color:var(--faint);padding:2px 0 8px}
@media(max-width:360px){
  .brandtxt small{max-width:130px}
  .tile .val b{font-size:22px}
}
</style>
</head>
<body>
<div class="app">

  <header class="top">
    <div class="brand">
      <div class="logo">SB</div>
      <div class="brandtxt">
        <b>SprayBot</b>
        <small id="netinfo">menghubungkan…</small>
      </div>
    </div>
    <div class="topbtns">
      <button class="iconbtn" id="btnTheme" aria-label="Ganti tema terang/gelap">🌙</button>
      <div class="live" id="livePill"><i></i><span id="liveTxt">siaga</span></div>
    </div>
  </header>

  <nav class="tabs" id="tabs" role="tablist" aria-label="Halaman">
    <button data-tab="dash" class="on" role="tab">Dashboard</button>
    <button data-tab="kontrol" role="tab">Kontrol</button>
    <button data-tab="kalibrasi" role="tab">Kalibrasi</button>
    <button data-tab="lahan" role="tab">Lahan</button>
    <button data-tab="setelan" role="tab">Setelan</button>
  </nav>

  <!-- ================= DASHBOARD ================= -->
  <section class="page on" id="page-dash" role="tabpanel">

    <div class="card hero">
      <div class="cardhead">
        <h2>Tinggi nozzle</h2>
        <span class="badge" id="motBadge">idle</span>
      </div>
      <svg class="gauge" viewBox="0 0 220 132" aria-hidden="true">
        <defs>
          <linearGradient id="gaugeGrad" x1="0" x2="1">
            <stop offset="0" style="stop-color:var(--accent2)"/>
            <stop offset=".55" stop-color="#ffffff"/>
            <stop offset="1" style="stop-color:var(--coral)"/>
          </linearGradient>
        </defs>
        <g id="gaugeTicks" stroke="#ffffff" stroke-width="2" stroke-linecap="round"></g>
        <path d="M20 112 A90 90 0 0 1 200 112" fill="none" stroke="rgba(255,255,255,.18)" stroke-width="16" stroke-linecap="round"/>
        <path id="gaugeArc" d="M20 112 A90 90 0 0 1 200 112" fill="none" stroke="url(#gaugeGrad)" stroke-width="16" stroke-linecap="round"/>
        <circle id="gaugeKnob" cx="20" cy="112" r="9" fill="#14202a" stroke="#fff" stroke-width="3"/>
      </svg>
      <div class="gaugeval"><b id="gaugePct">0</b><small>%</small></div>
      <div class="gaugemeta">
        <span id="gaugeSteps">0 / 0 step</span>
        <span id="gaugeCm">siap</span>
      </div>
    </div>

    <div class="tiles">
      <article class="tile">
        <span class="lbl">Level air</span>
        <div class="val"><b id="tankPct">100</b><i>%</i></div>
        <div class="mini"><span id="tankBar"></span></div>
        <div class="hint" id="waterHint">level aman</div>
      </article>
      <article class="tile mint">
        <span class="lbl">Pompa</span>
        <div class="val"><b id="pumpState" style="font-size:20px">OFF</b></div>
        <div class="hint" id="pumpHint">siap</div>
      </article>
      <article class="tile lemon">
        <span class="lbl">Suhu udara</span>
        <div class="val"><b id="temp">--</b><i>°C</i></div>
        <div class="hint" id="tempHint">DHT22</div>
      </article>
      <article class="tile coral">
        <span class="lbl">Kelembapan</span>
        <div class="val"><b id="hum">--</b><i>%</i></div>
        <div class="hint" id="humHint">udara</div>
      </article>
    </div>

    <div class="card">
      <div class="cardhead">
        <h2>Tangki 5 liter</h2>
        <span id="waterState" style="font-size:11.5px;font-weight:600;color:var(--muted)">diisi penuh</span>
      </div>
      <div class="water">
        <svg class="donut" viewBox="0 0 120 120" aria-hidden="true">
          <circle cx="60" cy="60" r="50" fill="none" stroke-width="14" style="stroke:var(--well)"/>
          <circle id="waterArc" cx="60" cy="60" r="50" fill="none" stroke-width="14" style="stroke:var(--accent)"
                  stroke-linecap="round" transform="rotate(-90 60 60)"
                  stroke-dasharray="314.16" stroke-dashoffset="0"/>
        </svg>
        <div class="watertxt">
          <b><span id="waterPct">100</span>%</b>
          <small id="waterLeft">± 5,0 liter tersisa</small>
          <div class="waterbar"><span id="waterBar"></span></div>
          <div class="warnrow">
            <span class="tag" id="tagWarn">≤ 15% kuning</span>
            <span class="tag" id="tagCrit">≤ 5% merah</span>
          </div>
        </div>
      </div>
      <div class="row2" style="margin-top:12px">
        <button class="btn ghost" id="btnTankReset">Tangki diisi penuh</button>
        <button class="btn ghost" id="btnLog">Muat riwayat</button>
      </div>
    </div>

    <div class="card">
      <div class="cardhead"><h2>Riwayat penyemprotan</h2><span class="h2sub" id="clock" style="margin-left:auto;font-size:11.5px;color:var(--muted)">--:--</span></div>
      <div class="tablewrap">
        <table>
          <thead><tr>
            <th>Tanggal</th><th>Jam</th><th>Durasi</th><th>Suhu</th><th>Lembap</th><th>Tinggi</th>
          </tr></thead>
          <tbody id="logBody"><tr><td colspan="6" class="empty">Belum ada riwayat</td></tr></tbody>
        </table>
      </div>
    </div>

    <footer>SprayBot · ESP32 · <span class="fwv">v5.1</span></footer>
  </section>

  <!-- ================= KONTROL ================= -->
  <section class="page" id="page-kontrol" role="tabpanel">

    <div class="card">
      <div class="cardhead">
        <h2>Gerak nozzle</h2>
        <span class="badge" id="motBadge2">idle</span>
      </div>
      <div class="pad">
        <button class="up hold" id="btnUp"><b>▲</b><small>naik</small></button>
        <button class="down hold" id="btnDown"><b>▼</b><small>turun</small></button>
        <button class="stop" id="btnStop"><b>■</b><small>stop</small></button>
      </div>
      <div class="steps" id="stepChips">
        <button data-mm="1">1 mm</button>
        <button data-mm="5">5 mm</button>
        <button data-mm="10" class="on">10 mm</button>
        <button data-mm="50">50 mm</button>
        <button data-mm="100">100 mm</button>
      </div>
      <p class="hint">Tap = gerak sejauh pilihan di atas. Tahan = jalan terus, berhenti saat jari dilepas.</p>
      <label class="slider">
        <span>Kecepatan gerak <b id="spdVal">1200</b> step/detik</span>
        <input type="range" id="spd" min="200" max="4000" step="100" value="1200">
      </label>
    </div>

    <div class="card">
      <div class="cardhead">
        <h2>Putar selama</h2>
        <span class="badge" id="spinBadge">siap</span>
      </div>
      <p class="hint" style="margin-top:0">
        Motor berputar terus selama waktu yang kamu isi, lalu <b>berhenti sendiri</b>.
        Untuk tes belt dan cek apakah putaran sudah halus. Limit switch tetap dijaga.
      </p>
      <label class="field">
        <span>Lama putar</span>
        <div class="unit"><input type="number" id="spinSec" min="1" max="7200" step="1" inputmode="decimal" value="10"><i id="spinUnitLbl">detik</i></div>
      </label>
      <div class="steps" id="spinUnit">
        <button data-unit="s" class="on">detik</button>
        <button data-unit="m">menit</button>
        <button data-unit="h">jam</button>
      </div>
      <div class="row2" style="margin-top:10px">
        <button class="btn primary" id="btnSpinUp">▲ Putar naik</button>
        <button class="btn primary" id="btnSpinDown">▼ Putar turun</button>
      </div>
      <button class="btn ghost big" id="btnSpinStop" style="margin-top:9px">■ Berhenti putar</button>
      <div class="bar"><span id="spinBar"></span></div>
      <p class="hint" id="spinHint">siap · 1.200 step/detik</p>
    </div>

    <div class="card">
      <div class="cardhead">
        <h2>Penyiraman</h2>
        <span class="badge" id="runBadge">siap</span>
      </div>
      <button class="btn primary big" id="btnRun">▶ Jalankan — pompa + stepper</button>
      <div style="height:9px"></div>
      <button class="btn danger big" id="btnStopAll">■ Stop semua</button>
      <p class="hint" id="runHint">Pompa 10 dtk · naik 40s · turun 38s</p>
    </div>

    <div class="card">
      <div class="cardhead"><h2>Tes pompa</h2><span class="badge">manual</span></div>
      <label class="field">
        <span>Lama pompa menyala</span>
        <div class="unit"><input type="number" id="pumpSec" min="1" max="600" inputmode="numeric" value="10"><i>detik</i></div>
      </label>
      <div class="steps" id="pumpChips">
        <button data-s="5">5s</button>
        <button data-s="10">10s</button>
        <button data-s="15">15s</button>
        <button data-s="20">20s</button>
        <button data-s="30">30s</button>
        <button data-s="60">60s</button>
      </div>
      <div class="row2" style="margin-top:10px">
        <button class="btn" id="btnPump">Nyalakan pompa</button>
        <button class="btn ghost" id="btnPumpOff">Matikan</button>
      </div>
    </div>

    <footer>SprayBot · ESP32 · <span class="fwv">v5.1</span></footer>
  </section>

  <!-- ================= KALIBRASI ================= -->
  <section class="page" id="page-kalibrasi" role="tabpanel">

    <div class="card">
      <div class="cardhead">
        <h2>Durasi gerak</h2>
        <span class="badge" id="calBadge">tersimpan</span>
      </div>
      <div class="steps" id="unitChips">
        <button data-unit="s" class="on">detik</button>
        <button data-unit="m">menit</button>
      </div>
      <label class="field" style="margin-top:11px">
        <span>Naik penuh — bawah ke atas</span>
        <div class="unit"><input type="number" id="upSec" min="0.5" max="9600" step="0.5" inputmode="decimal" value="40"><i id="unitUpLbl">detik</i></div>
      </label>
      <label class="field">
        <span>Turun penuh — atas ke bawah</span>
        <div class="unit"><input type="number" id="downSec" min="0.5" max="9600" step="0.5" inputmode="decimal" value="38"><i id="unitDownLbl">detik</i></div>
      </label>
      <label class="field">
        <span>Jeda di ujung atas/bawah</span>
        <div class="unit"><input type="number" id="dwellSec" min="0" max="30" step="0.1" inputmode="decimal" value="0.4"><i>detik</i></div>
      </label>
      <p class="hint" id="timingHint">Naik 40s · turun 38s</p>
      <div class="note">
        Ukur dengan stopwatch: tekan <b>Home</b> (paling bawah), lalu <b>Naik</b> sampai mentok atas.
        Isi durasi itu di sini. Motor tidak bisa lebih cepat dari <b id="minMove">12</b> detik penuh.
      </div>
    </div>

    <div class="card">
      <div class="cardhead"><h2>Pompa &amp; jumlah pass</h2></div>
      <label class="field">
        <span>Pompa nyala</span>
        <div class="unit"><input type="number" id="pumpOnSec" min="0.2" max="600" step="0.2" inputmode="decimal" value="5"><i>detik</i></div>
      </label>
      <label class="field">
        <span>Pompa mati (jeda tetes)</span>
        <div class="unit"><input type="number" id="pumpOffSec" min="0" max="600" step="0.2" inputmode="decimal" value="2"><i>detik</i></div>
      </label>
      <label class="field">
        <span>Jumlah bolak-balik</span>
        <div class="unit"><input type="number" id="passes" min="1" max="99" step="1" inputmode="numeric" value="1"><i>pass</i></div>
      </label>
      <button class="btn primary big" id="btnSaveTiming">Simpan kalibrasi</button>
    </div>

    <div class="card">
      <div class="cardhead"><h2>Titik nol &amp; tinggi maksimum</h2></div>
      <div class="row2">
        <button class="btn ghost" id="btnHome">⌂ Home (nol)</button>
        <button class="btn ghost" id="btnSetMax">⇧ Set max di sini</button>
      </div>
      <div class="note">
        <b>Home</b> menurunkan nozzle sampai limit bawah dan menganggapnya 0%.
        <b>Set max</b> menyimpan posisi sekarang sebagai 100% — naikkan nozzle setinggi tanaman
        (1–1,5 m) dulu, baru tekan.
      </div>
    </div>

    <footer>SprayBot · ESP32 · <span class="fwv">v5.1</span></footer>
  </section>

  <!-- ================= LAHAN ================= -->
  <section class="page" id="page-lahan" role="tabpanel">

    <div class="card">
      <div class="cardhead">
        <h2>Mode lahan</h2>
        <span class="badge" id="rowBadge">off</span>
      </div>
      <p class="hint" style="margin-top:0">
        Nozzle menyemprot sambil bergerak selama fase <b>aktif</b>, lalu pompa mati dan nozzle diam
        selama fase <b>jeda</b>. Cocok kalau jarak antar-tanaman tidak rapat.
      </p>
      <label class="field">
        <span>Fase aktif — ada tanaman</span>
        <div class="unit"><input type="number" id="rowActiveSec" min="0.5" max="3600" step="0.5" inputmode="decimal" value="30"><i>detik</i></div>
      </label>
      <label class="field">
        <span>Fase jeda — tanpa tanaman</span>
        <div class="unit"><input type="number" id="rowGapSec" min="0" max="3600" step="0.5" inputmode="decimal" value="10"><i>detik</i></div>
      </label>
      <label class="field">
        <span>Jumlah baris</span>
        <div class="unit"><input type="number" id="rowCount" min="0" max="999" step="1" inputmode="numeric" value="0"><i>0 = terus</i></div>
      </label>
      <p class="hint" id="rowHint">aktif 30s · jeda 10s · terus sampai stop</p>
      <div class="row2" style="margin-top:12px">
        <button class="btn primary" id="btnRowStart">▶ Mulai</button>
        <button class="btn ghost" id="btnSaveRow">Simpan</button>
      </div>
    </div>

    <div class="card">
      <div class="cardhead"><h2>Urutan kerja</h2></div>
      <div class="note" style="margin-top:0">
        <b>1.</b> Isi tangki, hidupkan pompa sebentar untuk buang udara.<br>
        <b>2.</b> Tekan Home, lalu naikkan nozzle setinggi tanaman dan tekan Set max.<br>
        <b>3.</b> Isi durasi naik/turun di tab Kalibrasi, simpan.<br>
        <b>4.</b> Mulai mode lahan. Tekan <b>Stop semua</b> kapan saja untuk berhenti.
      </div>
    </div>

    <footer>SprayBot · ESP32 · <span class="fwv">v5.1</span></footer>
  </section>

  <!-- ================= SETELAN ================= -->
  <section class="page" id="page-setelan" role="tabpanel">

    <div class="card">
      <div class="cardhead">
        <h2>Tampilan</h2>
        <span class="badge act" id="themeBadge">terang</span>
      </div>
      <div class="row2" style="margin-bottom:12px">
        <button class="btn" id="btnLight">☀ Terang</button>
        <button class="btn ghost" id="btnDark">🌙 Gelap</button>
      </div>
      <span class="field"><span>Palet warna</span></span>
      <div class="palrow" id="palRow">
        <button data-pal="mono"><span class="sw"><i style="background:#121212"></i><i style="background:#ffffff"></i><i style="background:#e2e2de"></i><i style="background:#a6a6a1"></i></span>Mono</button>
        <button data-pal="pastel"><span class="sw"><i style="background:#bcd9f2"></i><i style="background:#a7e1ca"></i><i style="background:#f1e08f"></i><i style="background:#f6b4a3"></i></span>Pastel</button>
        <button data-pal="ocean"><span class="sw"><i style="background:#173f5f"></i><i style="background:#9fcbef"></i><i style="background:#9fdce0"></i><i style="background:#8fc6d6"></i></span>Ocean</button>
        <button data-pal="sage"><span class="sw"><i style="background:#2f6b4f"></i><i style="background:#bfe0c4"></i><i style="background:#ece2a8"></i><i style="background:#e9c9a7"></i></span>Sage</button>
      </div>
      <p class="hint">Pilihan disimpan di HP ini, jadi tidak mengubah setelan ESP32.</p>
    </div>

    <div class="card">
      <div class="cardhead">
        <h2>WiFi</h2>
        <span class="badge" id="staBadge">hotspot</span>
      </div>
      <form id="wifiForm">
        <label class="field">
          <span>Nama WiFi (SSID)</span>
          <input id="ssid" autocomplete="off" autocapitalize="off" spellcheck="false" placeholder="WiFi rumah / lokasi kerja">
        </label>
        <label class="field">
          <span>Password WiFi</span>
          <input id="pass" type="password" autocomplete="off" placeholder="kosongkan kalau tanpa password">
        </label>
        <button class="btn primary big" type="submit">Simpan &amp; restart</button>
      </form>
      <div class="row2" style="margin-top:9px">
        <button class="btn ghost" id="btnTime">Sinkron jam dari HP</button>
        <button class="btn ghost" id="btnForget">Lupakan WiFi</button>
      </div>
      <div class="note" id="netNote">
        Sambungkan HP ke hotspot <b>SprayBot-XXXX</b>, lalu buka <b>192.168.4.1</b>.
        Kalau WiFi rumah tersimpan dan gagal tersambung, hotspot tetap hidup sebagai cadangan.
      </div>
    </div>

    <div class="card">
      <div class="cardhead"><h2>Tentang</h2></div>
      <div class="note" style="margin-top:0">
        <b>SprayBot <span class="fwv">v5.1</span></b> · ESP32 · stepper NEMA 23 + driver TB6600 · tangki 5 L.<br>
        Satu motor di tengah memutar belt, kedua nozzle bergerak berlawanan arah
        (kanan turun saat kiri naik). Batas atas/bawah dibaca dari limit switch, bukan dari hitungan langkah.
      </div>
    </div>

    <footer>SprayBot · ESP32 · <span class="fwv">v5.1</span></footer>
  </section>

</div>

<div class="dock">
  <div class="dockin">
    <button class="btn primary" id="btnRun2">▶ Jalankan</button>
    <button class="btn danger" id="btnStop2">■ Stop</button>
  </div>
</div>

<div id="toast"></div>

<script>
/* ============================================================
   Bagian JS. Semua angka datang dari /api/status; tidak ada data
   contoh. Prinsip yang dijaga:
   - field yang sedang diketik / sudah diubah tidak boleh ditimpa
   - satu perintah pada satu waktu (ESP32 hanya punya 1 koneksi)
   - setiap permintaan punya batas waktu
   ============================================================ */
const $ = function (id) { return document.getElementById(id); };
const LS = (function () {
  try { localStorage.setItem('_t', '1'); localStorage.removeItem('_t'); return localStorage; }
  catch (e) { const m = {}; return { getItem: function (k) { return m[k] || null; }, setItem: function (k, v) { m[k] = v; } }; }
})();

/* ---------- tema & palet ---------- */
function applyLook() {
  const th = LS.getItem('sb-theme') || 'light';
  const pal = LS.getItem('sb-pal') || 'pastel';
  document.documentElement.setAttribute('data-theme', th);
  document.documentElement.setAttribute('data-pal', pal);
  $('btnTheme').textContent = (th === 'dark') ? '☀' : '🌙';
  $('themeBadge').textContent = (th === 'dark') ? 'gelap' : 'terang';
  $('btnLight').className = 'btn' + (th === 'dark' ? ' ghost' : '');
  $('btnDark').className = 'btn' + (th === 'dark' ? '' : ' ghost');
  const ps = $('palRow').querySelectorAll('button');
  for (let i = 0; i < ps.length; i++) {
    ps[i].className = (ps[i].getAttribute('data-pal') === pal) ? 'on' : '';
  }
  const meta = document.querySelector('meta[name=theme-color]');
  if (meta) meta.setAttribute('content', th === 'dark' ? '#0c1216' : '#e8eef2');
}
function setTheme(th) { LS.setItem('sb-theme', th); applyLook(); }
function setPal(p) { LS.setItem('sb-pal', p); applyLook(); }

/* ---------- tab ---------- */
function setTab(name) {
  const bs = $('tabs').querySelectorAll('button');
  for (let i = 0; i < bs.length; i++) bs[i].className = (bs[i].getAttribute('data-tab') === name) ? 'on' : '';
  const ps = document.querySelectorAll('.page');
  for (let i = 0; i < ps.length; i++) ps[i].className = (ps[i].id === 'page-' + name) ? 'page on' : 'page';
  LS.setItem('sb-tab', name);
  window.scrollTo({ top: 0, behavior: 'smooth' });
}

/* ---------- HTTP ---------- */
let cmdBusy = 0;
function api(path, ms) {
  const lim = ms || 5000;
  let ac = null;
  try { ac = ('AbortController' in window) ? new AbortController() : null; } catch (e) { ac = null; }
  const t = ac ? setTimeout(function () { ac.abort(); }, lim) : null;
  const opt = { cache: 'no-store' };
  if (ac) opt.signal = ac.signal;
  return fetch(path, opt)
    .then(function (r) { return r.json(); })
    .catch(function () { return null; })
    .then(function (v) { if (t) clearTimeout(t); return v; });
}
function cmd(path, ms) {
  cmdBusy++;
  return api(path, ms || 8000).then(function (v) { cmdBusy--; return v; },
                                     function (e) { cmdBusy--; throw e; });
}

/* ---------- toast ---------- */
let toastTimer = null;
function toast(msg, kind) {
  const el = $('toast');
  el.textContent = msg;
  el.className = 'on' + (kind ? ' ' + kind : '');
  if (toastTimer) clearTimeout(toastTimer);
  toastTimer = setTimeout(function () { el.className = ''; }, 2400);
}

/* ---------- field: jangan ditimpa ---------- */
const dirty = {};
const CAL_FIELDS = { upSec:1, downSec:1, dwellSec:1, pumpOnSec:1, pumpOffSec:1, passes:1, rowActiveSec:1, rowGapSec:1, rowCount:1 };
document.addEventListener('input', function (e) {
  const t = e.target;
  if (!t || t.tagName !== 'INPUT' || !t.id) return;
  dirty[t.id] = 1;
  if (CAL_FIELDS[t.id]) {
    const b = $('calBadge');
    if (b) { b.textContent = 'belum disimpan'; b.className = 'badge warn'; }
  }
});
function setIf(id, val) {
  const el = $(id);
  if (!el) return;
  if (document.activeElement === el) return;
  if (dirty[id]) return;
  const v = String(val);
  if (el.value !== v) el.value = v;
}
const sec1 = function (ms) { return Math.round(ms / 100) / 10; };

/* ---------- satuan durasi naik/turun: detik atau menit ---------- */
let UNIT = LS.getItem('sb-unit') || 's';        // 's' = detik, 'm' = menit
function toUnit(ms) {                            // milidetik -> angka yang ditampilkan
  if (UNIT === 'm') return Math.round(ms / 600) / 100;   // 40 000 ms -> 0,67
  return sec1(ms);
}
function fromUnit(v) {                           // angka yang diketik -> detik
  const n = parseFloat(v) || 0;
  return UNIT === 'm' ? n * 60 : n;
}
function unitName() { return UNIT === 'm' ? 'menit' : 'detik'; }
function paintUnit() {
  const bs = $('unitChips').querySelectorAll('button');
  for (let i = 0; i < bs.length; i++) bs[i].className = (bs[i].getAttribute('data-unit') === UNIT) ? 'on' : '';
  $('unitUpLbl').textContent = unitName();
  $('unitDownLbl').textContent = unitName();
  const mx = (UNIT === 'm') ? 160 : 9600;
  $('upSec').max = mx; $('downSec').max = mx;
  $('upSec').step = (UNIT === 'm') ? 0.05 : 0.5;
  $('downSec').step = (UNIT === 'm') ? 0.05 : 0.5;
  for (const k in dirty) delete dirty[k];       // nilai lama dalam satuan lama
  if (S) { setIf('upSec', toUnit(S.upMs || 40000)); setIf('downSec', toUnit(S.downMs || 38000)); }
}
const nf = function (n) { return Math.round(n).toLocaleString('id-ID'); };

/* ---------- gauge ---------- */
const ARC_LEN = Math.PI * 90;
const TICKS = 31;
let tickNodes = [];
(function buildGauge() {
  const g = $('gaugeTicks');
  if (!g) return;
  let html = '';
  for (let i = 0; i < TICKS; i++) {
    const a = Math.PI - (i / (TICKS - 1)) * Math.PI;
    const r1 = 104, r2 = (i % 5 === 0) ? 114 : 109;
    const x1 = 110 + r1 * Math.cos(a), y1 = 112 - r1 * Math.sin(a);
    const x2 = 110 + r2 * Math.cos(a), y2 = 112 - r2 * Math.sin(a);
    html += '<line class="tickn" x1="' + x1.toFixed(1) + '" y1="' + y1.toFixed(1) +
            '" x2="' + x2.toFixed(1) + '" y2="' + y2.toFixed(1) + '" opacity="0.22"/>';
  }
  g.innerHTML = html;
  tickNodes = g.querySelectorAll('line');
  const arc = $('gaugeArc');
  if (arc) arc.setAttribute('stroke-dasharray', ARC_LEN.toFixed(2));
})();

function drawGauge(p) {
  const v = Math.max(0, Math.min(100, p));
  const arc = $('gaugeArc');
  if (arc) arc.setAttribute('stroke-dashoffset', (ARC_LEN * (1 - v / 100)).toFixed(2));
  const a = Math.PI - (v / 100) * Math.PI;
  const kx = 110 + 90 * Math.cos(a), ky = 112 - 90 * Math.sin(a);
  const knob = $('gaugeKnob');
  if (knob) { knob.setAttribute('cx', kx.toFixed(1)); knob.setAttribute('cy', ky.toFixed(1)); }
  const lit = v > 0.5 ? Math.round((v / 100) * (TICKS - 1)) : -1;
  for (let i = 0; i < tickNodes.length; i++) {
    tickNodes[i].setAttribute('opacity', i <= lit ? '0.85' : '0.22');
  }
}

/* ---------- donut air ---------- */
const DONUT_LEN = 2 * Math.PI * 50;
function drawWater(p, low, crit) {
  const v = Math.max(0, Math.min(100, p));
  const arc = $('waterArc');
  if (arc) {
    arc.setAttribute('stroke-dasharray', DONUT_LEN.toFixed(2));
    arc.setAttribute('stroke-dashoffset', (DONUT_LEN * (1 - v / 100)).toFixed(2));
    if (arc.style) arc.style.stroke = crit ? 'var(--bad)' : (low ? 'var(--warn)' : 'var(--accent)');
  }
  $('waterPct').textContent = Math.round(v);
  $('waterBar').style.width = v + '%';
  $('waterBar').style.background = crit ? 'var(--bad)' : (low ? 'var(--warn)' : 'var(--accent)');
  $('waterLeft').textContent = '± ' + (v * 0.05).toFixed(1).replace('.', ',') + ' liter tersisa';
}

/* ---------- status ---------- */
let S = null;

function applyStatus(s) {
  if (!s) return;
  S = s;
  const low = !!s.water;          // pelampung: air kritis
  const warn = !!s.waterWarn;
  const pctv = Math.max(0, Math.min(100, s.pct || 0));

  drawGauge(pctv);
  $('gaugePct').textContent = Math.round(pctv);
  $('gaugeSteps').textContent = nf(s.pos || 0) + ' / ' + nf(s.max || 0) + ' step';
  $('gaugeCm').textContent = s.moving
    ? (s.dir > 0 ? 'bergerak naik' : 'bergerak turun')
    : 'diam';

  // badge gerak
  let mtxt = s.moving ? (s.dir > 0 ? 'naik' : 'turun') : 'idle';
  const mcls = 'badge' + (s.moving ? ' act' : '');
  if (s.spin) { mtxt = 'putar'; }
  $('motBadge').textContent = mtxt;  $('motBadge').className = mcls;
  $('motBadge2').textContent = mtxt; $('motBadge2').className = mcls;

  // tile
  $('temp').textContent = (s.temp === null || s.temp === undefined) ? '--' : s.temp.toFixed(1).replace('.', ',');
  $('hum').textContent = (s.hum === null || s.hum === undefined) ? '--' : Math.round(s.hum);
  $('tankPct').textContent = (s.tankPct === undefined) ? 100 : s.tankPct;
  $('tankBar').style.width = Math.max(0, Math.min(100, s.tankPct === undefined ? 100 : s.tankPct)) + '%';
  $('pumpState').textContent = s.pump ? 'ON' : 'OFF';
  $('pumpState').style.color = s.pump ? 'var(--ok)' : '';
  $('pumpHint').textContent = s.pump ? ('sisa ' + s.left + ' dtk') : 'siap';

  // air
  const tp = (s.tankPct === undefined) ? 100 : s.tankPct;
  const crit = low || tp <= 5;
  drawWater(tp, warn || tp <= 15, crit);
  $('waterState').textContent = crit ? 'kritis — isi air' : (warn || tp <= 15 ? 'sisa sedikit' : 'level aman');
  $('waterState').style.color = crit ? 'var(--bad)' : (warn || tp <= 15 ? 'var(--warn)' : 'var(--muted)');
  $('waterHint').textContent = crit ? 'AIR KRITIS' : (warn || tp <= 15 ? 'sisa sedikit' : 'level aman');
  $('tempHint').textContent = (s.temp === null || s.temp === undefined) ? 'sensor belum ada' : 'DHT22';
  $('tagWarn').className = 'tag' + ((warn || tp <= 15) ? ' on' : '');
  $('tagCrit').className = 'tag' + (crit ? ' on' : '');

  // jam & jaringan
  if (s.epoch > 1600000000) {
    const d = new Date(s.epoch * 1000);
    const hh = ('0' + d.getHours()).slice(-2), mm = ('0' + d.getMinutes()).slice(-2);
    if ($('clock')) $('clock').textContent = hh + ':' + mm;
  }
  if (s.fw) {
    var fws = document.querySelectorAll('.fwv');
    for (var fi = 0; fi < fws.length; fi++) fws[fi].textContent = 'v' + s.fw;
  }
  $('netinfo').textContent = s.sta ? (s.ssid + ' · ' + s.ip) : ('Hotspot ' + s.ap + ' · 192.168.4.1');
  $('staBadge').textContent = s.sta ? 'online' : 'hotspot';
  $('staBadge').className = 'badge' + (s.sta ? ' act' : '');

  // status besar di header
  const running = s.mode === 3;
  const liveRow = !!s.rowMode;
  $('liveTxt').textContent = running ? 'menyemprot'
                          : s.spin ? 'memutar'
                          : (liveRow ? 'mode lahan' : 'siaga');
  $('livePill').className = 'live' + (running || liveRow || s.spin ? ' run' : '');

  // run / lahan
  $('runBadge').textContent = running ? 'berjalan' : 'siap';
  $('runBadge').className = 'badge' + (running ? ' act' : '');
  $('rowBadge').textContent = liveRow ? (s.rowPhase === 2 ? 'jeda' : 'aktif') : 'off';

  // putar berdurasi
  const spOn = !!s.spin;
  $('spinBadge').textContent = spOn ? (Math.round(s.spinLeft || 0) + ' dtk') : 'siap';
  $('spinBadge').className = 'badge' + (spOn ? ' act' : '');
  $('spinBar').style.width = Math.max(0, Math.min(100, s.spinPct || 0)) + '%';
  if (spOn) {
    $('spinHint').textContent = 'berputar · sisa ' + fmtSec(Math.round(s.spinLeft || 0));
  } else if (document.activeElement !== $('spinSec')) {
    $('spinHint').textContent = 'siap · ' + nf(s.spUp || 1200) + ' step/detik';
  }
  $('btnSpinUp').disabled   = spOn || running;
  $('btnSpinDown').disabled = spOn || running;
  $('btnSpinStop').disabled = !spOn;
  $('rowBadge').className = 'badge' + (liveRow ? (s.rowPhase === 2 ? ' warn' : ' act') : '');

  // sinkron field
  setIf('upSec', toUnit(s.upMs || 40000));
  setIf('downSec', toUnit(s.downMs || 38000));
  setIf('dwellSec', sec1(s.dwellMs || 400));
  setIf('pumpOnSec', sec1(s.pumpOnMs || 5000));
  setIf('pumpOffSec', sec1(s.pumpOffMs || 2000));
  setIf('passes', s.passes || 1);
  setIf('rowActiveSec', sec1(s.rowActiveMs || 30000));
  setIf('rowGapSec', sec1(s.rowGapMs || 10000));
  setIf('rowCount', s.rows || 0);

  // durasi efektif (yang benar-benar terjadi)
  const efU = s.effUpMs || s.upMs || 40000;
  const efD = s.effDownMs || s.downMs || 38000;
  let ket = 'Naik ' + sec1(efU).toString().replace('.', ',') + 's · turun ' +
            sec1(efD).toString().replace('.', ',') + 's';
  if (efU > (s.upMs || 40000) + 300 || efD > (s.downMs || 38000) + 300) {
    ket += ' · dibatasi kecepatan motor';
  }
  $('timingHint').textContent = ket;

  if (s.max && s.minStepUs) {
    $('minMove').textContent = sec1((s.max * s.minStepUs) / 1000).toString().replace('.', ',');
  }
  $('runHint').textContent = 'Pompa ' + sec1(s.pumpOnMs || 5000) + 's/' + sec1(s.pumpOffMs || 2000) +
    's · naik ' + sec1(efU) + 's · turun ' + sec1(efD) + 's';

  $('rowHint').textContent = 'aktif ' + sec1(s.rowActiveMs || 30000) + 's · jeda ' +
    sec1(s.rowGapMs || 10000) + 's · ' + ((s.rows || 0) === 0 ? 'terus sampai stop' : (s.rows + ' baris'));

  // slider kecepatan hanya disetel sekali / kalau tidak disentuh
  if (document.activeElement !== $('spd') && !dirty['spd']) {
    $('spd').value = s.spUp || 1200;
  }
  $('spdVal').textContent = nf(s.spUp || 1200);

  // tombol
  $('btnUp').disabled = running;
  $('btnDown').disabled = running;
  $('btnStop').disabled = false;
  $('btnRun').disabled = running || low;
  $('btnRun2').disabled = running || low;
  $('btnPump').disabled = low;
  $('btnRowStart').disabled = low;

}

let refreshing = false;
function refresh() {
  if (refreshing || cmdBusy) return;
  refreshing = true;
  api('/api/status')
    .then(function (s) { if (s) applyStatus(s); })
    .finally(function () { refreshing = false; });
}

/* ---------- jog: tap = langkah, tahan = jalan ---------- */
const MM_PER_STEP = 0.025;         // 40 langkah = 1 mm (1/8 microstep + pulley GT2 20T)
let STEP_MM = parseFloat(LS.getItem('sb-step') || '10');
const HOLD_MS = 220;

function stepCount(mm) { return Math.max(1, Math.round(mm / MM_PER_STEP)); }

function hold(btn, dir) {
  const sign = (dir === 'up') ? 1 : -1;
  let timer = null, active = false;

  function start(e) {
    e.preventDefault();
    if (btn.setPointerCapture) { try { btn.setPointerCapture(e.pointerId); } catch (x) {} }
    active = true;
    timer = setTimeout(function () {
      timer = null;
      if (active) cmd('/api/jog?d=' + dir);
    }, HOLD_MS);
  }
  function end() {
    if (!active) return;
    active = false;
    if (timer) {                    // tap pendek -> langkah pasti
      clearTimeout(timer); timer = null;
      cmd('/api/step?n=' + stepCount(STEP_MM) + '&d=' + sign + '&sps=1000');
    } else {                        // tahan -> berhenti
      cmd('/api/jog?d=stop');
    }
  }
  btn.addEventListener('pointerdown', start);
  btn.addEventListener('pointerup', end);
  btn.addEventListener('pointerleave', end);
  btn.addEventListener('pointercancel', end);
  btn.addEventListener('contextmenu', function (e) { e.preventDefault(); });
}
hold($('btnUp'), 'up');
hold($('btnDown'), 'down');

$('btnStop').onclick = function () { cmd('/api/jog?d=stop'); };
$('btnStop2').onclick = function () { cmd('/api/stop').then(function (r) { toast('Semua berhenti', 'ok'); }); };

/* ---------- pilih langkah ---------- */
function paintSteps() {
  const bs = $('stepChips').querySelectorAll('button');
  for (let i = 0; i < bs.length; i++) {
    bs[i].className = (parseFloat(bs[i].getAttribute('data-mm')) === STEP_MM) ? 'on' : '';
  }
}
$('stepChips').onclick = function (e) {
  const b = e.target.closest('button');
  if (!b) return;
  STEP_MM = parseFloat(b.getAttribute('data-mm'));
  LS.setItem('sb-step', String(STEP_MM));
  paintSteps();
};

/* ---------- kecepatan ---------- */
let spdTimer = null;
$('spd').addEventListener('input', function () {
  dirty['spd'] = 1;
  $('spdVal').textContent = nf($('spd').value);
  if (spdTimer) clearTimeout(spdTimer);
  spdTimer = setTimeout(function () {
    const v = $('spd').value;
    cmd('/api/speed?up=' + v + '&down=' + v);
  }, 350);
});

/* ---------- kalibrasi ---------- */
function saveTiming() {
  const q = 'up=' + fromUnit($('upSec').value || 40) +
            '&down=' + fromUnit($('downSec').value || 38) +
            '&dwell=' + ($('dwellSec').value || 0.4) +
            '&on=' + ($('pumpOnSec').value || 5) +
            '&off=' + ($('pumpOffSec').value || 2) +
            '&passes=' + ($('passes').value || 1) +
            '&active=' + ($('rowActiveSec').value || 30) +
            '&gap=' + ($('rowGapSec').value || 10) +
            '&rows=' + ($('rowCount').value || 0);
  return cmd('/api/timing?' + q).then(function (r) {
    if (r && r.ok) {
      for (const k in dirty) delete dirty[k];
      const b = $('calBadge');
      if (b) { b.textContent = 'tersimpan'; b.className = 'badge'; }
    }
    return r;
  });
}

function cekDurasi(r) {
  if (!r || !r.ok) { toast('Gagal menyimpan — coba lagi', 'err'); return; }
  const mUp = fromUnit($('upSec').value) * 1000;
  const mDn = fromUnit($('downSec').value) * 1000;
  const efU = r.effUpMs || mUp, efD = r.effDownMs || mDn;
  if (Math.max(Math.abs(efU - mUp), Math.abs(efD - mDn)) > 300) {
    toast('Terlalu cepat — dipakai ' + sec1(efU) + 's naik / ' + sec1(efD) + 's turun', 'warn');
  } else {
    toast('Kalibrasi disimpan', 'ok');
  }
}
$('btnSaveTiming').onclick = function () { saveTiming().then(cekDurasi); };
$('btnSaveRow').onclick = function () {
  saveTiming().then(function (r) { if (r && r.ok) toast('Kalibrasi lahan disimpan', 'ok'); });
};

$('btnRowStart').onclick = function () {
  saveTiming().then(function () {
    return cmd('/api/row');
  }).then(function (r) {
    toast(r && r.ok ? 'Mode lahan dimulai' : 'Tidak bisa mulai', r && r.ok ? 'ok' : 'err');
  });
};

$('btnHome').onclick = function () {
  if (confirm('Turunkan nozzle sampai limit bawah dan anggap 0%?')) cmd('/api/home');
};
$('btnSetMax').onclick = function () {
  if (confirm('Simpan posisi sekarang sebagai 100%?')) {
    cmd('/api/setmax').then(function (r) {
      if (r && r.ok) toast('Tinggi maksimum disimpan', 'ok');
      else toast('Posisi terlalu rendah', 'warn');
    });
  }
};

/* ---------- pompa ---------- */
$('pumpChips').onclick = function (e) {
  const b = e.target.closest('button');
  if (!b) return;
  $('pumpSec').value = b.getAttribute('data-s');
};
$('btnPump').onclick = function () {
  cmd('/api/pump?sec=' + ($('pumpSec').value || 10)).then(function (r) {
    toast(r && r.ok ? 'Pompa nyala' : 'Air kritis — pompa dikunci', r && r.ok ? 'ok' : 'err');
  });
};
$('btnPumpOff').onclick = function () { cmd('/api/pump/off'); };
$('btnTankReset').onclick = function () {
  cmd('/api/tank?reset=1').then(function () { toast('Tangki dihitung penuh', 'ok'); });
};

/* ---------- putar berdurasi (tes motor / belt) ---------- */
let SP_U = LS.getItem('sb-spinu') || 's';           // s = detik, m = menit, h = jam
const SP_K = { s: 1, m: 60, h: 3600 };
const SP_MAX = { s: 7200, m: 120, h: 2 };

function spinSecs() {
  const v = parseFloat($('spinSec').value) || 10;
  return v * (SP_K[SP_U] || 1);
}
function fmtSec(sec) {
  const t = function (n) { return String(Math.round(n * 10) / 10).replace('.', ','); };
  if (sec >= 3600) return t(sec / 3600) + ' jam';
  if (sec >= 60)   return t(sec / 60) + ' menit';
  return t(sec) + ' detik';
}
function paintSpinUnit() {
  const bs = $('spinUnit').querySelectorAll('button');
  for (let i = 0; i < bs.length; i++) {
    bs[i].className = (bs[i].getAttribute('data-unit') === SP_U) ? 'on' : '';
  }
  $('spinUnitLbl').textContent = (SP_U === 's') ? 'detik' : (SP_U === 'm' ? 'menit' : 'jam');
  $('spinSec').max  = SP_MAX[SP_U];
  $('spinSec').step = (SP_U === 's') ? 1 : 0.5;
  if (!dirty['spinSec']) $('spinSec').value = (SP_U === 's') ? 10 : 0.5;
  $('spinHint').textContent = 'siap · ' + fmtSec(spinSecs());
}
function sendSpin(dir) {
  const sec = spinSecs();
  cmd('/api/spin?sec=' + sec + '&dir=' + dir).then(function (r) {
    if (r && r.ok) {
      toast('Putar ' + (dir === 'up' ? 'naik' : 'turun') + ' · ' + fmtSec(sec), 'ok');
      refresh();
    } else {
      toast('Tidak bisa mulai — sedang menyemprot', 'err');
    }
  });
}
$('spinUnit').onclick = function (e) {
  const b = e.target.closest('button');
  if (!b) return;
  SP_U = b.getAttribute('data-unit');
  LS.setItem('sb-spinu', SP_U);
  delete dirty['spinSec'];
  paintSpinUnit();
};
$('spinSec').addEventListener('input', function () {
  dirty['spinSec'] = 1;
  $('spinHint').textContent = 'siap · ' + fmtSec(spinSecs());
});
$('btnSpinUp').onclick   = function () { sendSpin('up'); };
$('btnSpinDown').onclick = function () { sendSpin('down'); };
$('btnSpinStop').onclick = function () {
  cmd('/api/spin?stop=1').then(function () { toast('Putaran berhenti', 'ok'); refresh(); });
};

/* ---------- run ---------- */
let busyRun = false;
function doRun() {
  if (busyRun) return;
  busyRun = true;
  $('btnRun').disabled = true;
  saveTiming().then(function () {
    return cmd('/api/run');
  }).then(function (r) {
    toast(r && r.ok ? 'Mulai menyemprot' : 'Tidak bisa mulai', r && r.ok ? 'ok' : 'err');
    busyRun = false;
    $('btnRun').disabled = false;
    setTimeout(loadLogs, 900);
  }, function () { busyRun = false; $('btnRun').disabled = false; });
}
$('btnRun').onclick = doRun;
$('btnRun2').onclick = doRun;
$('btnStopAll').onclick = function () {
  cmd('/api/stop').then(function () { toast('Semua berhenti', 'ok'); });
};

/* ---------- riwayat ---------- */
function loadLogs() {
  api('/api/logs').then(function (arr) {
    const tb = $('logBody');
    if (!arr || !arr.length) {
      tb.innerHTML = '<tr><td colspan="6" class="empty">Belum ada riwayat</td></tr>';
      return;
    }
    let h = '';
    for (let i = 0; i < arr.length; i++) {
      const e = arr[i];
      h += '<tr><td>' + e.d + '</td><td>' + e.t + '</td><td>' + e.dur + 's</td>' +
           '<td>' + String(e.temp).replace('.', ',') + '°</td><td>' + e.hum + '%</td><td>' + e.pct + '%</td></tr>';
    }
    tb.innerHTML = h;
  });
}
$('btnLog').onclick = function () { loadLogs(); toast('Riwayat dimuat', 'ok'); };

/* ---------- wifi ---------- */
$('wifiForm').addEventListener('submit', function (ev) {
  ev.preventDefault();
  const ssid = $('ssid').value.trim();
  if (!ssid) { toast('SSID tidak boleh kosong', 'err'); return; }
  const pass = $('pass').value;
  $('netNote').innerHTML = 'Menyimpan… ESP32 restart, lalu sambungkan HP ke WiFi <b>' + ssid + '</b>.';
  cmd('/api/wifi?ssid=' + encodeURIComponent(ssid) + '&pass=' + encodeURIComponent(pass));
});
$('btnForget').onclick = function () {
  if (confirm('Hapus WiFi tersimpan? ESP32 akan restart.')) cmd('/api/forget');
};
$('btnTime').onclick = function () {
  cmd('/api/time?epoch=' + Math.floor(Date.now() / 1000)).then(function () {
    toast('Jam disamakan dengan HP', 'ok');
    refresh();
  });
};

/* ---------- pasang semua ---------- */
$('tabs').onclick = function (e) {
  const b = e.target.closest('button');
  if (b) setTab(b.getAttribute('data-tab'));
};
$('btnTheme').onclick = function () {
  setTheme(document.documentElement.getAttribute('data-theme') === 'dark' ? 'light' : 'dark');
};
$('btnLight').onclick = function () { setTheme('light'); };
$('btnDark').onclick = function () { setTheme('dark'); };
$('palRow').onclick = function (e) {
  const b = e.target.closest('button');
  if (b) setPal(b.getAttribute('data-pal'));
};

applyLook();
paintSteps();
paintUnit();
paintSpinUnit();
setTab(LS.getItem('sb-tab') || 'dash');
refresh();
loadLogs();
setInterval(function () { if (!document.hidden) refresh(); }, 1500);
setInterval(function () { if (!document.hidden) loadLogs(); }, 15000);
</script>
</body>
</html>
)HTML";
