// Auto-generated from web/aeroshaft_dashboard.html by web/embed_dashboard.py - do not edit.
#pragma once
#include <pgmspace.h>
const char INDEX_HTML[] PROGMEM = R"AEROWEB(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>AeroShaft Monitor</title>
<style>
:root{
  --bg:#060d1a; --surface:#0b1628; --panel:#0f1d33; --rim:#1d3253; --rim2:#284670;
  --text:#e8f0fb; --muted:#8aa3c2; --faint:#5d7898;
  --brand:#1e64ff; --brand2:#4d8dff; --cyan:#38bdf8; --green:#22c55e; --amber:#f59e0b; --red:#ef4444; --purple:#a78bfa; --pink:#f472b6;
  --shadow:0 6px 24px rgba(0,0,0,.35); --radius:14px;
  color-scheme:dark;
}
:root[data-theme="light"]{
  --bg:#eef3fa; --surface:#ffffff; --panel:#ffffff; --rim:#d6e1f0; --rim2:#bccde6;
  --text:#0d1b2e; --muted:#4f6684; --faint:#7d93b0;
  --brand:#0b4fe0; --brand2:#2f6cf0; --cyan:#0284c7; --green:#16a34a; --amber:#c27803; --red:#dc2626; --purple:#7c3aed; --pink:#db2777;
  --shadow:0 4px 18px rgba(20,40,80,.08); color-scheme:light;
}
@media (prefers-color-scheme: light){ :root:not([data-theme="dark"]){
  --bg:#eef3fa; --surface:#ffffff; --panel:#ffffff; --rim:#d6e1f0; --rim2:#bccde6;
  --text:#0d1b2e; --muted:#4f6684; --faint:#7d93b0;
  --brand:#0b4fe0; --brand2:#2f6cf0; --cyan:#0284c7; --green:#16a34a; --amber:#c27803; --red:#dc2626; --purple:#7c3aed; --pink:#db2777;
  --shadow:0 4px 18px rgba(20,40,80,.08); color-scheme:light; } }
*{box-sizing:border-box}
html,body{margin:0}
body{background:var(--bg);color:var(--text);font:13px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,Arial,sans-serif;-webkit-font-smoothing:antialiased}
button,input,select{font:inherit;color:inherit}
h2{font-size:14px;margin:0;font-weight:700}
h3{font-size:12px;margin:0;font-weight:700}
.sub{margin:2px 0 0;color:var(--muted);font-size:11px}
.num{font-variant-numeric:tabular-nums}

