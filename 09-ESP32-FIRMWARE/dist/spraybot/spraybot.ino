/* ============================================================
   SPRAYBOT v5.1  -  ESP32 Controller
   ------------------------------------------------------------
   File gabungan ini +- 2590 baris. Halaman web disimpan sebagai
   raw string PROGMEM (cari: PAGE_HTML). Compiler tidak boleh
   melihat <div> di luar string itu.
   Kalau Arduino IDE menunjukkan > 3000 baris, atau error
   "extended character" di baris ribuan, yang terbuka BUKAN file
   ini. Tutup tab, buka ulang file yang benar.
   ------------------------------------------------------------
   Fitur:
   - ESP32 jadi hotspot sendiri (mode AP) -> buka 192.168.4.1
   - Bisa atur WiFi tujuan dari halaman web (pindah lokasi)
   - Stepper NEMA 23 + driver TB6600 (1/8 microstep, maks 4.000 step/detik)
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


#define FW_VER "5.1"   // tampil di halaman web (tab Setelan > Tentang)

/* ---------------- PIN ---------------- */
// Driver TB6600 + motor NEMA 23 (200 step/putaran, 1,8 derajat).
// Mikrostep TB6600 diset lewat DIP S1-S3: OFF, ON, OFF -> 1/8 (1600 step/putaran).
// Cek tabel yang tercetak di badan modul karena urutan DIP bisa beda batch.
#define PIN_STEP      26   // pulsa langkah  -> TB6600 PUL+
#define PIN_DIR       27   // arah putar     -> TB6600 DIR+
#define PIN_EN        25   // ENA driver (tidak dipakai pada wiring final)

/* ENA / enable driver.
   Wiring final cara-pasang-6 (TB6600 common cathode):
     PUL+ -> GPIO26, DIR+ -> GPIO27, PUL-/DIR- -> GND
     ENA+ dan ENA- KOSONG -> driver selalu aktif.
   Karena itu MOTOR_USE_EN = 0: GPIO25 dibiarkan LOW dan tidak dipakai.
   Ini disengaja: kalau ENA dipakai untuk melepas motor saat idle, carriage
   lift vertikal bisa turun sendiri karena kehilangan torsi tahan.

   Kalau memakai A4988/DRV8825, atau TB6600 dengan ENA disambung:
     ENA+ -> GPIO25, ENA- -> GND (common cathode)
     set MOTOR_USE_EN = 1, EN_LEVEL_ON = LOW, EN_LEVEL_OFF = HIGH.
   Untuk A4988/DRV8825 (EN aktif LOW) nilainya sama: ON=LOW, OFF=HIGH. */
#define MOTOR_USE_EN   0
#define EN_LEVEL_ON    LOW
#define EN_LEVEL_OFF   HIGH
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
   TB6600 / opto  : opto-coupler lambat, 5 us sering TIDAK terbaca
                    -> gejala: motor bergetar/dengung tapi tidak berputar.
   Pakai 20 us: aman untuk opto TB6600.
   TB6600 butuh minimal ~2,5 us; sisa waktu interval masih cukup untuk low time. */
#define STEP_PULSE_US  20UL
// Batas kecepatan NEMA 23 + TB6600: interval tercepat 250 us = 4.000 step/detik.
// Di atas ini NEMA 23 pada 12-14,5 V sering kehilangan langkah (terutama saat beban).
// Naikkan hanya kalau PSU 24 V dan motor sudah diuji tidak slip.
#define MOTOR_MIN_US   250UL
#define MOTOR_MAX_SPS  (1000000UL / MOTOR_MIN_US)
// Hanya dipakai kalau MOTOR_USE_EN = 1: lepas motor setelah diam selama ini.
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
// 1/8 microstep + pulley GT2 20T = 1600 step/putaran = 40 step/mm
// 1200 mm langkah penuh -> 48.000 step (berlaku sama untuk NEMA 23 1,8 derajat)
uint32_t maxSteps   = 48000;
uint32_t speedUp    = 1200;     // step/detik jog manual naik (45 rpm)
uint32_t speedDown  = 1500;     // step/detik jog manual turun (56 rpm)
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

enum : uint8_t { MODE_IDLE, MODE_JOG, MODE_HOME, MODE_SWEEP, MODE_SPIN };
uint8_t  mode        = MODE_IDLE;
uint8_t  sweepPhase  = 0;      // 1 = naik, 2 = turun
uint32_t jogStartMs  = 0;

// pompa
bool     pumpOn     = false;
uint32_t pumpEndMs  = 0;
bool     pumpCycle  = false;   // mode siklus nyala/mati
uint8_t  pumpPhase  = 0;       // 1 = nyala, 2 = mati
uint32_t pumpNextMs = 0;

