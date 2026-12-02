#pragma once
#include <pgmspace.h>

static const char HUD_HTML[] PROGMEM = R"FOHUD(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
<title>First Officer — Pilot Monitoring HUD</title>
<style>
  :root {
    --bg: #0c0e12;
    --hdr-bg: rgba(15, 18, 24, 0.96);
    --card: rgba(18, 22, 28, 0.92);
    --border: rgba(255, 255, 255, 0.14);
    --cyan: #00e5ff;
    --blue: #0078d4;
    --yellow: #ffcc00;
    --red: #ff3b30;
    --green: #30d158;
    --sky: #389bd8;
    --ground: #8a4819;
    --fg: #ffffff;
    --dim: #9aa0a6;
    --input-bg: #0d1117;
    --btn-bg: rgba(255,255,255,0.08);
    --dial-bg: #090b10;
    --comp-bg: #2b2e33;
    --dial-fg: #ffffff;
    --dial-track: rgba(255,255,255,0.09);
    --dial-ring: rgba(255,255,255,0.20);
    --lx-ring-bg: #171a1f;
    --lx-lcd-bg: #020304;
    --lx-lcd-bd: rgba(255,255,255,0.16);
    --lx-green: #22e63a;
    --lx-sink: #00b4ff;
    --tick-maj: #ffffff;
    --tick-min: rgba(255,255,255,0.45);
    --vario-pos: #9ef0b8;
    --vario-neg: #7cc7ff;
    --comp-n: #ff3b30;
    --comp-ew: #30d158;
    --comp-s: #ffffff;
    --wind-arrow: #00a8ff;
    --hdg-box-bg: rgba(0,0,0,0.78);
    --hdg-box-bd: rgba(255,255,255,0.28);
    --wind-box-bg: rgba(16,19,24,0.86);
    --wind-box-bd: rgba(0,229,255,0.38);
    --plane-fill: #ffffff;
    --plane-stroke: #11151b;
    --bezel-shadow: 0 0 0 4px #1c2026, 0 0 0 7px #0e1115, 0 14px 34px rgba(0,0,0,0.85), inset 0 2px 6px rgba(255,255,255,0.12), inset 0 -4px 10px rgba(0,0,0,0.85);
    --mono: ui-monospace, 'B612 Mono', 'Cascadia Mono', Consolas, monospace;
    --sans: system-ui, -apple-system, 'Segoe UI', Roboto, sans-serif;
  }
  body.light {
    --bg: #eef3f8;
    --hdr-bg: #ffffff;
    --card: #ffffff;
    --border: rgba(15, 23, 42, 0.22);
    --cyan: #0057b8;
    --blue: #0057b8;
    --yellow: #b45309;
    --red: #d91b14;
    --green: #0a7a28;
    --sky: #46a6e6;
    --ground: #9a5220;
    --fg: #0f172a;
    --dim: #334155;
    --input-bg: #f8fafc;
    --btn-bg: #e2e8f0;
    --dial-bg: #f8fafc;
    --comp-bg: #f1f5f9;
    --dial-fg: #0f172a;
    --dial-track: rgba(15,23,42,0.14);
    --dial-ring: rgba(15,23,42,0.40);
    --lx-ring-bg: #e2e8f0;
    --lx-lcd-bg: #ffffff;
    --lx-lcd-bd: rgba(15,23,42,0.28);
    --lx-green: #0ea629;
    --lx-sink: #0057b8;
    --tick-maj: #0f172a;
    --tick-min: rgba(15,23,42,0.45);
    --vario-pos: #0a7a28;
    --vario-neg: #0057b8;
    --comp-n: #d91b14;
    --comp-ew: #0a7a28;
    --comp-s: #0f172a;
    --wind-arrow: #0057b8;
    --hdg-box-bg: rgba(255,255,255,0.95);
    --hdg-box-bd: rgba(15,23,42,0.45);
    --wind-box-bg: rgba(255,255,255,0.95);
    --wind-box-bd: rgba(0,87,184,0.55);
    --plane-fill: #0f172a;
    --plane-stroke: #ffffff;
    --bezel-shadow: 0 0 0 4px #cbd5e1, 0 0 0 7px #94a3b8, 0 10px 24px rgba(15,23,42,0.18);
  }
  * { box-sizing: border-box; margin: 0; padding: 0; user-select: none; -webkit-user-select: none; }
  body { background: var(--bg); color: var(--fg); font-family: var(--sans); min-height: 100vh; display: flex; flex-direction: column; }

  header {
    display: flex; flex-wrap: wrap; align-items: center; justify-content: space-between; gap: 8px;
    padding: 10px 14px; background: var(--hdr-bg); border-bottom: 1px solid var(--border);
  }
  .brand { display: flex; align-items: center; gap: 8px; font-family: var(--mono); font-weight: 700; font-size: 13px; }
  .brand-badge { background: rgba(0,120,212,0.14); border: 1px solid var(--cyan); color: var(--cyan); font-size: 10px; padding: 2px 7px; border-radius: 4px; }
  .toolbar { display: flex; align-items: center; gap: 6px; flex-wrap: wrap; }
  .tab-btn {
    background: var(--btn-bg); border: 1px solid var(--border); color: var(--dim);
    padding: 6px 10px; border-radius: 6px; font-size: 11.5px; font-weight: 700; cursor: pointer;
  }
  .tab-btn.active { background: var(--blue); color: #fff; border-color: var(--blue); }
  .pill {
    display: flex; align-items: center; gap: 6px; font-family: var(--mono); font-size: 11px; font-weight: 700;
    padding: 4px 10px; border-radius: 999px; background: var(--btn-bg); border: 1px solid var(--border);
  }
  .dot { width: 8px; height: 8px; border-radius: 50%; background: var(--green); box-shadow: 0 0 8px var(--green); }
  .dot.bad { background: var(--red); box-shadow: 0 0 8px var(--red); }
  .armed-pill.armed { background: rgba(217,27,20,0.18); border-color: var(--red); color: var(--red); }

  main { flex: 1; padding: 12px; display: flex; flex-direction: column; gap: 12px; max-width: 1160px; width: 100%; margin: 0 auto; }

  /* LXNAV View */
  #view-lxnav { display: flex; flex-direction: column; align-items: center; gap: 10px; }
  .lx-grid { display: flex; flex-wrap: wrap; justify-content: center; align-items: center; gap: 16px; width: 100%; }
  .gauge-wrap { display: flex; flex-direction: column; align-items: center; gap: 6px; }
  .gauge-title { font-family: var(--mono); font-size: 11px; font-weight: 700; color: var(--dim); letter-spacing: .07em; text-transform: uppercase; }
  .gauge-circle {
    position: relative; width: 220px; height: 220px; border-radius: 50%; background: var(--dial-bg); cursor: pointer;
    box-shadow: var(--bezel-shadow);
    overflow: hidden;
  }
  .gauge-circle.single { width: min(86vw, 320px); height: min(86vw, 320px); }
  .gauge-circle::after {
    content: ''; position: absolute; inset: 0 0 50% 0; border-radius: 50% 50% 0 0; pointer-events: none;
    background: linear-gradient(180deg, rgba(255,255,255,0.08) 0%, rgba(255,255,255,0) 100%);
  }
  body.light .gauge-circle::after { display: none; }
  svg.dial { width: 100%; height: 100%; display: block; }
  svg.dial-layer {
    position: absolute; inset: 0; width: 100%; height: 100%; display: block;
    pointer-events: none; will-change: transform; transform-origin: 50% 50%;
  }

  /* Simple Big-Number Pilot View */
  #view-simple { display: none; flex-direction: column; gap: 10px; }
  .simple-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(150px, 1fr)); gap: 10px; }
  .card { background: var(--card); border: 1px solid var(--border); border-radius: 12px; padding: 14px; text-align: center; }
  .lbl { font-size: 11px; color: var(--dim); text-transform: uppercase; letter-spacing: .07em; font-family: var(--mono); }
  .val { font-size: 38px; font-weight: 800; line-height: 1.1; margin: 4px 0; font-family: var(--mono); font-variant-numeric: tabular-nums; }
  .unit { font-size: 12px; color: var(--dim); }

  /* Status + Voice Control Dock */
  .msg-bar {
    background: var(--card); border: 1px solid var(--border); border-radius: 10px;
    padding: 10px 14px; font-family: var(--mono); font-size: 13px; font-weight: 700; min-height: 40px;
    display: flex; align-items: center; justify-content: space-between; gap: 8px; flex-wrap: wrap;
  }
  .controls {
    background: var(--card); border: 1px solid var(--border); border-radius: 12px;
    padding: 12px; display: flex; flex-direction: column; gap: 10px;
  }
  .row { display: flex; gap: 8px; align-items: center; justify-content: space-between; flex-wrap: wrap; }
  button.primary {
    flex: 1; padding: 13px; border: none; border-radius: 10px; font-size: 15px; font-weight: 800;
    cursor: pointer; color: #fff; background: var(--blue);
  }
  button.primary.stop { background: var(--red); }
  button.sec {
    background: var(--btn-bg); border: 1px solid var(--border); color: var(--fg);
    padding: 10px 12px; border-radius: 9px; font-size: 12.5px; font-weight: 700; cursor: pointer;
  }
  label { font-size: 12px; color: var(--dim); display: flex; align-items: center; gap: 6px; font-family: var(--mono); font-weight: 600; }
  input, select {
    background: var(--input-bg); color: var(--fg); border: 1px solid var(--border);
    border-radius: 7px; padding: 6px 8px; font-size: 13px; font-family: var(--mono);
  }
  input[type="number"] { width: 74px; }
  input[type="checkbox"] { width: 16px; height: 16px; accent-color: var(--cyan); }

  .gps-pill.fix-ok { border-color: var(--green); color: var(--green); }
  .gps-pill.fix-2d { border-color: var(--yellow); color: var(--yellow); }
  .gps-pill.fix-no { border-color: var(--red); color: var(--red); }

  /* Full-Screen Messages View */
  .map-btn {
    background: var(--btn-bg); border: 1px solid var(--border); color: var(--fg);
    padding: 4px 8px; border-radius: 6px; font-family: var(--mono); font-size: 11px; font-weight: 700; cursor: pointer;
  }
  .map-btn.active { background: var(--blue); border-color: var(--blue); color: #fff; }
  #view-msgs {
    display: none; flex-direction: column; flex: 1; min-height: calc(100vh - 88px);
    background: var(--card); border: 1px solid var(--border); border-radius: 12px; overflow: hidden;
  }
  .msg-head {
    display: flex; flex-wrap: wrap; align-items: center; justify-content: space-between; gap: 8px;
    padding: 10px 12px; background: var(--hdr-bg); border-bottom: 1px solid var(--border);
    font-family: var(--mono); font-size: 11.5px; font-weight: 700;
  }
  .msg-list {
    flex: 1; overflow-y: auto; padding: 10px; display: flex; flex-direction: column; gap: 7px;
  }
  .msg-item {
    display: flex; align-items: flex-start; gap: 8px; padding: 8px 10px; border-radius: 8px;
    background: var(--btn-bg); border: 1px solid var(--border); font-family: var(--mono); font-size: 12.5px;
  }
  .sev { padding: 2px 6px; border-radius: 4px; font-size: 10px; font-weight: 800; color: #fff; flex-shrink: 0; }
  .sev-crit { background: var(--red); }
  .sev-warn { background: var(--yellow); color: #111; }
  .sev-info { background: var(--blue); }
  .sev-dim  { background: var(--dim); }
</style>
</head>
<body>

<header>
  <div class="brand">
    <span>FIRST OFFICER</span>
    <span class="brand-badge">PILOT MONITORING</span>
  </div>
  <div class="toolbar">
    <button id="tab-single" class="tab-btn active" onclick="setView('single')">Single Dial</button>
    <button id="tab-all" class="tab-btn" onclick="setView('all')">All 4</button>
    <button id="tab-simple" class="tab-btn" onclick="setView('simple')">Pilot Numbers</button>
    <button id="tab-msgs" class="tab-btn" onclick="setView('msgs')">Messages</button>
    <button id="themeBtn" class="tab-btn" onclick="toggleTheme()">Light Mode</button>
    <a class="tab-btn" href="/bridge" style="text-decoration:none;display:inline-flex;align-items:center;">Log Bridge</a>
    <div class="pill"><span id="conn-dot" class="dot bad"></span><span id="conn-txt">NO LINK</span></div>
    <div id="gps-pill" class="pill gps-pill fix-no">NO FIX · 0 SAT</div>
    <div id="mode-pill" class="pill" style="color:var(--cyan);">MODE: --</div>
    <div id="arm-pill" class="pill armed-pill">DISARMED</div>
  </div>
</header>

<main>
  <!-- VIEW 1: LXNAV DIALS -->
  <section id="view-lxnav">
    <div class="lx-grid">
      <!-- DIAL 1: ARTIFICIAL HORIZON / PFD -->
      <div class="gauge-wrap" id="dial-1" onclick="onDialTap(1)">
        <div class="gauge-title">1. Horizon / PFD</div>
        <div class="gauge-circle single">
          <svg class="dial" viewBox="0 0 200 200">
            <defs><clipPath id="clip-pfd"><circle cx="100" cy="100" r="94"/></clipPath></defs>
            <g clip-path="url(#clip-pfd)">
              <g id="pfd-horizon" style="transform-origin:100px 100px;">
                <rect x="-120" y="-180" width="440" height="280" fill="var(--sky)"/>
                <rect x="-120" y="100" width="440" height="280" fill="var(--ground)"/>
                <line x1="-120" y1="100" x2="320" y2="100" stroke="#fff" stroke-width="1.8"/>
                <line x1="82" y1="40" x2="118" y2="40" stroke="#fff" stroke-width="1.4"/>
                <text x="76" y="43" fill="#fff" font-size="8" text-anchor="end">30</text><text x="124" y="43" fill="#fff" font-size="8">30</text>
                <line x1="78" y1="60" x2="122" y2="60" stroke="#fff" stroke-width="1.4"/>
                <text x="72" y="63" fill="#fff" font-size="8" text-anchor="end">20</text><text x="128" y="63" fill="#fff" font-size="8">20</text>
                <line x1="84" y1="80" x2="116" y2="80" stroke="#fff" stroke-width="1.4"/>
                <text x="78" y="83" fill="#fff" font-size="8" text-anchor="end">10</text><text x="122" y="83" fill="#fff" font-size="8">10</text>
                <line x1="84" y1="120" x2="116" y2="120" stroke="#fff" stroke-width="1.4" stroke-dasharray="4,3"/>
                <text x="78" y="123" fill="#fff" font-size="8" text-anchor="end">10</text><text x="122" y="123" fill="#fff" font-size="8">10</text>
                <line x1="78" y1="140" x2="122" y2="140" stroke="#fff" stroke-width="1.4" stroke-dasharray="4,3"/>
                <text x="72" y="143" fill="#fff" font-size="8" text-anchor="end">20</text><text x="128" y="143" fill="#fff" font-size="8">20</text>
              </g>
              <path d="M40,55 A80,80 0 0,1 160,55" fill="none" stroke="rgba(255,255,255,0.7)" stroke-width="1.5"/>
              <polygon points="100,22 96,28 104,28" fill="#fff"/>
              <line x1="86" y1="24" x2="88" y2="28" stroke="#fff" stroke-width="1.5"/>
              <line x1="72" y1="28" x2="75" y2="33" stroke="#fff" stroke-width="1.5"/>
              <line x1="58" y1="36" x2="62" y2="42" stroke="#fff" stroke-width="2"/>
              <line x1="114" y1="24" x2="112" y2="28" stroke="#fff" stroke-width="1.5"/>
              <line x1="128" y1="28" x2="125" y2="33" stroke="#fff" stroke-width="1.5"/>
              <line x1="142" y1="36" x2="138" y2="42" stroke="#fff" stroke-width="2"/>
              <circle cx="100" cy="100" r="3.5" fill="var(--yellow)"/>
              <path d="M58,100 L84,100 L84,105" fill="none" stroke="var(--yellow)" stroke-width="3" stroke-linecap="round"/>
              <path d="M142,100 L116,100 L116,105" fill="none" stroke="var(--yellow)" stroke-width="3" stroke-linecap="round"/>
              <rect x="4" y="84" width="38" height="32" rx="4" fill="#000" stroke="rgba(255,255,255,0.45)"/>
              <text id="pfd-spd" x="23" y="102" fill="#fff" font-family="var(--mono)" font-size="13" font-weight="700" text-anchor="middle">--</text>
              <text id="pfd-spd-u" x="23" y="112" fill="var(--dim)" font-family="var(--mono)" font-size="6.5" text-anchor="middle">m/s</text>
              <rect x="156" y="84" width="40" height="32" rx="4" fill="#000" stroke="rgba(255,255,255,0.45)"/>
              <text id="pfd-alt" x="176" y="102" fill="#fff" font-family="var(--mono)" font-size="13" font-weight="700" text-anchor="middle">--</text>
              <text x="176" y="112" fill="var(--dim)" font-family="var(--mono)" font-size="6.5" text-anchor="middle">ALT m</text>
              <rect x="70" y="168" width="60" height="17" rx="4" fill="#16181c" stroke="rgba(255,255,255,0.22)"/>
              <text id="pfd-mode" x="100" y="180" fill="var(--cyan)" font-family="var(--mono)" font-size="9" font-weight="700" text-anchor="middle">--</text>
            </g>
            <circle cx="100" cy="100" r="95" fill="none" stroke="rgba(0,0,0,0.85)" stroke-width="4"/>
          </svg>
        </div>
      </div>

      <!-- DIAL 2: LXNAV S80 VARIOMETER -->
      <div class="gauge-wrap" id="dial-2" onclick="onDialTap(2)" style="display:none;">
        <div class="gauge-title">2. LXNAV Variometer</div>
        <div class="gauge-circle single">
          <svg class="dial" viewBox="0 0 200 200">
            <defs>
              <clipPath id="clip-vario"><circle cx="100" cy="100" r="94"/></clipPath>
            </defs>
            <g clip-path="url(#clip-vario)">
              <!-- Outer matte scale ring -->
              <rect width="200" height="200" fill="var(--lx-ring-bg)"/>
              <!-- Perimeter ticks & numbers (0 left, +5 top right, -5 bottom right) -->
              <g id="vario-ticks"></g>
              <!-- Inset D-shaped OLED / Daylight screen window -->
              <path d="M 103,55 A 45,45 0 0,0 103,145 L 198,145 L 198,55 Z"
                    fill="var(--lx-lcd-bg)" stroke="var(--lx-lcd-bd)" stroke-width="1.2"/>
              <!-- LXNAV Glowing Green Climb / Blue Sink Slider Arc along inner rim (r=52.5, always outside D-window) -->
              <path d="M 126.2,54.5 A 52.5,52.5 0 1,0 126.2,145.5" fill="none" stroke="var(--dial-track)" stroke-width="4.5" stroke-linecap="round"/>
              <path id="vario-slider-arc" d="" fill="none" stroke="var(--lx-green)" stroke-width="5" stroke-linecap="round"/>
              <!-- Left curved zone label: Vario 5m/s -->
              <text x="76" y="102" fill="var(--dial-fg)" font-family="var(--sans)" font-size="8" font-weight="600" text-anchor="middle">Vario</text>
              <text x="76" y="112" fill="#ff7b29" font-family="var(--mono)" font-size="8" font-weight="800" text-anchor="middle">5m/s</text>

              <!-- Blue average-vario bug & Red instant marker along inner arc (r ~ 47..55) -->
              <g id="vario-avg-bug" style="transform-origin:100px 100px; transform:rotate(-90deg);">
                <polygon points="100,45 96.5,52.5 103.5,52.5" fill="#1e90ff" stroke="rgba(0,0,0,0.4)" stroke-width="0.6"/>
              </g>
              <g id="vario-red-bug" style="transform-origin:100px 100px; transform:rotate(-90deg);">
                <polygon points="100,44 103.5,48.5 100,53 96.5,48.5" fill="#ff3b30" stroke="var(--dial-fg)" stroke-width="0.7"/>
              </g>

              <!-- Top Right: Average / Live Vario -->
              <text x="143" y="67" fill="var(--dim)" font-family="var(--sans)" font-size="7.5" font-weight="600" text-anchor="middle">Average vario</text>
              <text id="vario-val" x="156" y="91" fill="var(--dial-fg)" font-family="var(--sans)" font-size="25" font-weight="700" text-anchor="end">0.0</text>
              <text x="158" y="91" fill="var(--dial-fg)" font-family="var(--sans)" font-size="10.5" font-weight="600" text-anchor="start">m/s</text>

              <!-- Middle Status Strip: Speed + Audio Icon + Battery Bar -->
              <text id="vario-gs" x="129" y="109" fill="var(--dial-fg)" font-family="var(--sans)" font-size="12.5" font-weight="700" text-anchor="end">--</text>
              <text id="vario-gs-lbl" x="131" y="109" fill="var(--dim)" font-family="var(--sans)" font-size="8" font-weight="600" text-anchor="start">m/s</text>
              <!-- Speaker Icon -->
              <g id="vario-spk" transform="translate(152, 100)" fill="#1e90ff">
                <polygon points="0,3 3,3 6,0 6,9 3,6 0,6"/>
                <path d="M7.5,2.2 Q9.5,4.5 7.5,6.8" fill="none" stroke="currentColor" stroke-width="1.2" stroke-linecap="round"/>
                <path d="M9.5,1 Q12.2,4.5 9.5,8" fill="none" stroke="currentColor" stroke-width="1.2" stroke-linecap="round"/>
              </g>
              <!-- Battery Pill Icon -->
              <g transform="translate(167, 100.5)">
                <rect x="0" y="0" width="15" height="8" rx="1.5" fill="none" stroke="var(--dim)" stroke-width="1"/>
                <rect x="15" y="2.2" width="1.8" height="3.6" rx="0.6" fill="var(--dim)"/>
                <rect id="vario-batt-bar" x="1.5" y="1.5" width="12" height="5" rx="0.8" fill="#30d158"/>
              </g>

              <!-- Bottom Right: Altitude -->
              <text x="147" y="120" fill="var(--dim)" font-family="var(--sans)" font-size="7.5" font-weight="600" text-anchor="middle">Altitude</text>
              <text id="vario-alt" x="160" y="141" fill="var(--dial-fg)" font-family="var(--sans)" font-size="23" font-weight="700" text-anchor="end">--</text>
              <text x="162" y="141" fill="var(--dial-fg)" font-family="var(--sans)" font-size="11" font-weight="600" text-anchor="start">m</text>

              <!-- Red Tapered Perimeter Vario Needle -->
              <g id="vario-needle" style="transform-origin:100px 100px; transform:rotate(-90deg); will-change:transform;">
                <polygon points="100,9 95.8,37 104.2,37" fill="#e63928" stroke="rgba(0,0,0,0.45)" stroke-width="0.7" stroke-linejoin="round"/>
              </g>
            </g>
            <!-- Outer Hardware Bezel Ring -->
            <circle cx="100" cy="100" r="95" fill="none" stroke="var(--dial-ring)" stroke-width="2.5"/>
          </svg>
        </div>
      </div>

      <!-- DIAL 3: LX Eos COMPASS & WIND -->
      <div class="gauge-wrap" id="dial-3" onclick="onDialTap(3)" style="display:none;">
        <div class="gauge-title">3. Compass & Wind</div>
        <div class="gauge-circle single" style="background:var(--lx-ring-bg);">
          <!-- Layer 1: GPU-composited outer rotating compass rose (r=62..91) -->
          <svg id="comp-rose" class="dial-layer" viewBox="0 0 200 200"></svg>
          <!-- Layer 2: Fixed LXNAV inner OLED/Daylight circular window + green turn slider -->
          <svg class="dial" viewBox="0 0 200 200" style="position:relative; z-index:2;">
            <polygon points="100,6 95.5,14 104.5,14" fill="#ff9f0a"/>
            <!-- LXNAV Inner Screen + Green Slider Rim -->
            <circle cx="100" cy="100" r="56.5" fill="none" stroke="var(--dial-track)" stroke-width="3.8"/>
            <path id="comp-slider-arc" d="" fill="none" stroke="var(--lx-green)" stroke-width="4.4" stroke-linecap="round"/>
            <circle cx="100" cy="100" r="52.5" fill="var(--lx-lcd-bg)" stroke="var(--lx-lcd-bd)" stroke-width="1.2"/>

            <!-- Rotating Wind Arrow inside inner screen -->
            <g id="wind-arrow-grp" style="transform-origin:100px 100px;">
              <line x1="100" y1="78" x2="100" y2="57" stroke="var(--wind-arrow)" stroke-width="2.6" stroke-linecap="round"/>
              <polygon points="100,52 95.5,60 104.5,60" fill="var(--wind-arrow)"/>
            </g>

            <!-- Top HDG Digital Readout -->
            <text id="comp-hdg" x="100" y="67" fill="var(--dial-fg)" font-family="var(--sans)" font-size="14.5" font-weight="800" text-anchor="middle">---°</text>

            <!-- Typical Aviation HSI Airplane Symbol -->
            <g transform="translate(100, 89) scale(0.78)">
              <path d="M0,-16 C1.6,-16 2.3,-13.5 2.3,-10.5 L2.3,-3.5 L15.5,3 L15.5,5.8 L2.3,2.5 L2.3,10 L7.2,13.8 L7.2,16 L0,14.2 L-7.2,16 L-7.2,13.8 L-2.3,10 L-2.3,2.5 L-15.5,5.8 L-15.5,3 L-2.3,-3.5 L-2.3,-10.5 C-2.3,-13.5 -1.6,-16 0,-16 Z"
                    fill="var(--plane-fill)" stroke="var(--plane-stroke)" stroke-width="0.95" stroke-linejoin="round"/>
            </g>

            <!-- Bottom LX Eos Green Wind Circle Badge + Wind / HW / XW Readout -->
            <circle cx="65" cy="118" r="8.5" fill="var(--lx-green)"/>
            <g id="comp-wind-badge-arrow" style="transform-origin:65px 118px;">
              <line x1="65" y1="122.5" x2="65" y2="114" stroke="#081008" stroke-width="2" stroke-linecap="round"/>
              <polygon points="65,111 62,115.5 68,115.5" fill="#081008"/>
            </g>
            <text id="comp-wind" x="78" y="116" fill="var(--cyan)" font-family="var(--sans)" font-size="10" font-weight="800" text-anchor="start">---° / --</text>
            <text id="comp-hw" x="78" y="126.5" fill="var(--dial-fg)" font-family="var(--mono)" font-size="8" font-weight="700" text-anchor="start">NO WIND</text>
            <text id="comp-xw" x="100" y="140" fill="var(--lx-green)" font-family="var(--mono)" font-size="9" font-weight="800" text-anchor="middle">XW --</text>
            <circle cx="100" cy="100" r="95" fill="none" stroke="var(--dial-ring)" stroke-width="2.5"/>
          </svg>
        </div>
      </div>

      <!-- DIAL 4: BATTERY & EFFICIENCY (V, A, mAh, Wh/km, mAh/km) -->
      <div class="gauge-wrap" id="dial-4" onclick="onDialTap(4)" style="display:none;">
        <div class="gauge-title">4. Battery & Efficiency</div>
        <div class="gauge-circle single">
          <svg class="dial" viewBox="0 0 200 200">
            <defs><clipPath id="clip-pow"><circle cx="100" cy="100" r="94"/></clipPath></defs>
            <g clip-path="url(#clip-pow)">
              <rect width="200" height="200" fill="var(--dial-bg)"/>
              <circle cx="100" cy="100" r="84" fill="none" stroke="var(--dial-track)" stroke-width="7"/>
              <circle id="pow-arc" cx="100" cy="100" r="84" fill="none" stroke="var(--green)" stroke-width="7"
                      stroke-dasharray="527.8" stroke-dashoffset="0" stroke-linecap="round"
                      transform="rotate(-90 100 100)"/>
              <text x="100" y="42" fill="var(--dim)" font-family="var(--mono)" font-size="8.5" font-weight="700" text-anchor="middle">POWER MONITOR</text>
              <text id="pow-v" x="66" y="72" fill="var(--dial-fg)" font-family="var(--mono)" font-size="19" font-weight="800" text-anchor="middle">--V</text>
              <text x="66" y="83" fill="var(--dim)" font-size="7.5" text-anchor="middle">VOLTAGE</text>
              <text id="pow-a" x="134" y="72" fill="var(--cyan)" font-family="var(--mono)" font-size="19" font-weight="800" text-anchor="middle">--A</text>
              <text x="134" y="83" fill="var(--dim)" font-size="7.5" text-anchor="middle">CURRENT</text>
              <line x1="34" y1="92" x2="166" y2="92" stroke="var(--dial-track)" stroke-width="1"/>
              <text id="pow-mah" x="100" y="114" fill="var(--yellow)" font-family="var(--mono)" font-size="18" font-weight="800" text-anchor="middle">0 mAh</text>
              <text x="100" y="125" fill="var(--dim)" font-size="7.5" text-anchor="middle">CONSUMED</text>
              <line x1="34" y1="133" x2="166" y2="133" stroke="var(--dial-track)" stroke-width="1"/>
              <text id="pow-whkm" x="100" y="153" fill="var(--green)" font-family="var(--mono)" font-size="16" font-weight="800" text-anchor="middle">-- Wh/km</text>
              <text id="pow-mahkm" x="100" y="171" fill="var(--cyan)" font-family="var(--mono)" font-size="11.5" font-weight="800" text-anchor="middle">-- mAh/km</text>
            </g>
            <circle cx="100" cy="100" r="95" fill="none" stroke="var(--dial-ring)" stroke-width="2"/>
          </svg>
        </div>
      </div>
    </div>
  </section>

  <!-- VIEW 2: BIG-NUMBER PILOT HUD -->
  <section id="view-simple">
    <div class="simple-grid">
      <div class="card"><div class="lbl">Airspeed</div><div id="s-ias" class="val">--</div><div id="s-ias-u" class="unit">m/s</div></div>
      <div class="card"><div class="lbl">Rel Alt</div><div id="s-alt" class="val">--</div><div class="unit">meters</div></div>
      <div class="card"><div class="lbl">Groundspd</div><div id="s-gs" class="val" style="font-size:28px">--</div><div id="s-gs-u" class="unit">m/s</div></div>
      <div class="card"><div class="lbl">Battery</div><div id="s-batt" class="val" style="font-size:28px">--</div><div id="s-batt-lbl" class="unit">volts / mAh</div></div>
      <div class="card"><div class="lbl">Wind</div><div id="s-wind" class="val" style="font-size:24px">--</div><div id="s-wind-u" class="unit">dir / spd</div></div>
      <div class="card"><div class="lbl">Efficiency</div><div id="s-whkm" class="val" style="font-size:24px; color:var(--green)">--</div><div id="s-mahkm" class="unit">-- mAh/km</div></div>
    </div>
  </section>

  <!-- VIEW 3: FULL-SCREEN MESSAGES & GPS DIAGNOSTICS -->
  <section id="view-msgs">
    <div class="msg-head">
      <div style="display:flex; flex-wrap:wrap; gap:12px;">
        <span id="ml-gps">GPS: NO FIX (0 SAT) | HDOP --</span>
        <span id="ml-pos">LAT -- | LON --</span>
        <span id="ml-cnt">0 MESSAGES</span>
      </div>
      <div style="display:flex; gap:6px;">
        <button class="map-btn" onclick="clearMsgs()">Clear Log</button>
      </div>
    </div>
    <div id="msg-list" class="msg-list">
      <div class="msg-item"><span class="sev sev-dim">WAIT</span><span>Waiting for ArduPilot STATUSTEXT messages...</span></div>
    </div>
  </section>

  <!-- LATEST STATUSTEXT -->
  <div id="msgBar" class="msg-bar">
    <span id="msg-txt">Waiting for MAVLink telemetry...</span>
    <span id="hdg-batt" style="color:var(--dim); font-size:11px;">--V | ---°</span>
  </div>

  <!-- VOICE & TRIP CONTROLS -->
  <section id="controlsDock" class="controls">
    <div class="row">
      <button id="voiceBtn" class="primary" onclick="toggleVoice()">START VOICE</button>
      <button class="sec" onclick="testVoice()">Test Audio</button>
      <button class="sec" onclick="resetTrip()">Reset Trip</button>
    </div>
    <div class="row">
      <label>Callout
        <select id="intervalSel">
          <option value="1500">1.5s (Landing)</option>
          <option value="2500" selected>2.5s (Approach)</option>
          <option value="5000">5.0s (Cruise)</option>
          <option value="0">Alerts Only</option>
        </select>
      </label>
      <label>Units
        <select id="unitSel">
          <option value="ms" selected>m/s</option>
          <option value="kmh">km/h</option>
          <option value="kt">knots</option>
        </select>
      </label>
      <label><input id="modeVoiceChk" type="checkbox" checked> Speak Mode Changes</label>
    </div>
    <div class="row">
      <label>Low Spd Warn (m/s) <input id="stallInp" type="number" step="0.5" value="11.0"></label>
      <label>Approach Alt (m) <input id="appAltInp" type="number" step="5" value="40"></label>
    </div>
  </section>
</main>

<script>
let voiceOn = false;
let audioCtx = null;
let wakeLock = null;
let lastSpokenAt = 0;
let lastStallBeepAt = 0;
let lastStatusSeq = 0;
let prevMode = null;
let prevArmed = null;
let viewMode = 'single'; // 'single' | 'all' | 'simple' | 'msgs'
let dialPage = 1;        // 1..4

// GPS Status & Message Log State
const msgHistory = [];
let seenStatusSeq = 0;
let msgPrevConn = null;
let msgPrevMode = null;
let msgPrevArmed = null;
let msgPrevFix = null;

function gpsFixLabel(fix) {
  const names = {0:'NO GPS', 1:'NO FIX', 2:'2D FIX', 3:'3D FIX', 4:'DGPS', 5:'RTK FLT', 6:'RTK FIX'};
  return names[fix] || ('FIX ' + fix);
}

function appendMsg(sevCode, text) {
  const t = new Date().toTimeString().slice(0, 8);
  const sevMap = ['EMERG','ALERT','CRIT','ERR','WARN','NOTICE','INFO','DEBUG'];
  const lbl = sevMap[sevCode] || 'INFO';
  const cls = sevCode <= 3 ? 'sev-crit' : (sevCode === 4 ? 'sev-warn' : (sevCode <= 6 ? 'sev-info' : 'sev-dim'));
  msgHistory.unshift({t, lbl, cls, text});
  if (msgHistory.length > 80) msgHistory.pop();
  renderMsgList();
}

function renderMsgList() {
  const el = document.getElementById('msg-list');
  const cnt = document.getElementById('ml-cnt');
  if (!el) return;
  if (cnt) cnt.textContent = `${msgHistory.length} MESSAGE${msgHistory.length === 1 ? '' : 'S'}`;
  if (!msgHistory.length) {
    el.innerHTML = '<div class="msg-item"><span class="sev sev-dim">INFO</span><span>No STATUSTEXT messages yet.</span></div>';
    return;
  }
  el.innerHTML = '';
  for (const m of msgHistory) {
    const row = document.createElement('div');
    row.className = 'msg-item';
    const b = document.createElement('span');
    b.className = 'sev ' + m.cls;
    b.textContent = m.lbl;
    const tm = document.createElement('span');
    tm.style.color = 'var(--dim)';
    tm.textContent = m.t;
    const tx = document.createElement('span');
    tx.style.wordBreak = 'break-word';
    tx.textContent = m.text;
    row.append(b, tm, tx);
    el.appendChild(row);
  }
}

function clearMsgs() {
  msgHistory.length = 0;
  renderMsgList();
}

function applyTheme(isLight) {
  document.body.classList.toggle('light', isLight);
  const btn = document.getElementById('themeBtn');
  if (btn) {
    btn.textContent = isLight ? 'Dark Mode' : 'Light Mode';
    btn.classList.toggle('active', isLight);
  }
  try { localStorage.setItem('mav_theme', isLight ? 'light' : 'dark'); } catch (e) {}
}

function toggleTheme() {
  applyTheme(!document.body.classList.contains('light'));
}

try {
  if (localStorage.getItem('mav_theme') === 'light') applyTheme(true);
} catch (e) {}

// Smooth 60fps time-based & rate-assisted animation targets (no 359->0 snap or Loiter wrap bug!)
const anim = {
  hdgTarget: 0, hdgCur: 0, hdgRate: 0,
  windDirTarget: 0, windDirCur: 0,
  pitchTarget: 0, pitchCur: 0,
  rollTarget: 0, rollCur: 0,
  climbTarget: 0, climbCur: 0, avgClimbCur: 0,
  lastPollMs: performance.now(),
  lastFrameMs: performance.now(),
  inited: false
};

function mod360(deg) {
  return ((deg % 360) + 360) % 360;
}

function shortestDelta(target, cur) {
  return ((mod360(target - cur) + 180) % 360) - 180;
}

function describeArc(cx, cy, r, aStartDeg, aEndDeg) {
  const sweep = aEndDeg >= aStartDeg ? 1 : 0;
  const diff = Math.abs(aEndDeg - aStartDeg);
  if (diff < 0.8) return '';
  const sRad = aStartDeg * Math.PI / 180;
  const eRad = aEndDeg * Math.PI / 180;
  const x1 = cx + r * Math.sin(sRad), y1 = cy - r * Math.cos(sRad);
  const x2 = cx + r * Math.sin(eRad), y2 = cy - r * Math.cos(eRad);
  return `M ${x1.toFixed(1)},${y1.toFixed(1)} A ${r},${r} 0 ${diff > 180 ? 1 : 0},${sweep} ${x2.toFixed(1)},${y2.toFixed(1)}`;
}

function renderSmoothDials(ts) {
  const dt = Math.min(0.05, Math.max(0.001, (ts - anim.lastFrameMs) / 1000.0));
  anim.lastFrameMs = ts;

  // Dead-reckon heading smoothly between MAVLink ATTITUDE packets using yawspeed
  const ageSincePoll = Math.min(0.15, Math.max(0, (ts - anim.lastPollMs) / 1000.0));
  const predictedHdg = mod360(anim.hdgTarget + anim.hdgRate * ageSincePoll);

  const alphaHdg  = 1 - Math.exp(-dt / 0.12);
  const alphaAtt  = 1 - Math.exp(-dt / 0.08);
  const alphaSlow = 1 - Math.exp(-dt / 0.16);

  anim.hdgCur     += shortestDelta(predictedHdg, anim.hdgCur) * alphaHdg;
  anim.windDirCur += shortestDelta(anim.windDirTarget, anim.windDirCur) * alphaSlow;
  anim.pitchCur   += (anim.pitchTarget - anim.pitchCur) * alphaAtt;
  anim.rollCur    += shortestDelta(anim.rollTarget, anim.rollCur) * alphaAtt;
  const alphaAvg  = 1 - Math.exp(-dt / 3.5);
  anim.climbCur    += (anim.climbTarget - anim.climbCur) * alphaSlow;
  anim.avgClimbCur += (anim.climbTarget - anim.avgClimbCur) * alphaAvg;

  document.getElementById('pfd-horizon').style.transform =
    `rotate(${-anim.rollCur.toFixed(2)}deg) translateY(${(anim.pitchCur * 2.0).toFixed(2)}px)`;
  document.getElementById('comp-rose').style.transform =
    `rotate3d(0,0,1,${(-anim.hdgCur).toFixed(2)}deg)`;
  const windRelDeg = anim.windDirCur + 180 - anim.hdgCur;
  document.getElementById('wind-arrow-grp').style.transform = `rotate(${windRelDeg.toFixed(2)}deg)`;
  document.getElementById('comp-wind-badge-arrow').style.transform = `rotate(${windRelDeg.toFixed(2)}deg)`;

  // Compass turn-rate green slider arc from top lubber (0 deg)
  const turnSweep = Math.max(-110, Math.min(110, (anim.hdgRate || 0) * 2.2));
  const cSlider = document.getElementById('comp-slider-arc');
  if (cSlider) {
    cSlider.setAttribute('d', Math.abs(turnSweep) > 2 ? describeArc(100, 100, 56.5, 0, turnSweep) : describeArc(100, 100, 56.5, -2, 2));
  }

  const clampV = (v) => Math.max(-5.2, Math.min(5.2, v));
  const needleDeg = -90 + clampV(anim.climbCur) * 24.0;
  const avgBugDeg = -90 + clampV(anim.avgClimbCur) * 24.0;
  document.getElementById('vario-needle').style.transform = `rotate(${needleDeg.toFixed(2)}deg)`;
  document.getElementById('vario-red-bug').style.transform = `rotate(${needleDeg.toFixed(2)}deg)`;
  document.getElementById('vario-avg-bug').style.transform = `rotate(${avgBugDeg.toFixed(2)}deg)`;

  const vSlider = document.getElementById('vario-slider-arc');
  if (vSlider) {
    vSlider.setAttribute('d', describeArc(100, 100, 52.5, -90, needleDeg));
    vSlider.setAttribute('stroke', anim.climbCur >= 0 ? 'var(--lx-green)' : 'var(--lx-sink)');
  }

  requestAnimationFrame(renderSmoothDials);
}
requestAnimationFrame(renderSmoothDials);

function setView(v) {
  viewMode = v;
  ['single','all','simple','msgs'].forEach((id) => {
    const btn = document.getElementById('tab-' + id);
    if (btn) btn.classList.toggle('active', v === id);
  });

  const isDial = (v === 'single' || v === 'all');
  const isFull = (v === 'msgs');
  document.getElementById('view-lxnav').style.display  = isDial ? 'flex' : 'none';
  document.getElementById('view-simple').style.display = (v === 'simple') ? 'flex' : 'none';
  document.getElementById('view-msgs').style.display   = isFull ? 'flex' : 'none';
  document.getElementById('msgBar').style.display      = isFull ? 'none' : 'flex';
  document.getElementById('controlsDock').style.display = isFull ? 'none' : 'flex';

  for (let i = 1; i <= 4; i++) {
    const el = document.getElementById('dial-' + i);
    const circle = el.querySelector('.gauge-circle');
    el.style.display = (v === 'all' || i === dialPage) ? 'flex' : 'none';
    circle.classList.toggle('single', v === 'single');
  }
}

function onDialTap(i) {
  if (viewMode === 'all') {
    dialPage = i;
    setView('single');
  } else {
    dialPage = (dialPage % 4) + 1;
    setView('single');
  }
}

function beep(freq=880, dur=0.14) {
  try {
    if (!audioCtx) audioCtx = new (window.AudioContext || window.webkitAudioContext)();
    if (audioCtx.state === 'suspended') audioCtx.resume();
    const osc = audioCtx.createOscillator();
    const gain = audioCtx.createGain();
    osc.frequency.value = freq;
    gain.gain.value = 0.25;
    osc.connect(gain); gain.connect(audioCtx.destination);
    osc.start(); osc.stop(audioCtx.currentTime + dur);
  } catch (e) {}
}

function speak(text, interrupt=false) {
  if (!voiceOn || !('speechSynthesis' in window)) return;
  if (interrupt) window.speechSynthesis.cancel();
  else if (window.speechSynthesis.speaking) return;
  const u = new SpeechSynthesisUtterance(text);
  u.rate = 1.15;
  window.speechSynthesis.speak(u);
}

function prettyModeSpeech(m) {
  const map = {
    'FBWA': 'fly by wire A', 'FBWB': 'fly by wire B', 'RTL': 'R T L',
    'QRTL': 'Q R T L', 'QLOITER': 'Q loiter', 'QLAND': 'Q land',
    'QSTABILIZE': 'Q stabilize', 'QHOVER': 'Q hover', 'ACRO': 'acro',
    'AUTO': 'auto', 'CRUISE': 'cruise', 'LOITER': 'loiter', 'MANUAL': 'manual',
    'STABILIZE': 'stabilize', 'TRAINING': 'training', 'GUIDED': 'guided', 'CIRCLE': 'circle'
  };
  return map[m] || m;
}

async function toggleVoice() {
  voiceOn = !voiceOn;
  const btn = document.getElementById('voiceBtn');
  if (voiceOn) {
    btn.textContent = 'STOP VOICE';
    btn.classList.add('stop');
    beep(660, 0.12);
    speak('First Officer active', true);
    try { if ('wakeLock' in navigator) wakeLock = await navigator.wakeLock.request('screen'); } catch (e) {}
  } else {
    btn.textContent = 'START VOICE';
    btn.classList.remove('stop');
    if ('speechSynthesis' in window) window.speechSynthesis.cancel();
    if (wakeLock) { try { await wakeLock.release(); } catch (e) {} wakeLock = null; }
  }
}

function testVoice() {
  const was = voiceOn;
  voiceOn = true;
  beep(880, 0.12);
  speak('Mode fly by wire A. Speed 14, Alt 18. Gimbal in, cleared for land', true);
  if (!was) setTimeout(() => { voiceOn = false; }, 100);
}

async function resetTrip() {
  try { await fetch('/api/reset_trip', {method: 'POST'}); } catch (e) {}
}

function fmtSpeed(ms, unit) {
  if (unit === 'kmh') return [ms * 3.6, 'km/h'];
  if (unit === 'kt')  return [ms * 1.94384, 'kt'];
  return [ms, 'm/s'];
}

function fmtMMSS(sec) {
  const s = Math.max(0, Math.floor(sec));
  const h = Math.floor(s / 3600);
  const m = Math.floor((s % 3600) / 60);
  const rem = s % 60;
  if (h > 0) return `${h}:${String(m).padStart(2,'0')}:${String(rem).padStart(2,'0')}`;
  return `${String(m).padStart(2,'0')}:${String(rem).padStart(2,'0')}`;
}

async function poll() {
  try {
    const r = await fetch('/api/telem', {cache: 'no-store'});
    const d = await r.json();

    const unit = document.getElementById('unitSel').value;
    const [ias, uLbl] = fmtSpeed(d.airspeed, unit);
    const [gs]  = fmtSpeed(d.groundspeed, unit);
    const [wspd] = fmtSpeed(d.wind_spd, unit);

    document.getElementById('conn-dot').className = 'dot' + (d.connected ? '' : ' bad');
    document.getElementById('conn-txt').textContent = d.connected ? 'LINK OK' : 'NO LINK';
    document.getElementById('mode-pill').textContent = 'MODE: ' + (d.mode || '--');
    const armPill = document.getElementById('arm-pill');
    armPill.textContent = d.armed ? 'ARMED' : 'DISARMED';
    armPill.classList.toggle('armed', !!d.armed);

    // GPS Fix & Satellites pill + Messages header diagnostics
    const fix = d.gps_fix || 0, sats = d.gps_sats || 0;
    const fixTxt = `${gpsFixLabel(fix)} · ${sats} SAT`;
    const gpsPill = document.getElementById('gps-pill');
    gpsPill.textContent = fixTxt;
    gpsPill.className = 'pill gps-pill ' + (fix >= 3 ? 'fix-ok' : (fix === 2 ? 'fix-2d' : 'fix-no'));

    const hasPos = d.lat && d.lon && (Math.abs(d.lat) > 0.01 || Math.abs(d.lon) > 0.01);
    const hdopTxt = (d.hdop > 0 && d.hdop < 99) ? d.hdop.toFixed(1) : '--';
    document.getElementById('ml-gps').textContent = `GPS: ${fixTxt} | HDOP ${hdopTxt}`;
    document.getElementById('ml-pos').textContent = hasPos ? `LAT ${d.lat.toFixed(6)} | LON ${d.lon.toFixed(6)}` : 'LAT -- | LON --';

    // Capture incoming STATUSTEXT + live Link/GPS/Mode/Arm events into full-screen message history
    if (d.status_seq > seenStatusSeq && d.statustext) {
      seenStatusSeq = d.status_seq;
      appendMsg(d.status_sev ?? 6, d.statustext);
    }
    if (msgPrevConn === null || d.connected !== msgPrevConn) {
      msgPrevConn = !!d.connected;
      if (d.connected) appendMsg(6, `Telemetry active (${d.mode || 'LINK OK'})`);
      else appendMsg(4, 'MAVLink telemetry disconnected');
    }
    if (d.connected) {
      if (msgPrevMode !== null && d.mode && d.mode !== msgPrevMode) {
        appendMsg(6, `Flight mode -> ${d.mode}`);
      }
      if (d.mode && d.mode !== 'UNKNOWN') msgPrevMode = d.mode;
      if (msgPrevArmed !== null && d.armed !== msgPrevArmed) {
        appendMsg(d.armed ? 4 : 6, d.armed ? 'Vehicle ARMED' : 'Vehicle DISARMED');
      }
      msgPrevArmed = !!d.armed;
      if (msgPrevFix === null || (fix >= 3 && msgPrevFix < 3) || (fix < 3 && msgPrevFix >= 3)) {
        if (msgPrevFix !== null || fix > 0) appendMsg(fix >= 3 ? 6 : 4, `GPS: ${fixTxt}`);
      }
      msgPrevFix = fix;
    }

    // Smooth animation targets
    anim.pitchTarget = d.pitch_deg;
    anim.rollTarget  = d.roll_deg;
    anim.hdgTarget   = d.heading;
    anim.hdgRate     = d.yawspeed_dps || 0;
    anim.climbTarget = d.climb;
    anim.windDirTarget = d.wind_dir;
    anim.lastPollMs  = performance.now();
    if (!anim.inited && d.connected) {
      anim.hdgCur = anim.hdgTarget;
      anim.windDirCur = anim.windDirTarget;
      anim.inited = true;
    }

    // 1. PFD text
    document.getElementById('pfd-spd').textContent = d.connected ? Math.round(ias) : '--';
    document.getElementById('pfd-spd-u').textContent = uLbl;
    document.getElementById('pfd-alt').textContent = d.connected ? Math.round(d.alt_rel) : '--';
    document.getElementById('pfd-mode').textContent = (d.mode || '--').slice(0, 8);

    // 2. LXNAV S80 Variometer text
    const avgV = anim.avgClimbCur;
    const vEl = document.getElementById('vario-val');
    vEl.textContent = (avgV >= 0 ? '' : '-') + Math.abs(avgV).toFixed(1);
    document.getElementById('vario-gs').textContent = d.connected ? Math.round(gs) : '--';
    document.getElementById('vario-gs-lbl').textContent = uLbl;
    document.getElementById('vario-alt').textContent = d.connected ? Math.round(d.alt_rel) : '--';
    const spkEl = document.getElementById('vario-spk');
    spkEl.style.color = voiceOn ? '#1e90ff' : 'var(--dim)';
    spkEl.setAttribute('fill', voiceOn ? '#1e90ff' : 'var(--dim)');
    const bPct = (d.batt_rem >= 0) ? Math.min(100, Math.max(0, d.batt_rem)) : 100;
    const bBar = document.getElementById('vario-batt-bar');
    bBar.setAttribute('width', (12 * bPct / 100).toFixed(1));
    bBar.setAttribute('fill', bPct > 40 ? '#30d158' : (bPct > 20 ? '#ffcc00' : '#ff3b30'));

    // 3. LX Eos Compass & Wind (Head/Tail + Crosswind XW)
    document.getElementById('comp-hdg').textContent = `${String(Math.round(d.heading) % 360).padStart(3,'0')}°`;
    const windGrp = document.getElementById('wind-arrow-grp');
    const windBadge = document.getElementById('comp-wind-badge-arrow');
    const xwEl = document.getElementById('comp-xw');
    let hwSummary = `dir / ${uLbl}`;
    if (d.wind_valid) {
      windGrp.style.opacity = '1';
      windBadge.style.opacity = '1';
      document.getElementById('comp-wind').textContent = `${String(Math.round(d.wind_dir)).padStart(3,'0')}° / ${wspd.toFixed(1)} ${uLbl}`;
      const relRad = (d.wind_dir - d.heading) * Math.PI / 180;
      const headMs = d.wind_spd * Math.cos(relRad);
      const crossMs = d.wind_spd * Math.sin(relRad);
      const [headU] = fmtSpeed(Math.abs(headMs), unit);
      const [crossU] = fmtSpeed(Math.abs(crossMs), unit);
      const hwTxt = (headMs >= 0 ? `HEAD ${headU.toFixed(1)}` : `TAIL ${headU.toFixed(1)}`) + ` ${uLbl}`;
      document.getElementById('comp-hw').textContent = hwTxt;
      let xwTxt = `XW 0.0 ${uLbl}`;
      if (Math.abs(crossMs) >= 0.15) {
        // crossMs > 0 means wind from Right wing (pushes Left); crossMs < 0 means from Left wing (pushes Right)
        xwTxt = crossMs > 0 ? `XW R ${crossU.toFixed(1)} ◀` : `XW L ${crossU.toFixed(1)} ▶`;
      }
      xwEl.textContent = xwTxt;
      xwEl.setAttribute('fill', Math.abs(crossMs) >= 7.0 ? 'var(--red)' : (Math.abs(crossMs) >= 4.0 ? 'var(--yellow)' : 'var(--lx-green)'));
      hwSummary = `${hwTxt} | ${xwTxt}`;
    } else {
      windGrp.style.opacity = '0.2';
      windBadge.style.opacity = '0.25';
      document.getElementById('comp-wind').textContent = `---° / -- ${uLbl}`;
      document.getElementById('comp-hw').textContent = 'NO WIND';
      xwEl.textContent = 'XW --';
      xwEl.setAttribute('fill', 'var(--dim)');
    }

    // 4. Battery & Wh/km + mAh/km
    document.getElementById('pow-v').textContent = d.connected ? `${d.batt_v.toFixed(1)}V` : '--V';
    document.getElementById('pow-a').textContent = d.connected ? `${d.batt_a.toFixed(1)}A` : '--A';
    document.getElementById('pow-mah').textContent = `${Math.round(d.batt_mah)} mAh`;
    document.getElementById('pow-whkm').textContent =
      (d.wh_km_inst > 0 && d.wh_km_inst < 999) ? `${d.wh_km_inst.toFixed(1)} Wh/km` : '-- Wh/km';
    document.getElementById('pow-mahkm').textContent =
      (d.mah_km_inst > 0 && d.mah_km_inst < 99999) ? `${Math.round(d.mah_km_inst)} mAh/km` : '-- mAh/km';
    const pct = (d.batt_rem >= 0) ? Math.min(100, Math.max(0, d.batt_rem)) : 100;
    const powArc = document.getElementById('pow-arc');
    powArc.setAttribute('stroke-dashoffset', (527.8 * (1 - pct / 100)).toFixed(1));
    powArc.setAttribute('stroke', pct > 40 ? 'var(--green)' : (pct > 20 ? 'var(--yellow)' : 'var(--red)'));

    // Big-Number View
    document.getElementById('s-ias').textContent = d.connected ? ias.toFixed(1) : '--';
    document.getElementById('s-ias-u').textContent = uLbl;
    document.getElementById('s-alt').textContent = d.connected ? d.alt_rel.toFixed(1) : '--';
    document.getElementById('s-gs').textContent = d.connected ? gs.toFixed(1) : '--';
    document.getElementById('s-gs-u').textContent = uLbl;
    document.getElementById('s-batt').textContent = d.connected ? `${d.batt_v.toFixed(1)}V` : '--';
    document.getElementById('s-batt-lbl').textContent = `${d.batt_a.toFixed(1)}A / ${Math.round(d.batt_mah)}mAh`;
    document.getElementById('s-wind').textContent = d.wind_valid ? `${Math.round(d.wind_dir)}° / ${wspd.toFixed(1)}` : '--';
    document.getElementById('s-wind-u').textContent = hwSummary;
    document.getElementById('s-whkm').textContent =
      (d.wh_km_inst > 0 && d.wh_km_inst < 999) ? `${d.wh_km_inst.toFixed(1)} Wh/km` : '-- Wh/km';
    document.getElementById('s-mahkm').textContent =
      (d.mah_km_inst > 0 && d.mah_km_inst < 99999) ? `${Math.round(d.mah_km_inst)} mAh/km` : '-- mAh/km';

    // Message & summary bar
    const msgEl = document.getElementById('msg-txt');
    if (d.statustext) {
      msgEl.textContent = d.statustext;
    } else if (d.connected) {
      msgEl.textContent = `Telemetry active (${d.mode || 'LINK OK'})`;
    } else {
      msgEl.textContent = 'Waiting for MAVLink telemetry...';
    }
    document.getElementById('hdg-batt').textContent = `${d.batt_v.toFixed(1)}V | ${d.batt_a.toFixed(1)}A | ${String(Math.round(d.heading)%360).padStart(3,'0')}°`;

    // Voice Engine
    if (d.connected) {
      const modeChanged = (prevMode !== null && d.mode && d.mode !== prevMode);
      const armChanged  = (prevArmed !== null && d.armed !== prevArmed);
      if (d.mode && d.mode !== 'UNKNOWN') prevMode = d.mode;
      prevArmed = d.armed;

      if (!voiceOn) return;
      const now = Date.now();

      if (armChanged) {
        beep(d.armed ? 780 : 440, 0.14);
        speak(d.armed ? 'Armed' : 'Disarmed', true);
        lastSpokenAt = now;
        return;
      }
      if (modeChanged && document.getElementById('modeVoiceChk').checked) {
        beep(700, 0.10);
        speak('Mode ' + prettyModeSpeech(d.mode), true);
        lastSpokenAt = now;
        return;
      }
      if (d.status_seq > lastStatusSeq) {
        lastStatusSeq = d.status_seq;
        const txt = (d.statustext || '').trim();
        if (txt && (d.status_sev <= 5 || /GIMBAL|WARN|FAIL|STALL|LAND/i.test(txt))) {
          if (d.status_sev <= 4 || /WARN/i.test(txt)) beep(980, 0.18);
          speak(txt.replace(/[:_]/g, ' '), true);
          lastSpokenAt = now;
          return;
        }
      }
      const stallLim = parseFloat(document.getElementById('stallInp').value) || 0;
      if (d.armed && d.alt_rel > 3.0 && stallLim > 0 && d.airspeed < stallLim) {
        if (now - lastStallBeepAt > 2000) {
          lastStallBeepAt = now;
          beep(1200, 0.12);
          setTimeout(() => beep(1200, 0.12), 160);
          speak('Low speed ' + Math.round(ias), true);
          lastSpokenAt = now;
          return;
        }
      }
      const interval = parseInt(document.getElementById('intervalSel').value, 10);
      const appAlt = parseFloat(document.getElementById('appAltInp').value) || 40;
      if (interval > 0 && d.armed) {
        const effInterval = (d.alt_rel <= appAlt) ? interval : Math.max(interval, 6000);
        if (now - lastSpokenAt >= effInterval) {
          lastSpokenAt = now;
          speak('Speed ' + Math.round(ias) + ', Alt ' + Math.round(d.alt_rel), false);
        }
      }
    }
  } catch (e) {}
}

(function buildVarioScale() {
  const g = document.getElementById('vario-ticks');
  if (!g) return;
  const ns = 'http://www.w3.org/2000/svg';
  for (let v = -5; v <= 5; v += 0.5) {
    const isMajor = Number.isInteger(v);
    // 0 at left (-90 deg), +5 top-right (+30 deg), -5 bottom-right (-210 deg) -> 24 deg per m/s
    const rad = (-90 + v * 24.0) * Math.PI / 180;
    const sin = Math.sin(rad), cos = Math.cos(rad);
    const r1 = isMajor ? 77 : 82, r2 = 91;
    const line = document.createElementNS(ns, 'line');
    line.setAttribute('x1', (100 + r1 * sin).toFixed(1));
    line.setAttribute('y1', (100 - r1 * cos).toFixed(1));
    line.setAttribute('x2', (100 + r2 * sin).toFixed(1));
    line.setAttribute('y2', (100 - r2 * cos).toFixed(1));
    line.setAttribute('stroke', isMajor ? 'var(--tick-maj)' : 'var(--tick-min)');
    line.setAttribute('stroke-width', isMajor ? '2.1' : '1.2');
    line.setAttribute('stroke-linecap', 'round');
    g.appendChild(line);
    if (isMajor) {
      const rt = 65;
      const txt = document.createElementNS(ns, 'text');
      txt.setAttribute('x', (100 + rt * sin).toFixed(1));
      txt.setAttribute('y', (104.5 - rt * cos).toFixed(1));
      txt.setAttribute('text-anchor', 'middle');
      txt.setAttribute('font-size', '12.5');
      txt.setAttribute('font-weight', '700');
      txt.setAttribute('font-family', 'var(--sans)');
      txt.setAttribute('fill', 'var(--dial-fg)');
      txt.textContent = String(Math.abs(v));
      g.appendChild(txt);
    }
  }
})();

(function buildCompassRose() {
  const g = document.getElementById('comp-rose');
  if (!g) return;
  const ns = 'http://www.w3.org/2000/svg';
  const cards = {0:'N', 90:'E', 180:'S', 270:'W'};
  const cardColors = {0:'var(--comp-n)', 90:'var(--comp-ew)', 180:'var(--comp-s)', 270:'var(--comp-ew)'};

  for (let deg = 0; deg < 360; deg += 5) {
    const isMajor = (deg % 30 === 0);
    const isMid   = (deg % 10 === 0);
    const rad = deg * Math.PI / 180;
    const sin = Math.sin(rad), cos = Math.cos(rad);
    const r1 = isMajor ? 79 : (isMid ? 83 : 86), r2 = 91;
    const line = document.createElementNS(ns, 'line');
    line.setAttribute('x1', (100 + r1 * sin).toFixed(1));
    line.setAttribute('y1', (100 - r1 * cos).toFixed(1));
    line.setAttribute('x2', (100 + r2 * sin).toFixed(1));
    line.setAttribute('y2', (100 - r2 * cos).toFixed(1));
    line.setAttribute('stroke', isMajor ? 'var(--tick-maj)' : 'var(--tick-min)');
    line.setAttribute('stroke-width', isMajor ? '1.6' : '1');
    g.appendChild(line);

    if (isMajor) {
      const rt = 68;
      const txt = document.createElementNS(ns, 'text');
      const x = 100 + rt * sin, y = 100 - rt * cos;
      txt.setAttribute('x', x.toFixed(1));
      txt.setAttribute('y', (y + 3.5).toFixed(1));
      txt.setAttribute('text-anchor', 'middle');
      txt.setAttribute('font-size', cards[deg] ? '11.5' : '8.5');
      txt.setAttribute('font-weight', '800');
      txt.setAttribute('font-family', 'var(--mono)');
      // Only N=Red, E/W=Green, S & all numbers=Theme Ink
      txt.setAttribute('fill', cardColors[deg] || 'var(--comp-s)');
      txt.setAttribute('transform', `rotate(${deg} ${x.toFixed(1)} ${y.toFixed(1)})`);
      txt.textContent = cards[deg] || String(deg / 10);
      g.appendChild(txt);
    }
  }
})();

async function pollLoop() {
  await poll();
  setTimeout(pollLoop, 50);
}
pollLoop();
</script>
</body>
</html>
)FOHUD";