/* header */
.top{position:sticky;top:0;z-index:20;background:color-mix(in srgb,var(--bg) 88%,transparent);backdrop-filter:blur(10px);border-bottom:1px solid var(--rim)}
.top-in{max-width:1480px;margin:auto;padding:10px 16px;display:flex;align-items:center;gap:12px;flex-wrap:wrap}
.brand{display:flex;align-items:center;gap:10px;margin-right:auto}
.mark{display:flex;gap:2px}
.mark i{display:grid;place-items:center;width:20px;height:24px;background:var(--brand);color:#fff;font-style:normal;font-weight:900;font-size:13px;border-radius:2px}
.brand b{font-size:15px;letter-spacing:.02em}
.brand span{display:block;font-size:10px;color:var(--muted);letter-spacing:.12em;text-transform:uppercase}
.pill{display:inline-flex;align-items:center;gap:6px;border:1px solid var(--rim);border-radius:999px;padding:4px 10px;font-size:11px;color:var(--muted);white-space:nowrap;background:var(--surface)}
.dot{width:8px;height:8px;border-radius:50%;background:var(--faint)}
.dot.on{background:var(--green);box-shadow:0 0 8px var(--green)}
.dot.off{background:var(--red)}
.ep{display:flex;gap:6px}
.ep input{width:170px;background:var(--surface);border:1px solid var(--rim);border-radius:8px;padding:5px 8px;font-size:12px}
.btn{background:var(--brand);color:#fff;border:0;border-radius:8px;padding:6px 12px;font-weight:600;font-size:12px;cursor:pointer}
.btn:hover{background:var(--brand2)}
.btn.ghost{background:var(--surface);color:var(--text);border:1px solid var(--rim)}
.btn.ghost:hover{border-color:var(--brand2)}
.btn.sm{padding:4px 9px;font-size:11px}
.btn.danger{background:color-mix(in srgb,var(--red) 85%,#000)}
.iconbtn{background:var(--surface);border:1px solid var(--rim);border-radius:8px;width:32px;height:30px;cursor:pointer}

/* tabs */
.tabs{max-width:1480px;margin:auto;padding:0 16px;display:flex;gap:4px;overflow-x:auto;scrollbar-width:none}
.tabs::-webkit-scrollbar{display:none}
.tab-btn{background:none;border:0;border-bottom:2px solid transparent;color:var(--muted);padding:8px 12px;font-weight:600;font-size:12px;cursor:pointer;white-space:nowrap}
.tab-btn.active{color:var(--text);border-bottom-color:var(--brand2)}
.tab-btn .cnt{background:var(--red);color:#fff;border-radius:999px;padding:0 6px;font-size:10px;margin-left:4px;display:none}

main{max-width:1480px;margin:auto;padding:14px 16px 90px}
.tab{display:none}
.tab.active{display:block}
.banner{display:none;margin-bottom:12px;padding:9px 12px;border-radius:10px;border:1px solid var(--amber);background:color-mix(in srgb,var(--amber) 12%,var(--surface));color:var(--amber);font-size:12px}

.grid{display:grid;gap:12px}
.g2{grid-template-columns:repeat(2,minmax(0,1fr))}
.g3{grid-template-columns:repeat(3,minmax(0,1fr))}
.g4{grid-template-columns:repeat(4,minmax(0,1fr))}
.hero{grid-template-columns:1.35fr 1fr 1fr}
.mt{margin-top:12px}
.card{background:var(--panel);border:1px solid var(--rim);border-radius:var(--radius);box-shadow:var(--shadow);padding:14px;min-width:0}
.card-h{display:flex;align-items:flex-start;justify-content:space-between;gap:8px;margin-bottom:10px}
.badge{display:inline-block;border-radius:999px;padding:3px 9px;font-size:10px;font-weight:800;letter-spacing:.06em;white-space:nowrap;border:1px solid}
.b-ok{color:var(--green);border-color:color-mix(in srgb,var(--green) 45%,transparent);background:color-mix(in srgb,var(--green) 12%,transparent)}
.b-watch{color:var(--amber);border-color:color-mix(in srgb,var(--amber) 45%,transparent);background:color-mix(in srgb,var(--amber) 12%,transparent)}
.b-bad{color:var(--red);border-color:color-mix(in srgb,var(--red) 50%,transparent);background:color-mix(in srgb,var(--red) 14%,transparent)}
.b-none{color:var(--muted);border-color:var(--rim);background:transparent}
.kv{display:flex;justify-content:space-between;gap:10px;padding:6px 0;border-top:1px solid var(--rim);font-size:12px;color:var(--muted)}
.kv:first-child{border-top:0}
.kv b{color:var(--text);font-weight:600;text-align:right}
.bar{height:7px;border-radius:7px;background:var(--rim);overflow:hidden}
.bar i{display:block;height:100%;width:0;border-radius:7px;background:var(--brand2);transition:width .4s}
.big{font-size:26px;font-weight:800;line-height:1.1}
.unit{font-size:12px;color:var(--muted);font-weight:500;margin-left:2px}
.muted{color:var(--muted)}
.small{font-size:11px}

/* gauge */
.gauge-wrap{display:flex;align-items:center;gap:16px}
.gauge{width:150px;height:130px;flex:0 0 150px}
.gauge .trk{fill:none;stroke:var(--rim);stroke-width:11;stroke-linecap:round}
.gauge .arc{fill:none;stroke:var(--green);stroke-width:11;stroke-linecap:round;transition:stroke-dashoffset .6s,stroke .4s}
.gauge text{fill:var(--text);font-weight:800;text-anchor:middle}

/* KPI tiles */
.kpis{grid-template-columns:repeat(7,minmax(0,1fr))}
.kpi{padding:12px}
.kpi .lbl{font-size:10px;color:var(--muted);font-weight:700;letter-spacing:.08em;text-transform:uppercase;display:flex;justify-content:space-between;gap:4px}
.kpi .val{font-size:21px;font-weight:800;margin-top:4px}
.kpi .note{font-size:10px;color:var(--muted);margin-top:2px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.kpi canvas{width:100%;height:34px;display:block;margin-top:6px}
.st{width:8px;height:8px;border-radius:50%;display:inline-block;background:var(--faint)}

/* charts */
.chart{width:100%;height:200px;display:block}
.chart.tall{height:250px}
.chart.short{height:120px}

/* sensors */
.sens-head{display:flex;justify-content:space-between;align-items:flex-start;gap:8px}
.sens-name{font-weight:700}
.sens-pin{font-size:10px;color:var(--faint)}
.sens-val{font-size:22px;font-weight:800;margin:8px 0 2px}

/* AI */
.verdict{font-size:20px;font-weight:800;line-height:1.2}
.prob{display:grid;grid-template-columns:minmax(0,180px) 1fr 44px;gap:8px;align-items:center;font-size:11px;margin-top:6px}
.prob b{font-weight:600;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.prob span{text-align:right;color:var(--muted)}
.evi{display:flex;gap:6px;flex-wrap:wrap;margin-top:8px}
.evi span{border:1px solid var(--rim);border-radius:6px;padding:2px 8px;font-size:10px;font-weight:700;color:var(--faint)}
.evi span.on{color:#fff;background:var(--brand);border-color:var(--brand)}
table{width:100%;border-collapse:collapse;font-size:11.5px}
th{color:var(--muted);font-weight:700;text-align:left;padding:5px 6px;border-bottom:1px solid var(--rim);font-size:10.5px;text-transform:uppercase;letter-spacing:.05em}
td{padding:5px 6px;border-bottom:1px solid var(--rim);font-variant-numeric:tabular-nums;vertical-align:top}
tr.abn td{color:var(--red);font-weight:700}
.fbar{position:relative;height:8px;background:var(--rim);border-radius:4px;min-width:80px}
.fbar .band{position:absolute;top:0;bottom:0;background:color-mix(in srgb,var(--green) 35%,transparent);border-radius:4px}
.fbar .mk{position:absolute;top:-3px;width:3px;height:14px;border-radius:2px;background:var(--text)}
.alert-item{border:1px solid var(--rim);border-radius:10px;padding:10px;margin-top:8px;cursor:pointer}
.alert-item .t{display:flex;justify-content:space-between;gap:8px;font-weight:700}
.alert-item .body{display:none;margin-top:8px;font-size:12px}
.alert-item.open .body{display:block}

/* acoustic */
.legend{display:flex;gap:12px;flex-wrap:wrap;font-size:10.5px;color:var(--muted);margin-top:6px}
.legend i{display:inline-block;width:10px;height:10px;border-radius:2px;margin-right:4px;vertical-align:-1px}
.zbars{display:grid;grid-template-columns:repeat(5,1fr);gap:8px;align-items:end;height:120px;margin-top:6px}
.zcol{display:flex;flex-direction:column;align-items:center;gap:4px;height:100%;justify-content:flex-end}
.zcol .col{width:70%;border-radius:4px 4px 0 0;background:var(--cyan);min-height:2px;transition:height .4s}
.zcol small{font-size:9.5px;color:var(--muted);text-align:center}
.btnrow{display:flex;gap:6px;flex-wrap:wrap;margin-top:8px}

/* lift */
.shaft{position:relative;height:300px;width:120px;margin:auto;border-left:3px solid var(--rim2);border-right:3px solid var(--rim2)}
.shaft .fl{position:absolute;left:-30px;right:0;height:1px;background:var(--rim);font-size:10px;color:var(--muted)}
.cabin{position:absolute;left:12px;right:12px;height:44px;border:2px solid var(--cyan);border-radius:6px;background:color-mix(in srgb,var(--cyan) 12%,var(--surface));transition:bottom 1s linear;display:flex;justify-content:center}
.cabin i{width:2px;background:var(--text);margin:6px 2px;transition:margin .4s}

/* chat */
.chat{display:flex;flex-direction:column;height:calc(100vh - 190px);min-height:420px}
.chat-log{flex:1;overflow-y:auto;padding:4px 2px;display:flex;flex-direction:column;gap:10px}
.msg{max-width:86%;padding:9px 12px;border-radius:12px;font-size:12.5px;line-height:1.55;white-space:pre-wrap;word-wrap:break-word}
.msg.bot{background:var(--surface);border:1px solid var(--rim);align-self:flex-start;border-bottom-left-radius:4px}
.msg.me{background:var(--brand);color:#fff;align-self:flex-end;border-bottom-right-radius:4px}
.msg code{background:color-mix(in srgb,var(--rim) 70%,transparent);padding:0 4px;border-radius:4px;font-size:11.5px}
.msg .meta{display:block;font-size:9.5px;color:var(--faint);margin-top:4px}
.msg.me .meta{color:#cfe0ff}
.chips{display:flex;gap:6px;flex-wrap:wrap;margin:8px 0}
.chip{border:1px solid var(--rim);background:var(--surface);border-radius:999px;padding:4px 10px;font-size:11px;cursor:pointer;color:var(--text)}
.chip:hover{border-color:var(--brand2);color:var(--brand2)}
.chat-in{display:flex;gap:8px}
.chat-in input{flex:1;background:var(--surface);border:1px solid var(--rim);border-radius:10px;padding:9px 12px}
.typing{align-self:flex-start;color:var(--muted);font-size:11px;padding-left:4px;display:none}
.toast{background:var(--panel);border:1px solid var(--rim2);border-left:5px solid var(--amber);border-radius:10px;box-shadow:0 12px 30px rgba(0,0,0,.4);padding:10px 12px;font-size:12px;cursor:pointer;animation:tin .25s ease-out}
.toast.crit{border-left-color:var(--red)} .toast.info{border-left-color:var(--cyan)}
.toast b{display:block;margin-bottom:2px}
@keyframes tin{from{transform:translateX(30px);opacity:0}to{transform:none;opacity:1}}
.al-card{border:1px solid var(--rim);border-left:5px solid var(--amber);border-radius:10px;padding:10px 12px;margin-top:8px}
.al-card.crit{border-left-color:var(--red);background:color-mix(in srgb,var(--red) 6%,transparent)}
.al-card.info{border-left-color:var(--cyan)}
.al-card .t{display:flex;justify-content:space-between;gap:8px;font-weight:800}
.rec{border:1px solid var(--rim);border-radius:10px;padding:9px 11px;margin-top:8px;font-size:12px}
.rec .p{font-size:10px;font-weight:800;letter-spacing:.06em;margin-right:6px}
.fab{position:fixed;right:18px;bottom:18px;z-index:40;width:54px;height:54px;border-radius:50%;border:0;background:var(--brand);color:#fff;font-size:22px;box-shadow:0 8px 24px rgba(0,0,0,.35);cursor:pointer}
.dock{position:fixed;right:18px;bottom:84px;z-index:40;width:min(420px,calc(100vw - 24px));background:var(--panel);border:1px solid var(--rim2);border-radius:16px;box-shadow:0 18px 50px rgba(0,0,0,.45);padding:12px;display:none}
.dock.open{display:block}
.dock .chat{height:min(560px,calc(100vh - 160px));min-height:300px}

.chat-grid{grid-template-columns:minmax(0,1fr) 300px}
@media (max-width:860px){ .chat-grid{grid-template-columns:minmax(0,1fr)} }
@media (max-width:1200px){ .kpis{grid-template-columns:repeat(4,minmax(0,1fr))} .hero{grid-template-columns:repeat(2,minmax(0,1fr))} .hero>.card:first-child{grid-column:1/-1} }
@media (max-width:860px){ .g2,.g3,.g4,.hero{grid-template-columns:minmax(0,1fr)} .hero>.card:first-child{grid-column:auto} .kpis{grid-template-columns:repeat(2,minmax(0,1fr))} .ep input{width:130px} }
@media (max-width:520px){ .gauge-wrap{flex-direction:column;align-items:flex-start} .msg{max-width:94%} .brand span{display:none} }
@media (prefers-reduced-motion:reduce){ *{transition:none!important} }
</style>
</head>
<body>
<header class="top">
  <div class="top-in">
    <div class="brand">
      <div class="mark" aria-hidden="true"><i>A</i><i>S</i></div>
      <div><b>KONE AeroShaft AI</b><span>Elevator predictive maintenance · edge monitor</span></div>
    </div>
    <span class="pill"><span class="dot" id="connDot"></span><span id="connTxt">CONNECTING</span></span>
    <span class="pill" id="modePill">PROTOTYPE</span>
    <span class="pill num" id="upPill">UP --</span>
    <div class="ep">
      <input id="endpoint" placeholder="device address (auto)" aria-label="Device address">
      <button class="btn sm" id="connectBtn">Connect</button>
    </div>
    <button class="iconbtn" id="themeBtn" title="Theme">◑</button>
  </div>
  <nav class="tabs" id="tabs">
    <button class="tab-btn active" data-tab="overview">Overview</button>
    <button class="tab-btn" data-tab="maint">Maintenance<span class="cnt" id="maintCnt">0</span></button>
    <button class="tab-btn" data-tab="sensors">Sensors</button>
    <button class="tab-btn" data-tab="acoustic">Acoustics · FFT</button>
    <button class="tab-btn" data-tab="ai">AI &amp; Alerts<span class="cnt" id="alertCnt">0</span></button>
    <button class="tab-btn" data-tab="physics">Physics &amp; Wear</button>
    <button class="tab-btn" data-tab="lift">Lift</button>
    <button class="tab-btn" data-tab="motor">Motor<span class="cnt" id="motorDot" style="background:var(--green)">ON</span></button>
    <button class="tab-btn" data-tab="data">Data &amp; Control</button>
    <button class="tab-btn" data-tab="assistant">Assistant</button>
  </nav>
</header>

<main>
  <div class="banner" id="banner"></div>

  <!-- ===================== OVERVIEW ===================== -->
  <section class="tab active" id="tab-overview">
    <div class="grid hero">
      <div class="card">
        <div class="card-h"><div><h2>Equipment condition</h2><p class="sub">Health index from all trusted sensors</p></div><span class="badge b-none" id="hBadge">--</span></div>
        <div class="gauge-wrap">
          <svg class="gauge" viewBox="0 0 120 104" aria-label="Health gauge">
            <path class="trk" d="M18 92 A50 50 0 1 1 102 92"/>
            <path class="arc" id="gArc" d="M18 92 A50 50 0 1 1 102 92"/>
            <text x="60" y="66" font-size="28" id="gVal">--</text>
            <text x="60" y="84" font-size="9" fill="currentColor" style="fill:var(--muted);font-weight:600">/ 100</text>
          </svg>
          <div style="min-width:0">
            <div class="verdict" id="hStatus">--</div>
            <p class="sub" id="hMsg" style="font-size:12px">Waiting for data…</p>
            <div class="kv"><span>Leading contributor</span><b id="hLead">--</b></div>
            <div class="kv"><span>Sensor-fusion confidence</span><b id="hConf">--</b></div>
            <div class="kv"><span>Cross-check</span><b id="hXc">--</b></div>
          </div>
        </div>
      </div>
      <div class="card">
        <div class="card-h"><div><h2>AI diagnosis</h2><p class="sub">On-device neural network · runs on the ESP32</p></div><span class="badge b-none" id="oAiBadge">--</span></div>
        <div class="verdict" id="oAiClass">--</div>
        <p class="sub" id="oAiSub">--</p>
        <div class="bar mt"><i id="oAiBar"></i></div>
        <div class="evi" id="oEvi"></div>
        <p class="sub mt" id="oInsight"></p>
      </div>
      <div class="card">
        <div class="card-h"><div><h2>Active alert</h2><p class="sub">Most severe open alert</p></div><span class="badge b-ok" id="oAlBadge">NONE</span></div>
        <div class="verdict" id="oAlTitle" style="font-size:16px">No active alerts</div>
        <div id="oAlParams" class="small mt"></div>
        <p class="small mt" id="oAlAction"></p>
        <button class="btn ghost sm mt" data-goto="ai">Open AI &amp; Alerts</button>
      </div>
    </div>
    <div class="grid kpis mt" id="kpis"></div>
    <div class="grid g2 mt">
      <div class="card"><div class="card-h"><div><h2>Health &amp; AI confidence</h2><p class="sub">Last 5 minutes (browser history)</p></div></div><canvas class="chart" id="cHealth"></canvas></div>
      <div class="card"><div class="card-h"><div><h2>Live spectrum</h2><p class="sub">KY-038 FFT, 0-4 kHz · <span id="oSndClass">--</span></p></div></div><canvas class="chart" id="cSpecMini"></canvas></div>
    </div>
  </section>

  <!-- ===================== PREDICTIVE MAINTENANCE ===================== -->
  <section class="tab" id="tab-maint">
    <div class="grid g2">
      <div class="card">
        <div class="card-h"><div><h2>1 · Live sensor monitoring</h2><p class="sub">Measured now vs expected normal range · updates every second</p></div><span class="badge b-none" id="pmLiveBadge">--</span></div>
        <div style="overflow-x:auto"><table><thead><tr><th>Sensor</th><th>Parameter</th><th style="text-align:right">Measured</th><th>Normal range</th><th>State</th></tr></thead><tbody id="pmLive"></tbody></table></div>
      </div>
      <div class="card">
        <div class="card-h"><div><h2>2 · Predictive maintenance</h2><p class="sub">On-device AI + trend forecasts + wear tracking</p></div><span class="badge b-none" id="pmCondBadge">--</span></div>
        <div class="grid g2" style="gap:8px">
          <div><div class="small muted">AI monitoring</div><div class="verdict" style="font-size:16px" id="pmAiState">--</div><div class="small muted" id="pmAiSub">--</div></div>
          <div><div class="small muted">Operating condition</div><div class="verdict" style="font-size:16px" id="pmCond">--</div><div class="small muted" id="pmCtx">--</div></div>
        </div>
        <div class="kv mt"><span>Current diagnosis · confidence</span><b id="pmDiag">--</b></div>
        <div class="kv"><span>LifeTrace degradation</span><b id="pmLt">--</b></div>
        <h3 class="mt">Time-to-limit forecasts</h3>
        <div style="overflow-x:auto"><table class="mt"><thead><tr><th>Signal</th><th style="text-align:right">Now</th><th style="text-align:right">Trend /min</th><th style="text-align:right">Warning limit</th><th>Prediction</th></tr></thead><tbody id="pmFc"></tbody></table></div>
        <p class="small muted">Least-squares trend over the last 5 minutes, extrapolated to the warning limit. A forecast is shown only when the trend is rising and fits well (R² ≥ 0.5); an alert is raised when the limit is predicted within 30 minutes.</p>
      </div>
    </div>
    <div class="card mt">
      <div class="card-h"><div><h2>3 · Active alerts</h2><p class="sub">Every open alert · severity · confidence · responsible readings</p></div><span class="badge b-ok" id="pmActBadge">NONE</span></div>
      <div id="pmActive"><p class="muted small">No active alerts.</p></div>
    </div>
    <div class="grid g2 mt">
      <div class="card">
        <div class="card-h"><div><h2>4 · Fault history</h2><p class="sub">Stored on the ESP32 (survives reboots) · <span id="pmHistInfo">--</span></p></div>
          <div class="btnrow" style="margin:0"><select id="pmFilter" class="btn ghost sm"><option value="all">All</option><option value="real">Real faults</option><option value="test">Motor-test</option><option value="maint">Maintenance</option></select><a class="btn ghost sm" id="pmCsv" target="_blank">CSV</a></div></div>
        <div style="overflow-x:auto;max-height:520px;overflow-y:auto"><table><thead><tr><th>Time</th><th>Event</th><th>Severity</th><th>Fault / note</th><th style="text-align:right">Conf.</th></tr></thead><tbody id="pmHist"></tbody></table></div>
        <div class="btnrow"><button class="btn ghost sm" id="pmHistRefresh">Refresh</button><button class="btn danger sm" data-cmd="history clear" data-confirm="Delete the complete fault and maintenance history stored on the device?">Clear history</button></div>
      </div>
      <div class="card">
        <div class="card-h"><div><h2>5 · Maintenance recommendations</h2><p class="sub">Prioritised from active alerts, forecasts, sensor health and wear</p></div></div>
        <div id="pmRec"></div>
        <h3 class="mt">Log maintenance performed</h3>
        <div class="grid" style="grid-template-columns:minmax(0,1fr) 140px;gap:8px;margin-top:6px">
          <input id="pmNote" class="btn ghost" style="text-align:left" placeholder="What was done (e.g. tightened motor mount bolts)">
          <input id="pmBy" class="btn ghost" style="text-align:left" placeholder="Technician">
        </div>
        <div class="btnrow"><select id="pmAlertSel" class="btn ghost sm"><option value="0">Not linked to an alert</option></select><button class="btn sm" id="pmLog">Save to history</button><span class="small muted" id="pmLogState"></span></div>
      </div>
    </div>
  </section>

  <!-- ===================== SENSORS ===================== -->
  <section class="tab" id="tab-sensors">
    <div class="grid g3" id="sensCards"></div>
    <div class="grid g2 mt">
      <div class="card"><div class="card-h"><div><h2>Vibration</h2><p class="sub">RMS g · dashed = watch / warning limits</p></div></div><canvas class="chart" id="cVib"></canvas></div>
      <div class="card"><div class="card-h"><div><h2>Temperatures</h2><p class="sub">Air (DHT22) · motor (DS18B20) · enclosure (BMP280)</p></div></div><canvas class="chart" id="cTemp"></canvas></div>
      <div class="card"><div class="card-h"><div><h2>Motor current</h2><p class="sub">A · measured (or demo profile when no sensor)</p></div></div><canvas class="chart" id="cCur"></canvas></div>
      <div class="card"><div class="card-h"><div><h2>Sound level</h2><p class="sub">FFT level dB and learned normal</p></div></div><canvas class="chart" id="cSnd"></canvas></div>
      <div class="card"><div class="card-h"><div><h2>Humidity &amp; dew-point margin</h2><p class="sub">%RH · margin °C</p></div></div><canvas class="chart" id="cHum"></canvas></div>
      <div class="card"><div class="card-h"><div><h2>Pressure &amp; height</h2><p class="sub">hPa · relative height m</p></div></div><canvas class="chart" id="cPress"></canvas></div>
    </div>
    <div class="card mt">
      <div class="card-h"><div><h2>Sensor self-diagnostics (CM-SSD / CrossSense)</h2><p class="sub">The device checks its own sensors before blaming the lift</p></div><span class="badge b-none" id="xcBadge">--</span></div>
      <div class="grid g2">
        <div><div class="verdict" id="xcVerdict" style="font-size:17px">--</div><p class="sub" id="xcDetail" style="font-size:12px"></p>
          <div class="kv"><span>Temperature sensor vote</span><b id="xcVote">--</b></div>
          <div class="kv"><span>Fusion confidence</span><b id="xcConf">--</b></div></div>
        <div id="trustRows"></div>
      </div>
    </div>
  </section>

  <!-- ===================== ACOUSTIC ===================== -->
  <section class="tab" id="tab-acoustic">
    <div class="grid g2" style="margin-bottom:12px">
      <div class="card">
        <div class="card-h"><div><h2>Sound classification</h2><p class="sub">On-device classifier · music, speech, noise and impacts are never treated as faults</p></div><span class="badge b-none" id="scStatus">--</span></div>
        <div class="grid g2" style="gap:8px">
          <div><div class="small muted">Detected sound category</div><div class="verdict" id="scCat">--</div><div class="small muted" id="scCatSub">--</div></div>
          <div><div class="small muted">Abnormal mechanical sound</div><div class="verdict" style="font-size:16px" id="scMech">--</div><div class="small muted" id="scMechSub">--</div></div>
        </div>
        <div class="kv mt"><span>Classification confidence</span><b id="scConf">--</b></div>
        <div class="bar"><i id="scConfBar"></i></div>
        <div class="kv mt"><span>Dominant frequency</span><b id="scPeak">--</b></div>
        <div class="kv"><span>Sound intensity · above adaptive background</span><b id="scInt">--</b></div>
        <div id="scProbs" class="mt"></div>
        <p class="small muted mt">A mechanical sound must win 4 of the last 6 seconds (enter) and drops out at 1 of 6 (hysteresis). A fault alert additionally needs vibration or motor-current evidence; after an alert clears there is a 60 s cooldown. Below 55 % confidence the sound is reported as UNCERTAIN, never as a fault.</p>
      </div>
      <div class="card">
        <div class="card-h"><div><h2>False-positive statistics</h2><p class="sub">Since the last reboot</p></div></div>
        <div style="overflow-x:auto"><table><thead><tr><th>Category</th><th style="text-align:right">Seconds</th><th style="text-align:right">Episodes</th><th>Treated as</th></tr></thead><tbody id="scStats"></tbody></table></div>
        <div class="kv mt"><span>Old spectral rule flagged "abnormal"</span><b id="scLegacy">--</b></div>
        <div class="kv"><span>…suppressed as non-mechanical (false positives avoided)</span><b id="scSupp">--</b></div>
        <div class="kv"><span>Mechanical confirmed · corroborated · not corroborated</span><b id="scMechStats">--</b></div>
        <p class="small muted" id="scModel">--</p>
      </div>
    </div>
    <div class="grid g2">
      <div class="card">
        <div class="card-h"><div><h2>Spectrum</h2><p class="sub">256-point FFT · Welch average of clean frames · taps removed</p></div><span class="badge b-none" id="aClass">--</span></div>
        <canvas class="chart tall" id="cSpec"></canvas>
        <div class="legend"><span><i style="background:var(--cyan)"></i>below 1 kHz</span><span><i style="background:var(--purple)"></i>1-4 kHz</span><span><i style="background:var(--red)"></i>band above normal (z &gt; 3)</span></div>
      </div>
      <div class="card">
        <div class="card-h"><div><h2>Spectrogram</h2><p class="sub">Last 2 minutes · time →, frequency ↑ · brighter = louder</p></div></div>
        <canvas class="chart tall" id="cSpecgram"></canvas>
      </div>
    </div>
    <div class="grid g3 mt">
      <div class="card">
        <h2>Band deviation from normal</h2><p class="sub">z-score per band (abnormal &gt; 3)</p>
        <div class="zbars" id="zbars"></div>
      </div>
      <div class="card">
        <h2>Acoustic features</h2>
        <div class="kv"><span>Sound class</span><b id="aCls2">--</b></div>
        <div class="kv"><span>Level · normal</span><b id="aLvl">--</b></div>
        <div class="kv"><span>Dominant tone · tonality</span><b id="aTone">--</b></div>
        <div class="kv"><span>Spectral flatness · centroid</span><b id="aFlat">--</b></div>
        <div class="kv"><span>Persistence (3 of 5 s needed)</span><b id="aPers">--</b></div>
        <div class="kv"><span>Taps / impacts rejected</span><b id="aImp">--</b></div>
        <div class="kv"><span>Sampling</span><b id="aAdc">--</b></div>
      </div>
      <div class="card">
        <h2>Acoustic self-test</h2>
        <p class="sub">Adds a synthetic sound to the live microphone signal so the FFT → classifier → AI → alert chain can be checked. Sound alone stays unconfirmed by design.</p>
        <div class="btnrow">
          <button class="btn ghost sm" data-cmd="sndtest 1">Tap</button>
          <button class="btn ghost sm" data-cmd="sndtest 2">Grinding</button>
          <button class="btn ghost sm" data-cmd="sndtest 3">Squeal</button>
          <button class="btn ghost sm" data-cmd="sndtest 4">Hum</button>
          <button class="btn ghost sm" data-cmd="sndtest 5">Rattle</button>
          <button class="btn ghost sm" data-cmd="sndtest 10">Bearing defect</button>
        </div>
        <div class="small muted mt">Non-mechanical sounds (must NOT raise faults):</div>
        <div class="btnrow">
          <button class="btn ghost sm" data-cmd="sndtest 6">Music</button>
          <button class="btn ghost sm" data-cmd="sndtest 7">Speech</button>
          <button class="btn ghost sm" data-cmd="sndtest 8">Clapping</button>
          <button class="btn ghost sm" data-cmd="sndtest 9">Environment</button>
          <button class="btn sm" data-cmd="sndtest 0">Stop</button>
        </div>
        <p class="small muted mt" id="aTestState">Self-test off.</p>
      </div>
    </div>
  </section>

  <!-- ===================== AI & ALERTS ===================== -->
  <section class="tab" id="tab-ai">
    <div class="grid g2">
      <div class="card">
        <div class="card-h"><div><h2>AI fault diagnosis</h2><p class="sub" id="aiModel">--</p></div><span class="badge b-none" id="aiBadge">--</span></div>
        <div class="verdict" id="aiClass">--</div>
        <p class="sub" id="aiSub" style="font-size:12px">--</p>
        <div class="bar mt"><i id="aiBar"></i></div>
        <div class="evi" id="aiEvi"></div>
        <div id="probs" class="mt"></div>
      </div>
      <div class="card">
        <div class="card-h"><div><h2>Active alert</h2><p class="sub">Measured vs normal range · cause · action</p></div><span class="badge b-ok" id="alBadge">NONE</span></div>
        <div class="verdict" id="alTitle" style="font-size:16px">No active alerts</div>
        <p class="sub" id="alAi"></p>
        <table class="mt"><thead><tr><th>Parameter</th><th>Measured</th><th>Normal range</th></tr></thead><tbody id="alParams"></tbody></table>
        <p class="small mt"><b class="muted">Possible cause · </b><span id="alCause">--</span></p>
        <p class="small"><b class="muted">Recommended action · </b><span id="alAction">--</span></p>
      </div>
    </div>
    <div class="card mt">
      <div class="card-h"><div><h2>Diagnosis timeline</h2><p class="sub">Stable AI class per second (last 5 min) and confidence</p></div><div class="legend" id="tlLegend" style="margin:0"></div></div>
      <canvas class="chart" id="cTimeline"></canvas>
    </div>
    <div class="grid g2 mt">
      <div class="card">
        <div class="card-h"><div><h2>Model inputs</h2><p class="sub">16 features · green band = healthy range seen in training (mean ± 2σ)</p></div></div>
        <table><thead><tr><th>Feature</th><th style="text-align:right">Value</th><th style="width:45%">vs healthy</th></tr></thead><tbody id="featRows"></tbody></table>
      </div>
      <div class="card">
        <div class="card-h"><div><h2>Alert history</h2><p class="sub">Newest first · click to expand</p></div><span class="small muted" id="alTotal">--</span></div>
        <div id="alHist"><p class="muted small">No alerts since boot.</p></div>
      </div>
    </div>
  </section>

  <!-- ===================== PHYSICS ===================== -->
  <section class="tab" id="tab-physics">
    <div class="grid g2">
      <div class="card"><div class="card-h"><div><h2>Thermal model (I²R)</h2><p class="sub">Motor rise over ambient vs rise expected from current · gap = unexplained heat</p></div><span class="badge b-none" id="pThBadge">--</span></div><canvas class="chart" id="cTherm"></canvas></div>
      <div class="card"><div class="card-h"><div><h2>Vibration vs load model</h2><p class="sub">Residual σ: vibration above what the motor load explains</p></div><span class="badge b-none" id="pVbBadge">--</span></div><canvas class="chart" id="cVres"></canvas></div>
    </div>
    <div class="grid g3 mt">
      <div class="card">
        <h2>LifeTrace degradation</h2><p class="sub">Each motor run vs the frozen healthy reference (first 20 runs)</p>
        <div class="big mt num" id="ltDeg">--</div>
        <div class="bar mt"><i id="ltBar"></i></div>
        <div class="kv mt"><span>Runs · reference</span><b id="ltRuns">--</b></div>
        <div class="kv"><span>Most drifting quantity</span><b id="ltWorst">--</b></div>
        <div class="kv"><span>Runs to limit (trend)</span><b id="ltRtl">--</b></div>
      </div>
      <div class="card">
        <h2>Physics values</h2>
        <div class="kv"><span>Motor temperature</span><b id="pMt">--</b></div>
        <div class="kv"><span>Rise · expected · residual</span><b id="pRise">--</b></div>
        <div class="kv"><span>Vibration residual</span><b id="pVr">--</b></div>
        <div class="kv"><span>Motor state · runs</span><b id="pRun">--</b></div>
        <div class="kv"><span>Current vs rated</span><b id="pLoad">--</b></div>
      </div>
      <div class="card">
        <h2>How it works</h2>
        <p class="small muted">Expectations come from physics learned on-line with recursive least squares: vibration ≈ a + b·I, and motor rise ≈ c + k·F(I²) with a 10-minute thermal time constant. Only the part the physics cannot explain counts as an anomaly, which avoids false alarms when the lift simply carries more load. These models need the current sensor and the DS18B20.</p>
      </div>
    </div>
  </section>

  <!-- ===================== LIFT ===================== -->
  <section class="tab" id="tab-lift">
    <div class="grid g2">
      <div class="card">
        <div class="card-h"><div><h2>Lift cycle</h2><p class="sub">Visual simulation (no position sensor fitted)</p></div><span class="badge b-none" id="lState">--</span></div>
        <div class="shaft" id="shaft"><div class="cabin" id="cabin"><i id="doorL"></i><i id="doorR"></i></div></div>
      </div>
      <div class="card">
        <h2>Cabin</h2>
        <div class="big mt" id="lFloor">--</div>
        <div class="kv mt"><span>Position</span><b id="lPos">--</b></div>
        <div class="kv"><span>Cycle phase</span><b id="lPhase">--</b></div>
        <div class="kv"><span>Motor load</span><b id="lLoad">--</b></div>
        <div class="kv"><span>Barometric height · vertical speed</span><b id="lBaro">--</b></div>
        <div class="bar mt"><i id="lBar"></i></div>
        <canvas class="chart short mt" id="cLift"></canvas>
        <p class="small muted mt">The BMP280 measures about 12 Pa per metre of travel, so when it rides on the cabin its height and vertical speed act as an independent motion signal for the sensor cross-check.</p>
      </div>
    </div>
  </section>

  <!-- ===================== MOTOR (test-rig vibration motor) ===================== -->
  <section class="tab" id="tab-motor">
    <div class="grid g2">
      <div class="card">
        <div class="card-h"><div><h2>Vibration motor control</h2><p class="sub">L298N · 6 V DC motor · 24 kHz PWM on GPIO21 · soft start/stop</p></div><span class="badge b-none" id="mBadge">--</span></div>
        <div class="btnrow" style="margin-top:0">
          <button class="btn" id="mToggle" style="min-width:150px;padding:10px 16px;font-size:14px">Turn motor ON</button>
          <button class="btn danger" id="mStop" style="padding:10px 16px;font-size:14px">■ STOP</button>
        </div>
        <div class="kv mt" style="border:0;align-items:center"><span>Speed set-point</span><b class="big num" id="mSet">0 %</b></div>
        <input type="range" id="mSlider" min="0" max="100" step="1" value="0" aria-label="Motor speed" style="width:100%;accent-color:var(--brand2);height:28px">
        <div class="btnrow"><button class="btn ghost sm" data-mspeed="25">25 %</button><button class="btn ghost sm" data-mspeed="50">50 %</button><button class="btn ghost sm" data-mspeed="75">75 %</button><button class="btn ghost sm" data-mspeed="100">100 %</button>
          <span style="flex:1"></span><button class="btn ghost sm" id="mFwd">⟳ Forward</button><button class="btn ghost sm" id="mRev">⟲ Reverse</button></div>
        <div class="kv mt"><span>Status</span><b id="mStatus">--</b></div>
        <div class="kv"><span>Speed</span><b id="mSpeed">--</b></div>
        <div class="kv"><span>PWM duty cycle (actual)</span><b id="mDuty">--</b></div>
        <div class="bar"><i id="mDutyBar"></i></div>
        <div class="kv mt"><span>Direction · run time · starts</span><b id="mDir">--</b></div>
        <div class="kv"><span>Motor current</span><b id="mCur">--</b></div>
        <div class="kv"><span>Sync with ESP32</span><b id="mSync">--</b></div>
        <p class="small muted">The motor only shakes the rig. Monitoring, FFT, the AI and alerts are unaware of this control: they react to the real vibration, sound and current it produces, exactly as they would to a machine fault. Speeds 1-100 % map to 25-100 % PWM duty so the motor never stalls. It is always OFF after a reboot and stops automatically after 30 minutes.</p>
      </div>
      <div class="card">
        <div class="card-h"><div><h2>Effect on the monitoring</h2><p class="sub">PWM duty vs what the sensors measure (last 5 min)</p></div></div>
        <canvas class="chart" id="cMotor"></canvas>
        <canvas class="chart mt" id="cMotorVib"></canvas>
      </div>
    </div>
    <div class="card mt">
      <h2>L298N connections</h2><p class="sub">ENA jumper removed · common ground is mandatory · motor on its own supply</p>
      <div style="overflow-x:auto"><table class="mt"><thead><tr><th>L298N terminal</th><th>Connect to</th><th>Notes</th></tr></thead><tbody>
        <tr><td>ENA</td><td>ESP32-S3 GPIO 21</td><td>PWM speed. Remove the ENA jumper. 10 kΩ ENA → GND keeps the motor off while the ESP32 boots</td></tr>
        <tr><td>IN1</td><td>ESP32-S3 GPIO 18</td><td>Direction (FWD: IN1 high, IN2 low)</td></tr>
        <tr><td>IN2</td><td>ESP32-S3 GPIO 7</td><td>Direction (REV: IN1 low, IN2 high; both low = coast)</td></tr>
        <tr><td>GND</td><td>Motor supply (−) <b>and</b> ESP32 GND</td><td>Common ground; one short wire to the ESP32 GND pin</td></tr>
        <tr><td>+12V / VS</td><td>Motor supply (+), 7.4-9 V recommended</td><td>The L298N drops ~2 V, so 7.4-9 V gives ~6 V at the motor. Never from the ESP32 5 V pin</td></tr>
        <tr><td>+5V</td><td>Leave unconnected</td><td>Keep the 5V-EN jumper if VS ≥ 7 V (onboard regulator feeds the L298N logic). Do not power the ESP32 from it</td></tr>
        <tr><td>OUT1 / OUT2</td><td>6 V DC motor terminals</td><td>100 nF ceramic across the motor terminals; twist the two motor wires</td></tr>
        <tr><td>ENB, IN3, IN4, OUT3, OUT4</td><td>Not used</td><td>Leave open (channel B unused)</td></tr>
      </tbody></table></div>
      <p class="small muted mt">Noise: add 470 µF across VS-GND at the L298N, keep motor wires away from the KY-038, I²C and current-sensor wires, and mount the motor (with a small off-centre weight on its shaft) on the same plate as the MPU6050 so its vibration is measured.</p>
    </div>
  </section>

  <!-- ===================== DATA & CONTROL ===================== -->
  <section class="tab" id="tab-data">
    <div class="grid g3">
      <div class="card">
        <h2>Downloads</h2><p class="sub">Device logs and training data</p>
        <div class="btnrow"><a class="btn ghost sm" id="dlCsv" target="_blank">Device log (/csv)</a><a class="btn ghost sm" id="dlFeat" target="_blank">AI features (/features.csv)</a><button class="btn ghost sm" id="dlBrowser">Browser log (CSV)</button><a class="btn ghost sm" id="dlAlerts" target="_blank">Alerts (JSON)</a></div>
        <h2 class="mt">Training label</h2><p class="sub">Labels the live AI features while you create a condition on the test rig</p>
        <div class="btnrow"><select id="labelSel" class="btn ghost sm"></select><button class="btn sm" id="labelSet">Set label</button></div>
        <p class="small muted mt" id="labelState">--</p>
      </div>
      <div class="card">
        <h2>Device control</h2><p class="sub">Safe commands only (no relay, no reboot)</p>
        <div class="kv"><span>TFT page</span><b><select id="pageSel" class="btn ghost sm"></select></b></div>
        <div class="kv"><span>Demo scenario</span><b><select id="scenSel" class="btn ghost sm"><option value="0">0 · Live</option><option value="1">1 · Vibration</option><option value="2">2 · Thermal</option><option value="3">3 · Acoustic</option><option value="4">4 · Multi-sensor</option><option value="5">5 · Sensor fault</option></select></b></div>
        <div class="btnrow mt"><button class="btn ghost sm" data-cmd="save">Save models</button><button class="btn ghost sm" data-cmd="bzero">Zero altitude</button><button class="btn ghost sm" data-cmd="czero" data-confirm="Calibrate current zero? The motor must be OFF.">Zero current</button><button class="btn danger sm" data-cmd="baseline" data-confirm="Erase all learned baselines and models? Do this only while the machine is healthy.">Reset learning</button></div>
        <p class="small muted mt" id="cmdState"></p>
      </div>
      <div class="card">
        <h2>Device</h2>
        <div class="kv"><span>Firmware · IP</span><b id="dFw">--</b></div>
        <div class="kv"><span>Uptime · free heap</span><b id="dUp">--</b></div>
        <div class="kv"><span>BLE terminal</span><b id="dBle">--</b></div>
        <div class="kv"><span>Touch · TFT page</span><b id="dTouch">--</b></div>
        <div class="kv"><span>ADC DMA</span><b id="dAdc">--</b></div>
        <div class="kv"><span>Errors · last</span><b id="dErr">--</b></div>
      </div>
    </div>
    <div class="card mt">
      <div class="card-h"><div><h2>Live log</h2><p class="sub">Last 60 samples received by this browser</p></div><span class="small muted" id="logN">0 rows</span></div>
      <div style="overflow-x:auto"><table><thead><tr><th>Time</th><th>Vib g</th><th>Air °C</th><th>Motor °C</th><th>RH %</th><th>Sound dB</th><th>Current A</th><th>hPa</th><th>Health</th><th>AI</th><th>Conf</th></tr></thead><tbody id="logRows"></tbody></table></div>
    </div>
  </section>

  <!-- ===================== ASSISTANT ===================== -->
  <section class="tab" id="tab-assistant">
    <div class="grid chat-grid">
      <div class="card" id="chatHome"></div>
      <div class="card">
        <h2>Ask about</h2>
        <div class="chips" id="topicChips"></div>
        <p class="small muted">The assistant runs offline in this browser on the device's live data (no internet or cloud AI needed). It understands typos, remembers the topic for follow-ups like "why?" or "what should I do?", and can run safe device commands.</p>
        <label class="small" style="display:flex;gap:6px;align-items:center;margin-top:8px"><input type="checkbox" id="ttsOn"> Read answers aloud</label>
        <label class="small" style="display:flex;gap:6px;align-items:center;margin-top:6px"><input type="checkbox" id="autoAlert" checked> Announce new alerts in the chat</label>
      </div>
    </div>
  </section>
</main>

<div id="toasts" style="position:fixed;top:70px;right:16px;z-index:60;display:flex;flex-direction:column;gap:8px;width:min(380px,calc(100vw - 32px))"></div>
<div class="dock" id="dock"></div>
<button class="fab" id="fab" title="Assistant" aria-label="Open assistant">💬</button>

<!-- one chat component, moved between the Assistant tab and the floating dock -->
<div id="chatTpl" style="display:none">
  <div class="chat" id="chat">
    <div class="card-h" style="margin-bottom:6px"><div><h2>🤖 AeroShaft Assistant</h2><p class="sub">Offline · live device data</p></div><button class="btn ghost sm" id="chatClear">Clear</button></div>
    <div class="chat-log" id="chatLog"></div>
    <div class="typing" id="typing">Assistant is thinking…</div>
    <div class="chips" id="chatChips"></div>
    <div class="chat-in"><input id="chatInput" placeholder="Ask anything: status, motor temperature, why this alert, run sound test…" autocomplete="off"><button class="btn" id="chatSend">Send</button></div>
  </div>
</div>

<script>
/* AeroShaft Assistant - offline conversational engine.
 * Runs entirely in the browser on the live /api, /alerts and /info data, so it
 * works on the ESP32 access point without internet. Pure functions: the page
 * passes a context, the engine returns {text, chips, cmd, confirm}.
 * Tested in Node by tools/test_chat.js (module.exports at the bottom).
 */
(function (root) {
'use strict';

// ---------------------------------------------------------------- knowledge
const CLASS_KB = [
  { id: 0, name: 'NORMAL', keys: ['normal', 'healthy'],
    what: 'All monitored signals match the learned healthy behaviour of this machine.',
    sensors: 'all', cause: '-', action: 'No action. Keep the monitor running so the baselines stay current.' },
  { id: 1, name: 'IMBALANCE / MISALIGNMENT', keys: ['imbalance', 'unbalance', 'misalignment', 'misaligned', 'alignment', 'balance'],
    what: 'Smooth, periodic vibration that grows with motor load: a rotating mass is off-centre or the shaft/coupling is misaligned.',
    sensors: 'vibration (high, low crest factor) + low-frequency sound, current ripple',
    cause: 'Rotating-mass imbalance, coupling/shaft misalignment or a worn sheave.',
    action: 'Check motor-to-gear coupling alignment, sheave runout and mounting bolts; balance or realign.' },
  { id: 2, name: 'BEARING WEAR / GRINDING', keys: ['bearing', 'bearings', 'grinding', 'grind', 'wear', 'lubrication'],
    what: 'Broadband 1-4 kHz noise with impulsive vibration: rolling elements or races are damaged or dry.',
    sensors: 'sound 1-4 kHz band + vibration crest factor, mild extra heat',
    cause: 'Rolling-element bearing wear, poor lubrication or contamination.',
    action: 'Inspect and lubricate motor/sheave bearings, check for play and heat; plan bearing replacement.' },
  { id: 3, name: 'FRICTION / BRAKE DRAG', keys: ['friction', 'brake', 'drag', 'squeal', 'squeak', 'rubbing', 'rub'],
    what: 'The motor works against extra friction: more current, heat the current does not explain, often a squeal.',
    sensors: 'current (high, ripple) + thermal residual + tonal sound > 1 kHz',
    cause: 'Brake shoe not fully lifting, guide-shoe or rope friction.',
    action: 'Check brake air gap and release, guide shoes/rails lubrication and rope tension. Do not keep running hot.' },
  { id: 4, name: 'ELECTRICAL OVERLOAD', keys: ['overload', 'electrical', 'overcurrent', 'winding', 'supply'],
    what: 'The motor draws more than its rated current; the heating matches the current (I^2R), mechanics stay quiet.',
    sensors: 'current above rating + motor temperature rise',
    cause: 'Overload, supply problem or a winding/drive fault.',
    action: 'Verify load vs rating, supply voltage and drive settings; measure winding insulation if repeated.' },
  { id: 5, name: 'OVERHEATING / COOLING', keys: ['overheating', 'overheat', 'cooling', 'ventilation', 'fan', 'hot motor'],
    what: 'The motor is hotter than its current explains: heat is not being removed.',
    sensors: 'DS18B20 motor temperature vs the I^2 thermal model and ambient',
    cause: 'Blocked ventilation, failed fan or high machine-room temperature.',
    action: 'Clear vents, check the cooling fan and room temperature; reduce duty until cooled.' },
  { id: 6, name: 'LOOSE PART / RATTLE', keys: ['loose', 'rattle', 'rattling', 'knock', 'knocking', 'impact', 'bolt'],
    what: 'Repeated short impacts: something loose strikes the structure while running.',
    sensors: 'impact rate above normal + high vibration crest factor',
    cause: 'Loose panel, bracket, fastener or component striking the structure.',
    action: 'Inspect and tighten fasteners, covers and brackets around the motor and car/top frame.' },
  { id: 7, name: 'EXTERNAL NOISE', keys: ['external', 'ambient', 'background', 'people', 'talking', 'music'],
    what: 'Loud sound with no matching vibration, current or heat change: the source is outside the machine.',
    sensors: 'sound only (no corroboration)',
    cause: 'Noise in the surroundings, not the machine.',
    action: 'No maintenance action; check the surroundings if it coincides with operation.' },
];

const CONCEPTS = {
  fft: { keys: ['fft', 'fourier', 'spectrum', 'frequency', 'frequencies', 'spectrogram', 'band', 'bands'],
    text: '**FFT acoustic analysis**: the KY-038 is sampled by ADC DMA at 8 kHz. Every 32 ms frame (256 samples) gets a Hann window and a Fast Fourier Transform. The power is grouped into 5 bands (60-250, 250-500, 500-1k, 1-2k, 2-4k Hz) and compared with the learned spectrum of this machine, separately for motor idle and running. Grinding shows up in 1-4 kHz, hum in 60-500 Hz, squeal as a new narrow tone. On top of that a small neural network (22 features per second: spectral shape, dominant frequency movement, harmonics, flux, impact rhythm) sorts every active second into normal elevator, mechanical, music, speech, environment or impact. Only a mechanical pattern that wins 4 of 6 seconds counts, and a fault alert also needs vibration or motor-current evidence. Music, speech, claps and taps are shown but ignored.' },
  taps: { keys: ['tap', 'taps', 'tapping', 'touch mic', 'false alarm', 'false', 'sensitive', 'transient', 'impulse', 'impulses'],
    text: '**Tap and impact rejection**: each frame is split into 8 ms blocks. A sharp energy rise (x4 over the previous block and x8 over the noise floor), clipping or a crest factor > 4 marks the frame as an impact; it and its ring-down are removed from the spectrum. An abnormal sound must also persist 3 of 5 seconds, and sound alone can never raise more than WATCH. On top of that the sound classifier labels claps and taps as IMPACT (and music or speech as such), and those categories never feed fault detection. That is why tapping the microphone no longer triggers alerts.' },
  zscore: { keys: ['z', 'zscore', 'sigma', 'standard deviation', 'deviation', 'baseline', 'baselines', 'learned', 'normal behaviour'],
    text: '**Baselines and z-scores**: for the first ~60 s (and slowly afterwards) the device learns the mean and spread of each signal while everything is healthy. A z-score tells how many standard deviations the live value is from that learned normal; above +3 is treated as abnormal. Learning pauses whenever something is anomalous, so a developing fault is not absorbed. Baselines are saved to flash.' },
  cmssd: { keys: ['cross', 'crosscheck', 'cross-check', 'cmssd', 'cm-ssd', 'crosssense', 'self', 'diagnostics', 'trust', 'consistency', 'disagree'],
    text: '**CM-SSD / CrossSense**: before blaming the lift the device checks its own sensors. Every sensor gets a trust score (offline, frozen, railed, CRC errors, implausible jumps). Sensors are then compared: e.g. IMU vibration while the mic is quiet and motor current is idle means the IMU (or its mounting) is suspect, not the machine. Untrusted sensors are excluded from the health index and the AI.' },
  paead: { keys: ['physics', 'paead', 'pae-ad', 'model', 'thermal model', 'load model', 'i2r', 'newton', 'expected'],
    text: '**PAE-AD physics models**: (1) vibration is predicted from motor current (more load, more vibration); only vibration *above* what the load explains is anomalous. (2) A first-order I^2R thermal model predicts the motor temperature rise from the current; heat the current does not explain points to friction, bearings or cooling. Both are learned on-line with recursive least squares.' },
  lifetrace: { keys: ['lifetrace', 'degradation', 'wear trend', 'rul', 'remaining', 'life', 'predictive', 'fingerprint', 'runs'],
    text: '**LifeTrace**: every motor run (detected from the current sensor) becomes a fingerprint: duration, mean/peak current, vibration, sound level and motor heating. The first 20 healthy runs are frozen as the reference; later runs are compared with it to show a degradation % and a runs-to-limit trend. It shows slow wear; true remaining-useful-life needs failure history.' },
  ai: { keys: ['mlp', 'neural', 'network', 'machine learning', 'ml', 'how does the ai', 'how ai', 'works', 'algorithm', 'inference', 'local'],
    text: '**On-device AI**: a small neural network (16 inputs -> 24 hidden -> 8 classes, 608 weights) runs on the ESP32 every second in about 0.27 ms, with no cloud. Inputs are relative features (z-scores vs learned normal, load ratio, thermal residual...). Three guards stop single-sensor false alarms: a class must win 5 of the last 8 seconds, each fault needs evidence from 2 sensor types, and confidence is scaled by sensor trust.' },
  confidence: { keys: ['confidence', 'sure', 'certain', 'certainty', 'probability', 'percent', 'accurate', 'accuracy'],
    text: '**Confidence** = model probability x vote agreement (last 8 s) x mean sensor trust x sensor coverage, and x0.6 if the fault is not confirmed by a second sensor type. So it drops when sensors are missing or untrusted, or when the pattern flickers.' },
  health: { keys: ['health index', 'health score', 'index', 'score', 'rule'],
    text: '**Health index (0-100)**: weighted severity of vibration, air temperature, sound, motor current and motor temperature over the trusted sensors (100 = all at rest). Status NORMAL / WATCH / WARNING / CRITICAL comes from fixed prototype limits; sound alone can only reach WATCH.' },
  voting: { keys: ['vote', 'votes', 'voting', 'corroboration', 'corroborated', 'confirmed', 'unconfirmed', 'evidence'],
    text: '**Voting and corroboration**: the AI class must win at least 5 of the last 8 one-second inferences. Each fault class also needs physical evidence from at least two sensor types (VIB, SND, CUR, THERM); otherwise it is shown as UNCONFIRMED, its confidence is reduced and the alert is capped at WATCH.' },
  novelty: { keys: ['novelty', 'unknown', 'unclassified', 'new fault'],
    text: '**Novelty**: how far the current feature pattern is from healthy data, in healthy standard deviations. Above 8 with evidence from two sensor types, but no trained class matching, the device reports an UNCLASSIFIED ANOMALY and asks you to record a labelled sample.' },
  safety: { keys: ['safe', 'safety', 'control', 'stop the lift', 'relay', 'brake control'],
    text: '**Safety boundary**: AeroShaft is an independent monitoring and advisory device. It never controls brakes, door locks, motor drives or safety circuits; the relay output on GPIO4 is locked off. Follow your certified maintenance procedures for any action.' },
};

const SENSORS = {
  vibration: { name: 'Vibration (MPU6050)', keys: ['vibration', 'vib', 'vibrating', 'shake', 'shaking', 'mpu', 'mpu6050', 'imu', 'accelerometer', 'accel', 'oscillation'], pin: 'mpu6050' },
  airtemp: { name: 'Air temperature (DHT22)', keys: ['air', 'ambient temperature', 'room', 'dht', 'dht22'], pin: 'dht22' },
  humidity: { name: 'Humidity (DHT22)', keys: ['humidity', 'humid', 'moisture', 'dew', 'condensation', 'rh'], pin: 'dht22' },
  motortemp: { name: 'Motor temperature (DS18B20)', keys: ['motor temperature', 'motor temp', 'ds18b20', 'ds18', 'probe', 'winding temperature'], pin: 'ds18b20' },
  sound: { name: 'Sound (KY-038)', keys: ['sound', 'noise', 'noisy', 'acoustic', 'mic', 'microphone', 'audio', 'ky038', 'ky-038', 'loud'], pin: 'ky038' },
  current: { name: 'Motor current', keys: ['current', 'amps', 'amp', 'ampere', 'amperes', 'load', 'acs712', 'acs', 'power draw'], pin: 'current' },
  pressure: { name: 'Pressure (BMP280)', keys: ['pressure', 'bmp', 'bmp280', 'barometer', 'altitude', 'height', 'enclosure'], pin: 'bmp280' },
  temperature: { name: 'Temperatures', keys: ['temperature', 'temp', 'temps', 'hot', 'heat', 'warm', 'thermal'], pin: null },
};

const SYN = { vibe: 'vibration', vibrations: 'vibration', temps: 'temperature', tempreture: 'temperature', temprature: 'temperature',
  sensers: 'sensors', sensor: 'sensors', alarms: 'alerts', alarm: 'alerts', alert: 'alerts', warnings: 'alerts',
  faults: 'fault', problems: 'problem', issues: 'problem', issue: 'problem', recomend: 'recommend', recommendation: 'recommend',
  recommendations: 'recommend', diagnose: 'diagnosis', diagnostic: 'diagnosis', prediction: 'predict', predicted: 'predict',
  elevator: 'lift', elevators: 'lift', machine: 'lift', u: 'you', pls: 'please', plz: 'please', wat: 'what', whats: 'what is',
  hw: 'how', r: 'are', thx: 'thanks', ty: 'thanks' };

// ---------------------------------------------------------------- helpers
const isNum = v => v !== null && v !== undefined && v !== '' && Number.isFinite(Number(v));
const f = (v, n = 2, u = '') => isNum(v) ? Number(v).toFixed(n) + (u ? ' ' + u : '') : '--';
const sgn = v => isNum(v) ? (Number(v) >= 0 ? '+' : '') + Number(v).toFixed(1) : '--';
const dot = lvl => lvl === 'ok' ? '🟢' : lvl === 'watch' ? '🟡' : lvl === 'bad' ? '🔴' : '⚪';

function normalize(q) {
  let s = String(q || '').toLowerCase().replace(/[’']/g, '').replace(/[^a-z0-9#.\-+ ]+/g, ' ');
  s = s.split(/\s+/).filter(Boolean).map(w => SYN[w] || w).join(' ');
  return ' ' + s + ' ';
}
function lev(a, b) {
  if (Math.abs(a.length - b.length) > 1) return 2;
  const m = a.length, n = b.length, d = [];
  for (let i = 0; i <= m; i++) { d[i] = [i]; }
  for (let j = 1; j <= n; j++) d[0][j] = j;
  for (let i = 1; i <= m; i++) for (let j = 1; j <= n; j++)
    d[i][j] = Math.min(d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + (a[i - 1] === b[j - 1] ? 0 : 1));
  return d[m][n];
}
// keyword match: phrase substring, whole word, or 1-typo fuzzy for words >= 5 chars
function hit(s, key) {
  if (key.includes(' ')) return s.includes(' ' + key + ' ') || s.includes(' ' + key);
  if (s.includes(' ' + key + ' ')) return true;
  if (key.length >= 5) {
    for (const w of s.trim().split(' ')) if (w.length >= 5 && lev(w, key) <= 1) return true;
  }
  return false;
}
const any = (s, keys) => keys.some(k => hit(s, k));
const count = (s, keys) => keys.reduce((n, k) => n + (hit(s, k) ? 1 : 0), 0);

function findSensor(s) {
  // most specific first
  for (const id of ['motortemp', 'airtemp', 'humidity', 'pressure', 'current', 'sound', 'vibration', 'temperature'])
    if (any(s, SENSORS[id].keys)) return id;
  return null;
}
function findClass(s) {
  let best = null, bn = 0;
  for (const c of CLASS_KB) { const n = count(s, c.keys); if (n > bn) { bn = n; best = c; } }
  return best;
}
function findConcept(s) {
  let best = null, bn = 0;
  for (const [k, c] of Object.entries(CONCEPTS)) { const n = count(s, c.keys); if (n > bn) { bn = n; best = k; } }
  return best;
}

// ---------------------------------------------------------------- live readings
function lim(ctx) { return (ctx.info && ctx.info.limits) || { vib_watch_g: 0.2, vib_warn_g: 0.35, vib_crit_g: 0.6, air_watch_c: 45, air_warn_c: 55, air_crit_c: 65,
  motor_watch_c: 55, motor_warn_c: 70, motor_crit_c: 85, current_rated_a: 2, current_watch_x: 0.9, current_warn_x: 1.1, current_crit_x: 1.4,
  humid_watch_pct: 85, dew_margin_c: 2, sound_watch_idx: 55, sound_warn_idx: 75 }; }

function trendOf(ctx, key, secs = 60) {
  const h = ctx.hist && ctx.hist[key];
  if (!h || h.length < 8) return null;
  const pts = h.slice(-secs).map((v, i) => [i, v]).filter(p => isNum(p[1]));
  if (pts.length < 8) return null;
  const n = pts.length, mx = pts.reduce((a, p) => a + p[0], 0) / n, my = pts.reduce((a, p) => a + p[1], 0) / n;
  let sxy = 0, sxx = 0, mn = Infinity, mxv = -Infinity;
  for (const [x, y] of pts) { sxy += (x - mx) * (y - my); sxx += (x - mx) ** 2; mn = Math.min(mn, y); mxv = Math.max(mxv, y); }
  return { slopePerMin: sxx ? sxy / sxx * 60 : 0, min: mn, max: mxv, avg: my, n };
}
function trendWord(t, unit, eps) {
  if (!t) return '';
  const s = t.slopePerMin;
  const dir = Math.abs(s) < eps ? 'stable' : s > 0 ? 'rising' : 'falling';
  return `Last ${t.n} s: ${dir}${dir === 'stable' ? '' : ' (' + (s > 0 ? '+' : '') + s.toFixed(unit === 'g' ? 3 : 2) + ' ' + unit + '/min)'}, range ${t.min.toFixed(unit === 'g' ? 3 : 1)}-${t.max.toFixed(unit === 'g' ? 3 : 1)} ${unit}.`;
}

function sensorReport(ctx, id, detail) {
  const d = ctx.d || {}, L = lim(ctx), info = ctx.info || {}, pins = info.pins || {};
  const pin = SENSORS[id] && SENSORS[id].pin && pins[SENSORS[id].pin] ? `\nWiring: ${pins[SENSORS[id].pin]}.` : '';
  switch (id) {
    case 'vibration': {
      if (!d.mpu_online) return `${dot('bad')} **Vibration**: the MPU6050 is offline (${d.fault_mpu || 'no data'}). Check SDA GPIO8 / SCL GPIO9 and its 3.3 V supply.` + pin;
      const v = Number(d.vibration_rms_g), lvl = v > L.vib_warn_g ? 'bad' : v > L.vib_watch_g || Number(d.vib_z) > 3 ? 'watch' : 'ok';
      let t = `${dot(lvl)} **Vibration RMS ${f(v, 3, 'g')}** (z ${sgn(d.vib_z)} vs learned normal${isNum(d.vib_base_g) ? ' ' + f(d.vib_base_g, 3) + ' g' : ''}).`;
      t += `\nLimits: watch ${L.vib_watch_g} g, warning ${L.vib_warn_g} g, critical ${L.vib_crit_g} g. Crest factor ${f(d.vib_crest, 1)} (impacts > 5, smooth imbalance < 2).`;
      if (d.phys_vib_ready) t += `\nPhysics: ${sgn(d.phys_vib_resid_z)} sd vs what the motor load predicts${Number(d.phys_vib_resid_z) > 3 ? ' -> **more than load explains**' : ''}.`;
      t += `\nSensor trust ${d.trust_mpu}/100 (${d.fault_mpu}).`;
      if (detail) t += '\n' + trendWord(trendOf(ctx, 'vib'), 'g', 0.002) + pin;
      return t;
    }
    case 'airtemp': {
      if (!d.temp_online) return `${dot('bad')} **Air temperature**: the DHT22 is offline (${d.fault_temp || 'no data'}). Check data on GPIO5 with a 10 kOhm pull-up.` +
        (d.bmp_online ? `\nThe BMP280 enclosure temperature is ${f(d.bmp_temp_c, 1, 'C')}.` : '') + pin;
      const v = Number(d.temperature_c), lvl = v > L.air_warn_c ? 'bad' : v > L.air_watch_c ? 'watch' : 'ok';
      let t = `${dot(lvl)} **Air temperature ${f(v, 1, 'C')}**, slope ${f(d.temp_slope_c_per_min, 2)} C/min. Limits: watch ${L.air_watch_c} C, warning ${L.air_warn_c} C.`;
      if (detail) t += '\n' + trendWord(trendOf(ctx, 'air'), 'C', 0.05) + pin;
      return t;
    }
    case 'humidity': {
      if (!d.temp_online) return `${dot('bad')} **Humidity**: the DHT22 is offline, so humidity and dew point are unavailable.` + pin;
      const margin = Number(d.temperature_c) - Number(d.dew_point_c);
      const lvl = Number(d.humidity_pct) > L.humid_watch_pct || margin < L.dew_margin_c ? 'watch' : 'ok';
      return `${dot(lvl)} **Humidity ${f(d.humidity_pct, 1, '%RH')}**, dew point ${f(d.dew_point_c, 1, 'C')} (margin ${f(margin, 1, 'C')}). Condensation risk starts below a ${L.dew_margin_c} C margin or above ${L.humid_watch_pct} %RH.` + (detail ? pin : '');
    }
    case 'motortemp': {
      if (!d.ds18_online) return `${dot(d.ds18_seen ? 'bad' : 'none')} **Motor temperature**: DS18B20 ${d.ds18_seen ? 'was seen but is now offline' : 'not detected'} (${d.fault_ds18 || 'no data'}). Wire DQ to GPIO17 with a 4.7 kOhm pull-up to 3.3 V and VDD to 3.3 V.` + pin;
      const v = Number(d.motor_temp_c), lvl = v > L.motor_warn_c ? 'bad' : v > L.motor_watch_c || Number(d.therm_resid_c) > 6 ? 'watch' : 'ok';
      let t = `${dot(lvl)} **Motor temperature ${f(v, 1, 'C')}**, slope ${f(d.motor_temp_slope, 2)} C/min. Limits: watch ${L.motor_watch_c} C, warning ${L.motor_warn_c} C, critical ${L.motor_crit_c} C.`;
      if (isNum(d.motor_rise_c)) t += `\nRise over ambient ${f(d.motor_rise_c, 1, 'C')}` + (d.phys_therm_ready ? `, expected from current ${f(d.motor_rise_expected_c, 1, 'C')} -> residual ${sgn(d.therm_resid_c)} C${Number(d.therm_resid_c) > 6 ? ' (**unexplained heat**)' : ''}.` : ' (thermal model still learning).');
      if (detail) t += '\n' + trendWord(trendOf(ctx, 'motor'), 'C', 0.05) + pin;
      return t;
    }
    case 'sound': {
      const tr = Number(d.trust_sound);
      if (tr < 50) return `${dot('bad')} **Sound**: KY-038 signal not usable (${d.fault_sound}). Set the pot so the bias is ~1500-2500 ADC (now ${f(d.sound_bias, 0)}), power it from 3.3 V.` + pin;
      const cls = d.sound_cat || d.sound_class || '--';
      const external = ['MUSIC', 'SPEECH', 'ENVIRONMENT', 'IMPACT'].includes(cls);
      const bad = d.sound_cat !== undefined ? (d.sound_mech_confirmed || cls === 'MECHANICAL') : ['GRINDING', 'SQUEAL/FRICTION', 'LOW HUM', 'RATTLE/KNOCK'].includes(cls);
      let t = `${dot(d.sound_mech_confirmed ? 'bad' : bad ? 'watch' : cls === 'UNCERTAIN' ? 'watch' : 'ok')} **Sound: ${cls}**` +
        (d.sound_cat !== undefined ? ` (${d.sound_cat_conf}% confidence)` : '') + `. Level ${f(d.sound_level_db, 1, 'dB')}` +
        (isNum(d.sound_act_db) ? `, ${sgn(d.sound_act_db)} dB above the background` : '') + `, dominant frequency ${f(d.sound_peak_hz, 0, 'Hz')}.`;
      if (external) t += `\nThis is recognised as **${cls.toLowerCase()}**, not as a machine sound, so it is **ignored** for fault detection (no alert, not learned as normal).`;
      else if (cls === 'UNCERTAIN') t += '\nThe sound could not be classified with enough confidence, so it is **not** treated as a fault.';
      else if (d.sound_mech_confirmed) t += `\n**Mechanical sound pattern confirmed** (${d.sound_mech_votes}/6 windows). A fault alert is raised only if vibration or motor current confirms it.`;
      else if (cls === 'MECHANICAL') t += `\nPossible mechanical sound (${d.sound_mech_votes}/6 windows) - waiting for 4 of 6 to confirm.`;
      if (d.sound_stats) t += `\nSince boot the old spectral rule flagged ${d.sound_stats.legacy_flagged_s} s as abnormal; ${d.sound_stats.legacy_suppressed_s} s of that were recognised as non-mechanical and suppressed.`;
      if (d.sound_fft_baseline_ready) t += `\nFFT z-scores: level ${sgn(d.sound_z)}, 1-4 kHz ${sgn(d.sound_z_hf)}, 60-500 Hz ${sgn(d.sound_z_lf)}; persistent ${d.sound_persist}/5 s. Dominant tone ${f(d.sound_peak_hz, 0, 'Hz')} (${f(d.sound_tonal_db, 1)} dB above floor).`;
      else t += `\nThe FFT baseline is still learning (${d.sound_baseline_n || 0}/60 s).`;
      t += `\nTaps/impacts rejected so far: ${d.sound_impulses_rejected} (rate ${f(d.sound_impulse_rate, 1)}/s).`;
      if (Number(d.sound_test) > 0) t += '\n⚠ An acoustic self-test signal is currently being injected.';
      if (detail) t += pin;
      return t;
    }
    case 'current': {
      if (!d.current_online) return `${dot(d.current_fitted ? 'bad' : 'none')} **Motor current**: sensor ${d.current_fitted ? 'fault' : 'not detected'} (${d.fault_current}). The dashboard shows a demo load of ${f(d.current_sim_a, 2, 'A')} meanwhile.\nWire the sensor output through a 10k/20k divider to GPIO1 with a 100 kOhm pull-down, then run "zero current" with the motor off.` + pin;
      const r = L.current_rated_a, v = Number(d.current_a), x = v / r;
      const lvl = x > L.current_warn_x ? 'bad' : x > L.current_watch_x || Number(d.current_z) > 3 ? 'watch' : 'ok';
      let t = `${dot(lvl)} **Motor current ${f(v, 2, 'A')}** (${(x * 100).toFixed(0)} % of rated ${r} A), motor ${d.motor_running ? 'RUNNING' : 'IDLE'}. Peak ${f(d.current_peak_a, 2, 'A')}, ripple ${f(d.current_ripple_pct, 0)} %, z ${sgn(d.current_z)} vs normal` +
        (isNum(d.cur_base_a) ? ` ${f(d.cur_base_a, 2)} A` : '') + `.\nLimits: watch ${(L.current_watch_x * r).toFixed(2)} A, warning ${(L.current_warn_x * r).toFixed(2)} A, critical ${(L.current_crit_x * r).toFixed(2)} A.`;
      if (detail) t += '\n' + trendWord(trendOf(ctx, 'cur'), 'A', 0.02) + pin;
      return t;
    }
    case 'pressure': {
      if (!d.bmp_online) return `${dot(d.bmp_seen ? 'bad' : 'none')} **BMP280**: ${d.bmp_seen ? 'offline' : 'not detected at 0x76/0x77'} (${d.fault_bmp}). Wire SDA GPIO8 / SCL GPIO9, SDO to GND (0x76), CSB to 3.3 V.` + pin;
      return `${dot('ok')} **Pressure ${f(d.pressure_hpa, 2, 'hPa')}**, enclosure ${f(d.bmp_temp_c, 1, 'C')}, relative height ${f(d.altitude_rel_m, 2, 'm')}, vertical speed ${f(d.vertical_speed_ms, 2, 'm/s')}. Temperature vote: ${d.temp_vote}.` + (detail ? pin : '');
    }
    case 'temperature': {
      return [sensorReport(ctx, 'airtemp', false), sensorReport(ctx, 'motortemp', false), d.bmp_online ? `🌡 Enclosure (BMP280) ${f(d.bmp_temp_c, 1, 'C')}.` : ''].filter(Boolean).join('\n\n');
    }
  }
  return '';
}

function allSensors(ctx) {
  const d = ctx.d || {};
  const row = (ok, name, val) => `${ok === true ? '🟢' : ok === false ? '🔴' : '⚪'} ${name}: ${val}`;
  return '**All sensors**\n' + [
    row(d.mpu_online, 'Vibration (MPU6050)', d.mpu_online ? f(d.vibration_rms_g, 3, 'g') + ' · z ' + sgn(d.vib_z) : 'offline'),
    row(d.temp_online, 'Air temp / humidity (DHT22)', d.temp_online ? f(d.temperature_c, 1, 'C') + ' · ' + f(d.humidity_pct, 0, '%RH') : 'offline'),
    row(d.ds18_online ? true : d.ds18_seen ? false : null, 'Motor temp (DS18B20)', d.ds18_online ? f(d.motor_temp_c, 1, 'C') : d.fault_ds18 || 'not fitted'),
    row(Number(d.trust_sound) >= 50, 'Sound (KY-038)', (d.sound_cat || d.sound_class || '--') + (d.sound_cat !== undefined ? ' ' + d.sound_cat_conf + '%' : '') + ' · ' + f(d.sound_level_db, 1, 'dB')),
    row(d.current_online ? true : d.current_fitted ? false : null, 'Motor current', d.current_online ? f(d.current_a, 2, 'A') + (d.motor_running ? ' running' : ' idle') : (d.fault_current || 'not fitted') + ' (demo ' + f(d.current_sim_a, 2, 'A') + ')'),
    row(d.bmp_online ? true : d.bmp_seen ? false : null, 'Pressure (BMP280)', d.bmp_online ? f(d.pressure_hpa, 1, 'hPa') : d.fault_bmp || 'not fitted'),
  ].join('\n') + '\n⚪ = optional sensor not fitted.';
}

function statusSummary(ctx, full) {
  const d = ctx.d;
  const st = d.health_status || 'LIMITED DATA';
  const lvl = st === 'NORMAL' ? 'ok' : st === 'WATCH' || st === 'LIMITED DATA' ? 'watch' : 'bad';
  let t = `${dot(lvl)} **Health ${f(d.health_score, 0)}/100 - ${st}**. ${d.health_message || ''}`;
  t += `\n🤖 AI: **${d.ai_unknown ? 'UNCLASSIFIED ANOMALY' : d.ai_class}** (${d.ai_confidence_pct}% confidence${d.ai_class !== 'NORMAL' ? ', ' + (d.ai_corroborated ? 'confirmed by ' + d.ai_evidence : 'not confirmed by a second sensor') : ''}).`;
  t += `\n🔎 Cross-check: ${d.xc_verdict} (fusion confidence ${d.confidence_pct}%).`;
  if (Number(d.alerts_active) > 0) t += `\n🚨 ${d.alerts_active} active alert(s), most severe: **${d.alert_severity} ${d.alert_title}**.`;
  else t += '\n✅ No active alerts.';
  if (d.demo_injection_active) t += `\n⚠ Demo scenario "${d.demo_scenario_name}" is active: the health gauge shows a synthetic response.`;
  if (full) {
    t += '\n\n' + allSensors(ctx);
    if (d.leading_risk) t += `\n\nLeading contributor: ${d.leading_risk}. ${d.insight_text || ''}`;
    if (Number(d.lifetrace_ref_runs) >= 20) t += `\nLifeTrace degradation ${f(d.degradation_pct, 0)} % (worst: ${d.degradation_worst}).`;
  }
  return t;
}

function activeAlerts(ctx) {
  const a = (ctx.alerts && ctx.alerts.alerts) || [];
  const order = { CRITICAL: 3, WARNING: 2, WATCH: 1, INFO: 0 };
  return a.filter(x => x.active).sort((x, y) => (order[y.severity] - order[x.severity]) || (y.id - x.id));
}
function alertText(al, long) {
  let t = `🚨 **Alert #${al.id} [${al.severity}] ${al.title}**${al.active ? '' : ' (resolved)'}`;
  if (al.ai) t += `\nAI: ${al.ai}`;
  t += `\nConfidence ${al.confidence_pct}%${al.xcheck ? ' · ' + al.xcheck : ''}`;
  const ab = (al.params || []).filter(p => p.abnormal);
  const show = long ? (al.params || []) : ab;
  if (show.length) t += '\n' + show.map(p => `${p.abnormal ? '▲' : '•'} ${p.name}: ${p.value} (normal ${p.normal})`).join('\n');
  t += `\n**Possible cause:** ${al.cause}\n**Action:** ${al.action}`;
  return t;
}

// ---------------------------------------------------------------- command parsing
const SND_TESTS = { off: 0, stop: 0, tap: 1, taps: 1, grinding: 2, grind: 2, squeal: 3, squeak: 3, hum: 4, rattle: 5, knock: 5, knocking: 5, music: 6, song: 6, speech: 7, speaking: 7, voice: 7, clapping: 8, clap: 8, environment: 9, noise: 9, bearing: 10 };
const PAGES = { overview: 1, sensors: 2, 'sensor suite': 2, lift: 3, 'motor status': 12, 'vibration motor': 12, motor: 4, trend: 5, trends: 5, crosscheck: 6, 'cross check': 6, scenario: 7, device: 8, extended: 9, fft: 10, spectrum: 10, acoustic: 10, ai: 11, diagnosis: 11 };

// Test-rig vibration motor (L298N). Starting it asks for confirmation; stopping never does.
function parseMotor(s) {
  if (!/\bmotor\b/.test(s) || /\b(temperature|temp|heat|hot|current|amps?|load|winding|overload|tft|screen|display|page)\b/.test(s)) return null;
  if (/^\s*(is|are|was|what|what is|how|does|do|why|when|which|show|tell)\b/.test(s.trim())) return null;   // a question, not an order
  if (/\b(emergency|e-stop|estop|kill)\b/.test(s)) return { cmds: ['motor stop'], text: 'Emergency stop: PWM set to 0 immediately, driver outputs off.' };
  if (/\b(off|stop|halt|disable|shut|switch off|turn off)\b/.test(s)) return { cmds: ['motor off'], text: 'Stopping the vibration motor (soft ramp-down, then the driver coasts).' };
  const cmds = [];
  if (/\b(reverse|rev|backward|backwards|anticlockwise|counter)\b/.test(s)) cmds.push('motor rev');
  else if (/\b(forward|fwd|clockwise)\b/.test(s)) cmds.push('motor fwd');
  const m = s.match(/\b(\d{1,3})\s*(%|percent)?/);
  const pct = m && Number(m[1]) <= 100 ? Number(m[1]) : null;
  if (pct !== null) cmds.push('motor ' + pct);
  const start = /\b(on|start|run|enable|spin|turn on|switch on|begin)\b/.test(s);
  if (start) cmds.push('motor on');
  if (!cmds.length) return null;                     // a question about the motor, not a command
  const parts = [];
  if (cmds.includes('motor rev')) parts.push('reverse direction');
  if (cmds.includes('motor fwd')) parts.push('forward direction');
  if (pct !== null) parts.push(`speed ${pct} %`);
  return { cmds, confirm: start, text: `Motor: ${[start ? 'start' : null, ...parts].filter(Boolean).join(', ')}.` +
    (start ? ' The rig will start vibrating; the monitoring should react to it like a real fault.' : pct !== null ? ' (Applies immediately if the motor is running.)' : '') };
}

function motorStatus(d) {
  if (!d || d.motor_on === undefined) return 'This firmware does not report a test motor.';
  const run = d.motor_on ? `**ON** - speed ${d.motor_speed_pct} %, PWM duty ${f(d.motor_duty_pct, 1)} %${d.motor_ramping ? ' (ramping to ' + f(d.motor_target_duty_pct, 0) + ' %)' : ''}, ${d.motor_dir}, running ${d.motor_run_s} s`
    : `**OFF** (speed set-point ${d.motor_speed_pct} %)`;
  return `🌀 Test motor ${run}.\nPWM ${Number(d.motor_pwm_hz) / 1000} kHz on GPIO21 via the L298N; ${d.motor_starts} start(s) since boot; auto-stop after ${d.motor_max_run_min} min.` +
    `\nCurrent: ${d.current_online ? f(d.current_a, 2, 'A') : 'N/A (current sensor not fitted)'} · vibration seen by the MPU6050: ${d.mpu_online ? f(d.vibration_rms_g, 3, 'g') : 'offline'}.`;
}

function parseCommand(s) {
  const mot = parseMotor(s);
  if (mot) return mot;
  const want = /\b(run|start|do|play|inject|simulate|show|switch|go|open|set|record|label|save|zero|re-zero|rezero|calibrate|reset|clear|stop|turn|demo|change)\b/.test(s);
  if (!want) return null;
  if (/(sound|acoustic|audio|mic).*(test|self)|self.?test|inject/.test(s) || (/\b(simulate|play)\b/.test(s) && Object.keys(SND_TESTS).some(k => s.includes(' ' + k)))) {
    if (/\b(stop|off|end|disable|cancel)\b/.test(s)) return { cmd: 'sndtest 0', text: 'Stopping the acoustic self-test.' };
    for (const [k, v] of Object.entries(SND_TESTS)) if (v && s.includes(' ' + k)) return { cmd: 'sndtest ' + v, text: `Injecting a synthetic **${k}** into the live microphone signal. Watch the Acoustics tab: the FFT, sound class and AI react within ~5 s. ${v >= 6 && v <= 9 ? 'This is an external sound: it should be classified as music, speech, impact or environment and must **not** raise a mechanical fault alert.' : 'Sound alone should stay unconfirmed (the AI needs vibration or current to confirm a fault).'} Say "stop sound test" to end it.` };
    return { cmd: null, text: 'Which sound? I can inject **tap, grinding, squeal, hum, rattle, bearing, music, speech, clapping or environment** (e.g. "run sound test grinding").', chips: ['Run sound test grinding', 'Run sound test tap', 'Stop sound test'] };
  }
  let m = s.match(/(tft|screen|display|page)\D{0,12}(\d{1,2})/);
  if (m && /tft|screen|display|page/.test(s)) { const p = Number(m[2]); if (p >= 1 && p <= 12) return { cmd: 'page ' + p, text: `Switching the TFT to page ${p}.` }; }
  if (/\b(tft|screen|display)\b/.test(s)) for (const [k, v] of Object.entries(PAGES)) if (s.includes(' ' + k + ' ')) return { cmd: 'page ' + v, text: `Switching the TFT to page ${v} (${k}).` };
  if (/\bdemo|scenario\b/.test(s)) {
    if (/\b(stop|off|end|live|exit|disable)\b/.test(s)) return { cmd: 'scenario 0', text: 'Back to live sensor mode (demo off).' };
    m = s.match(/(\d)/); if (m && Number(m[1]) <= 5) return { cmd: 'scenario ' + m[1], text: `Starting demo scenario ${m[1]}. This is a synthetic display response only; no real alerts are generated.`, confirm: true };
  }
  if (/\b(label|record|recording)\b/.test(s)) {
    if (/\b(stop|off|end|unlabel|none)\b/.test(s)) return { cmd: 'label -1', text: 'Training label cleared (unlabelled).' };
    m = s.match(/\b([0-7])\b/);
    let c = m ? Number(m[1]) : null;
    if (c === null) { const k = findClass(s); if (k) c = k.id; }
    if (c !== null) return { cmd: 'label ' + c, text: `Labelling live AI features as class ${c} (${CLASS_KB[c].name}). Download them from /features.csv (last 4 min) or use tools/collect_data.py. Make sure the machine is really in that condition.`, confirm: true };
  }
  if (/\b(zero|rezero|re-zero|calibrate)\b/.test(s) && /\b(current|amp|amps|acs)\b/.test(s)) return { cmd: 'czero', text: 'Current zero calibration (2 s). **The motor must be OFF.**', confirm: true };
  if (/\b(zero|rezero|re-zero|calibrate)\b/.test(s) && /\b(altitude|pressure|baro|bmp|height)\b/.test(s)) return { cmd: 'bzero', text: 'Barometric altitude re-zeroed.' };
  if (/\b(reset|clear|relearn)\b/.test(s) && /\b(baseline|baselines|learning|models?)\b/.test(s)) return { cmd: 'baseline', text: 'This erases all learned baselines, physics models and LifeTrace and relearns for ~60 s. **Only do it while the machine is healthy.**', confirm: true };
  if (/\bsave\b/.test(s)) return { cmd: 'save', text: 'Saving learned baselines and models to flash.' };
  return null;
}

// ---------------------------------------------------------------- main entry
function answer(question, ctx) {
  ctx.mem = ctx.mem || {};
  const mem = ctx.mem;
  const s = normalize(question);
  const d = ctx.d;
  const out = (text, chips, extra) => Object.assign({ text, chips: chips || [] }, extra || {});

  // pending confirmation
  if (mem.pending && s.trim().split(' ').length > 1 && parseCommand(s)) mem.pending = null;   // a new command replaces the question
  if (mem.pending) {
    const p = mem.pending; mem.pending = null;
    if (/\b(yes|yeah|yep|ok|okay|sure|confirm|do it|go ahead|proceed|y)\b/.test(s)) return out('Done: ' + p.text, p.cmds ? ['Motor status', 'Stop motor'] : [], { cmd: p.cmd, cmds: p.cmds });
    if (/\b(no|nope|cancel|stop|dont|n)\b/.test(s)) return out('Cancelled - nothing was sent to the device.', ['Status report']);
  }

  if (/^\s*(hi|hello|hey|hai|hii|namaste|good (morning|afternoon|evening)|greetings)\b/.test(s.trim()) && s.trim().split(' ').length <= 4)
    return out(`Hello! I'm the AeroShaft assistant, running offline in your browser on the ESP32's live data.${d ? '\n\n' + statusSummary(ctx, false) : '\nConnect to the device to see live data.'}`, ['Full report', 'All sensors', 'AI diagnosis', 'What can you do?']);
  if (/\b(thanks|thank you|great|awesome|nice|cool|perfect)\b/.test(s) && s.trim().split(' ').length <= 5) return out("You're welcome! Ask me anything about the lift, sensors, AI or alerts.", ['Status report']);
  if (/\b(bye|goodbye|see you)\b/.test(s)) return out('Goodbye! The device keeps monitoring and the alerts stay on the TFT and the dashboard.');
  if (/\b(help|what can you do|capabilit|commands|features|how to use|guide)\b/.test(s) && !findSensor(s))
    return out('I can:\n• **Report** live status, any sensor, trends, normal ranges and wiring ("motor temperature", "is vibration rising?", "normal current range", "where is DS18B20 connected")\n• **Explain** the AI diagnosis, confidence, every alert, causes and actions ("why this alert?", "what should I do?")\n• **Teach** the methods: FFT, tap rejection, baselines/z-scores, CM-SSD cross-check, physics models, LifeTrace, the neural network, training\n• **Run the test motor**: "start motor at 60%", "motor speed 30", "reverse motor", "stop motor", "motor status"\n• **Control** safe device functions: "run sound test grinding", "show page 11 on the TFT", "label 3", "zero current", "save models", "demo scenario 2"\n• Read answers aloud with 🔊', ['Full report', 'Run sound test grinding', 'How does the AI work?', 'Explain tap rejection']);

  // commands (work even when offline: they are queued by the page)
  const cmd = parseCommand(s);
  if (cmd) {
    if (!cmd.cmd && !cmd.cmds) return out(cmd.text, cmd.chips);
    if (cmd.confirm) { mem.pending = cmd; return out(cmd.text + '\n\nShall I send it to the device?', ['Yes', 'No'], { awaitingConfirm: true }); }
    if (cmd.cmds) return out(cmd.text, ['Motor status', 'Stop motor'], { cmds: cmd.cmds });
    return out(cmd.text, ['Status report', 'Stop sound test'], { cmd: cmd.cmd });
  }
  // motor status questions ("is the motor running?", "motor speed")
  if (/\bmotor\b/.test(s) && !/\b(temperature|temp|heat|hot|current|amps?|load|winding|overload|overheating|limit|forecast|when will|history|recommend|recommendations|mode)\b/.test(s)) {
    if (!d) return out('Not connected to the device, so I cannot read the motor state.');
    return out(motorStatus(d), d.motor_on ? ['Stop motor', 'Set motor speed to 80%', 'Vibration'] : ['Start motor at 50%', 'Vibration']);
  }

  const concept = findConcept(s), cls = findClass(s), sensor = findSensor(s);
  const asksExplain = /\b(what is|what are|explain|meaning|mean|define|how does|how do|how is|how are|tell me about|why)\b/.test(s);

  // knowledge that needs no live data
  if (/\b(train|retrain|training|dataset|data set|collect|collection|accuracy|accurate|reliable|how good|synthetic|real data)\b/.test(s)) {
    const acc = ctx.info && ctx.info.ai ? ` Current model: ${ctx.info.ai.model}.` : '';
    return out('**Training the on-device model**' + acc + '\n1. Record labelled features: `python tools/collect_data.py --port COM8 --label 0 --seconds 600 --out data/normal_1.csv` (or say "label 3" here and download /features.csv).\n2. Aim for ≥10 min NORMAL (idle and running, several loads) and ≥3 min per fault class, created safely on a test rig.\n3. `python tools/train_model.py --synthetic 400 --csv "data/*.csv"` prints accuracy and a confusion matrix and writes src/ai_model.h.\n4. `pio run -t upload` to deploy. Synthetic accuracy only shows the classes are separable; real accuracy needs real fault data.', ['How does the AI work?', 'Label 0 (normal)']);
  }
  if ((/\b(pin|pins|gpio|wire|wiring|wired|connect|connected to|connection|hookup|circuit)\b/.test(s) || /\bwhere\b.*\b(connected|plugged|attached|go)\b/.test(s)) && !/\b(online|offline|wifi|bluetooth|ble)\b/.test(s)) {
    const pins = (ctx.info && ctx.info.pins) || {};
    if (sensor && SENSORS[sensor].pin && pins[SENSORS[sensor].pin]) return out(`**${SENSORS[sensor].name}** wiring: ${pins[SENSORS[sensor].pin]}.`, ['All wiring']);
    const lines = Object.entries(pins).map(([k, v]) => `• ${k.toUpperCase()}: ${v}`);
    return out('**Wiring**\n' + (lines.length ? lines.join('\n') : '• MPU6050 + BMP280: I2C SDA 8 / SCL 9 (0x68 / 0x76)\n• DHT22: GPIO5\n• DS18B20: GPIO17 + 4.7k pull-up\n• KY-038: GPIO2\n• Current: GPIO1 via divider + 100k pull-down') + '\nMPU6050 (0x68/0x69) and BMP280 (0x76/0x77) never share an address, so they coexist on one bus.');
  }
  if (concept === 'safety' || /\b(is it safe|safe to)\b/.test(s)) {
    const base = CONCEPTS.safety.text;
    return out(d ? base + '\n\n' + statusSummary(ctx, false) : base);
  }

  // class / concept explanations
  // live yes/no question about a fault ("is the motor overheating?")
  const CLASS_SENSOR = { 1: 'vibration', 2: 'sound', 3: 'current', 4: 'current', 5: 'motortemp', 6: 'vibration', 7: 'sound' };
  if (cls && cls.id !== 0 && d && /^\s*(is|are|any|do|does|did|check|has|have)\b/.test(s.trim()) && !/\b(what is|explain)\b/.test(s)) {
    mem.topic = { type: 'class', id: cls.id };
    const pr = Number((d.ai_probs || [])[cls.id]) || 0, now = d.ai_class === cls.name;
    const rep = sensorReport(ctx, CLASS_SENSOR[cls.id], false);
    const sensorAbnormal = /^(🔴|🟡)/u.test(rep);          // the related reading itself is outside normal
    const verdict = now ? `**Yes - the AI currently reports ${cls.name}** (${d.ai_confidence_pct}% confidence, ${d.ai_corroborated ? 'confirmed by ' + d.ai_evidence : 'not yet confirmed by a second sensor'}).`
      : pr >= 30 ? `**Possibly** - ${cls.name} has ${pr.toFixed(0)}% probability right now, but the stable diagnosis is ${d.ai_class}.`
      : sensorAbnormal ? `**The reading is abnormal, but not because of ${cls.name.toLowerCase()}** - the AI gives that only ${pr.toFixed(0)}% and attributes the pattern to **${d.ai_class}**${d.ai_class !== 'NORMAL' ? ' (' + d.ai_confidence_pct + '% confidence)' : ''}.`
      : `**No** - ${cls.name} has only ${pr.toFixed(0)}% probability; the current diagnosis is **${d.ai_class}**.`;
    const other = !now && sensorAbnormal ? CLASS_KB.find(x => x.name === d.ai_class) : null;
    return out(verdict + '\n\n' + rep + (now ? `\n\n**Action:** ${cls.action}` : other && other.id ? `\n\n**Action (${other.name}):** ${other.action}` : ''),
      ['What is ' + cls.name.split(' /')[0].toLowerCase() + '?', 'AI diagnosis']);
  }
  if (cls && cls.id !== 0 && (asksExplain || !sensor)) {
    mem.topic = { type: 'class', id: cls.id };
    const now = d && d.ai_class === cls.name ? `\n\n➡ The AI currently reports this (${d.ai_confidence_pct}% confidence${d.ai_corroborated ? ', confirmed' : ', unconfirmed'}).` : d ? `\n\nRight now the AI gives it ${f((d.ai_probs || [])[cls.id], 0)}% probability.` : '';
    return out(`**${cls.name}**\n${cls.what}\n• Detected from: ${cls.sensors}\n• Typical cause: ${cls.cause}\n• Action: ${cls.action}${now}`, ['AI diagnosis', 'What should I do?']);
  }
  if (concept && concept !== 'safety' && (asksExplain || !sensor) && !(concept === 'confidence' && !asksExplain && d)) {
    mem.topic = { type: 'concept', id: concept };
    const live = d && concept === 'confidence' ? `Now: AI confidence **${d.ai_confidence_pct}%** (model ${f(Math.max(...(d.ai_probs || [0])), 0)}%, ${d.ai_votes}/8 votes${d.ai_class !== 'NORMAL' ? ', ' + (d.ai_corroborated ? 'confirmed' : 'unconfirmed x0.6') : ''}), sensor-fusion confidence **${d.confidence_pct}%**.\n` : '';
    return out(live + CONCEPTS[concept].text, concept === 'fft' ? ['Sound reading', 'Run sound test squeal'] : ['Status report', 'AI diagnosis']);
  }

  if (!d) return out('I am not connected to the device yet. Join the Wi-Fi **KONE-AeroShaft-AP** (password 12345678) and open http://192.168.4.1, or set the device address at the top and press Connect.\nI can still explain the methods, faults, wiring and training - just ask.', ['How does the AI work?', 'Explain tap rejection', 'Wiring']);

  // follow-ups on the last topic
  const followWhy = /^\s*(why|how come|reason|cause)\b/.test(s.trim()) || /\b(why is that|what caused|cause of|reason for)\b/.test(s);
  const followDo = /\b(what (should|do|can) i do|what now|how (to|do i) fix|fix it|recommend|action|next step|what to do|maintenance|repair|solve)\b/.test(s);
  const maintPlanQ = /\bmaintenance (recommend|plan|schedule|needed|required)\b|\brecommend\w* (for )?maintenance\b|\bwhat maintenance\b|\bservice needed\b/.test(s);
  if ((followWhy || followDo) && !sensor && !maintPlanQ) {
    const al = activeAlerts(ctx)[0];
    if (al) return out(followWhy ? `**Why:** ${al.cause}\nEvidence:\n${(al.params || []).filter(p => p.abnormal).map(p => `▲ ${p.name} ${p.value} (normal ${p.normal})`).join('\n') || '• see the alert parameters'}\n${al.ai ? 'AI: ' + al.ai : ''}` :
      `**Recommended action for "${al.title}":**\n${al.action}\n\nThen watch whether the alert resolves (it clears automatically 10 s after the condition ends).`, ['Explain this alert', 'Status report']);
    if (mem.topic && mem.topic.type === 'class') { const c = CLASS_KB[mem.topic.id]; return out(followWhy ? `**Typical cause of ${c.name}:** ${c.cause}` : `**Action for ${c.name}:** ${c.action}`); }
    return out(`There is nothing to fix right now. ${d.insight_title || ''}: ${d.insight_text || ''}\nRecommendation: ${d.health_status === 'NORMAL' ? 'continue normal monitoring; keep the sensors mounted rigidly.' : d.health_message}`, ['Status report', 'Sensor health']);
  }

  // operating mode / analytics context
  if (/\b(test mode|operating mode|mode|context|settling|learning baseline|is it learning)\b/.test(s) && !/\b(sound test|self.?test)\b/.test(s)) {
    return out(`⚙ Analytics context: **${d.op_ctx_name || 'IDLE'}**${d.ctx_settling ? ` - settling for ${d.ctx_settle_s} s after a motor change (no learning, only critical alerts)` : ''}.\n` +
      (d.test_mode ? 'The test motor is exciting the rig: its normal vibration and sound are learned per speed band and are **not reported as elevator faults**. Deviations from that healthy test signature are still detected and tagged 🧪 TEST.\n' : 'No commanded excitation: everything measured is treated as real machine behaviour.\n') +
      `Baselines for this context: ${d.ctx_baseline_ready ? 'ready' : 'learning (' + (d.ctx_vib_baseline_n || 0) + '/60 s)'}.`, ['Forecasts', 'Fault history']);
  }
  // time-to-limit forecasts
  if (/\b(forecast|forecasts|when will|time to limit|how long until|how long before|reach the limit|predicted|eta|before it fails|going to fail)\b/.test(s)) {
    const fs = d.forecasts || [];
    if (!fs.length) return out('This firmware does not report forecasts.');
    const lines = fs.map(fc => {
      if (fc.n < 90) return `• ${fc.name}: collecting data (${fc.n}/90 s)`;
      if (fc.valid && isNum(fc.eta_min)) return `• ${fc.name}: ${f(fc.value, fc.unit === 'g' ? 3 : 1)} ${fc.unit}, rising ${(+fc.slope_per_min).toFixed(3)} ${fc.unit}/min → **limit ${fc.limit} ${fc.unit} in ~${fc.eta_min < 120 ? fc.eta_min.toFixed(0) + ' min' : (fc.eta_min / 60).toFixed(1) + ' h'}** (R² ${f(fc.r2, 2)})`;
      return `• ${fc.name}: ${isNum(fc.value) ? f(fc.value, fc.unit === 'g' ? 3 : 1) + ' ' + fc.unit + ', ' : ''}no rising trend - no limit crossing predicted`;
    });
    return out('📈 **Time-to-limit forecasts** (trend over the last 5 min):\n' + lines.join('\n') +
      (Number(d.lifetrace_ref_runs) >= 20 ? `\n• LifeTrace wear: ${f(d.degradation_pct, 0)} %${isNum(d.runs_to_limit) ? ', ~' + f(d.runs_to_limit, 0) + ' runs to the alarm level' : ''}` : '') +
      '\nThese are trend extrapolations, not a remaining-useful-life estimate.', ['Maintenance recommendations', 'Fault history']);
  }
  // persistent fault / maintenance history
  if (/\b(fault history|fault log|history|maintenance log|maintenance history|past faults|previous faults|logbook|log book)\b/.test(s) && Array.isArray(ctx.history)) {
    const h = ctx.history.slice(-12).reverse();
    if (!h.length) return out(`The stored history is empty (${d.history_records || 0} records on the device).`);
    const t = r => r.epoch > 0 ? new Date(r.epoch * 1000).toLocaleString() : `boot #${r.boot} +${Math.floor(r.up / 60)} min`;
    return out(`🗂 **Fault & maintenance history** (${d.history_records} records stored on the ESP32, newest first):\n` +
      h.map(r => r.ev === 'MAINT' ? `🔧 ${t(r)} - maintenance: ${r.note}${r.by ? ' (' + r.by + ')' : ''}`
        : `${r.ev === 'RESOLVED' ? '✅' : r.test ? '🧪' : '🔴'} ${t(r)} - ${r.ev} #${r.id} ${r.title}${r.sev ? ' [' + r.sev + ']' : ''}${r.conf != null ? ' ' + r.conf + '%' : ''}`).join('\n'),
      ['Active alerts', 'Maintenance recommendations']);
  }
  if (maintPlanQ) {
    const act = activeAlerts(ctx), rec = [];
    for (const a of act) rec.push(`${a.test ? '🧪 TEST' : a.severity === 'CRITICAL' ? '🔴 IMMEDIATE' : a.severity === 'WARNING' ? '🟠 HIGH' : a.severity === 'WATCH' ? '🟡 MEDIUM' : 'ℹ INFO'}: ${a.title} - ${a.action}`);
    for (const fc of (d.forecasts || [])) if (fc.valid && isNum(fc.eta_min) && fc.eta_min <= 240) rec.push(`🔵 PLAN: ${fc.name} predicted to reach ${fc.limit} ${fc.unit} in ~${fc.eta_min.toFixed(0)} min - inspect before then.`);
    if (Number(d.lifetrace_ref_runs) >= 20 && Number(d.degradation_pct) >= 25) rec.push(`🔵 PLAN: gradual drift in ${d.degradation_worst} (${f(d.degradation_pct, 0)} %).`);
    return out('🛠 **Maintenance recommendations**\n' + (rec.length ? rec.join('\n') : '✅ No maintenance required now; continue routine inspections.'), ['Forecasts', 'Fault history']);
  }

  // alerts
  const alertNo = s.match(/(?:alerts?|#)\s*#?(\d{1,4})/);
  if (/\balerts\b/.test(s) || alertNo) {
    const list = (ctx.alerts && ctx.alerts.alerts) || [];
    if (alertNo) { const al = list.find(x => x.id === Number(alertNo[1])); if (al) { mem.topic = { type: 'alert', id: al.id }; return out(alertText(al, true), ['What should I do?', 'Why?']); } }
    const act = activeAlerts(ctx);
    if (/\b(history|past|previous|all|last|recent|log)\b/.test(s)) {
      if (!list.length) return out('No alerts have been raised since boot.');
      return out(`**Alert history** (${ctx.alerts.total} since boot, newest first):\n` + list.map(a => `${a.active ? '🔴' : '⚪'} #${a.id} ${a.severity} ${a.title} - ${a.active ? 'ACTIVE' : 'resolved'} (t+${a.t_start_s}s, ${a.confidence_pct}%)`).join('\n'), list.length ? ['Explain alert ' + list[0].id] : []);
    }
    if (!act.length) return out(`✅ No active alerts.${list.length ? ` ${ctx.alerts.total} raised since boot; the last was #${list[0].id} ${list[0].title}.` : ''}`, ['Alert history', 'Status report']);
    mem.topic = { type: 'alert', id: act[0].id };
    return out(act.map((a, i) => alertText(a, i === 0)).join('\n\n'), ['What should I do?', 'Why?', 'Alert history']);
  }

  // AI diagnosis
  if (/\b(ai|diagnosis|predict|fault|problem|wrong|anomaly|anomalies|detect|classif|class|classes|is everything|anything wrong|any fault)\b/.test(s) && !sensor) {
    mem.topic = { type: 'ai' };
    const p = (d.ai_probs || []).map((v, i) => [i, Number(v)]).sort((a, b) => b[1] - a[1]);
    const names = (ctx.info && ctx.info.ai && ctx.info.ai.classes) || CLASS_KB.map(c => c.name);
    let t = `🤖 **AI diagnosis: ${d.ai_unknown ? 'UNCLASSIFIED ANOMALY' : d.ai_class}** - ${d.ai_confidence_pct}% confidence, ${d.ai_votes}/8 votes${d.ai_class !== 'NORMAL' ? ', ' + (d.ai_corroborated ? '**confirmed** by ' + d.ai_evidence : '**unconfirmed** (needs a second sensor type)') : ''}.`;
    t += '\nTop probabilities now: ' + p.slice(0, 3).map(([i, v]) => `${names[i]} ${v.toFixed(0)}%`).join(', ') + '.';
    t += `\nEvidence from sensor types: ${d.ai_evidence}. Novelty ${f(d.ai_novelty, 1)} (healthy < ~5).`;
    const c = CLASS_KB.find(x => x.name === d.ai_class);
    if (c && c.id !== 0) t += `\n${c.what}\n**Action:** ${c.action}`;
    t += `\nModel: ${d.ai_model}, ${d.ai_infer_us} us per inference on the ESP32.`;
    return out(t, ['Why this confidence?', 'Show alerts', 'How does the AI work?']);
  }
  if (concept === 'confidence') return out(`AI confidence is **${d.ai_confidence_pct}%** and sensor-fusion confidence **${d.confidence_pct}%**.\n` + CONCEPTS.confidence.text, ['Sensor health']);

  // sensor health / trust
  if (/\b(offline|online|working|broken|faulty|health of sensors|sensors health|trust|which sensors|disconnected|not working|status of sensors|connected)\b/.test(s) || (/\bsensors\b/.test(s) && /\b(ok|health|status|check)\b/.test(s))) {
    const rows = [['MPU6050', d.trust_mpu, d.fault_mpu, true], ['DHT22', d.trust_temp, d.fault_temp, true], ['KY-038', d.trust_sound, d.fault_sound, true],
      ['Current', d.trust_current, d.fault_current, d.current_fitted ?? d.current_online], ['DS18B20', d.trust_ds18, d.fault_ds18, d.ds18_seen ?? d.ds18_online], ['BMP280', d.trust_bmp, d.fault_bmp, d.bmp_seen ?? d.bmp_online]];
    const t = rows.map(([n, tr, fl, fit]) => `${!fit ? '⚪' : tr >= 80 ? '🟢' : tr >= 50 ? '🟡' : '🔴'} ${n}: trust ${fit ? tr : '-'} (${fl})`).join('\n');
    const bad = rows.filter(r => r[3] && r[1] < 50).map(r => r[0]);
    return out(`**Sensor self-diagnostics (CM-SSD)**\n${t}\nCross-check verdict: **${d.xc_verdict}** - ${d.xc_detail}` + (bad.length ? `\n\nFix first: ${bad.join(', ')} (excluded from the health index and the AI until trusted again).` : ''), bad.length ? ['Wiring', 'Explain cross-check'] : ['Explain cross-check']);
  }

  // thresholds / normal ranges
  if (/\b(normal range|range|limit|limits|threshold|thresholds|safe value|maximum|max|allowed|acceptable|should be)\b/.test(s)) {
    const L = lim(ctx);
    const r = L.current_rated_a;
    const lines = {
      vibration: `Vibration RMS: watch > ${L.vib_watch_g} g, warning > ${L.vib_warn_g} g, critical > ${L.vib_crit_g} g; learned normal ${isNum(d.vib_base_g) ? f(d.vib_base_g, 3) + ' ± ' + f(3 * d.vib_base_sd, 3) + ' g' : 'still learning'}.`,
      airtemp: `Air temperature: watch > ${L.air_watch_c} C, warning > ${L.air_warn_c} C, critical > ${L.air_crit_c} C.`,
      humidity: `Humidity: watch > ${L.humid_watch_pct} %RH or dew-point margin < ${L.dew_margin_c} C.`,
      motortemp: `Motor temperature: watch > ${L.motor_watch_c} C, warning > ${L.motor_warn_c} C, critical > ${L.motor_crit_c} C; unexplained heat > ${L.therm_resid_watch_c || 6} C over the I^2 model.`,
      current: `Motor current (rated ${r} A): watch > ${(L.current_watch_x * r).toFixed(2)} A, warning > ${(L.current_warn_x * r).toFixed(2)} A, critical > ${(L.current_crit_x * r).toFixed(2)} A${isNum(d.cur_base_a) ? `; learned normal ${f(d.cur_base_a, 2)} ± ${f(3 * d.cur_base_sd, 2)} A` : ''}.`,
      sound: `Sound: abnormal when the FFT z-score stays > 3 for 3 of 5 s (learned level ${isNum(d.sound_level_base_db) ? f(d.sound_level_base_db, 1) + ' dB' : 'learning'}); index watch > ${L.sound_watch_idx}, warning > ${L.sound_warn_idx} only with vibration/current support.`,
      pressure: 'Pressure is not a fault indicator here; it gives enclosure temperature (sensor voting) and cabin height/vertical speed.',
    };
    if (sensor && sensor !== 'temperature') return out('**Normal range** - ' + lines[sensor]);
    if (sensor === 'temperature') return out('**Normal ranges**\n• ' + lines.airtemp + '\n• ' + lines.motortemp);
    return out('**Normal ranges and limits**\n• ' + Object.values(lines).join('\n• '));
  }

  // trends
  if (/\b(trend|trends|rising|increasing|going up|falling|decreasing|going down|changing|last minute|history|over time|stable)\b/.test(s)) {
    const map = { vibration: ['vib', 'g', 0.002], airtemp: ['air', 'C', 0.05], temperature: ['air', 'C', 0.05], motortemp: ['motor', 'C', 0.05], current: ['cur', 'A', 0.02], sound: ['soundDb', 'dB', 0.3], humidity: ['hum', '%', 0.3], pressure: ['press', 'hPa', 0.05] };
    const ids = sensor ? [sensor] : ['vibration', 'airtemp', 'motortemp', 'current', 'sound'];
    const lines = ids.map(id => { const m = map[id]; const t = trendOf(ctx, m[0]); return t ? `• ${SENSORS[id].name}: ${trendWord(t, m[1], m[2])}` : `• ${SENSORS[id].name}: not enough data yet`; });
    const h = trendOf(ctx, 'health');
    if (!sensor && h) lines.push(`• Health index: ${trendWord(h, 'pts', 0.5)}`);
    return out('**Trends (browser history)**\n' + lines.join('\n'), ['Full report']);
  }

  // reports
  if (/\b(report|summary|summarize|summarise|overview|brief|everything|full)\b/.test(s)) return out(statusSummary(ctx, true), ['Trends', 'Show alerts', 'AI diagnosis']);
  if (/\b(all sensors|sensors|readings|values|measurements|data|live)\b/.test(s) && !sensor) return out(allSensors(ctx), ['Sensor health', 'Trends']);

  // single sensor
  if (sensor) {
    mem.topic = { type: 'sensor', id: sensor };
    return out(sensorReport(ctx, sensor, true), sensor === 'sound' ? ['Explain FFT', 'Run sound test grinding'] : ['Normal range', 'Is it rising?']);
  }

  // device / misc
  if (/\b(uptime|ip|firmware|version|heap|memory|wifi|bluetooth|ble|device|esp32|esp)\b/.test(s))
    return out(`**Device**: firmware ${d.firmware}, IP ${d.ip}, uptime ${Math.floor(d.uptime_s / 3600)}h ${Math.floor(d.uptime_s % 3600 / 60)}m, free heap ${d.heap_kb ?? '--'} KB.\nWi-Fi AP ${(ctx.info && ctx.info.ap) || 'KONE-AeroShaft-AP'} · BLE terminal ${d.ble_name} (${d.ble_connected ? 'linked' : 'advertising'}) · TFT page ${Number(d.tft_page) + 1}/${d.tft_page_count}.\nADC DMA ${d.adc_dma ? 'active' : 'polled'}, overflows ${d.adc_overflows ?? 0}, restarts ${d.adc_restarts ?? 0}.`, ['Sensor health']);
  if (/\b(lift|floor|cabin|car|position|door)\b/.test(s))
    return out(`🛗 Lift (simulation - no position sensor fitted): **${d.lift_state}**, floor ${d.floor === 0 ? 'G' : d.floor}, ${f(d.lift_position_m, 1, 'm')}, cycle ${f(d.lift_phase_pct, 0)} %.` + (d.bmp_online ? `\nBarometric height change ${f(d.altitude_rel_m, 2, 'm')}, vertical speed ${f(d.vertical_speed_ms, 2, 'm/s')}.` : ''));
  if (/\b(status|health|condition|how is|how are|ok|fine|state)\b/.test(s)) return out(statusSummary(ctx, false), ['Full report', 'AI diagnosis', 'Show alerts']);
  if (concept) return out(CONCEPTS[concept].text);
  if (cls) return out(`**${cls.name}**: ${cls.what}`);

  return out("I'm not sure I understood. Try one of these, or ask about a sensor, the AI, alerts, trends, limits, wiring or training.", ['Status report', 'All sensors', 'AI diagnosis', 'Show alerts', 'What can you do?']);
}

const api = { answer, normalize, parseCommand, CLASS_KB, CONCEPTS };
if (typeof module !== 'undefined' && module.exports) module.exports = api;
else root.AeroChat = api;
})(typeof window !== 'undefined' ? window : globalThis);

</script>
<script>
'use strict';
const $=id=>document.getElementById(id);
const isNum=v=>v!==null&&v!==undefined&&v!==''&&Number.isFinite(Number(v));
const fmt=(v,n=2)=>isNum(v)?Number(v).toFixed(n):'--';
const fz=v=>isNum(v)?(Number(v)>=0?'+':'')+Number(v).toFixed(1):'--';
const clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
const esc=t=>String(t??'').replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const css=n=>getComputedStyle(document.documentElement).getPropertyValue(n).trim();
const LVL={ok:'b-ok',watch:'b-watch',bad:'b-bad',none:'b-none'};
function badge(el,lvl,txt){ el.className='badge '+(LVL[lvl]||'b-none'); el.textContent=txt; }
function statusLvl(s){ return s==='NORMAL'?'ok':s==='WATCH'?'watch':(s==='WARNING'||s==='CRITICAL')?'bad':'none'; }
function lvlColor(l){ return l==='ok'?css('--green'):l==='watch'?css('--amber'):l==='bad'?css('--red'):css('--faint'); }

const DEF_CLASSES=['NORMAL','IMBALANCE / MISALIGNMENT','BEARING WEAR / GRINDING','FRICTION / BRAKE DRAG','ELECTRICAL OVERLOAD','OVERHEATING / COOLING','LOOSE PART / RATTLE','EXTERNAL NOISE'];
const CLASS_COL=['#22c55e','#f97316','#ef4444','#ec4899','#eab308','#dc2626','#a855f7','#64748b'];
const DEF_FEATS=['vib_z','vib_phys_z','vib_crest','snd_z_level','snd_z_hf','snd_z_lf','snd_flat_delta','snd_tonal_delta','snd_impulse','cur_z','cur_load','cur_ripple','therm_rise','therm_resid','temp_slope','running'];
const PAGES=['Command overview','Sensor suite','Lift simulator','Motor monitor','Trends','Cross-check','Scenario lab','Device status','Extended sensors','Acoustic FFT','AI diagnosis','Motor status'];

// ------------------------------------------------------------ state
const N=300;                      // 5 min of 1 Hz history
const H={t:[],pos:[],mDuty:[],mSet:[],vib:[],air:[],motor:[],bmpT:[],hum:[],dewM:[],sound:[],soundDb:[],soundBase:[],cur:[],press:[],alt:[],health:[],aiConf:[],aiCls:[],fusion:[],rise:[],riseExp:[],vres:[],spec:[]};
let D=null, INFO=null, ALERTS={total:0,active:0,alerts:[]}, lastAlertIds=new Set(), firstAlerts=true;
let curTab='overview', log=[], lastTs=0;
function push(k,v){ const a=H[k]; a.push(v); if(a.length>N) a.shift(); }

// ------------------------------------------------------------ canvas helpers
function fit(cv){
  const r=window.devicePixelRatio||1, w=cv.clientWidth, h=cv.clientHeight;
  if(!w||!h) return null;
  if(cv.width!==Math.round(w*r)||cv.height!==Math.round(h*r)){ cv.width=Math.round(w*r); cv.height=Math.round(h*r); }
  const c=cv.getContext('2d'); c.setTransform(r,0,0,r,0,0); c.clearRect(0,0,w,h);
  return {c,w,h};
}
function niceRange(lo,hi){ if(!isFinite(lo)||!isFinite(hi)) return [0,1]; if(hi-lo<1e-9){ const p=Math.abs(hi)*0.05||0.5; lo-=p; hi+=p; } const pad=(hi-lo)*0.08; return [lo-pad,hi+pad]; }
// series: [{data,color,label,unit,dp,dash,fill}], o: {min,max,lines:[{v,color,label}],secs}
function lineChart(cv,series,o={}){
  const F=fit(cv); if(!F) return; const {c,w,h}=F;
  const R=10,T=20,B=18; let L=42, pw, ph=h-T-B;
  let lo=Infinity,hi=-Infinity, n=0;
  for(const s of series) for(const v of s.data) if(isNum(v)){ lo=Math.min(lo,v); hi=Math.max(hi,v); n=Math.max(n,s.data.length); }
  const font='10px system-ui,sans-serif'; c.font=font;
  if(!isFinite(lo)){ c.fillStyle=css('--faint'); c.textAlign='center'; c.fillText(o.empty||'No data yet',w/2,h/2); return; }
  for(const l of (o.lines||[])) if(isNum(l.v)&&l.v<hi*1.6+0.01&&l.v>lo-(hi-lo)) { lo=Math.min(lo,l.v); hi=Math.max(hi,l.v); }
  if(isNum(o.min)) lo=Math.min(lo,o.min); if(isNum(o.max)) hi=Math.max(hi,o.max);
  [lo,hi]=niceRange(lo,hi);
  if(isNum(o.min)&&lo<o.min) lo=o.min;          // fixed scales (e.g. 0-100 %) are not padded
  if(isNum(o.max)&&hi>o.max) hi=o.max;
  const span=Math.abs(hi-lo), dp=span<0.1?3:span<2?2:span<20?1:0;
  const labels=[0,1,2,3,4].map(k=>(lo+(hi-lo)*k/4).toFixed(dp));
  L=Math.max(30,Math.max(...labels.map(t=>c.measureText(t).width))+9); pw=w-L-R;   // fit the widest axis label
  const X=i=>L+(n<=1?pw:i*pw/(Math.max(n,2)-1)), Y=v=>T+ph-(v-lo)/(hi-lo)*ph;
  c.strokeStyle=css('--rim'); c.fillStyle=css('--faint'); c.lineWidth=1; c.textAlign='right'; c.textBaseline='middle';
  for(let k=0;k<=4;k++){ const y=Y(lo+(hi-lo)*k/4); c.beginPath(); c.moveTo(L,y); c.lineTo(w-R,y); c.stroke(); c.fillText(labels[k],L-5,y); }
  c.textAlign='left'; c.textBaseline='alphabetic'; c.fillText('-'+n+' s',L,h-4); c.textAlign='right'; c.fillText('now',w-R,h-4);
  for(const l of (o.lines||[])){ if(!isNum(l.v)||l.v<lo||l.v>hi) continue; const y=Y(l.v); c.setLineDash([5,4]); c.strokeStyle=l.color; c.beginPath(); c.moveTo(L,y); c.lineTo(w-R,y); c.stroke(); c.setLineDash([]);
    c.fillStyle=l.color; c.textAlign='right'; c.fillText(l.label,w-R-2,y-3); }
  for(const s of series){
    const d=s.data, off=n-d.length; c.strokeStyle=s.color; c.lineWidth=s.width||1.8; c.setLineDash(s.dash||[]);
    c.beginPath(); let pen=false;
    d.forEach((v,i)=>{ if(!isNum(v)){ pen=false; return; } const x=X(i+off), y=Y(v); pen?c.lineTo(x,y):c.moveTo(x,y); pen=true; });
    c.stroke(); c.setLineDash([]);
    if(s.fill){ c.globalAlpha=.12; c.fillStyle=s.color; c.beginPath(); let st=null;
      d.forEach((v,i)=>{ if(!isNum(v)) return; const x=X(i+off),y=Y(v); if(st===null){ st=x; c.moveTo(x,Y(lo)); } c.lineTo(x,y); });
      if(st!==null){ c.lineTo(X(d.length-1+off),Y(lo)); c.closePath(); c.fill(); } c.globalAlpha=1; }
  }
  // legend
  let lx=L; c.textAlign='left'; c.textBaseline='middle';
  for(const s of series){ if(!s.label) continue; const last=[...s.data].reverse().find(isNum);
    const txt=s.label+' '+(isNum(last)?Number(last).toFixed(s.dp??2)+(s.unit?' '+s.unit:''):'--');
    c.fillStyle=s.color; c.fillRect(lx,6,9,3); c.fillStyle=css('--muted'); c.fillText(txt,lx+12,8); lx+=c.measureText(txt).width+26; }
}
function spark(cv,data,color){
  const F=fit(cv); if(!F) return; const {c,w,h}=F; const v=data.filter(isNum); if(v.length<2) return;
  let lo=Math.min(...v), hi=Math.max(...v); if(hi-lo<1e-9){ lo-=1; hi+=1; }
  c.strokeStyle=color; c.lineWidth=1.5; c.beginPath(); let pen=false;
  data.forEach((x,i)=>{ if(!isNum(x)){ pen=false; return; } const px=i*(w-2)/(data.length-1)+1, py=h-2-(x-lo)/(hi-lo)*(h-4); pen?c.lineTo(px,py):c.moveTo(px,py); pen=true; });
  c.stroke();
}
function specChart(cv,spec,bandZ,ready){
  const F=fit(cv); if(!F) return; const {c,w,h}=F;
  if(!spec||!spec.length){ c.fillStyle=css('--faint'); c.font='10px system-ui'; c.textAlign='center'; c.fillText('No spectrum yet',w/2,h/2); return; }
  const L=30,B=16,T=6, pw=w-L-6, ph=h-B-T;
  const lo=Math.min(...spec)-3, hi=Math.max(lo+30,Math.max(...spec)+3);
  c.font='10px system-ui'; c.fillStyle=css('--faint'); c.textAlign='right'; c.textBaseline='middle'; c.strokeStyle=css('--rim');
  for(let k=0;k<=3;k++){ const v=lo+(hi-lo)*k/3, y=T+ph-ph*k/3; c.beginPath(); c.moveTo(L,y); c.lineTo(w-6,y); c.stroke(); c.fillText(v.toFixed(0),L-4,y); }
  const bw=pw/spec.length;
  spec.forEach((v,i)=>{ const band=i<2?0:i<4?1:i<8?2:i<16?3:4; const hot=ready&&bandZ&&Number(bandZ[band])>3;
    const bh=clamp((v-lo)/(hi-lo),0,1)*ph; c.fillStyle=hot?css('--red'):i>=8?css('--purple'):css('--cyan');
    c.fillRect(L+i*bw+1,T+ph-bh,Math.max(1,bw-2),bh); });
  c.fillStyle=css('--faint'); c.textBaseline='alphabetic'; c.textAlign='center';
  ['0','1k','2k','3k','4 kHz'].forEach((t,k)=>{ c.textAlign=k===0?'left':k===4?'right':'center'; c.fillText(t,L+pw*k/4,h-3); });
}
function viridis(t){ t=clamp(t,0,1); const s=[[13,8,135],[84,2,163],[139,10,165],[185,50,137],[219,92,104],[244,136,73],[254,188,43],[240,249,33]];
  const x=t*(s.length-1), i=Math.min(s.length-2,Math.floor(x)), f=x-i; const a=s[i], b=s[i+1];
  return `rgb(${a[0]+(b[0]-a[0])*f|0},${a[1]+(b[1]-a[1])*f|0},${a[2]+(b[2]-a[2])*f|0})`; }
function specgram(cv){
  const F=fit(cv); if(!F) return; const {c,w,h}=F; const cols=H.spec.slice(-120);
  if(!cols.length){ c.fillStyle=css('--faint'); c.font='10px system-ui'; c.textAlign='center'; c.fillText('Collecting spectra…',w/2,h/2); return; }
  let lo=Infinity,hi=-Infinity; for(const s of cols) for(const v of s){ lo=Math.min(lo,v); hi=Math.max(hi,v); }
  if(hi-lo<10) hi=lo+10;
  const L=30,B=14, pw=w-L, ph=h-B, cw=pw/120, rh=ph/32;
  cols.forEach((s,ci)=>{ const x=L+(120-cols.length+ci)*cw; s.forEach((v,ri)=>{ c.fillStyle=viridis((v-lo)/(hi-lo)); c.fillRect(x,ph-(ri+1)*rh,cw+0.6,rh+0.6); }); });
  c.fillStyle=css('--faint'); c.font='10px system-ui'; c.textAlign='right'; c.textBaseline='middle';
  ['0','1k','2k','3k','4k'].forEach((t,k)=>c.fillText(t,L-4,clamp(ph-ph*k/4,7,ph-5)));
  c.textAlign='left'; c.textBaseline='alphabetic'; c.fillText('-120 s',L,h-2); c.textAlign='right'; c.fillText('now',w,h-2);
}
function timeline(cv){
  const F=fit(cv); if(!F) return; const {c,w,h}=F; const L=42,R=10,T=20, stripH=22, B=18;
  const cls=H.aiCls, n=cls.length;
  if(!n){ c.fillStyle=css('--faint'); c.font='10px system-ui'; c.textAlign='center'; c.fillText('No inferences yet',w/2,h/2); return; }
  const pw=w-L-R, bw=pw/Math.max(n,2);
  cls.forEach((k,i)=>{ c.fillStyle=isNum(k)?CLASS_COL[k]:css('--rim'); c.fillRect(L+i*bw,T,bw+0.5,stripH); });
  // confidence line under the strip
  const top=T+stripH+8, ph=h-top-B;
  c.strokeStyle=css('--rim'); c.font='10px system-ui'; c.fillStyle=css('--faint'); c.textAlign='right'; c.textBaseline='middle';
  [0,50,100].forEach(v=>{ const y=top+ph-ph*v/100; c.beginPath(); c.moveTo(L,y); c.lineTo(w-R,y); c.stroke(); c.fillText(v+'%',L-5,y); });
  c.strokeStyle=css('--brand2'); c.lineWidth=1.8; c.beginPath(); let pen=false;
  H.aiConf.forEach((v,i)=>{ if(!isNum(v)){ pen=false; return; } const x=L+i*bw+bw/2, y=top+ph-ph*v/100; pen?c.lineTo(x,y):c.moveTo(x,y); pen=true; }); c.stroke();
  c.textAlign='left'; c.textBaseline='alphabetic'; c.fillText('-'+n+' s',L,h-3); c.textAlign='right'; c.fillText('now',w-R,h-3);
  c.textAlign='left'; c.fillStyle=css('--muted'); c.fillText('class',4,T+15);
}

// ------------------------------------------------------------ static UI
const KPI=[
  {id:'vib',  name:'Vibration', unit:'g',   dp:3, col:'#38bdf8', hist:'vib'},
  {id:'air',  name:'Air temp',  unit:'°C',  dp:1, col:'#f59e0b', hist:'air'},
  {id:'motor',name:'Motor temp',unit:'°C',  dp:1, col:'#ef4444', hist:'motor'},
  {id:'hum',  name:'Humidity',  unit:'%RH', dp:0, col:'#22d3ee', hist:'hum'},
  {id:'snd',  name:'Sound',     unit:'dB',  dp:1, col:'#a78bfa', hist:'soundDb'},
  {id:'cur',  name:'Current',   unit:'A',   dp:2, col:'#fbbf24', hist:'cur'},
  {id:'prs',  name:'Pressure',  unit:'hPa', dp:1, col:'#34d399', hist:'press'},
];
$('kpis').innerHTML=KPI.map(k=>`<div class="card kpi"><div class="lbl"><span>${k.name}</span><span class="st" id="k_${k.id}_st"></span></div>
  <div class="val num"><span id="k_${k.id}_v">--</span><span class="unit">${k.unit}</span></div><div class="note" id="k_${k.id}_n">--</div><canvas id="k_${k.id}_c"></canvas></div>`).join('');

const SENS=[
  {id:'mpu', name:'MPU6050 · vibration', pin:'mpu6050'},
  {id:'dht', name:'DHT22 · air temp & humidity', pin:'dht22'},
  {id:'ds',  name:'DS18B20 · motor temperature', pin:'ds18b20'},
  {id:'ky',  name:'KY-038 · acoustic (FFT)', pin:'ky038'},
  {id:'cur', name:'Current sensor · motor load', pin:'current'},
  {id:'bmp', name:'BMP280 · pressure & enclosure', pin:'bmp280'},
];
$('sensCards').innerHTML=SENS.map(s=>`<div class="card"><div class="sens-head"><div><div class="sens-name">${s.name}</div><div class="sens-pin" id="s_${s.id}_pin">--</div></div><span class="badge b-none" id="s_${s.id}_b">--</span></div>
  <div class="sens-val num" id="s_${s.id}_v">--</div><div class="small muted" id="s_${s.id}_d">--</div>
  <div class="kv mt" style="border:0"><span>Trust</span><b id="s_${s.id}_tn">--</b></div><div class="bar"><i id="s_${s.id}_t"></i></div></div>`).join('');
$('trustRows').innerHTML=SENS.map(s=>`<div class="prob"><b>${s.name.split(' ·')[0]}</b><div class="bar"><i id="tr_${s.id}"></i></div><span id="tr_${s.id}_n">--</span></div>`).join('');
$('zbars').innerHTML=['60-250 Hz','250-500','500-1k','1-2k','2-4k'].map((b,i)=>`<div class="zcol"><small class="num" id="zv${i}">--</small><div class="col" id="zc${i}"></div><small>${b}</small></div>`).join('');
$('shaft').insertAdjacentHTML('afterbegin',[0,1,2,3,4,5].map(i=>`<div class="fl" style="bottom:${i*51.2}px"><span style="position:absolute;left:0;top:-7px">${i?i:'G'}</span></div>`).join(''));
$('pageSel').innerHTML=PAGES.map((p,i)=>`<option value="${i+1}">${i+1} · ${p}</option>`).join('');
function classNames(){ return (INFO&&INFO.ai&&INFO.ai.classes)||DEF_CLASSES; }
function featNames(){ return (INFO&&INFO.ai&&INFO.ai.features)||DEF_FEATS; }
function buildClassUI(){
  const cn=classNames();
  $('labelSel').innerHTML='<option value="-1">-1 · unlabelled</option>'+cn.map((c,i)=>`<option value="${i}">${i} · ${esc(c)}</option>`).join('');
  $('tlLegend').innerHTML=cn.map((c,i)=>`<span><i style="background:${CLASS_COL[i]}"></i>${esc(c.split(' /')[0])}</span>`).join('');
}
buildClassUI();

// ------------------------------------------------------------ tabs
function showTab(t){
  curTab=t;
  document.querySelectorAll('.tab-btn').forEach(b=>b.classList.toggle('active',b.dataset.tab===t));
  document.querySelectorAll('.tab').forEach(s=>s.classList.toggle('active',s.id==='tab-'+t));
  if(t==='assistant'){ $('chatHome').appendChild($('chat')); $('dock').classList.remove('open'); $('fab').style.display='none'; }
  else { $('fab').style.display=''; if(!$('dock').contains($('chat'))) $('dock').appendChild($('chat')); }
  try{ localStorage.setItem('as-tab',t); }catch(_){}
  if(t==='maint'&&typeof loadHistory==='function'&&D) loadHistory();
  drawAll();
}
document.querySelectorAll('.tab-btn').forEach(b=>b.addEventListener('click',()=>showTab(b.dataset.tab)));
document.querySelectorAll('[data-goto]').forEach(b=>b.addEventListener('click',()=>showTab(b.dataset.goto)));
$('fab').addEventListener('click',()=>{ $('dock').classList.toggle('open'); if($('dock').classList.contains('open')) $('chatInput').focus(); });

// ------------------------------------------------------------ device I/O
function base(){
  const v=$('endpoint').value.trim();
  if(v) return (/^https?:/.test(v)?v:'http://'+v).replace(/\/$/,'');
  return location.protocol==='file:'?'http://192.168.4.1':location.origin;
}
function tfetch(path,ms=2500){
  const ctl=window.AbortController?new AbortController():null, t=ctl&&setTimeout(()=>ctl.abort(),ms);
  return fetch(base()+path,{cache:'no-store',signal:ctl&&ctl.signal}).finally(()=>t&&clearTimeout(t));
}
let cmdQueue=[];
async function sendCmd(c){
  try{ const r=await tfetch('/cmd?c='+encodeURIComponent(c),3000); const j=await r.json(); $('cmdState').textContent=(j.ok?'✓ Sent: ':'✗ Refused: ')+c; return j.ok; }
  catch(e){ $('cmdState').textContent='✗ Could not reach the device for: '+c; return false; }
}
document.addEventListener('click',async e=>{
  const b=e.target.closest('[data-cmd]'); if(!b) return;
  if(b.dataset.confirm&&!confirm(b.dataset.confirm)) return;
  await sendCmd(b.dataset.cmd);
});
$('pageSel').addEventListener('change',e=>sendCmd('page '+e.target.value));
$('scenSel').addEventListener('change',e=>sendCmd('scenario '+e.target.value));
$('labelSet').addEventListener('click',()=>sendCmd('label '+$('labelSel').value));

let inFlight=false, pollN=0, lastActive=-1;
async function poll(){
  if(inFlight) return; inFlight=true;
  try{
    if(!INFO||pollN%30===0){ try{ const ri=await tfetch('/info'); if(ri.ok){ INFO=await ri.json(); buildClassUI(); } }catch(_){} }
    const r=await tfetch('/api'); if(!r.ok) throw new Error('HTTP '+r.status);
    const d=await r.json(); onData(d);
    if(pollN%3===0||Number(d.alerts_active)!==lastActive){ lastActive=Number(d.alerts_active);
      try{ const ra=await tfetch('/alerts'); if(ra.ok) onAlerts(await ra.json()); }catch(_){} }
    setConn(true); pollN++;
  }catch(e){ setConn(false,e.name==='AbortError'?'timeout':e.message); }
  finally{ inFlight=false; setTimeout(poll,1000); }
}
function setConn(ok,msg){
  $('connDot').className='dot '+(ok?'on':'off');
  $('connTxt').textContent=ok?'LIVE':'OFFLINE'+(msg?' · '+msg:'');
}
$('connectBtn').addEventListener('click',()=>{ INFO=null; try{ localStorage.setItem('as-ep',$('endpoint').value.trim()); }catch(_){} poll(); });

// ------------------------------------------------------------ data handling
function onData(d){
  D=d;
  const uniq=d.uptime_s!==lastTs; lastTs=d.uptime_s;
  if(uniq){
    push('t',d.uptime_s); push('vib',d.mpu_online?Number(d.vibration_rms_g):NaN);
    push('air',d.temp_online?Number(d.temperature_c):NaN); push('motor',d.ds18_online?Number(d.motor_temp_c):NaN);
    push('bmpT',d.bmp_online?Number(d.bmp_temp_c):NaN); push('hum',d.temp_online?Number(d.humidity_pct):NaN);
    push('dewM',d.temp_online?Number(d.temperature_c)-Number(d.dew_point_c):NaN);
    push('sound',Number(d.sound_index)); push('soundDb',Number(d.sound_level_db)); push('soundBase',isNum(d.sound_level_base_db)?Number(d.sound_level_base_db):NaN);
    push('mDuty',isNum(d.motor_duty_pct)?Number(d.motor_duty_pct):NaN); push('mSet',d.motor_on?Number(d.motor_speed_pct):0);
    push('pos',Number(d.lift_position_m)); push('cur',Number(d.current_sim_a)); push('press',d.bmp_online?Number(d.pressure_hpa):NaN); push('alt',d.bmp_online?Number(d.altitude_rel_m):NaN);
    push('health',Number(d.health_score)); push('aiConf',Number(d.ai_confidence_pct)); push('aiCls',isNum(d.ai_class_id)?Number(d.ai_class_id):NaN);
    push('fusion',Number(d.confidence_pct)); push('rise',isNum(d.motor_rise_c)?Number(d.motor_rise_c):NaN);
    push('riseExp',d.phys_therm_ready?Number(d.motor_rise_expected_c):NaN); push('vres',d.phys_vib_ready?Number(d.phys_vib_resid_z):NaN);
    if(d.spectrum_db&&d.spectrum_db.length) push('spec',d.spectrum_db.map(Number));
    log.unshift({time:new Date().toLocaleTimeString(),vib:d.vibration_rms_g,air:d.temperature_c,motor:d.motor_temp_c,hum:d.humidity_pct,snd:d.sound_level_db,cur:d.current_sim_a,cur_real:d.current_online,prs:d.pressure_hpa,health:d.health_score,ai:d.ai_class,conf:d.ai_confidence_pct});
    if(log.length>600) log.pop();
  }
  renderText(d); renderMotor(d); renderMaint(); drawAll();
  // give the device the browser clock once, so its fault history gets real timestamps
  if(!d.time_synced&&!timeSent&&d.history_ok!==undefined){ timeSent=true; tfetch('/time?epoch='+Math.floor(Date.now()/1000)).catch(()=>{ timeSent=false; }); }
  if(curTab==='maint'&&Date.now()-histAt>10000) loadHistory();
}

// ------------------------------------------------------------ sound classifier
const SCATS=['NORMAL ELEVATOR','MECHANICAL','MUSIC','SPEECH','ENVIRONMENT','IMPACT','UNCERTAIN'];
const SCAT_COL=['#22c55e','#ef4444','#a78bfa','#38bdf8','#f59e0b','#94a3b8','#64748b'];
const SCAT_AS=['normal','possible fault (needs vibration/current)','ignored (not a fault)','ignored (not a fault)','ignored (not a fault)','ignored (not a fault)','ignored (low confidence)'];
function soundState(d){
  if(d.sound_cat===undefined) return {l:'none',t:'--'};
  if(d.sound_mech_confirmed) return {l:'bad',t:'MECHANICAL CONFIRMED'};
  if(d.sound_cat==='MECHANICAL') return {l:'watch',t:'MECHANICAL CANDIDATE'};
  if(['MUSIC','SPEECH','ENVIRONMENT','IMPACT'].includes(d.sound_cat)) return {l:'ok',t:'EXTERNAL SOUND · IGNORED'};
  if(d.sound_cat==='UNCERTAIN') return {l:'watch',t:'UNCERTAIN'};
  return {l:'ok',t:'NORMAL'};
}
function renderSoundCls(d){
  if(d.sound_cat===undefined) return;
  const st=soundState(d), ci=SCATS.indexOf(d.sound_cat);
  badge($('scStatus'),st.l,st.t);
  $('scCat').textContent=d.sound_cat; $('scCat').style.color=SCAT_COL[ci]||css('--text');
  $('scCatSub').textContent=d.sound_active?'raw this second: '+d.sound_raw_cat:'no significant sound activity';
  $('scMech').textContent=d.sound_mech_confirmed?'CONFIRMED':d.sound_cat==='MECHANICAL'?'candidate':'not detected';
  $('scMech').style.color=d.sound_mech_confirmed?css('--red'):d.sound_cat==='MECHANICAL'?css('--amber'):css('--green');
  $('scMechSub').textContent=`${d.sound_mech_votes}/6 recent windows mechanical`+(d.sound_mech_confirmed?' · alert only with vibration/current evidence':'');
  $('scConf').textContent=d.sound_cat_conf+' %'; $('scConfBar').style.width=d.sound_cat_conf+'%'; $('scConfBar').style.background=SCAT_COL[ci]||css('--brand2');
  $('scPeak').textContent=fmt(d.sound_peak_hz,0)+' Hz · tonality '+fmt(d.sound_tonal_db,1)+' dB';
  $('scInt').textContent=fmt(d.sound_level_db,1)+' dB · '+fz(d.sound_act_db)+' dB · index '+d.sound_index+'/100';
  const p=d.sound_cat_probs||[];
  $('scProbs').innerHTML=SCATS.slice(0,6).map((c,i)=>{ const v=Number(p[i])||0; return `<div class="prob"><b><span class="st" style="background:${SCAT_COL[i]};margin-right:6px"></span>${c}</b><div class="bar"><i style="width:${v}%;background:${SCAT_COL[i]}"></i></div><span>${v.toFixed(0)}%</span></div>`; }).join('');
  const s=d.sound_stats||{secs:[],events:[]};
  $('scStats').innerHTML=SCATS.map((c,i)=>`<tr><td><span class="st" style="background:${SCAT_COL[i]};margin-right:6px"></span>${c}</td><td style="text-align:right">${s.secs[i]??0}</td><td style="text-align:right">${s.events[i]??0}</td><td class="small muted">${SCAT_AS[i]}</td></tr>`).join('');
  $('scLegacy').textContent=(s.legacy_flagged_s??0)+' s';
  $('scSupp').textContent=(s.legacy_suppressed_s??0)+' s'+(s.legacy_flagged_s?' ('+Math.round(100*s.legacy_suppressed_s/s.legacy_flagged_s)+' %)':'');
  $('scMechStats').textContent=(s.mech_confirmed_s??0)+' s · '+(s.mech_corroborated_s??0)+' s · '+(s.mech_uncorroborated_s??0)+' s';
  $('scModel').textContent='Model: '+(d.sound_model||'--')+' · '+(d.sound_infer_us??'--')+' µs per second';
}

// ------------------------------------------------------------ motor control
// The slider sends while it moves, but never more than one request at a time
// (the ESP32 web server handles one client); the newest value always wins.
let mBusy=false, mPending=null, mUserAt=0, M=null;
function motorSupported(m){ return m&&m.motor_on!==undefined; }
function renderMotor(m){
  if(!motorSupported(m)){ $('mStatus').textContent='Not supported by this firmware'; return; }
  M=m;
  const on=!!m.motor_on, sp=Number(m.motor_speed_pct)||0, du=Number(m.motor_duty_pct)||0;
  badge($('mBadge'),on?'ok':'none',on?(m.motor_ramping?'RAMPING':'ON'):'OFF');
  $('mToggle').textContent=on?'Turn motor OFF':'Turn motor ON';
  $('mToggle').classList.toggle('danger',on);
  $('mStatus').textContent=on?(m.motor_ramping?'ON · ramping':'ON · steady'):'OFF';
  $('mStatus').style.color=on?css('--green'):css('--muted');
  $('mSpeed').textContent=sp+' %'+(on?'':' (applies when ON)');
  $('mDuty').textContent=du.toFixed(1)+' %'+(m.motor_ramping?' → '+fmt(m.motor_target_duty_pct,0)+' %':'')+' @ '+(Number(m.motor_pwm_hz)/1000)+' kHz';
  $('mDutyBar').style.width=du+'%'; $('mDutyBar').style.background=on?css('--green'):css('--faint');
  $('mDir').textContent=(m.motor_dir||'--')+' · '+(m.motor_run_s||0)+' s · '+(m.motor_starts||0);
  $('mFwd').classList.toggle('active',m.motor_dir==='FWD'); $('mRev').classList.toggle('active',m.motor_dir==='REV');
  $('mFwd').style.borderColor=m.motor_dir==='FWD'?css('--brand2'):''; $('mRev').style.borderColor=m.motor_dir==='REV'?css('--brand2'):'';
  const d=D||{};
  $('mCur').textContent=d.current_online?fmt(d.current_a,2)+' A (measured)':'N/A - current sensor not fitted';
  // do not fight the user while the slider is being moved
  if(Date.now()-mUserAt>1500&&document.activeElement!==$('mSlider')){ $('mSlider').value=sp; $('mSet').textContent=sp+' %'; }
  $('motorDot').style.display=on?'inline':'none';
  if(!m.motor_pwm_ok) $('mSync').textContent='⚠ PWM channel failed to start';
  else if(!mBusy&&!/synced|reach/.test($('mSync').textContent)) $('mSync').textContent='live (status polled every 1 s)';
}
async function motorSend(q){
  if(mBusy){ mPending=q; $('mSync').textContent='sending…'; return; }
  mBusy=true; $('mSync').textContent='sending…';
  try{ const r=await tfetch('/motor?'+q,2500); const m=await r.json(); renderMotor(m); $('mSync').textContent='✓ synced '+new Date().toLocaleTimeString(); }
  catch(e){ $('mSync').textContent='✗ device not reachable'; }
  finally{ mBusy=false; if(mPending){ const n=mPending; mPending=null; motorSend(n); } }
}
$('mSlider').addEventListener('input',e=>{ mUserAt=Date.now(); $('mSet').textContent=e.target.value+' %'; motorSend('speed='+e.target.value); });
$('mSlider').addEventListener('change',e=>{ mUserAt=Date.now(); motorSend('speed='+e.target.value); });
$('mToggle').addEventListener('click',()=>{ const on=!(M&&M.motor_on); mUserAt=Date.now();
  let sp=Number($('mSlider').value)||0; if(on&&sp===0){ sp=50; $('mSlider').value=50; $('mSet').textContent='50 %'; }
  motorSend(on?'on=1&speed='+sp:'on=0'); });
$('mStop').addEventListener('click',()=>motorSend('stop=1'));
$('mFwd').addEventListener('click',()=>motorSend('dir=fwd'));
$('mRev').addEventListener('click',()=>motorSend('dir=rev'));
// ------------------------------------------------------------ predictive maintenance tab
let HIST=[], histAt=0, timeSent=false, pmSeen=new Set(), pmFirst=true;
// Severity shown as Normal / Warning / Critical (WATCH = early warning)
function sevInfo(s){ return s==='CRITICAL'?{l:'bad',t:'CRITICAL',c:'crit'}:s==='WARNING'?{l:'watch',t:'WARNING',c:''}:s==='WATCH'?{l:'watch',t:'WARNING · early',c:''}:{l:'none',t:'NORMAL · info',c:'info'}; }
function absTime(up){
  if(!D) return 't+'+up+' s';
  if(D.time_synced&&D.epoch) return new Date((D.epoch-(D.uptime_s-up))*1000).toLocaleString();
  return 'boot +'+Math.floor(up/60)+'m'+String(up%60).padStart(2,'0')+'s';
}
function recTime(r){ return r.epoch>0?new Date(r.epoch*1000).toLocaleString():'boot #'+r.boot+' +'+Math.floor(r.up/60)+'m'+String(r.up%60).padStart(2,'0')+'s'; }
function pmRow(sensor,param,val,normal,state){
  const cls=state==='OK'?'ok':state==='WATCH'||state==='LEARNING'||state==='TEST'?'watch':state==='ALERT'||state==='OFFLINE'?'bad':'none';
  return `<tr class="${cls==='bad'?'abn':''}"><td>${sensor}</td><td>${param}</td><td style="text-align:right">${val}</td><td>${normal}</td><td><span class="badge ${LVL[cls]}">${state}</span></td></tr>`;
}
function renderMaint(){
  const d=D; if(!d) return;
  const L=(INFO&&INFO.limits)||{vib_watch_g:.2,vib_warn_g:.35,air_watch_c:45,motor_watch_c:55,motor_warn_c:70,current_rated_a:2,current_watch_x:.9,current_warn_x:1.1,humid_watch_pct:85};
  const test=!!d.test_mode, r=L.current_rated_a;
  // 1. live sensor table
  const rows=[];
  if(d.mpu_online){ const v=Number(d.vibration_rms_g), base=isNum(d.vib_base_g)?`${fmt(d.vib_base_g,3)} ± ${fmt(3*d.vib_base_sd,3)} g`:'learning';
    rows.push(pmRow('MPU6050','Vibration RMS',fmt(v,4)+' g',(test?'test-speed normal ':'')+base+` · limit ${L.vib_warn_g} g`, Number(d.vib_z)>3||(!test&&v>L.vib_watch_g)?'ALERT':isNum(d.vib_base_g)?'OK':'LEARNING'));
    rows.push(pmRow('MPU6050','Peak / RMS (crest)',fmt(d.vib_crest,2),'2.0 - 3.5',Number(d.vib_crest)>5?'WATCH':'OK')); }
  else rows.push(pmRow('MPU6050','Vibration','--','',d.fault_mpu==='OFFLINE'?'OFFLINE':'OFFLINE'));
  const sl=Number(d.trust_sound)>=50, sc=d.sound_cat||d.sound_class||'--', sbad=!!d.sound_mech_confirmed||d.sound_cat==='MECHANICAL';
  rows.push(pmRow('KY-038','Sound level (FFT)',fmt(d.sound_level_db,1)+' dB',isNum(d.sound_level_base_db)?`${fmt(d.sound_level_base_db,1)} dB ± 3σ`:'learning',!sl?'OFFLINE':sbad?(test?'TEST':'WATCH'):d.sound_fft_baseline_ready?'OK':'LEARNING'));
  rows.push(pmRow('KY-038','Sound category · dominant f',esc(sc)+' '+(d.sound_cat_conf??'')+'% · '+fmt(d.sound_peak_hz,0)+' Hz','no mechanical pattern',d.sound_mech_confirmed?'ALERT':sbad?'WATCH':'OK'));
  rows.push(d.ds18_online?pmRow('DS18B20','Motor temperature',fmt(d.motor_temp_c,1)+' °C',`< ${L.motor_watch_c} °C (warn ${L.motor_warn_c})`,d.motor_temp_c>L.motor_warn_c?'ALERT':d.motor_temp_c>L.motor_watch_c||d.therm_resid_c>6?'WATCH':'OK'):pmRow('DS18B20','Motor temperature','--','',d.ds18_seen?'OFFLINE':'NOT FITTED'));
  rows.push(d.temp_online?pmRow('DHT22','Air temp · humidity',fmt(d.temperature_c,1)+' °C · '+fmt(d.humidity_pct,0)+' %',`< ${L.air_watch_c} °C · < ${L.humid_watch_pct} %`,d.temperature_c>L.air_watch_c||d.humidity_pct>L.humid_watch_pct?'WATCH':'OK'):pmRow('DHT22','Air temp · humidity','--','','OFFLINE'));
  rows.push(d.current_online?pmRow('ACS712','Motor current',fmt(d.current_a,2)+' A',isNum(d.cur_base_a)?`${fmt(d.cur_base_a,2)} ± ${fmt(3*d.cur_base_sd,2)} A`:`< ${(L.current_watch_x*r).toFixed(2)} A`,d.current_a>L.current_warn_x*r?'ALERT':Number(d.current_z)>3?'WATCH':'OK'):pmRow('ACS712','Motor current','--','',d.current_fitted?'OFFLINE':'NOT FITTED'));
  const pv=H.press.filter(isNum), dp=pv.length>60?(pv[pv.length-1]-pv[pv.length-61]):NaN;
  rows.push(d.bmp_online?pmRow('BMP280','Pressure · change/min',fmt(d.pressure_hpa,1)+' hPa · '+(isNum(dp)?(dp>=0?'+':'')+dp.toFixed(2):'--'),'|Δ| < 0.3 hPa/min (no lift travel)',isNum(dp)&&Math.abs(dp)>0.3?'WATCH':'OK'):pmRow('BMP280','Pressure','--','',d.bmp_seen?'OFFLINE':'NOT FITTED'));
  rows.push(pmRow('L298N','Test motor',d.motor_on?d.motor_speed_pct+' % · duty '+fmt(d.motor_duty_pct,0)+' %':'OFF','commanded test excitation',d.motor_on?'TEST':'OK'));
  $('pmLive').innerHTML=rows.join('');
  const nOff=rows.filter(x=>x.includes('>OFFLINE<')).length, nAl=rows.filter(x=>x.includes('>ALERT<')).length;
  badge($('pmLiveBadge'),nAl?'bad':nOff?'watch':'ok',nAl?nAl+' ABNORMAL':nOff?nOff+' OFFLINE':'ALL OK');
  // 2. predictive status
  const st=d.health_status, cond=st==='CRITICAL'?'CRITICAL':st==='WARNING'?'WARNING':st==='WATCH'?'WARNING · early':st==='NORMAL'?'NORMAL':'LIMITED DATA';
  badge($('pmCondBadge'),st==='CRITICAL'?'bad':st==='WARNING'||st==='WATCH'?'watch':st==='NORMAL'?'ok':'none',cond);
  const aiState=d.ctx_settling?'SETTLING':!d.ctx_baseline_ready?'LEARNING':test?'TEST MODE':'ACTIVE';
  $('pmAiState').textContent=aiState; $('pmAiState').style.color=aiState==='ACTIVE'?css('--green'):css('--amber');
  $('pmAiSub').textContent=`${d.ai_inferences??'--'} inferences · ${d.ai_infer_us} µs each · on the ESP32`+(d.ctx_settling?` · ${d.ctx_settle_s} s to settle`:'');
  $('pmCond').textContent=cond; $('pmCond').style.color=lvlColor(st==='CRITICAL'||st==='WARNING'?'bad':st==='WATCH'?'watch':st==='NORMAL'?'ok':'none');
  $('pmCtx').textContent=(d.op_ctx_name||'--')+(test?' · test excitation is not reported as a fault':'');
  $('pmDiag').textContent=(d.ai_unknown?'UNCLASSIFIED ANOMALY':d.ai_class)+' · '+d.ai_confidence_pct+'%'+(d.ai_class!=='NORMAL'?(d.ai_corroborated?' · confirmed':' · unconfirmed'):'');
  $('pmLt').textContent=Number(d.lifetrace_ref_runs)>=20?fmt(d.degradation_pct,0)+' % · '+d.degradation_worst+(isNum(d.runs_to_limit)?' · ~'+fmt(d.runs_to_limit,0)+' runs to limit':''):d.current_online?'reference '+d.lifetrace_ref_runs+'/20 runs':'needs the current sensor';
  $('pmFc').innerHTML=(d.forecasts||[]).map(f=>{
    const dp=f.unit==='g'?4:2, has=f.n>0&&isNum(f.value);
    let pred='collecting data ('+f.n+'/90 s)', cls='none';
    if(f.n>=90){ if(f.valid&&isNum(f.eta_min)){ pred=f.eta_min<=0?'at/over limit':'limit in ~'+(f.eta_min<120?f.eta_min.toFixed(0)+' min':(f.eta_min/60).toFixed(1)+' h'); cls=f.eta_min<=30?'bad':'watch'; } else { pred='stable / no rising trend'; cls='ok'; } }
    return `<tr><td>${esc(f.name)}</td><td style="text-align:right">${has?fmt(f.value,dp)+' '+f.unit:'--'}</td><td style="text-align:right">${isNum(f.slope_per_min)&&f.n>=90?(f.slope_per_min>=0?'+':'')+Number(f.slope_per_min).toFixed(dp+1):'--'}</td><td style="text-align:right">${fmt(f.limit,dp)} ${f.unit}</td><td><span class="badge ${LVL[cls]}">${pred}</span>${f.valid?' <span class="small muted">R² '+fmt(f.r2,2)+'</span>':''}</td></tr>`;
  }).join('');
  // 3. active alerts
  const act=(ALERTS.alerts||[]).filter(x=>x.active).sort((x,y)=>({CRITICAL:3,WARNING:2,WATCH:1,INFO:0}[y.severity]-{CRITICAL:3,WARNING:2,WATCH:1,INFO:0}[x.severity])||(y.id-x.id));
  $('maintCnt').style.display=act.length?'inline':'none'; $('maintCnt').textContent=act.length;
  const top=act[0]; badge($('pmActBadge'),top?sevInfo(top.severity).l:'ok',top?act.length+' ACTIVE':'NONE');
  $('pmActive').innerHTML=act.length?act.map(a=>{ const s=sevInfo(a.severity);
    return `<div class="al-card ${s.c}"><div class="t"><span>${a.test?'🧪 ':''}#${a.id} ${esc(a.title)}</span><span class="badge ${LVL[s.l]}">${s.t}</span></div>
      <div class="small muted">Detected ${absTime(a.t_start_s)} · AI confidence <b>${a.confidence_pct}%</b>${a.xcheck?' · '+esc(a.xcheck):''}</div>
      ${a.ai?'<div class="small">AI: '+esc(a.ai)+'</div>':''}
      <table class="mt"><tbody>${(a.params||[]).map(p=>`<tr class="${p.abnormal?'abn':''}"><td>${p.abnormal?'▲ ':''}${esc(p.name)}</td><td>${esc(p.value)}</td><td class="muted">normal ${esc(p.normal)}</td></tr>`).join('')}</tbody></table>
      <p class="small" style="margin:6px 0 0"><b class="muted">Possible cause:</b> ${esc(a.cause)}<br><b class="muted">Recommended action:</b> ${esc(a.action)}</p></div>`; }).join(''):'<p class="muted small">No active alerts. The AI and the forecasts are monitoring every second.</p>';
  // 5. recommendations
  const recs=[];
  for(const a of act){ const pr=a.test?'TEST':a.severity==='CRITICAL'?'IMMEDIATE':a.severity==='WARNING'?'HIGH':a.severity==='WATCH'?'MEDIUM':'INFO';
    recs.push({p:pr,o:{IMMEDIATE:0,HIGH:1,MEDIUM:2,TEST:4,INFO:5}[pr],t:`${esc(a.title)} - ${esc(a.action)}`,s:`alert #${a.id}, ${a.confidence_pct}% confidence`}); }
  for(const f of (d.forecasts||[])) if(f.valid&&isNum(f.eta_min)&&f.eta_min<=240&&!act.some(a=>a.title.includes('PREDICTED')&&a.title.toUpperCase().includes(f.name.split(' ')[1]?.toUpperCase()||'#')))
    recs.push({p:'PLAN',o:3,t:`${esc(f.name)} is rising ${(+f.slope_per_min).toFixed(3)} ${f.unit}/min and is predicted to reach ${f.limit} ${f.unit} in ~${f.eta_min.toFixed(0)} min. Inspect before then.`,s:'trend forecast, R² '+fmt(f.r2,2)});
  const sens=[['MPU6050',d.trust_mpu,d.fault_mpu,true],['DHT22',d.trust_temp,d.fault_temp,true],['KY-038',d.trust_sound,d.fault_sound,true],['ACS712',d.trust_current,d.fault_current,d.current_fitted],['DS18B20',d.trust_ds18,d.fault_ds18,d.ds18_seen],['BMP280',d.trust_bmp,d.fault_bmp,d.bmp_seen]];
  for(const [n,t,f,seen] of sens) if(seen&&Number(t)<50) recs.push({p:'SENSOR',o:2,t:`Repair ${n}: ${esc(f)}. It is excluded from the AI until trusted again.`,s:'sensor self-diagnostics'});
  if(Number(d.lifetrace_ref_runs)>=20&&Number(d.degradation_pct)>=25) recs.push({p:'PLAN',o:3,t:`Gradual drift in ${esc(d.degradation_worst)} (${fmt(d.degradation_pct,0)} % of the alarm level). Schedule an inspection.`,s:'LifeTrace'});
  if(!recs.length) recs.push({p:'OK',o:9,t:'No maintenance required now. Continue routine inspections; the system keeps learning and forecasting.',s:d.op_ctx_name});
  const pcol={IMMEDIATE:'var(--red)',HIGH:'var(--amber)',MEDIUM:'var(--amber)',SENSOR:'var(--purple)',PLAN:'var(--cyan)',TEST:'var(--faint)',INFO:'var(--faint)',OK:'var(--green)'};
  $('pmRec').innerHTML=recs.sort((a,b)=>a.o-b.o).map(r=>`<div class="rec"><span class="p" style="color:${pcol[r.p]}">${r.p}</span>${r.t}<div class="small muted">${esc(r.s||'')}</div></div>`).join('');
  const sel=$('pmAlertSel'), cur=sel.value, opts=(ALERTS.alerts||[]).slice(0,10).map(a=>`<option value="${a.id}">#${a.id} ${esc(a.title)}</option>`).join('');
  if(sel.dataset.k!==opts){ sel.innerHTML='<option value="0">Not linked to an alert</option>'+opts; sel.dataset.k=opts; sel.value=cur; }
  $('pmHistInfo').textContent=(d.history_ok?d.history_records+' records':'storage unavailable')+' · clock '+(d.time_synced?'synced':'not synced');
  $('pmCsv').href=base()+'/history.csv';
}
async function loadHistory(){
  histAt=Date.now();
  try{ const r=await tfetch('/history?n=100&filter='+$('pmFilter').value,4000); if(!r.ok) return; HIST=await r.json(); }catch(_){ return; }
  const evc={RAISED:'b-watch',ESCALATED:'b-bad',RESOLVED:'b-ok',MAINT:'b-none'};
  $('pmHist').innerHTML=HIST.length?[...HIST].reverse().map(h=>{ const s=h.sev?sevInfo(h.sev):null;
    const what=h.ev==='MAINT'?'🔧 '+esc(h.note)+(h.by?' <span class="muted">('+esc(h.by)+')</span>':'')+(h.id?' <span class="muted">alert #'+h.id+'</span>':'')
      :(h.test?'🧪 ':'')+'#'+h.id+' '+esc(h.title)+(h.params?'<div class="small muted">'+esc(h.params)+'</div>':'')+(h.ev==='RESOLVED'?'<div class="small muted">active '+h.dur_s+' s</div>':'');
    return `<tr><td class="small">${recTime(h)}</td><td><span class="badge ${evc[h.ev]||'b-none'}">${h.ev}</span></td><td>${s?'<span class="badge '+LVL[s.l]+'">'+s.t+'</span>':''}</td><td>${what}</td><td style="text-align:right">${h.conf!=null?h.conf+'%':''}</td></tr>`; }).join(''):'<tr><td colspan="5" class="muted">No records yet.</td></tr>';
}
$('pmFilter').addEventListener('change',loadHistory);
$('pmHistRefresh').addEventListener('click',loadHistory);
$('pmLog').addEventListener('click',async()=>{
  const note=$('pmNote').value.trim(); if(!note){ $('pmLogState').textContent='Describe the work first.'; return; }
  try{ const r=await tfetch('/maint?note='+encodeURIComponent(note)+'&by='+encodeURIComponent($('pmBy').value.trim())+'&alert='+$('pmAlertSel').value,4000);
    const j=await r.json(); $('pmLogState').textContent=j.ok?'✓ saved':'✗ '+(j.error||'failed'); if(j.ok){ $('pmNote').value=''; loadHistory(); } }
  catch(_){ $('pmLogState').textContent='✗ device not reachable'; }
});
function beep(){ try{ const ac=new (window.AudioContext||window.webkitAudioContext)(), o=ac.createOscillator(), g=ac.createGain(); o.frequency.value=880; g.gain.value=.08; o.connect(g); g.connect(ac.destination); o.start(); o.stop(ac.currentTime+.25); }catch(_){} }
function toast(a){
  const s=sevInfo(a.severity), el=document.createElement('div');
  el.className='toast '+s.c;
  el.innerHTML=`<b>${a.test?'🧪 ':''}${esc(a.title)}</b><span class="badge ${LVL[s.l]}">${s.t}</span> <span class="small">AI ${a.confidence_pct}% · ${absTime(a.t_start_s)}</span><div class="small muted" style="margin-top:4px">${esc(a.action)}</div>`;
  el.addEventListener('click',()=>{ showTab('maint'); el.remove(); });
  $('toasts').prepend(el); setTimeout(()=>el.remove(),a.severity==='CRITICAL'?30000:12000);
  if(a.severity==='CRITICAL'||a.severity==='WARNING') beep();
}
function notifyAlerts(){
  const act=(ALERTS.alerts||[]).filter(x=>x.active);
  document.title=(act.length?'('+act.length+') ':'')+'AeroShaft Monitor';
  for(const a of act) if(!pmSeen.has(a.id)){ pmSeen.add(a.id); if(!pmFirst) toast(a); }
  pmFirst=false;
  if(curTab==='maint') loadHistory();
}
document.querySelectorAll('[data-mspeed]').forEach(b=>b.addEventListener('click',()=>{ mUserAt=Date.now(); $('mSlider').value=b.dataset.mspeed; $('mSet').textContent=b.dataset.mspeed+' %'; motorSend('speed='+b.dataset.mspeed); }));
function onAlerts(a){
  ALERTS=a||ALERTS; renderAlerts(); notifyAlerts(); renderMaint();
  const act=(ALERTS.alerts||[]).filter(x=>x.active);
  for(const al of act) if(!lastAlertIds.has(al.id)){ lastAlertIds.add(al.id);
    if(!firstAlerts&&$('autoAlert').checked) botSay(`🔔 New alert **#${al.id} [${al.severity}] ${al.title}** (confidence ${al.confidence_pct}%).\n**Action:** ${al.action}`,['Explain alert '+al.id,'What should I do?']); }
  firstAlerts=false;
}

// ------------------------------------------------------------ text rendering
function renderText(d){
  const L=(INFO&&INFO.limits)||{vib_watch_g:.2,vib_warn_g:.35,air_watch_c:45,air_warn_c:55,motor_watch_c:55,motor_warn_c:70,current_rated_a:2,current_watch_x:.9,current_warn_x:1.1,humid_watch_pct:85};
  $('upPill').textContent='UP '+Math.floor(d.uptime_s/3600)+'h '+String(Math.floor(d.uptime_s%3600/60)).padStart(2,'0')+'m';
  $('modePill').textContent=d.demo_injection_active?'DEMO SCENARIO':Number(d.sound_test)>0?'SOUND SELF-TEST':Number(d.current_test)>0?'CURRENT SELF-TEST':d.current_online?'ALL SENSORS LIVE':'PROTOTYPE · CURRENT SIMULATED';
  const ban=[]; if(d.demo_injection_active) ban.push(`Demo scenario ${d.demo_scenario} "${d.demo_scenario_name}" active: the health gauge and cross-check show a synthetic response; real alerts are suppressed.`);
  if(Number(d.sound_test)>0) ban.push('Acoustic self-test is injecting a synthetic sound into the microphone signal (Acoustics tab → Stop).');
  $('banner').style.display=ban.length?'block':'none'; $('banner').textContent=ban.join('  ·  ');
  // health
  const hs=clamp(Number(d.health_score)||0,0,100), st=d.health_status||'LIMITED DATA', hl=statusLvl(st);
  const arc=$('gArc'), len=arc.getTotalLength(); arc.style.strokeDasharray=len; arc.style.strokeDashoffset=len*(1-hs/100); arc.style.stroke=lvlColor(hl);
  $('gVal').textContent=Math.round(hs); badge($('hBadge'),hl,st); $('hStatus').textContent=st; $('hStatus').style.color=lvlColor(hl);
  $('hMsg').textContent=d.health_message||''; $('hLead').textContent=d.leading_risk||'--'; $('hConf').textContent=(d.confidence_pct??'--')+'%'; $('hXc').textContent=d.xc_verdict||'--';
  // AI
  const cls=d.ai_unknown?'UNCLASSIFIED ANOMALY':(d.ai_class||'--'), nrm=d.ai_class==='NORMAL', ext=d.ai_class==='EXTERNAL NOISE';
  const al=nrm?'ok':ext?'watch':d.ai_corroborated?'bad':'watch', atxt=nrm?'NORMAL':d.ai_corroborated?'CONFIRMED':'UNCONFIRMED';
  for(const [b,c,s,bar,ev] of [['oAiBadge','oAiClass','oAiSub','oAiBar','oEvi'],['aiBadge','aiClass','aiSub','aiBar','aiEvi']]){
    badge($(b),al,atxt); $(c).textContent=cls; $(c).style.color=lvlColor(al);
    $(s).textContent=`${d.ai_confidence_pct}% confidence · ${d.ai_votes}/8 votes · novelty ${fmt(d.ai_novelty,1)} · ${d.ai_infer_us} µs on the ESP32`;
    $(bar).style.width=(Number(d.ai_confidence_pct)||0)+'%'; $(bar).style.background=lvlColor(al);
    $(ev).innerHTML=['VIB','SND','CUR','THERM'].map(k=>`<span class="${String(d.ai_evidence||'').includes(k)?'on':''}">${k}</span>`).join('')+'<span style="border:0;font-weight:500">evidence by sensor type</span>';
  }
  $('oInsight').textContent=(d.insight_title?d.insight_title+': ':'')+(d.insight_text||'');
  $('aiModel').textContent='Model: '+(d.ai_model||'--');
  const cn=classNames(), p=d.ai_probs||[];
  $('probs').innerHTML=cn.map((c,i)=>{ const v=Number(p[i])||0; return `<div class="prob"><b><span class="st" style="background:${CLASS_COL[i]};margin-right:6px"></span>${esc(c)}</b><div class="bar"><i style="width:${v}%;background:${CLASS_COL[i]}"></i></div><span>${v.toFixed(0)}%</span></div>`; }).join('');
  // features
  const fn=featNames(), fv=d.ai_features||[], nm=INFO&&INFO.ai&&INFO.ai.normal_mean, ns=INFO&&INFO.ai&&INFO.ai.normal_std;
  $('featRows').innerHTML=fn.map((f,i)=>{
    const v=Number(fv[i]); let bar='';
    if(nm&&ns&&isNum(v)){ const m=nm[i], s=ns[i], lo=Math.min(m-4*s,v), hi=Math.max(m+4*s,v), span=hi-lo||1;
      const bl=(m-2*s-lo)/span*100, bw=4*s/span*100, mk=(v-lo)/span*100, out=Math.abs(v-m)>2*s;
      bar=`<div class="fbar"><div class="band" style="left:${bl}%;width:${bw}%"></div><div class="mk" style="left:calc(${mk}% - 1px);background:${out?css('--red'):css('--text')}"></div></div>`; }
    return `<tr><td>${esc(f)}</td><td style="text-align:right">${isNum(v)?v.toFixed(2):'--'}</td><td>${bar}</td></tr>`; }).join('');
  // KPIs
  const kp=(id,v,dp,lvl,note)=>{ $('k_'+id+'_v').textContent=isNum(v)?Number(v).toFixed(dp):'--'; $('k_'+id+'_st').style.background=lvlColor(lvl); $('k_'+id+'_n').textContent=note; };
  const vib=Number(d.vibration_rms_g);
  kp('vib',d.mpu_online?vib:NaN,3,!d.mpu_online?'bad':vib>L.vib_warn_g?'bad':vib>L.vib_watch_g||Number(d.vib_z)>3?'watch':'ok',d.mpu_online?'z '+fz(d.vib_z)+' · crest '+fmt(d.vib_crest,1):'MPU6050 offline');
  kp('air',d.temp_online?d.temperature_c:NaN,1,!d.temp_online?'bad':d.temperature_c>L.air_warn_c?'bad':d.temperature_c>L.air_watch_c?'watch':'ok',d.temp_online?fmt(d.temp_slope_c_per_min,2)+' °C/min':'DHT22 offline');
  kp('motor',d.ds18_online?d.motor_temp_c:NaN,1,!d.ds18_online?(d.ds18_seen?'bad':'none'):d.motor_temp_c>L.motor_warn_c?'bad':d.motor_temp_c>L.motor_watch_c||d.therm_resid_c>6?'watch':'ok',d.ds18_online?(isNum(d.motor_rise_c)?'rise '+fmt(d.motor_rise_c,1)+' °C':fmt(d.motor_temp_slope,2)+' °C/min'):(d.fault_ds18||'not fitted'));
  kp('hum',d.temp_online?d.humidity_pct:NaN,0,!d.temp_online?'bad':d.humidity_pct>L.humid_watch_pct?'watch':'ok',d.temp_online?'dew '+fmt(d.dew_point_c,1)+' °C':'DHT22 offline');
  const sc=d.sound_cat||d.sound_class||'--', sbad=d.sound_cat!==undefined?!!d.sound_mech_confirmed||d.sound_cat==='MECHANICAL':['GRINDING','SQUEAL/FRICTION','LOW HUM','RATTLE/KNOCK'].includes(sc);
  kp('snd',d.sound_level_db,1,Number(d.trust_sound)<50?'bad':sbad?'watch':'ok',sc);
  const ca=Number(d.current_sim_a), r=L.current_rated_a;
  kp('cur',ca,2,!d.current_online?'none':ca>L.current_warn_x*r?'bad':ca>L.current_watch_x*r||Number(d.current_z)>3?'watch':'ok',d.current_online?(d.motor_running?'running':'idle')+' · '+(ca/r*100).toFixed(0)+'% rated':'demo profile (no sensor)');
  kp('prs',d.bmp_online?d.pressure_hpa:NaN,1,d.bmp_online?'ok':d.bmp_seen?'bad':'none',d.bmp_online?'enclosure '+fmt(d.bmp_temp_c,1)+' °C':(d.fault_bmp||'not fitted'));
  // sensor cards
  const pins=(INFO&&INFO.pins)||{};
  const sc2=(id,ok,seen,val,det,trust,fault)=>{ badge($('s_'+id+'_b'),ok?(trust>=80?'ok':'watch'):seen?'bad':'none',ok?(trust>=80?'ONLINE':'DEGRADED'):seen?'FAULT':'NOT FITTED');
    $('s_'+id+'_v').textContent=val; $('s_'+id+'_d').textContent=det; $('s_'+id+'_tn').textContent=(seen?trust:'-')+' · '+fault;
    const t=Number(trust)||0; $('s_'+id+'_t').style.width=(seen?t:0)+'%'; $('s_'+id+'_t').style.background=t>=80?css('--green'):t>=50?css('--amber'):css('--red');
    $('tr_'+id).style.width=(seen?t:0)+'%'; $('tr_'+id).style.background=$('s_'+id+'_t').style.background; $('tr_'+id+'_n').textContent=seen?t:'-'; };
  SENS.forEach(s=>$('s_'+s.id+'_pin').textContent=pins[s.pin]||'');
  sc2('mpu',d.mpu_online,true,d.mpu_online?fmt(d.vibration_rms_g,4)+' g':'OFFLINE',d.mpu_online?`|a| ${fmt(d.gravity_g,3)} g · z ${fz(d.vib_z)} · crest ${fmt(d.vib_crest,1)}${d.phys_vib_ready?' · load resid '+fz(d.phys_vib_resid_z)+'σ':''}`:'Check SDA 8 / SCL 9',d.trust_mpu,d.fault_mpu);
  sc2('dht',d.temp_online,true,d.temp_online?`${fmt(d.temperature_c,1)} °C · ${fmt(d.humidity_pct,0)} %RH`:'OFFLINE',d.temp_online?`dew ${fmt(d.dew_point_c,1)} °C · slope ${fmt(d.temp_slope_c_per_min,2)} °C/min`:'Check GPIO5 + 10k pull-up',d.trust_temp,d.fault_temp);
  sc2('ds',d.ds18_online,d.ds18_seen??d.ds18_online,d.ds18_online?fmt(d.motor_temp_c,2)+' °C':'--',d.ds18_online?`slope ${fmt(d.motor_temp_slope,2)} °C/min${isNum(d.motor_rise_c)?' · rise '+fmt(d.motor_rise_c,1)+' °C':''}`:'GPIO17 + 4.7k pull-up',d.trust_ds18,d.fault_ds18);
  sc2('ky',Number(d.trust_sound)>=50,true,`${fmt(d.sound_level_db,1)} dB · ${sc}`,`index ${d.sound_index}/100 · bias ${fmt(d.sound_bias,0)} · ${fmt(d.sound_impulses_rejected,0)} taps rejected`,d.trust_sound,d.fault_sound);
  sc2('cur',d.current_online,d.current_fitted??d.current_online,d.current_online?fmt(d.current_a,3)+' A':'demo '+fmt(d.current_sim_a,2)+' A',d.current_online?`peak ${fmt(d.current_peak_a,2)} A · ripple ${fmt(d.current_ripple_pct,0)}% · z ${fz(d.current_z)} · ${d.motor_running?'RUNNING':'IDLE'}${isNum(d.current_start_a)?' · last start '+fmt(d.current_start_a,2)+' A → run '+(isNum(d.current_run_a)?fmt(d.current_run_a,2)+' A':'--'):''} · zero ${fmt(d.current_zero_mv,0)} mV, ${fmt(d.current_sens_mv_a,1)} mV/A${Number(d.current_test)>0?' · SELF-TEST':''}`:`GPIO1 ${fmt(d.current_pin_mv,0)} mV · ${d.current_hint||'divider + 100k pull-down'}`,d.trust_current,d.fault_current);
  sc2('bmp',d.bmp_online,d.bmp_seen??d.bmp_online,d.bmp_online?fmt(d.pressure_hpa,2)+' hPa':'--',d.bmp_online?`${fmt(d.bmp_temp_c,1)} °C · height ${fmt(d.altitude_rel_m,2)} m · vote ${d.temp_vote}`:'I2C 0x76 / 0x77',d.trust_bmp,d.fault_bmp);
  const xl=d.xc_verdict==='CONSISTENT'?'ok':d.xc_verdict==='CORROBORATED ANOMALY'?'bad':(d.xc_verdict==='STARTING'||d.xc_verdict==='LOW COVERAGE')?'none':'watch';
  badge($('xcBadge'),xl,xl==='ok'?'TRUSTED':xl==='none'?'LIMITED':'REVIEW'); $('xcVerdict').textContent=d.xc_verdict; $('xcVerdict').style.color=lvlColor(xl);
  $('xcDetail').textContent=d.xc_detail||''; $('xcVote').textContent=d.temp_vote||'-'; $('xcConf').textContent=d.confidence_pct+'%';
  // acoustic
  const sl=sbad?'bad':sc==='AMBIENT NOISE'||sc==='SENSOR FAULT'?'watch':sc==='LEARNING'?'none':'ok';
  badge($('aClass'),sl,sc); $('oSndClass').textContent=sc; $('aCls2').textContent=sc;
  $('aLvl').textContent=fmt(d.sound_level_db,1)+' dB · '+(isNum(d.sound_level_base_db)?fmt(d.sound_level_base_db,1)+' dB':'learning '+(d.sound_baseline_n||0)+'/60 s');
  $('aTone').textContent=fmt(d.sound_peak_hz,0)+' Hz · '+fmt(d.sound_tonal_db,1)+' dB'; $('aFlat').textContent=fmt(d.sound_flatness,2)+' · crest '+fmt(d.sound_crest,1);
  $('aPers').textContent=(d.sound_persist??'--')+'/5 s'; $('aImp').textContent=(d.sound_impulses_rejected??'--')+' · '+fmt(d.sound_impulse_rate,1)+' /s';
  $('aAdc').textContent=(d.adc_dma?'DMA 8 kHz':'polled')+' · ovf '+(d.adc_overflows??0)+' · rst '+(d.adc_restarts??0);
  const bz=d.sound_band_z||[]; for(let i=0;i<5;i++){ const z=Number(bz[i])||0; $('zv'+i).textContent=fz(z); $('zc'+i).style.height=clamp(Math.abs(z)/8*100,2,100)+'%';
    $('zc'+i).style.background=z>3?css('--red'):z>1.5?css('--amber'):i>=3?css('--purple'):css('--cyan'); }
  $('aTestState').textContent='Self-test: '+(Number(d.sound_test)?(d.sound_test_name||d.sound_test):'off')+'.';
  renderSoundCls(d);
  // physics
  badge($('pThBadge'),d.phys_therm_ready?(Number(d.therm_resid_c)>6?'watch':'ok'):'none',d.phys_therm_ready?'resid '+fz(d.therm_resid_c)+' °C':'LEARNING');
  badge($('pVbBadge'),d.phys_vib_ready?(Number(d.phys_vib_resid_z)>3?'watch':'ok'):'none',d.phys_vib_ready?fz(d.phys_vib_resid_z)+' σ':'LEARNING');
  $('pMt').textContent=d.ds18_online?fmt(d.motor_temp_c,1)+' °C':'not fitted';
  $('pRise').textContent=isNum(d.motor_rise_c)?`${fmt(d.motor_rise_c,1)} · ${d.phys_therm_ready?fmt(d.motor_rise_expected_c,1):'--'} · ${d.phys_therm_ready?fz(d.therm_resid_c):'--'} °C`:'needs DS18B20 + ambient';
  $('pVr').textContent=d.phys_vib_ready?fz(d.phys_vib_resid_z)+' σ':'learning (needs current sensor)';
  $('pRun').textContent=d.current_online?(d.motor_running?'RUNNING':'IDLE')+' · '+d.motor_runs+' runs':'needs current sensor';
  $('pLoad').textContent=d.current_online?fmt(d.current_a,2)+' / '+fmt(d.current_rated_a,1)+' A':'--';
  const deg=Number(d.degradation_pct)||0, ready=Number(d.lifetrace_ref_runs)>=20;
  $('ltDeg').textContent=ready?deg.toFixed(0)+' %':d.current_online?'learning':'needs current sensor';
  $('ltBar').style.width=(ready?deg:0)+'%'; $('ltBar').style.background=deg>=75?css('--red'):deg>=50?css('--amber'):css('--green');
  $('ltRuns').textContent=(d.lifetrace_runs??0)+' · '+(d.lifetrace_ref_runs??0)+'/20'; $('ltWorst').textContent=d.degradation_worst||'-'; $('ltRtl').textContent=isNum(d.runs_to_limit)?fmt(d.runs_to_limit,0):'no rising trend';
  // lift
  $('lState').textContent=d.lift_state||'--'; $('lFloor').textContent='Floor '+(d.floor===0?'G':d.floor);
  $('lPos').textContent=fmt(d.lift_position_m,1)+' m'; $('lPhase').textContent=fmt(d.lift_phase_pct,0)+' %'; $('lBar').style.width=(Number(d.lift_phase_pct)||0)+'%';
  $('lLoad').textContent=fmt(d.current_sim_a,2)+' A'+(d.current_online?'':' (demo)'); $('lBaro').textContent=d.bmp_online?fmt(d.altitude_rel_m,2)+' m · '+fmt(d.vertical_speed_ms,2)+' m/s':'BMP280 not fitted';
  $('cabin').style.bottom=(clamp((Number(d.lift_position_m)||0)/15,0,1)*256)+'px';
  const idle=String(d.lift_state||'').startsWith('IDLE'); $('doorL').style.margin=idle?'6px 14px 6px 2px':'6px 1px'; $('doorR').style.margin=idle?'6px 2px 6px 14px':'6px 1px';
  // device
  $('dFw').textContent=(d.firmware||'--')+' · '+(d.ip||'--'); $('dUp').textContent=$('upPill').textContent.replace('UP ','')+' · '+(d.heap_kb??'--')+' KB';
  $('dBle').textContent=(d.ble_name||'--')+' · '+(d.ble_connected?'linked':'advertising'); $('dTouch').textContent=(d.touch_ok?'OK':'STUCK')+' · page '+(Number(d.tft_page)+1)+'/'+d.tft_page_count;
  $('dAdc').textContent=$('aAdc').textContent; $('dErr').textContent=(d.error_count??0)+(d.last_error?' · '+d.last_error:'');
  $('labelState').textContent=Number(d.ai_label)>=0?'Recording label '+d.ai_label+' ('+classNames()[d.ai_label]+')':'No label set (features are unlabelled).';
  if(document.activeElement!==$('pageSel')) $('pageSel').value=String(Number(d.tft_page)+1);
  if(document.activeElement!==$('scenSel')) $('scenSel').value=String(d.demo_scenario||0);
  $('dlCsv').href=base()+'/csv'; $('dlFeat').href=base()+'/features.csv'; $('dlAlerts').href=base()+'/alerts';
  // log
  $('logN').textContent=log.length+' rows';
  $('logRows').innerHTML=log.slice(0,60).map(r=>`<tr><td>${r.time}</td><td>${fmt(r.vib,4)}</td><td>${fmt(r.air,1)}</td><td>${fmt(r.motor,1)}</td><td>${fmt(r.hum,0)}</td><td>${fmt(r.snd,1)}</td><td>${fmt(r.cur,2)}${r.cur_real?'':'*'}</td><td>${fmt(r.prs,1)}</td><td>${fmt(r.health,0)}</td><td>${esc(r.ai)}</td><td>${r.conf}%</td></tr>`).join('');
}
function renderAlerts(){
  const list=ALERTS.alerts||[], order={CRITICAL:3,WARNING:2,WATCH:1,INFO:0};
  const act=list.filter(x=>x.active).sort((x,y)=>(order[y.severity]-order[x.severity])||(y.id-x.id)), al=act[0];
  $('alertCnt').style.display=act.length?'inline':'none'; $('alertCnt').textContent=act.length;
  $('alTotal').textContent=(ALERTS.total||0)+' total · '+act.length+' active';
  const lv=s=>s==='CRITICAL'||s==='WARNING'?'bad':s==='WATCH'?'watch':'none';
  if(!al){ badge($('alBadge'),'ok','NONE'); badge($('oAlBadge'),'ok','NONE');
    $('alTitle').textContent=$('oAlTitle').textContent='No active alerts'; $('alTitle').style.color=$('oAlTitle').style.color=css('--green');
    $('alAi').textContent=list.length?'Last: #'+list[0].id+' '+list[0].title+' (resolved)':''; $('alParams').innerHTML=''; $('alCause').textContent=$('alAction').textContent='--';
    $('oAlParams').innerHTML=''; $('oAlAction').textContent='The device raises an alert only when a condition persists and is confirmed by the cross-check.'; }
  else { badge($('alBadge'),lv(al.severity),al.severity); badge($('oAlBadge'),lv(al.severity),al.severity);
    $('alTitle').textContent=$('oAlTitle').textContent='#'+al.id+' · '+al.title; $('alTitle').style.color=$('oAlTitle').style.color=lvlColor(lv(al.severity));
    $('alAi').textContent=(al.ai?'AI: '+al.ai+' · ':'')+'confidence '+al.confidence_pct+'%'+(al.xcheck?' · '+al.xcheck:'');
    $('alParams').innerHTML=(al.params||[]).map(p=>`<tr class="${p.abnormal?'abn':''}"><td>${p.abnormal?'▲ ':''}${esc(p.name)}</td><td>${esc(p.value)}</td><td>${esc(p.normal)}</td></tr>`).join('');
    $('alCause').textContent=al.cause; $('alAction').textContent=al.action;
    $('oAlParams').innerHTML=(al.params||[]).filter(p=>p.abnormal).slice(0,3).map(p=>`<div style="color:var(--red)">▲ ${esc(p.name)} ${esc(p.value)} <span class="muted">(normal ${esc(p.normal)})</span></div>`).join('');
    $('oAlAction').textContent='Action: '+al.action; }
  $('alHist').innerHTML=list.length?list.map(a=>`<div class="alert-item" data-aid="${a.id}"><div class="t"><span>${a.active?'🔴':'⚪'} #${a.id} ${esc(a.title)}</span><span class="badge ${LVL[lv(a.severity)]}">${a.severity}</span></div>
    <div class="small muted">t+${a.t_start_s}s → ${a.active?'active':'resolved t+'+a.t_last_s+'s'} · ${a.confidence_pct}% confidence</div>
    <div class="body">${a.ai?'<div>AI: '+esc(a.ai)+'</div>':''}${a.xcheck?'<div class="muted">'+esc(a.xcheck)+'</div>':''}
    <table class="mt"><tbody>${(a.params||[]).map(p=>`<tr class="${p.abnormal?'abn':''}"><td>${esc(p.name)}</td><td>${esc(p.value)}</td><td>${esc(p.normal)}</td></tr>`).join('')}</tbody></table>
    <p><b class="muted">Cause:</b> ${esc(a.cause)}<br><b class="muted">Action:</b> ${esc(a.action)}</p></div></div>`).join(''):'<p class="muted small">No alerts since boot.</p>';
}
$('alHist').addEventListener('click',e=>{ const it=e.target.closest('.alert-item'); if(it) it.classList.toggle('open'); });

// ------------------------------------------------------------ charts
function drawAll(){
  const L=(INFO&&INFO.limits)||{vib_watch_g:.2,vib_warn_g:.35,motor_watch_c:55,motor_warn_c:70,current_rated_a:2,current_warn_x:1.1,current_watch_x:.9};
  KPI.forEach(k=>{ const cv=$('k_'+k.id+'_c'); if(curTab==='overview'&&cv) spark(cv,H[k.hist].slice(-120),k.col); });
  if(curTab==='overview'){
    lineChart($('cHealth'),[{data:H.health,color:css('--green'),label:'Health',dp:0,fill:true},{data:H.aiConf,color:css('--brand2'),label:'AI conf',unit:'%',dp:0},{data:H.fusion,color:css('--amber'),label:'Fusion',unit:'%',dp:0,dash:[4,3]}],{min:0,max:100});
    specChart($('cSpecMini'),D&&D.spectrum_db,D&&D.sound_band_z,D&&D.sound_fft_baseline_ready);
  }
  if(curTab==='sensors'){
    const vm=[...H.vib].filter(isNum); const vmax=vm.length?Math.max(...vm):0;
    lineChart($('cVib'),[{data:H.vib,color:'#38bdf8',label:'RMS',unit:'g',dp:4,fill:true}],{min:0,lines:vmax>L.vib_watch_g*0.5?[{v:L.vib_watch_g,color:css('--amber'),label:'watch'},{v:L.vib_warn_g,color:css('--red'),label:'warning'}]:[]});
    lineChart($('cTemp'),[{data:H.air,color:'#f59e0b',label:'Air',unit:'°C',dp:1},{data:H.motor,color:'#ef4444',label:'Motor',unit:'°C',dp:1},{data:H.bmpT,color:'#a78bfa',label:'Enclosure',unit:'°C',dp:1}],{empty:'No temperature sensor online'});
    const r=L.current_rated_a; lineChart($('cCur'),[{data:H.cur,color:'#fbbf24',label:D&&D.current_online?'Current':'Demo',unit:'A',dp:2,fill:true}],{min:0,lines:[{v:L.current_watch_x*r,color:css('--amber'),label:'watch'},{v:L.current_warn_x*r,color:css('--red'),label:'warning'}]});
    lineChart($('cSnd'),[{data:H.soundDb,color:'#a78bfa',label:'Level',unit:'dB',dp:1,fill:true},{data:H.soundBase,color:css('--muted'),label:'Normal',unit:'dB',dp:1,dash:[5,4]}]);
    lineChart($('cHum'),[{data:H.hum,color:'#22d3ee',label:'RH',unit:'%',dp:0},{data:H.dewM,color:'#34d399',label:'Dew margin',unit:'°C',dp:1}],{empty:'DHT22 offline'});
    lineChart($('cPress'),[{data:H.press,color:'#34d399',label:'Pressure',unit:'hPa',dp:2}],{empty:'BMP280 not fitted'});
  }
  if(curTab==='acoustic'){ specChart($('cSpec'),D&&D.spectrum_db,D&&D.sound_band_z,D&&D.sound_fft_baseline_ready); specgram($('cSpecgram')); }
  if(curTab==='ai') timeline($('cTimeline'));
  if(curTab==='motor'){
    lineChart($('cMotor'),[{data:H.mDuty,color:css('--green'),label:'PWM duty',unit:'%',dp:0,fill:true},{data:H.mSet,color:css('--brand2'),label:'Speed set',unit:'%',dp:0,dash:[5,4]}],{min:0,max:100});
    lineChart($('cMotorVib'),[{data:H.vib,color:'#38bdf8',label:'Vibration RMS',unit:'g',dp:4,fill:true}],{min:0,empty:'MPU6050 offline'});
  }
  if(curTab==='lift') lineChart($('cLift'),[{data:H.pos,color:css('--cyan'),label:'Position',unit:'m',dp:1},{data:H.cur,color:'#fbbf24',label:'Load',unit:'A',dp:2,dash:[4,3]}],{min:0});
  if(curTab==='physics'){
    lineChart($('cTherm'),[{data:H.rise,color:'#ef4444',label:'Rise',unit:'°C',dp:1},{data:H.riseExp,color:css('--muted'),label:'Expected (I²)',unit:'°C',dp:1,dash:[5,4]}],{empty:'Needs DS18B20 + ambient + current sensor'});
    lineChart($('cVres'),[{data:H.vres,color:'#38bdf8',label:'Residual',unit:'σ',dp:1,fill:true}],{lines:[{v:3,color:css('--amber'),label:'+3σ'}],empty:'Load model learning (needs current sensor)'});
  }
}
window.addEventListener('resize',drawAll);

// ------------------------------------------------------------ CSV export
$('dlBrowser').addEventListener('click',()=>{
  const head='time,vibration_g,air_c,motor_c,humidity_pct,sound_db,current_a,current_measured,pressure_hpa,health,ai_class,ai_conf_pct\n';
  const rows=[...log].reverse().map(r=>[r.time,r.vib,r.air,r.motor,r.hum,r.snd,r.cur,r.cur_real?1:0,r.prs,r.health,'"'+r.ai+'"',r.conf].map(v=>v??'').join(','));
  const a=document.createElement('a'); a.href=URL.createObjectURL(new Blob([head+rows.join('\n')],{type:'text/csv'})); a.download='aeroshaft_browser_log.csv'; a.click();
});

// ------------------------------------------------------------ assistant UI
$('dock').appendChild($('chat'));
const chatCtx={mem:{}};
function md(t){ return esc(t).replace(/\*\*(.+?)\*\*/g,'<b>$1</b>').replace(/`([^`]+)`/g,'<code>$1</code>').replace(/(^|\s)\*(\S[^*]*?)\*(?=\s|$)/g,'$1<i>$2</i>'); }
function addMsg(who,text){
  const el=document.createElement('div'); el.className='msg '+who;
  el.innerHTML=md(text)+`<span class="meta">${who==='me'?'You':'Assistant'} · ${new Date().toLocaleTimeString([], {hour:'2-digit',minute:'2-digit'})}</span>`;
  $('chatLog').appendChild(el); $('chatLog').scrollTop=$('chatLog').scrollHeight;
  if(who==='bot'&&$('ttsOn').checked&&window.speechSynthesis){ try{ speechSynthesis.cancel(); speechSynthesis.speak(new SpeechSynthesisUtterance(text.replace(/[*`🟢🟡🔴⚪🤖🔎🚨✅⚠🌡🛗▲•➡🔔]/gu,''))); }catch(_){} }
}
function setChips(ch){ $('chatChips').innerHTML=(ch||[]).map(c=>`<button class="chip">${esc(c)}</button>`).join(''); }
function botSay(text,chips){ addMsg('bot',text); if(chips) setChips(chips); }
async function ask(q){
  q=String(q||'').trim(); if(!q) return;
  addMsg('me',q); $('chatInput').value=''; $('typing').style.display='block';
  await new Promise(r=>setTimeout(r,250));
  let res;
  if(D&&!HIST.length&&/history|log/i.test(q)){ try{ await loadHistory(); }catch(_){} }
  try{ res=window.AeroChat.answer(q,Object.assign(chatCtx,{d:D,alerts:ALERTS,info:INFO,hist:H,history:HIST})); }
  catch(e){ res={text:'Sorry, something went wrong while answering ('+e.message+').',chips:['Status report']}; }
  $('typing').style.display='none';
  addMsg('bot',res.text); setChips(res.chips);
  const cmds=res.cmds||(res.cmd?[res.cmd]:[]);
  for(const c of cmds){ const ok=await sendCmd(c); if(!ok){ addMsg('bot','⚠ I could not reach the device to run "'+c+'". Check the connection and try again.'); break; } }
  if(cmds.length) setTimeout(poll,400);
}
$('chatSend').addEventListener('click',()=>ask($('chatInput').value));
$('chatInput').addEventListener('keydown',e=>{ if(e.key==='Enter') ask($('chatInput').value); });
$('chatChips').addEventListener('click',e=>{ const c=e.target.closest('.chip'); if(c) ask(c.textContent); });
$('topicChips').innerHTML=['Full report','All sensors','AI diagnosis','Show alerts','What should I do?','Trends','Normal ranges','Sensor health','Motor temperature','Is the sound normal?','Explain FFT','Explain tap rejection','How does the AI work?','How do I train the model?','Run sound test grinding','Wiring','Motor status','Start motor at 50%','Stop motor','Forecasts','Fault history','Maintenance recommendations','Operating mode'].map(c=>`<button class="chip">${c}</button>`).join('');
$('topicChips').addEventListener('click',e=>{ const c=e.target.closest('.chip'); if(c) ask(c.textContent); });
$('chatClear').addEventListener('click',()=>{ $('chatLog').innerHTML=''; chatCtx.mem={}; greet(); });
function greet(){ botSay("Hello! I'm the AeroShaft assistant. I run offline in your browser on the ESP32's live data: ask about the lift's health, any sensor, the AI diagnosis, alerts, trends, limits or wiring - or tell me to run a sound test.",['Full report','AI diagnosis','What can you do?']); }
greet();

// ------------------------------------------------------------ theme + start
(()=>{ const root=document.documentElement; let t=''; try{ t=localStorage.getItem('as-theme')||''; }catch(_){}
  const apply=v=>{ if(v) root.dataset.theme=v; else delete root.dataset.theme; $('themeBtn').textContent=v==='light'?'☾':v==='dark'?'☀':'◑'; drawAll(); };
  apply(t); $('themeBtn').addEventListener('click',()=>{ t=t===''?'light':t==='light'?'dark':''; try{ localStorage.setItem('as-theme',t); }catch(_){} apply(t); }); })();
function startTab(){
  const h=(location.hash.match(/tab=(\w+)/)||[])[1];          // deep link: #tab=acoustic
  if(h&&$('tab-'+h)) return h;
  try{ const tb=localStorage.getItem('as-tab'); if(tb&&$('tab-'+tb)) return tb; }catch(_){}
  return 'overview';
}
try{ const ep=localStorage.getItem('as-ep'); if(ep) $('endpoint').value=ep; }catch(_){}
showTab(startTab());
window.addEventListener('hashchange',()=>showTab(startTab()));
// #ask=question1|question2 : asks once live data has arrived (shareable demo links)
(()=>{ const m=location.hash.match(/ask=([^&]+)/); if(!m) return;
  const qs=decodeURIComponent(m[1]).split('|'); let i=0;
  const step=()=>{ if(!D) return setTimeout(step,500); if(i<qs.length){ ask(qs[i++]); setTimeout(step,900); } };
  setTimeout(step,1500); })();
poll();
</script>
</body>
</html>
)AEROWEB";