// putar berdurasi (uji motor / belt): "putar selama N menit/detik"
bool     spinOn      = false;
uint32_t spinEndMs   = 0;
uint32_t spinTotalMs = 0;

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
  if (sps < 50) sps = 50;
  if (sps > MOTOR_MAX_SPS) sps = MOTOR_MAX_SPS;   // batas NEMA 23 + TB6600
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
  // key "V2": kalibrasi mekanik (1/8 microstep, GT2 20T); tetap berlaku untuk NEMA 23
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
   MOTOR STEPPER (non-blocking, driver TB6600 STEP/DIR)
   ============================================================ */
void motorEnable(bool en) {
#if !MOTOR_USE_EN
  // ENA tidak disambung: TB6600 selalu aktif, GPIO25 tidak dipakai.
  (void)en;
  motorEnabled = true;
#else
  if (en == motorEnabled) return;
  motorEnabled = en;
  digitalWrite(PIN_EN, en ? EN_LEVEL_ON : EN_LEVEL_OFF);
#endif
}

void stopMotor() {
  moving = false;
  lastMoveMs = millis();
}

void onArrive() {
  moving = false;
  spinOn = false;              // putar berdurasi ikut berhenti (mis. kena limit)
  if (mode == MODE_SPIN) mode = MODE_IDLE;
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
  motorEnable(true);
  motorEnabled   = true;
  lastStepUs     = micros();
  moving         = true;
  lastMoveMs     = millis();
}

// putar terus selama durasi tertentu, tidak peduli posisi (tetap dijaga limit)
void startSpin(uint8_t d, uint32_t ms, uint32_t sps) {
  if (ms < 200) ms = 200;
  if (ms > 7200000UL) ms = 7200000UL;      // maksimal 2 jam
  dir = d ? 1 : -1;
  digitalWrite(PIN_DIR, dir > 0 ? HIGH : LOW);
  stepIntervalUs = spsToInterval(sps);
  motorEnable(true);
  motorEnabled   = true;
  lastStepUs     = micros();
  lastMoveMs     = millis();
  spinOn         = true;
  spinTotalMs    = ms;
  spinEndMs      = millis() + ms;
  moving         = true;
  mode           = MODE_SPIN;
}

void motionTick() {
  if (!moving) {
    if (MOTOR_USE_EN && motorEnabled && (uint32_t)(millis() - lastMoveMs) > EN_IDLE_MS)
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

    // satu pulsa STEP: HIGH -> tunggu STEP_PULSE_US -> LOW
    digitalWrite(PIN_STEP, HIGH);
    delayMicroseconds(STEP_PULSE_US);
    digitalWrite(PIN_STEP, LOW);

    curPos += dir;
    if (spinOn) {
      if (curPos < 0) curPos = 0;
      if (curPos > (long)maxSteps) curPos = (long)maxSteps;
    }

    if (!spinOn && ((dir > 0 && curPos >= targetPos) || (dir < 0 && curPos <= targetPos))) {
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
    Serial.println("Mencoba connect ke WiFi tersimpan...");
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
  j += ",\"minStepUs\":" + String((unsigned long)MOTOR_MIN_US);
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
  j += ",\"fw\":\"" + String(FW_VER) + "\"";
  int32_t spinLeft = 0;
  int spinPct = 0;
  if (spinOn) {
    int32_t r = (int32_t)(spinEndMs - millis());
    if (r < 0) r = 0;
    spinLeft = (r + 999) / 1000;
    spinPct  = spinTotalMs ? (int)(100UL - (100UL * (uint32_t)r) / spinTotalMs) : 0;
    if (spinPct < 0) spinPct = 0;
    if (spinPct > 100) spinPct = 100;
  }
  j += ",\"spin\":"     + String(spinOn ? "true" : "false");
  j += ",\"spinLeft\":" + String((long)spinLeft);
  j += ",\"spinPct\":"  + String(spinPct);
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
    if (mode == MODE_JOG || mode == MODE_HOME || mode == MODE_SPIN) mode = MODE_IDLE;
    server.send(200, "application/json", "{\"ok\":true}");
    return;
  }

  if (mode == MODE_SWEEP) {
    server.send(200, "application/json", "{\"ok\":false,\"msg\":\"sedang running\"}");
    return;
  }

  spinOn = false;                 // jog manual membatalkan putar berdurasi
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
    if (v >= 100 && v <= (int)MOTOR_MAX_SPS) speedUp = v;
  }
  if (server.hasArg("down")) {
    int v = server.arg("down").toInt();
    if (v >= 100 && v <= (int)MOTOR_MAX_SPS) speedDown = v;
  }
  saveSettings();
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleHome() {
  if (mode == MODE_SWEEP) { server.send(409, "application/json", "{\"ok\":false}"); return; }
  spinOn      = false;
  mode        = MODE_HOME;
  jogStartMs  = millis();           // dipakai untuk timeout homing
  targetPos   = -1000000L;          // sentinel: turun sampai limit bawah
  dir         = -1;
  stepIntervalUs = spsToInterval(speedDown / 2);   // pelan saat homing
  digitalWrite(PIN_DIR, LOW);       // dir turun
  lastStepUs  = micros();
  moving      = true;
  lastMoveMs  = millis();
  motorEnable(true);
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

  spinOn     = false;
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
  // durasi naik/turun: 0,5 detik .. 9600 detik (160 menit)
  if (server.hasArg("up")) {
    float v = server.arg("up").toFloat();
    if (v >= 0.5f && v <= 9600.0f) upMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("down")) {
    float v = server.arg("down").toFloat();
    if (v >= 0.5f && v <= 9600.0f) downMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("dwell")) {
    float v = server.arg("dwell").toFloat();
    if (v >= 0.0f && v <= 300.0f) dwellMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("on")) {
    float v = server.arg("on").toFloat();
    if (v >= 0.2f && v <= 3600.0f) pumpOnMs = (uint32_t)(v * 1000.0f);
  }
  if (server.hasArg("off")) {
    float v = server.arg("off").toFloat();
    if (v >= 0.0f && v <= 3600.0f) pumpOffMs = (uint32_t)(v * 1000.0f);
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

// /api/spin?sec=90&dir=up|down&sps=1200   -> putar selama 90 detik
// /api/spin?stop=1                        -> stop
void handleSpin() {
  if (server.hasArg("stop")) {
    spinOn = false;
    stopMotor();
    if (mode == MODE_SPIN) mode = MODE_IDLE;
    server.send(200, "application/json", "{\"ok\":true,\"stop\":true}");
    return;
  }
  if (mode == MODE_SWEEP || rowMode) {
    server.send(409, "application/json", "{\"ok\":false,\"msg\":\"sedang running\"}");
    return;
  }
  float sec = server.hasArg("sec") ? server.arg("sec").toFloat() : 10.0f;
  if (sec < 0.5f)    sec = 0.5f;
  if (sec > 7200.0f) sec = 7200.0f;        // 2 jam
  uint8_t d  = (server.arg("dir") == "down") ? 0 : 1;
  uint32_t sps = server.hasArg("sps") ? (uint32_t)server.arg("sps").toInt() : 0;
  if (sps < 50 || sps > MOTOR_MAX_SPS) sps = d ? speedUp : speedDown;
  startSpin(d, (uint32_t)(sec * 1000.0f), sps);
  server.send(200, "application/json",
    "{\"ok\":true,\"sec\":" + String(sec, 1) + ",\"dir\":\"" + String(d ? "up" : "down") + "\"}");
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
  spinOn     = false;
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
  uint32_t sps = server.hasArg("sps") ? (uint32_t)server.arg("sps").toInt() : 800;
  if (sps < 50) sps = 50;
  if (sps > MOTOR_MAX_SPS) sps = MOTOR_MAX_SPS;

  long target = curPos + (d >= 0 ? n : -n);
  if (target < 0) target = 0;
  if (target > (long)maxSteps) target = (long)maxSteps;
  if (target == curPos) {
    server.send(409, "application/json", "{\"ok\":false,\"msg\":\"sudah di ujung\"}");
    return;
  }

  spinOn     = false;
  mode       = MODE_JOG;
  jogStartMs = millis();
  startMove(target, spsToInterval(sps));
  server.send(200, "application/json",
    "{\"ok\":true,\"from\":" + String(curPos) + ",\"to\":" + String(target) +
    ",\"sps\":" + String((unsigned long)sps) + "}");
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

#if MOTOR_USE_EN
  digitalWrite(PIN_EN, EN_LEVEL_OFF);   // driver OFF dulu
  motorEnabled = false;
#else
  digitalWrite(PIN_EN, LOW);            // ENA tidak dipakai (TB6600 selalu aktif)
  motorEnabled = true;                  // status motorOn = driver aktif
#endif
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
  server.on("/api/spin",     handleSpin);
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

  // putar berdurasi: berhenti tepat saat waktunya habis
  if (spinOn && (int32_t)(millis() - spinEndMs) >= 0) {
    spinOn = false;
    stopMotor();
    if (mode == MODE_SPIN) mode = MODE_IDLE;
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
