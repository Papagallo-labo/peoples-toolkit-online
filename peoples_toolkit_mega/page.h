// Web page for People's Toolkit Mega v6 (kept in its own file so the Arduino IDE does not scan it)
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>People's Toolkit Mega</title>
<link rel="manifest" href="/manifest.json"><link rel="icon" href="/icon.svg"><link rel="apple-touch-icon" href="/icon.svg">
<meta name="theme-color" content="#2a0845"><script>try{if((localStorage.getItem("ptk_theme")||"sw")==="sw")document.documentElement.classList.add("sw")}catch(e){document.documentElement.classList.add("sw")}</script><meta name="apple-mobile-web-app-capable" content="yes"><meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-title" content="Toolkit">
<style>
:root{--bg:#0e1116;--card:#171c24;--line:#2a323e;--txt:#e8edf3;--mut:#8b96a5;--acc:#3ddc97;--bad:#ff5c5c;--tx:#e8edf3;--mu:#8b96a5;--ac:#39d0ff;--ok:#3fb950;--wa:#e3b341;--er:#f85149;--tq:#ff7ad9;--pw:#ffd166;--fr:#a78bfa;--g1:#2ee59d;--g2:#f5c542;--g3:#e5484d}
*{box-sizing:border-box}
body{margin:0 auto;max-width:760px;padding:12px;background:var(--bg);color:var(--txt);font:15px/1.4 system-ui,-apple-system,Segoe UI,sans-serif}
header{display:flex;justify-content:space-between;align-items:center;gap:8px;margin-bottom:10px}
h1{font-size:16px;margin:0;line-height:1.2}
#viewGar h3{margin:0 0 8px;font-size:15px}#viewGar .row{display:flex;gap:6px;flex-wrap:wrap;align-items:center;margin:6px 0}
#viewGar input,#viewGar select{min-width:0}#viewGar .row>*{flex:1 1 110px}
#viewGar table{width:100%;border-collapse:collapse;font-size:13px}#viewGar td,#viewGar th{padding:5px 4px;border-bottom:1px solid var(--line);text-align:right}
#viewGar td:first-child,#viewGar th:first-child{text-align:left}#viewGar th{color:var(--mut);font-weight:500;cursor:pointer}
#viewGar .verdict{font-size:22px;font-weight:700;text-align:center;margin:6px 0}
#viewGar canvas{width:100%;height:180px;display:block;background:var(--bg);border:1px solid var(--line);border-radius:10px}
#viewGar .out{font-size:14px;margin-top:6px}#viewGar .out b{font-size:18px}
#viewGar small{color:var(--mut)}
/* ===== Autopilot */
#modes button{flex:1;padding:8px 4px;font-size:13px}
#viewAuto h3{margin:0 0 8px;font-size:15px}#viewAuto .btns{flex-wrap:wrap;margin-top:8px}#viewAuto .btns button{flex:1 1 90px}
#viewAuto .r2{display:grid;grid-template-columns:repeat(auto-fit,minmax(98px,1fr));gap:8px;margin:6px 0}#viewAuto .r2 select,#viewAuto .r2 input{width:100%;min-width:0}
#viewAuto .note,#aSub,#viewAuto li{color:var(--mut);font-size:13px}#viewAuto li{margin:6px 0}#viewAuto ul{padding-left:18px}
.hero2{text-align:center}.hero2 label{text-align:left}.amsg{font-size:21px;font-weight:700;line-height:1.25;margin:12px 0 4px;text-wrap:balance}
.lcd{display:grid;grid-template-columns:repeat(4,1fr);gap:1px;background:#0a2a5e;border:2px solid #0a2a5e;border-radius:10px;overflow:hidden;margin:12px 0 8px}
.lcd div{background:#cfe6ff;color:#06204a;padding:8px 2px}.lcd i{display:block;font:600 10px/1.2 system-ui;letter-spacing:.04em}.lcd b{font:700 21px/1.3 ui-monospace,Menlo,Consolas,monospace;white-space:nowrap}
.lcd.dim{opacity:.4}.lcd.go{animation:lcdp 1.4s infinite}@keyframes lcdp{50%{box-shadow:0 0 0 5px var(--ac)}}@media(prefers-reduced-motion:reduce){.lcd.go{animation:none}}
.bar{height:8px;border-radius:8px;background:var(--line);overflow:hidden}.bar i{display:block;height:100%;width:0;background:var(--ac);transition:width .5s}
.chips{display:flex;flex-wrap:wrap;gap:6px;margin-bottom:8px}.chips button{padding:6px 10px;font-size:13px}
#aSteps table,#viewAuto .t{width:100%;border-collapse:collapse;font-size:13px;margin:8px 0;font-variant-numeric:tabular-nums}#viewAuto td,#viewAuto th{padding:5px 3px;border-bottom:1px solid var(--line);text-align:left}#viewAuto th{color:var(--mut);font-weight:500}
#aSteps input,#aSteps select{padding:5px 3px;width:100%;min-width:44px;font-size:13px}#aSteps tr.now td{background:color-mix(in srgb,var(--ac) 18%,transparent)}
.tiles{display:grid;grid-template-columns:repeat(auto-fit,minmax(104px,1fr));gap:6px;margin:8px 0}.tiles div{background:var(--bg);border:1px solid var(--line);border-radius:10px;padding:8px}.tiles b{display:block;font-size:18px;font-variant-numeric:tabular-nums}.tiles i{font:12px system-ui;color:var(--mut)}
.say{border-left:3px solid var(--mut);padding:4px 0 4px 10px;margin:8px 0;font-size:14px}.say.ok{border-color:var(--ok)}.say.wa{border-color:var(--wa)}.say.er{border-color:var(--er)}
#aWarn .say{text-align:left}#viewAuto summary{cursor:pointer;font-weight:600;font-size:15px}#viewAuto canvas{background:var(--bg);border:1px solid var(--line);border-radius:10px}#ppC{height:auto!important}
/* ===== Synthwave theme */
html.sw{--bg:#120024;--card:rgba(38,8,70,.78);--line:#5a2a8c;--txt:#fbe9ff;--mut:#c4a3e8;--acc:#ff3cac;--bad:#ff2e63;--tx:#fbe9ff;--mu:#c4a3e8;--ac:#00f0ff;--ok:#00f5a0;--wa:#ffb84d;--er:#ff2e63;--tq:#ff71ce;--pw:#fffb96;--fr:#b967ff;--g1:#00f0ff;--g2:#ff71ce;--g3:#ff2e63}
html.sw body{background:linear-gradient(180deg,#0b0019 0%,#2a0845 45%,#5b0f63 75%,#7d1a6e 100%) fixed;min-height:100vh}
html.sw{background:#120024}
html.sw body::before{content:"";position:fixed;left:50%;bottom:26vh;width:52vmin;height:52vmin;transform:translateX(-50%);border-radius:50%;z-index:-2;
 background:repeating-linear-gradient(180deg,transparent 0 58%,#120024 58% 61%,transparent 61% 68%,#120024 68% 72%,transparent 72% 79%,#120024 79% 84%,transparent 84% 100%),linear-gradient(180deg,#fffb96 0%,#ff9e3d 40%,#ff3cac 75%,#b967ff 100%);opacity:.35;filter:blur(.3px)}
html.sw body::after{content:"";position:fixed;left:-50%;right:-50%;bottom:0;height:30vh;z-index:-1;transform:perspective(300px) rotateX(62deg);transform-origin:bottom;
 background:linear-gradient(transparent 0 0),repeating-linear-gradient(90deg,#ff3cac66 0 2px,transparent 2px 60px),repeating-linear-gradient(0deg,#ff3cac66 0 2px,transparent 2px 40px);
 -webkit-mask:linear-gradient(transparent,#000 40%);mask:linear-gradient(transparent,#000 40%)}
html.sw .card,html.sw .stat,html.sw .live{backdrop-filter:blur(6px);box-shadow:0 0 0 1px #ff3cac33,0 0 22px #b967ff22}
html.sw .big,html.sw #kRpm,html.sw .verdict{text-shadow:0 0 12px currentColor,0 0 28px #ff3cac88}
html.sw h1{background:linear-gradient(90deg,#00f0ff,#ff3cac,#fffb96);-webkit-background-clip:text;background-clip:text;color:transparent;text-shadow:none;letter-spacing:.5px}
html.sw #modes button.on,html.sw button.on,html.sw .seg .on{background:linear-gradient(90deg,#ff3cac,#b967ff)!important;color:#fff!important;box-shadow:0 0 14px #ff3cac99}
html.sw .gauge .nd polygon,html.sw .gauge circle{fill:#fffb96}html.sw .gauge{filter:drop-shadow(0 0 6px #00f0ff88)}
html.sw .logo circle:first-child{stroke:#ff3cac}
html.sw #kiosk{background:linear-gradient(180deg,#0b0019,#3a0a5a)!important}

.brand{display:flex;align-items:center;gap:8px}.brand small{font-size:11px;opacity:.7}
.logo{width:38px;height:38px;flex:none}
.gauge{display:block;width:100%;max-width:320px;margin:4px auto 0}
.gauge text{font-family:inherit;fill:currentColor}
.gauge .nd{transition:transform .15s linear}
header button{padding:6px 10px;white-space:nowrap}
.dot{display:inline-block;width:10px;height:10px;border-radius:50%;background:var(--bad);margin-right:8px}
.dot.ok{background:var(--acc)}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:12px;margin-bottom:10px}
.hero{text-align:center}
.big{font-size:76px;font-weight:700;line-height:1.05;font-variant-numeric:tabular-nums;color:var(--acc)}
.unit{font-size:22px;color:var(--mut);margin-left:8px;font-weight:500}
.tabs{display:flex;gap:6px;justify-content:center;margin-bottom:6px}
button,select,input{font:inherit;color:var(--txt);background:#0f141b;border:1px solid var(--line);border-radius:8px;padding:8px 12px}
button{cursor:pointer}
button.on,.tabs button.on{background:var(--acc);color:#04130c;border-color:var(--acc);font-weight:600}
button.off,button.rec{background:var(--bad);border-color:var(--bad);color:#fff}
a.btn{flex:1;font:inherit;color:var(--txt);background:#0f141b;border:1px solid var(--line);border-radius:8px;padding:8px 12px;text-decoration:none;text-align:center}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.grid .card{margin:0}
label{display:block;color:var(--mut);font-size:12px;margin-bottom:2px}
.grid b,.row b{font-size:22px;font-variant-numeric:tabular-nums}
canvas{width:100%;height:180px;display:block}
.row{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:10px}
.row>div{display:flex;flex-direction:column;gap:6px}
.row select,.row input{width:100%}
.btns{display:flex;gap:8px}
.btns button{flex:1}
small{color:var(--mut);display:block;margin-top:8px}
section{margin-top:10px}
#warn{display:none;border-color:var(--bad);color:var(--bad);font-weight:600}
#viewLab .pills{display:flex;gap:6px;flex-wrap:wrap}
#viewLab .pill{padding:2px 9px;border-radius:99px;font-size:12px;border:1px solid var(--line);color:var(--mu);font-variant-numeric:tabular-nums}
#viewLab .pill.on{color:var(--ok);border-color:#2f6f3a}
#viewLab .pill.off{color:var(--er);border-color:#7a2d2a}
#viewLab .card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:14px}
#viewLab .card h2{font-size:12px;text-transform:uppercase;letter-spacing:.09em;color:var(--mu);margin:0 0 10px;font-weight:600}
#viewLab .wide{grid-column:1/-1}
#viewLab .big{font:700 72px/1 ui-monospace,Menlo,Consolas,monospace;color:var(--ac);text-align:center;font-variant-numeric:tabular-nums;letter-spacing:-.02em}
#viewLab .big .u{font-size:18px;color:var(--mu);font-weight:500;margin-left:6px}
#viewLab .stats{display:grid;grid-template-columns:repeat(auto-fit,minmax(100px,1fr));gap:6px;margin:12px 0}
#viewLab .stat{background:var(--bg);border:1px solid var(--line);border-radius:10px;padding:7px 8px;text-align:center}
#viewLab .stat b{display:block;font:600 19px ui-monospace,Menlo,monospace;font-variant-numeric:tabular-nums}
#viewLab .stat span{font-size:11px;color:var(--mu)}
#viewLab button,#viewLab select,#viewLab input{font:inherit;color:var(--tx);background:#1d2530;border:1px solid var(--line);border-radius:9px;padding:7px 11px}
#viewLab input{width:100%}
#viewLab button{cursor:pointer}
#viewLab button:hover{border-color:var(--ac)}
#viewLab button:disabled{opacity:.45;cursor:default}
#viewLab button.pri{background:#1f6feb;border-color:#1f6feb}
#viewLab button.go{background:#238636;border-color:#238636}
#viewLab button.dan{background:#b62324;border-color:#b62324}
#viewLab .row{display:flex;flex-wrap:wrap;gap:6px;align-items:center;margin:8px 0}
#viewLab .sp{flex:1}
#viewLab canvas{width:100%;height:270px;display:block;background:var(--bg);border:1px solid var(--line);border-radius:10px;touch-action:none}
#viewLab canvas.tall{height:320px}
#viewLab .state{padding:10px 12px;border-radius:10px;border:1px dashed var(--line);margin:8px 0;font-weight:600}
#viewLab .state.armed{border-color:var(--wa);color:var(--wa)}
#viewLab .state.rec{border-color:var(--ok);color:var(--ok)}
#viewLab ol{margin:4px 0 8px 18px;padding:0;color:var(--mu)}
#viewLab ol li{margin:2px 0}
#viewLab .res{display:grid;grid-template-columns:repeat(auto-fit,minmax(140px,1fr));gap:6px;margin:10px 0}
#viewLab .res div{background:var(--bg);border:1px solid var(--line);border-radius:10px;padding:8px}
#viewLab .res b{display:block;font:600 20px ui-monospace,Menlo,monospace;font-variant-numeric:tabular-nums}
#viewLab .res span{font-size:11px;color:var(--mu)}
#viewLab .res .hl{border-color:var(--tq)}
#viewLab .res .hl b{color:var(--tq)}
#viewLab .warn{color:var(--wa);font-size:13px;margin:4px 0}
#viewLab .err{color:var(--er);font-weight:600}
#viewLab table{width:100%;border-collapse:collapse;font-size:13px;font-variant-numeric:tabular-nums}
#viewLab th,#viewLab td{padding:6px 6px;border-bottom:1px solid var(--line);text-align:right;white-space:nowrap}
#viewLab th:first-child,#viewLab td:first-child,#viewLab th:nth-child(2),#viewLab td:nth-child(2){text-align:left}
#viewLab th{color:var(--mu);font-weight:500;font-size:12px}
#viewLab .tw{overflow-x:auto}
#viewLab .grid2{display:grid;grid-template-columns:1fr 1fr;gap:8px}
#viewLab label{font-size:12px;color:var(--mu);display:block}
#viewLab label input{margin-top:3px}
#viewLab .note{font-size:12px;color:var(--mu)}
#viewLab .mono{font-family:ui-monospace,Menlo,monospace}
#m_toast{position:fixed;left:50%;bottom:18px;transform:translateX(-50%);background:#30363d;color:#fff;padding:10px 16px;border-radius:10px;opacity:0;transition:opacity .25s;pointer-events:none;z-index:9;max-width:90%}
#m_toast.show{opacity:1}
#viewLab .card{margin-bottom:10px}
</style></head><body>
<header>
  <div class="brand"><svg class="logo" viewBox="0 0 64 64" aria-label="Pappagallo Labo"><circle cx="32" cy="32" r="30" fill="#0d1b2a" stroke="#2ee59d" stroke-width="3"/><path d="M22 48c0-14 4-26 14-30 7-3 14 1 15 8 1 5-2 8-6 8l-3 0c-3 4-4 10-4 14z" fill="#2ee59d"/><path d="M36 18c6-2 12 0 15 6-4-1-8 0-10 3z" fill="#e5484d"/><path d="M51 26c3 1 4 4 3 7l-5-3z" fill="#f5c542"/><circle cx="43" cy="24" r="2.6" fill="#fff"/><circle cx="43.6" cy="24" r="1.3" fill="#0d1b2a"/><path d="M24 46c-4 4-6 8-6 12l6-4 2 5 3-10z" fill="#1f6feb"/></svg><div><h1 data-i="title">People's Toolkit Mega</h1><small>by Pappagallo Labo</small></div></div>
  <div style="display:flex;align-items:center;gap:6px"><b id="volt" style="display:none;font-variant-numeric:tabular-nums;color:var(--wa)"></b><span id="dot" class="dot"></span><button id="sens" class="on">Sensor ON</button></div>
</header>
<div class="tabs" id="modes" style="margin-bottom:10px"><button data-m="auto">Autopilot</button>
  <button data-m="speed" data-i="mSpeed">Speed tester</button><button data-m="tach" data-i="mTach">Motor RPM</button><button data-m="lab" data-i="mLab">Motor lab</button><button data-m="gar">Garage</button>
</div>
<div id="warn" class="card" data-i="warn">Sensor signal is chattering</div>

<div id="viewAuto" style="display:none">
 <div class="card hero2"><div class="r2"><label><span data-en="Motor" data-ja="モーター"></span><select id="aMot"></select></label><label><span data-en="Type" data-ja="種類"></span><select id="aTy"></select></label><label><span data-en="Brushes" data-ja="ブラシ"></span><select id="aBr"><option value="C" data-en="Carbon" data-ja="カーボン"></option><option value="M" data-en="Copper / metal" data-ja="銅（金属）"></option></select></label></div>
  <div id="aMsg" class="amsg"></div><div id="aSub" class="asub"></div>
  <div id="aLcd" class="lcd"><div><i data-en="VOLTAGE" data-ja="電圧"></i><b id="lV"></b></div><div><i data-en="LIMIT" data-ja="電流制限"></i><b id="lA"></b></div><div><i data-en="DIRECTION" data-ja="方向"></i><b id="lD"></b></div><div><i data-en="TIME" data-ja="時間"></i><b id="lT"></b></div></div>
  <div class="bar"><i id="aBar"></i></div>
  <div class="big"><span id="aRpm">0</span><span class="unit">rpm</span></div>
  <div class="btns"><button id="aStart" class="on"></button><button id="aNext" data-en="Skip / next" data-ja="スキップ"></button><button id="aEnd" data-en="Finish" data-ja="終了"></button></div>
  <div id="aWarn"></div>
 </div>
 <div class="card" id="aProgCard"><h3 data-en="Programme" data-ja="プログラム"></h3><div id="aRec" class="chips"></div><div id="aWhy" class="note"></div><div id="aSteps"></div>
  <details><summary data-en="Finish rules and sharing" data-ja="終了条件と共有"></summary><div class="r2"><label><span data-en="Max cycles" data-ja="最大サイクル数"></span><input id="aCyc" type="number" min="1" max="99"></label><label><span data-en="Stop when gain is under %" data-ja="伸びが何%未満で終了"></span><input id="aPlat" type="number" step="0.1" min="0"></label><label><span data-en="Target rpm (last step)" data-ja="目標回転数（最終ステップ）"></span><input id="aTar" type="number" min="0"></label><label><span data-en="Turn limit" data-ja="総回転数の上限"></span><input id="aCap" type="number" min="0"></label></div>
  <div class="btns"><button id="aCopy" data-en="Copy recipe code" data-ja="レシピコードをコピー"></button><button id="aPaste" data-en="Paste a friend's code" data-ja="コードを貼り付け"></button></div></details></div>
 <div class="card"><h3 data-en="This session" data-ja="今回のセッション"></h3><canvas id="aCh"></canvas><div class="note"><span style="color:var(--ok)">●</span> <span style="color:var(--tq)">●</span> <span data-en="settled rpm, each direction" data-ja="安定回転数（回転方向別）"></span> <span style="color:var(--pw)">- -</span> <span data-en="learning curve" data-ja="学習カーブ"></span></div><div id="aTiles" class="tiles"></div><div id="aCoach"></div><div class="btns"><button id="aCsv" data-en="Download session (CSV)" data-ja="セッションを保存（CSV）"></button><button id="aSvc" data-en="I cleaned and oiled it" data-ja="清掃・注油した"></button></div></div>
 <div class="card"><h3 data-en="Motor DNA" data-ja="モーターDNA"></h3><div class="note" data-en="Runs the motor at several known voltages. The slope is its winding and magnet, which break-in can't improve. The volts it loses are brushes and friction, which break-in can." data-ja="いくつかの正確な電圧で回します。傾きは巻線と磁石の実力で、慣らしでは変わりません。失われる電圧はブラシと摩擦で、ここが慣らしで良くなる部分です。"></div><canvas id="aDna"></canvas><div id="aDnaT"></div><button id="aDnaGo" data-en="Load the DNA test" data-ja="DNAテストを読み込む"></button></div>
 <div class="card"><h3 data-en="X-ray" data-ja="X線（内部の推定）"></h3><div id="aXr"></div></div>
 <div class="card"><details><summary data-en="Prove it: did that change really help?" data-ja="検証：その変更は本当に効いた？"></summary><div class="note" data-en="Keep the voltage the same. Capture A (before) and B (after) several times, swapping back and forth. You get an honest answer, not a feeling." data-ja="電圧は同じまま、A（変更前）とB（変更後）を交互に数回ずつ記録します。感覚ではなく、正直な答えが出ます。"></div><div class="btns"><button id="abA">A</button><button id="abB">B</button><button id="abX" data-en="Clear" data-ja="消去"></button></div><div id="abT"></div></details></div>
 <div class="card"><details><summary data-en="Recipe brain: which break-in works best?" data-ja="レシピ脳：どの慣らしが一番効く？"></summary><div id="brT"></div><div class="btns"><button id="brE" data-en="Share my results" data-ja="結果を共有"></button><button id="brI" data-en="Add someone's results" data-ja="他の人の結果を追加"></button><input id="brF" type="file" accept=".json" style="display:none"></div></details></div>
 <div class="card"><details id="ppD"><summary data-en="Motor passport" data-ja="モーターパスポート"></summary><div class="note" data-en="A card with a QR code for the motor's box. Any phone camera reads it, no app or internet needed." data-ja="モーターケースに貼るQRコード付きカード。どのスマホのカメラでも読めます。アプリもネットも不要です。"></div><canvas id="ppC" width="1000" height="560"></canvas><div class="btns"><button id="ppS" data-en="Save card" data-ja="カードを保存"></button></div></details></div>
 <div class="card"><details><summary data-en="Charger guide" data-ja="充電器ガイド"></summary><ul id="aTips"></ul></details></div>
</div>
<div id="viewSpeed" style="display:none">

<div class="card hero">
  <div class="tabs" id="tabs">
    <button data-u="kmh">km/h</button><button data-u="mph">mph</button><button data-u="ms">m/s</button>
  </div>
  <div class="big"><span id="spd">0.0</span><span class="unit" id="spdU">km/h</span></div>
</div>

<div class="grid">
  <div class="card"><label data-i="lRpm">Tire RPM</label><b id="rpm">0</b></div>
  <div class="card"><label data-i="lMrpm">Motor RPM (from gearing)</label><b id="mrpm">0</b></div>
  <div class="card"><label data-i="lPk">Peak speed</label><b id="pk">0.0</b></div>
  <div class="card"><label data-i="lPkm">Peak motor RPM</label><b id="pkm">0</b></div>
  <div class="card"><label data-i="lHz">Line pulse rate</label><b id="hz">0.0 Hz</b></div>
  <div class="card"><label data-i="lDist">Rolled distance</label><b id="dist">0.0 m</b></div>
</div>

<section class="card"><label data-i="lChart">Speed, last 10 s</label><canvas id="chart"></canvas></section>

<section class="card">
  <div class="row" style="margin-bottom:0">
    <div><label for="selSens">Sensor</label><select id="selSens"><option value="0">TCRT5000 (GPIO5)</option><option value="1">QRE1113 (GPIO4)</option></select></div>
    <div id="sigBox" style="display:none"><label>Line signal</label><b id="sig" style="font-size:16px">--</b></div>
  </div>
  <small id="sigTip" style="display:none">Mount the QRE1113 1 to 3 mm from the tire and roll the white line past it. It learns the black and white levels by itself. If the signal is weak, move it closer or shade it from sunlight. This choice applies to all three tabs.</small>
</section>

<section class="card">
  <div class="row">
    <div><label data-i="lOD">Tire OD (mm)</label>
      <select id="selOD"></select>
      <input id="inOD" type="number" step="0.1" min="5" max="60" data-ip="phOD" placeholder="OD in mm" style="display:none">
    </div>
    <div><label data-i="lGear">Gear ratio</label>
      <select id="selGear"></select>
      <input id="inGear" type="number" step="0.01" min="1" max="12" data-ip="phGear" placeholder="ratio, e.g. 4.2" style="display:none">
    </div>
  </div>
  <div class="row">
    <div><label data-i="lLines">White lines on tire</label>
      <select id="selLines"><option>1</option><option>2</option><option>3</option><option>4</option></select>
    </div>
    <div class="btns" style="align-self:end">
      <button id="reset" data-i="bReset">Reset run</button>
      <button id="csv">CSV</button>
    </div>
  </div>
  <small data-i="nSpeed">Speed is the free-spinning tire speed (OD x tire RPM), not on-track speed under load. Measure your real OD with calipers. Changing OD, gearing or line count resets the run.</small>
</section>

<section class="card">
  <label data-i="lTq">Torque test (car on a stand, wheels free, sensor on the tire line)</label>
  <div class="hero">
    <div class="big" style="font-size:48px"><span id="qTl">--</span><span class="unit">&micro;N&middot;m</span></div>
    <small id="qMsg">--</small>
  </div>
  <div class="row" style="margin-top:10px">
    <div><label data-i="lTqm">Peak torque (mN&middot;m)</label><b id="qTlm">--</b></div>
    <div><label data-i="lQrpm">Live motor RPM</label><b id="qRpm">0</b></div>
  </div>
  <div class="row">
    <div><label data-i="lPkR">Peak torque happened at</label><b id="qPkR" style="font-size:16px">--</b></div>
    <div><label data-i="lTop">Top motor RPM reached</label><b id="qTop">--</b></div>
  </div>
  <canvas id="qChart"></canvas>
  <div class="row" style="margin-top:10px">
    <div><label data-i="lMass">Mass of one wheel + tire (g)</label><input id="qMass" type="number" step="0.01" min="0"></div>
    <div><label data-i="lWh">Driven wheels</label><select id="qWh"><option>2</option><option>4</option></select></div>
  </div>
  <div class="row">
    <div><label data-i="lK">Wheel shape</label><select id="qK"><option value="0.5" data-i="kDisc">Solid disc</option><option value="0.75" data-i="kRim">Mostly rim and tire</option><option value="1" data-i="kRing">Thin ring</option></select></div>
    <div><label data-i="lScale">Calibration factor (1.00 = none)</label><input id="qScale" type="number" step="0.01" min="0.01"></div>
  </div>
  <div class="btns"><button id="qArm" class="on" data-i="bArm">Arm</button><button id="qClr" data-i="bClr">Clear</button><button id="qCsv">CSV</button></div>
  <small data-i="nTq">Uses the tire OD, gear ratio and white-line count set above. Torque is shown at the motor shaft, and the card reports the peak of the run. Only the wheels' inertia is counted, so expect it to read low: raise the calibration factor if you know the true value. 1 mN&middot;m = 1000 &micro;N&middot;m. Use fresh batteries or a 2.4-3.0 V supply.</small>
</section>

</div>

<div id="viewTach" style="display:none">
  <div class="card hero">
    <label data-i="lTrpm">Motor RPM</label>
    <div class="big"><span id="tRpm">0</span><span class="unit">RPM</span></div>
  </div>
  <div class="grid">
    <div class="card"><label data-i="lTpk">Peak RPM</label><b id="tPk">0</b></div>
    <div class="card"><label data-i="lThz">Pulse rate</label><b id="tHz">0.0 Hz</b></div>
  </div>
  <section class="card"><label data-i="lTchart">RPM, last 10 s</label><canvas id="tChart"></canvas></section>
  <section class="card">
    <div class="row">
      <div><label data-i="lPpr">Pulses per revolution</label><input id="tPpr" type="number" min="1" max="360" step="1"></div>
      <div></div>
    </div>
    <div id="tLs" style="color:var(--mut);margin:4px 0 10px">--</div>
    <div class="btns"><button id="tLogBtn">Start log</button><a class="btn" href="/log.csv" download="rpm_log.csv" data-i="bDl">Download CSV</a></div>
    <div class="btns" style="margin-top:8px"><button id="tPkRst" data-i="bPkRst">Reset peak</button><button id="tClr" data-i="bDel">Delete log</button></div>
    <small data-i="nTach">Put one strip of white tape (or an evenly spaced set) on the motor shaft, point the sensor at it and set the pulses per revolution. The log is saved on the board (t_ms,rpm at 100 Hz), so a WiFi dropout can't lose data. Starting a new log overwrites the saved one.</small>
  </section>
  <section class="card">
    <small style="margin:0">Motor torque test: open the <b>Motor lab</b> tab. It uses the armature weight and diameter, fits the spin-up and the coast-down, and draws torque and power curves.</small>
  </section>
</div>

<div id="viewLab" style="display:none">


<div class="pills" style="margin-bottom:10px"><span id="m_pConn" class="pill off">offline</span><span id="m_pFps" class="pill">0 samples/s</span><span id="m_pLost" class="pill">0 chatter trips</span></div>
<section class="card">
  <h2>Live</h2>
  <div class="big"><span id="m_rpm">0</span><span class="u">rpm</span></div>
  <div class="stats">
    <div class="stat"><b id="m_sPeak">0</b><span>Peak rpm</span></div>
    <div class="stat"><b id="m_sAvg">0</b><span>Avg 1 s</span></div>
    <div class="stat"><b id="m_sTq">0.00</b><span>Torque mN·m</span></div>
    <div class="stat"><b id="m_sRps">0</b><span>rev / s</span></div>
    <div class="stat"><b id="m_sGl">0</b><span>Glitches</span></div>
  </div>
  <div class="stats" style="margin-top:0">
    <div class="stat" style="border-color:#1f6feb"><b id="m_pRpm">—</b><span>Precision rpm (1 s gate)</span></div>
    <div class="stat" style="border-color:#1f6feb"><b id="m_pMean">—</b><span>Mean of last 10 gates</span></div>
    <div class="stat"><b id="m_pSd">—</b><span>± 1σ (gate to gate)</span></div>
    <div class="stat"><b id="m_pRip">—</b><span>Ripple ± 1σ (4 ms)</span></div>
  </div>
  <div class="row">
    <button id="m_bPeak">Reset peak</button>
    <button id="m_bRec">● Record CSV</button>
  </div>
  <p class="note">Torque here is live I·α: positive while speeding up, negative while slowing down. Use the torque test for stall torque.</p>
</section>

<section class="card">
  <h2>Live chart · 4 ms samples</h2>
  <div class="row">
    <select id="m_win"><option value="2">2 s</option><option value="5" selected>5 s</option><option value="10">10 s</option><option value="20">20 s</option><option value="30">30 s</option></select>
    <label style="display:flex;gap:5px;align-items:center;color:var(--tx)"><input type="checkbox" id="m_showTq" checked style="width:auto"> torque</label>
    <span class="sp"></span>
    <button id="m_bPause">Pause</button>
  </div>
  <canvas id="m_cLive" class="tall"></canvas>
</section>

<section class="card wide">
  <h2>Torque test · from armature inertia</h2>
  <div class="grid2" style="grid-template-columns:repeat(auto-fit,minmax(250px,1fr))">
    <div>
      <ol>
        <li>Motor stopped, battery fresh, nothing on the shaft but the RPM cap.</li>
        <li>Press <b>Arm</b>.</li>
        <li>Switch the motor <b>ON</b>, let it reach full speed and hold it 3–5 s (fast motors need longer).</li>
        <li>Switch it <b>OFF</b> and let it coast to a stop. Don't touch it.</li>
      </ol>
      <label>Motor name / note<input id="m_label" placeholder="e.g. Motor A, 2.4 V"></label>
      <div class="row">
        <button id="m_bArm" class="pri">Arm</button>
        <button id="m_bCancel">Cancel</button>
      </div>
      <div id="m_state" class="state">Idle</div>
      <div class="note mono" id="m_iNote"></div>
    </div>
    <div>
      <div id="m_resMsg"></div>
      <div class="res" id="m_res">
        <div class="hl"><b id="m_rStall">—</b><span>Stall torque mN·m</span></div>
        <div class="hl"><b id="m_rStallG">—</b><span>Stall torque g·cm</span></div>
        <div class="hl"><b id="m_rUnc">—</b><span>Uncertainty ± (95%)</span></div>
        <div><b id="m_rNoLoad">—</b><span>No-load rpm</span></div>
        <div><b id="m_rPow">—</b><span>Peak output W</span></div>
        <div><b id="m_rFric">—</b><span>Friction @ full speed mN·m</span></div>
        <div><b id="m_rGross">—</b><span>Stall incl. friction mN·m</span></div>
        <div><b id="m_rTau">—</b><span>Time constant ms</span></div>
        <div><b id="m_rT90">—</b><span>0→90% time ms</span></div>
        <div><b id="m_rR2">—</b><span>Fit R²</span></div>
        <div><b id="m_rPul">—</b><span>Pulses / glitches</span></div>
      </div>
    </div>
  </div>
  <div class="grid2" style="grid-template-columns:repeat(auto-fit,minmax(300px,1fr))">
    <canvas id="m_cRun"></canvas>
    <canvas id="m_cTq"></canvas>
  </div>
</section>

<section class="card wide" id="m_biCard">
  <h2>Break-in coach · fuzzy logic and self-learning model</h2>
  <div class="grid2" style="grid-template-columns:repeat(auto-fit,minmax(250px,1fr))">
    <div>
      <p class="note">Runs shorter than 20 s are kept but not learned from. Use a steady low voltage (a bench power supply is ideal here). With the smart coach on, your run and rest times are only the starting point: it lengthens or shortens them from how the motor behaves, tells you why, and warns you if friction or roughness jumps. The coach times each run, watches for heat (rpm falling while running), measures friction on every coast-down, and learns the bedding-in curve to tell you when the motor is done.</p>
      <div class="grid2">
        <label>Motor name<input id="m_biName" placeholder="e.g. Motor B #2"></label>
        <label>Voltage (note)<input id="m_biVolt" placeholder="e.g. 1.5 V"></label>
        <label>Run each cycle, s<input id="m_biRun" type="number" min="10" max="900" value="60"></label>
        <label>Cool between, s<input id="m_biCool" type="number" min="0" max="1800" value="120"></label>
        <label>Heat alarm, % drop/min<input id="m_biHeat" type="number" step="0.1" min="0.2" max="10" value="1.5"></label>
        <label>Done when gain over 3 cycles &lt; %<input id="m_biDone" type="number" step="0.05" min="0.05" max="5" value="0.3"></label>
      </div>
      <div class="row">
        <label style="display:flex;gap:5px;align-items:center;color:var(--tx)"><input type="checkbox" id="m_biFz" checked style="width:auto"> smart coach (adjusts run and rest)</label>
        <label style="display:flex;gap:5px;align-items:center;color:var(--tx)"><input type="checkbox" id="m_biAlt" checked style="width:auto"> alternate FWD / REV</label>
        <label style="display:flex;gap:5px;align-items:center;color:var(--tx)"><input type="checkbox" id="m_biSnd" checked style="width:auto"> sound + vibrate</label>
      </div>
      <div class="row">
        <button id="m_biStart" class="pri">Start session</button>
        <button id="m_biEnd">End session</button>
        <button id="m_biCsv">Download CSV</button>
        <button id="m_biReset" class="dan">Reset</button>
      </div>
    </div>
    <div>
      <div id="m_biCoach" class="state" style="font-size:18px;min-height:64px">Not started</div>
      <div class="res">
        <div class="hl"><b id="m_biProg">—</b><span>Break-in progress</span></div>
        <div><b id="m_biEta">—</b><span>Run time left (est.)</span></div>
        <div><b id="m_biCyc">0</b><span>Cycles</span></div>
        <div><b id="m_biMin">0.0</b><span>Total run min</span></div>
        <div><b id="m_biGain">—</b><span>RPM gain so far</span></div>
        <div><b id="m_biPred">—</b><span>Predicted final rpm</span></div>
        <div><b id="m_biFric">—</b><span>Friction trend</span></div>
        <div><b id="m_biFit">—</b><span>Model fit (R²)</span></div>
        <div><b id="m_biNext">—</b><span>Next run / rest, s</span></div>
        <div><b id="m_biConf">—</b><span>Sure it is finished</span></div>
        <div><b id="m_biWob">—</b><span>Speed wobble, turn to turn</span></div>
        <div><b id="m_biV">—</b><span>Supply volts (start → now)</span></div>
      </div>
      <div id="m_biWhy" class="note"></div>
    </div>
  </div>
  <canvas id="m_cBi"></canvas>
  <div class="tw" style="margin-top:8px"><table id="m_biTab"><thead><tr><th>#</th><th>Dir</th><th>Run s</th><th>Volts</th><th>Settled rpm</th><th>Δ vs first %</th><th>Heat %/min</th><th>Friction mN·m</th><th>Wobble %</th><th>Cool s</th><th>Coach</th></tr></thead><tbody></tbody></table></div>
</section>

<section class="card wide">
  <h2>Run history</h2>
  <div class="tw"><table id="m_hist"><thead><tr><th>#</th><th>Motor</th><th>Time</th><th>No-load rpm</th><th>Stall mN·m</th><th>Stall g·cm</th><th>Peak W</th><th>Friction mN·m</th><th>±95%</th><th>τ ms</th><th>R²</th><th></th></tr></thead><tbody></tbody></table></div>
  <h2 style="margin-top:14px">Repeatability · by motor</h2>
  <div class="tw"><table id="m_summ"><thead><tr><th>Motor</th><th>Runs</th><th>Stall mN·m mean</th><th>± SD</th><th>CV %</th><th>±95% of mean</th><th>No-load rpm mean</th><th>± SD</th><th>Friction mN·m</th></tr></thead><tbody></tbody></table></div>
  <p class="note">Lab practice: 5+ runs per motor, same battery state, motor warmed up 30 s first. CV under 2% = very repeatable.</p>
  <div class="row"><button id="m_bHistCsv">Download CSV</button><button id="m_bRunCsv">Last run raw pulses CSV</button><span class="sp"></span><button id="m_bHistClr" class="dan">Clear history</button></div>
</section>

<section class="card">
  <h2>Settings · armature</h2>
  <div class="grid2">
    <label>Strips per rev (PPR)<input id="m_fPpr" type="number" min="1" max="16" step="1"></label>
    <label>Max rpm (hard ceiling)<input id="m_fMr" type="number" min="1000" max="300000" step="1000"></label>
    <label>Armature weight g<input id="m_fAm" type="number" step="0.01"></label>
    <label>Armature diameter mm<input id="m_fAd" type="number" step="0.1"></label>
    <label>Shape factor (0.5 = solid)<input id="m_fK" type="number" step="0.01" min="0.1" max="1"></label>
    <label>&nbsp;<span class="mono" id="m_fI" style="color:var(--tx)"></span></label>
    <label>RPM cap weight g<input id="m_fCm" type="number" step="0.01"></label>
    <label>RPM cap diameter mm<input id="m_fCd" type="number" step="0.1"></label>
  </div>
  <div class="row"><button id="m_bSave" class="pri">Save to board</button></div>
  <p class="note">Weigh the armature on its own (kitchen scale is fine) and measure the iron stack with calipers. Torque scales directly with inertia, so a 10% error in weight or diameter² gives a 10% error in torque. Max rpm is only a hard ceiling (default 100000). Above 3000 rpm a smart filter rejects any pulse that arrives sooner than 45% of the normal spacing, at any speed.</p>
</section>

<section class="card">
  <h2>Inertia calibration · lab method</h2>
  <p class="note">Removes the guesswork in the shape factor. You measure the armature's real inertia by adding a known one (a flat steel washer glued or pressed onto the RPM cap) and comparing how fast it coasts down. Coast-down doesn't depend on the power supply, so a bench supply is fine here.</p>
  <ol>
    <li>Run a torque test as normal (switch OFF and let it coast). Press <b>Use last run as A</b>.</li>
    <li>Fit the washer. Weigh it and measure it. Run again, press <b>Use last run as B</b>.</li>
    <li>Press <b>Calculate</b>, then <b>Apply</b>. Remove the washer.</li>
  </ol>
  <div class="grid2">
    <label>Washer weight g<input id="m_cWm" type="number" step="0.01" value="3.00"></label>
    <label>Outer diameter mm<input id="m_cWo" type="number" step="0.05" value="20"></label>
    <label>Hole diameter mm<input id="m_cWi" type="number" step="0.05" value="8.4"></label>
    <label>&nbsp;<span class="mono" id="m_cWI" style="color:var(--tx)"></span></label>
  </div>
  <div class="row"><button id="m_bCalA">Use last run as A</button><button id="m_bCalB">Use last run as B</button><button id="m_bCalc" class="pri">Calculate</button><button id="m_bCalApply" class="go" disabled>Apply</button></div>
  <div id="m_calOut" class="note mono"></div>
</section>

<section class="card">
  <h2>Settings · WiFi login</h2>
  <div class="grid2">
    <label>WiFi or hotspot name<input id="m_wS" autocomplete="off"></label>
    <label>Password<input id="m_wP" type="password" autocomplete="off"></label>
  </div>
  <div class="row"><button id="m_bWifi">Save &amp; restart</button></div>
  <p class="note" id="m_netInfo"></p>
  <p class="note">Tip: keep the phone close to the board and the screen on while a test runs.</p>
</section>


<section class="card">
  <h2>Update over WiFi</h2>
  <p class="note" id="m_upVer">Program: --</p>
  <div class="grid2">
    <label>Program file (.ino.bin)<input id="m_upFile" type="file" accept=".bin,application/octet-stream"></label>
    <label>Update password<input id="m_upPass" type="password" autocomplete="off"></label>
  </div>
  <div class="row"><button id="m_bUp" class="pri">Update board</button></div>
  <div id="m_upBar" style="display:none;height:8px;background:var(--bg);border-radius:4px;overflow:hidden"><div id="m_upFill" style="height:8px;width:0;background:var(--ok)"></div></div>
  <div id="m_upMsg" style="font-weight:600;margin:8px 0"></div>
  <p class="note">In the Arduino IDE: Sketch, Export Compiled Binary, then Sketch, Show Sketch Folder. Look in the build folder for the file ending in .ino.bin (not bootloader, partitions or merged). Stop the motor and keep the board powered until this says it is finished. Your settings and history are kept.</p>
</section>

<div id="m_toast"></div>
</div>

<small style="text-align:center;margin:16px 0 8px">People's Toolkit Mega v6.0 &middot; free and open source &middot; written with AI and inputs by Pappagallo Labo</small>


<div id="viewGar" style="display:none">
 <div class="card"><h3>My motors</h3>
  <div class="row"><select id="gMot"></select><button id="gNew">+ New motor</button><button id="gDel">Delete</button></div>
  <div class="row"><input id="gNote" placeholder="Note for the next save, e.g. new brushes, oiled bushings"></div>
  <div class="row"><button id="gSaveRpm">Save live/peak RPM</button><button id="gSaveLab">Save Motor lab result</button><button id="gSaveSpd">Save top speed</button></div>
  <div id="gHist" class="out"></div><canvas id="gHistC" style="height:140px;margin-top:6px"></canvas>
 </div>
 <div class="card"><h3>Leaderboard</h3><small>Tap a heading to sort.</small><div id="gBoard"></div></div>
 <div class="card"><h3>Matched pairs</h3><small>Motors paired by best rpm, closest first. Handy for picking a matched set or a spare.</small><div id="gPairs" class="out"></div></div>
 <div class="card"><h3>Race-day check</h3><small>Spin the chosen motor on the Motor RPM tab, then press Check. It compares the live rpm with that motor's best.</small>
  <div class="row"><button id="gCheck">Check now</button></div><div id="gVerdict" class="verdict">—</div><div id="gWhy" class="out"></div></div>
 <div class="card"><h3>Fade test</h3><small>Run the motor at a steady supply. The test records rpm and shows how much it drops off over the run, like a race distance.</small>
  <div class="row"><select id="gFadeT"><option value="60">1 minute</option><option value="120" selected>2 minutes</option><option value="180">3 minutes</option></select><button id="gFade">Start fade test</button></div>
  <canvas id="gFadeC"></canvas><div id="gFadeR" class="out"></div></div>
 <div class="card"><h3>Brush wear forecast</h3><div id="gWear" class="out"><small>Needs 3 or more saved rpm results for this motor.</small></div></div>
 <div class="card"><h3>Calculators</h3>
  <div class="row"><label>Motor rpm<input id="cRpm" type="number"></label><label>Gear ratio<input id="cGear" type="number" step="0.1"></label><label>Tyre OD mm<input id="cOd" type="number" step="0.1"></label></div>
  <div class="row"><label>Measured top km/h<input id="cKmh" type="number" step="0.1"></label><label>Course length m<input id="cLen" type="number" step="0.1" value="200"></label><label>Laps<input id="cLaps" type="number" value="3"></label></div>
  <div class="row"><button id="cFill">Fill from my readings</button></div>
  <div id="cOut" class="out"></div>
  <small>Theory speed = motor rpm ÷ gear × tyre circumference. Drivetrain loss compares it with your measured speed. Lap times assume the car holds top speed, so treat them as a best case.</small></div>
 <div class="card"><h3>Share and backup</h3>
  <div class="row"><button id="gShare">Make result card</button><button id="gExp">Back up all (file)</button><button id="gImpB">Restore from file</button><input id="gImp" type="file" accept=".json" style="display:none"></div>
  <canvas id="gCard" width="1080" height="1080" style="height:auto;aspect-ratio:1;display:none"></canvas>
  <div class="row"><label><input type="checkbox" id="gVoice"> Speak results</label></div></div>
 <div class="card"><h3 data-g="hHealth">Motor health score</h3><div id="gHealth" class="out"></div></div>
 <div class="card"><h3 data-g="hTrue">Tyre and rotor smoothness</h3><small data-g="nTrue">Spin the tyre (Speed tester) or motor (Motor RPM). It measures how evenly each turn takes, live. A bent shaft, out-of-round tyre or loose wheel shows as a high number.</small>
  <div class="verdict" id="gTrue">—</div><div id="gTrueW" class="out"></div></div>
 <div class="card"><h3 data-g="hMulti">All my boards</h3><small data-g="nMulti">Add the address of each toolkit on your WiFi to watch them all here, e.g. a club running in 4 motors at once.</small>
  <div class="row"><input id="mbIp" placeholder="192.168.1.50"><input id="mbName" placeholder="Name"><input id="mbPpr" type="number" value="1" title="pulses per rev"><button id="mbAdd" data-g="bAdd">Add</button></div>
  <div id="mbList"></div></div>
 <div class="card"><h3 data-g="hKiosk">Shop / event mode</h3><small data-g="nKiosk">A full-screen motor test for a shop counter or race day: anyone types a name, tests a motor for 5 seconds and gets a score and a result card. Exit needs your 4-digit code.</small>
  <div class="row"><button id="kOpen" data-g="bKiosk">Start shop mode</button></div></div>
 <div class="card"><h3 data-g="hApp">Use it like an app</h3><small data-g="nApp">In Chrome or Safari choose "Add to Home screen". It opens full screen with the parrot icon. It still needs the board's WiFi to show live data.</small>
  <div class="row"><label>Theme</label><select id="gTheme"><option value="sw">Synthwave</option><option value="classic">Classic</option></select></div>
  <div class="row"><label data-g="lLang">Language</label><select id="gLang"><option value="en">English</option><option value="ja">日本語</option></select></div></div>
</div>
<div id="kiosk" style="display:none;position:fixed;inset:0;z-index:99;background:#0e1116;padding:16px;overflow:auto;text-align:center">
 <div class="brand" style="justify-content:center"><svg class="logo" viewBox="0 0 64 64" style="width:54px;height:54px"><use href="#"/></svg><div style="text-align:left"><b style="font-size:20px">People's Toolkit Mega</b><br><small>by Pappagallo Labo</small></div></div>
 <div style="font-size:min(22vw,140px);font-weight:800;color:#3ddc97;font-variant-numeric:tabular-nums;line-height:1.1;color:var(--acc)" id="kRpm">0</div><div style="color:#8b96a5" data-g="kUnit">rpm</div>
 <div class="row" style="max-width:520px;margin:12px auto"><input id="kName" data-gp="kName" placeholder="Your name / motor" style="flex:2"><button id="kGo" data-g="kGo" style="flex:1">Test (5 s)</button></div>
 <div id="kRes" style="font-size:22px;min-height:60px"></div>
 <div class="row" style="max-width:520px;margin:6px auto"><button id="kCard" data-g="kCard" style="display:none">Result card</button></div>
 <h3 data-g="kBoard">Today's top 10</h3><table id="kTop" style="max-width:520px;margin:0 auto;width:100%"></table>
 <button id="kExit" style="position:fixed;top:10px;right:10px;z-index:100;padding:10px 16px;font-size:16px;font-weight:700;background:#1f2a37;color:#e8edf3;border:2px solid #3ddc97;border-radius:8px" data-g="kExit">&larr; Back to tools (exit code)</button>
</div>

<script>
const $=id=>document.getElementById(id);

// ---- Text ----
const L={
en:{title:'People\'s Toolkit Mega',mSpeed:'Speed tester',mTach:'Motor RPM',mLab:'Motor lab',sOn:'Sensor ON',sOff:'Sensor OFF',
warn:'Sensor signal is chattering. Adjust the sensor height or the module\'s sensitivity knob.',
lRpm:'Tire RPM',lMrpm:'Motor RPM (from gearing)',lPk:'Peak speed',lPkm:'Peak motor RPM',lHz:'Line pulse rate',lDist:'Rolled distance',lChart:'Speed, last 10 s',
lOD:'Tire OD (mm)',lGear:'Gear ratio',lLines:'White lines on tire',bReset:'Reset run',custom:'Custom...',phOD:'OD in mm',phGear:'ratio, e.g. 4.2',
nSpeed:'Speed is the free-spinning tire speed (OD x tire RPM), not on-track speed under load. Measure your real OD with calipers. Changing OD, gearing or line count resets the run.',
lTq:'Torque test (car on a stand, wheels free, sensor on the tire line)',lTqm:'Peak torque (mN·m)',lQrpm:'Live motor RPM',lPkR:'Peak torque happened at',lTop:'Top motor RPM reached',
lMass:'Mass of one wheel + tire (g)',lWh:'Driven wheels',lK:'Wheel shape',kDisc:'Solid disc',kRim:'Mostly rim and tire',kRing:'Thin ring',lScale:'Calibration factor (1.00 = none)',bArm:'Arm',bClr:'Clear',
nTq:'Uses the tire OD, gear ratio and white-line count set above. Torque is shown at the motor shaft, and the card reports the peak of the run. Only the wheels\' inertia is counted, so expect it to read low: raise the calibration factor if you know the true value. 1 mN·m = 1000 µN·m. Use fresh batteries or a 2.4-3.0 V supply.',
qIdle:'Enter the wheel details, press Arm, then power the motor',qArmed:'Armed. Now power the motor.',qDone:'Run complete. Press Arm for another run.',qFail:'Not enough pulses - check the sensor and white line.',
lTrpm:'Motor RPM',lTpk:'Peak RPM',lThz:'Pulse rate',lTchart:'RPM, last 10 s',lPpr:'Pulses per revolution',bDl:'Download CSV',bPkRst:'Reset peak',bDel:'Delete log',
nTach:'Put one strip of white tape (or an evenly spaced set) on the motor shaft, point the sensor at it and set the pulses per revolution. The log is saved on the board (t_ms,rpm at 100 Hz), so a WiFi dropout can\'t lose data. Starting a new log overwrites the saved one.',
logStart:'Start log',logStop:'Stop log',lsNoFs:'Flash storage unavailable: pick a partition scheme that includes storage',lsRec:'REC',lsRows:'rows',lsFull:'Log stopped: flash full',lsSaved:'Idle · saved log',lsNone:'Idle · no log saved',
cOver:'Starting a new log overwrites the saved one. Continue?',cDel:'Delete the saved log?',
lFt:'Torque test (motor on a stand with a flywheel on the shaft, sensor on the flywheel mark)',lFMass:'Flywheel mass (g)',lFDia:'Flywheel diameter (mm)',lXm:'Extra weight on shaft (g)',lXd:'Extra part diameter (mm)',lInert:'Total inertia',
fIdle:'Enter the flywheel details, press Arm, then power the motor',
nFt:'Uses the pulses per revolution set above. Torque = flywheel inertia x how fast it spins up. Weigh the flywheel and measure its diameter with calipers. Put a coupling or any other part on the shaft under Extra weight. Pick a flywheel that takes about 1 to 3 seconds to reach full speed. The motor\'s own rotor and friction are not counted, so treat the result as a guide for comparing motors on the same setup. Raise the calibration factor only if you know the true torque of a reference motor. 1 mN·m = 1000 µN·m.'},};

const OD=[17,19,20,21,22,24,25,26,27,28];
const GEAR=[3.5,3.7,4,4.2,4.5,5];
const U={kmh:{f:3.6,l:'km/h',d:1},mph:{f:2.23694,l:'mph',d:1},ms:{f:1,l:'m/s',d:2}};
const HIST=200, MAXLOG=20000;
let cfg={od:26,gear:4,lines:1,unit:'kmh',mode:'auto'};
try{Object.assign(cfg,JSON.parse(localStorage.getItem('ptk')||'{}'))}catch(e){}
const save=()=>{try{localStorage.setItem('ptk',JSON.stringify(cfg))}catch(e){}};
const T=k=>L.en[k]||k;

let nZero=0,lastN=0,lastT=0,tRef=0,peakV=0,peakM=0,hist=[],log=[],sensorOn=true,lastMsg=0,lastC={hz:0,v:0,rpm:0,motor:0};
let lastTrips=null,warnUntil=0;

function fill(sel,inp,list,fmt,cur){
  sel.innerHTML=list.map(v=>`<option value="${v}">${fmt(v)}</option>`).join('')+'<option value="custom" data-i="custom">'+T('custom')+'</option>';
  if(list.includes(cur)){sel.value=String(cur);inp.style.display='none'}
  else{sel.value='custom';inp.value=cur;inp.style.display=''}
}
fill($('selOD'),$('inOD'),OD,v=>v+' mm',cfg.od);
fill($('selGear'),$('inGear'),GEAR,v=>v.toFixed(1)+' : 1',cfg.gear);
$('selLines').value=String(cfg.lines);

function applyLang(){
  document.title=T('title');
  document.querySelectorAll('[data-i]').forEach(e=>{e.textContent=T(e.dataset.i)});
  document.querySelectorAll('[data-ip]').forEach(e=>{e.placeholder=T(e.dataset.ip)});
  TQ.speed.setMsg(TQ.speed.msg);
  $('sens').textContent=sensorOn?T('sOn'):T('sOff');
  tLogPoll();
}

function readCfg(){
  const so=$('selOD'),sg=$('selGear');
  $('inOD').style.display=so.value==='custom'?'':'none';
  $('inGear').style.display=sg.value==='custom'?'':'none';
  cfg.od=so.value==='custom'?(parseFloat($('inOD').value)||26):parseFloat(so.value);
  cfg.gear=sg.value==='custom'?(parseFloat($('inGear').value)||4):parseFloat(sg.value);
  cfg.lines=parseInt($('selLines').value)||1;
  save();resetRun();
}
['selOD','inOD','selGear','inGear','selLines'].forEach(id=>$(id).addEventListener('change',readCfg));

document.querySelectorAll('#tabs button').forEach(b=>b.onclick=()=>{cfg.unit=b.dataset.u;save();tabs();render(lastC);draw()});
function tabs(){document.querySelectorAll('#tabs button').forEach(b=>b.classList.toggle('on',b.dataset.u===cfg.unit))}
tabs();

function setMode(m){
  cfg.mode=m;save();
  $('viewSpeed').style.display=m==='speed'?'':'none';
  $('viewTach').style.display=m==='tach'?'':'none';
  $('viewLab').style.display=m==='lab'?'':'none';
  $('viewGar').style.display=m==='gar'?'':'none';
  $('viewAuto').style.display=m==='auto'?'':'none';
  if(m==='auto'&&window.autoShow)window.autoShow();
  if(m==='gar'&&window.garShow)window.garShow();
  document.querySelectorAll('#modes button').forEach(b=>b.classList.toggle('on',b.dataset.m===m));
  if(m==='tach')tLogPoll();
  if(m==='lab'&&window.labShow)window.labShow();
  draw();tqDraw();tDraw();
}
document.querySelectorAll('#modes button').forEach(b=>b.onclick=()=>setMode(b.dataset.m));

function resetRun(){nZero=lastN;tRef=lastT;peakV=0;peakM=0;hist=[];log=[]}
$('reset').onclick=resetRun;

function dl(name,text){
  const a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob([text],{type:'text/csv'}));
  a.download=name;a.click();
  setTimeout(()=>URL.revokeObjectURL(a.href),1000);
}
$('csv').onclick=()=>dl(`toolkit_${cfg.od}mm_${cfg.gear}to1.csv`,
  't_s,pulse_hz,tire_rpm,speed_kmh,motor_rpm\n'+log.map(r=>r.map(v=>v.toFixed(3)).join(',')).join('\n'));

$('sens').onclick=()=>fetch('/sensor?on='+(sensorOn?0:1)).catch(()=>{});

let sensT=-1,sensBusy=0;
$('selSens').onchange=()=>{
  sensBusy=Date.now()+1500;
  fetch('/senstype?v='+$('selSens').value).then(r=>{if(!r.ok)r.text().then(alert)}).catch(()=>{}).then(()=>{sensBusy=Date.now()+300});
};
function sensTick(d){
  if(d.s===undefined)return;
  if(d.s!==sensT&&Date.now()>sensBusy){sensT=d.s;$('selSens').value=String(d.s)}
  const q=d.s===1;
  $('sigBox').style.display=$('sigTip').style.display=q?'':'none';
  if(!q)return;
  const pc=Math.round((d.b-d.l)/40.95),e=$('sig');
  e.textContent=!sensorOn?'Sensor off':pc<8?'No line seen. Roll the tire':(pc<25?'Weak ':'Good ')+pc+'%';
  e.style.color=!sensorOn||pc<8?'':pc<25?'#ffb020':'#3ddc97';
}

function calc(hz){
  const rps=hz/cfg.lines, circ=Math.PI*cfg.od/1000;
  return {hz,rpm:rps*60,v:rps*circ,motor:rps*60*cfg.gear};
}

function render(c){
  const u=U[cfg.unit];
  $('spd').textContent=(c.v*u.f).toFixed(u.d);
  $('spdU').textContent=u.l;
  $('rpm').textContent=Math.round(c.rpm).toLocaleString();
  $('mrpm').textContent=Math.round(c.motor).toLocaleString();
  $('pk').textContent=(peakV*u.f).toFixed(u.d)+' '+u.l;
  $('pkm').textContent=Math.round(peakM).toLocaleString();
  $('hz').textContent=c.hz.toFixed(1)+' Hz';
  $('dist').textContent=(((lastN-nZero)/cfg.lines)*Math.PI*cfg.od/1000).toFixed(1)+' m';
}

function prep(id){
  const cv=$(id),x=cv.getContext('2d'),dpr=window.devicePixelRatio||1;
  const w=cv.clientWidth,h=cv.clientHeight;
  if(!w||!h)return null;
  if(cv.width!==Math.round(w*dpr)||cv.height!==Math.round(h*dpr)){cv.width=Math.round(w*dpr);cv.height=Math.round(h*dpr)}
  x.setTransform(dpr,0,0,dpr,0,0);x.clearRect(0,0,w,h);
  x.font='11px system-ui';x.fillStyle='#8b96a5';x.strokeStyle='#2a323e';x.lineWidth=1;
  return {x,w,h};
}
function lineChart(id,data,scale,mx,left,fmt){
  const g=prep(id);if(!g)return;const {x,w,h}=g;
  for(let i=0;i<=4;i++){
    const y=h-14-(h-24)*i/4;
    x.beginPath();x.moveTo(left,y);x.lineTo(w,y);x.stroke();
    x.fillText(fmt(mx*i/4),0,y+4);
  }
  if(data.length<2)return;
  x.strokeStyle='#3ddc97';x.lineWidth=2;x.beginPath();
  data.forEach((v,i)=>{
    const px=left+(w-left)*i/(HIST-1),py=h-14-(h-24)*(v*scale/mx);
    i?x.lineTo(px,py):x.moveTo(px,py);
  });
  x.stroke();
}
function draw(){
  if(cfg.mode!=='speed')return;
  const f=U[cfg.unit].f;
  let mx=5;for(const v of hist)if(v*f>mx)mx=v*f;mx*=1.15;
  lineChart('chart',hist,f,mx,34,v=>v.toFixed(0));
}

const es=new EventSource('http://'+location.hostname+':81/events');
es.onopen=()=>$('dot').classList.add('ok');
es.onerror=()=>$('dot').classList.remove('ok');
es.onmessage=e=>{
  let d;try{d=JSON.parse(e.data)}catch(err){return}
  lastMsg=Date.now();$('dot').classList.add('ok');
  lastN=d.n;lastT=d.t;
  d.ts=(d.p||[]).map(tqTsec);                                                 // pulse times in seconds, counted once
  if(d.n<nZero)nZero=0;                       // sensor was restarted
  sensorOn=!!d.on;
  const b=$('sens');b.textContent=sensorOn?T('sOn'):T('sOff');b.className=sensorOn?'on':'off';
  if(d.w!==undefined){const tw=+d.w;if(lastTrips!==null&&tw>lastTrips)warnUntil=Date.now()+4000;lastTrips=tw}
  $('warn').style.display=Date.now()<warnUntil?'block':'none';
  sensTick(d);
  {const v=+d.v,e=$('volt');window.boardV=v>0.05?v:NaN;e.style.display=v>=0?'':'none';if(v>=0)e.textContent=v.toFixed(2)+' V';}
  const c=calc(sensorOn?d.hz:0);lastC=c;
  if(c.v>peakV)peakV=c.v;
  if(c.motor>peakM)peakM=c.motor;
  hist.push(c.v);if(hist.length>HIST)hist.shift();
  if(log.length<MAXLOG)log.push([(d.t-tRef)/1000,c.hz,c.rpm,c.v*3.6,c.motor]);
  if(cfg.mode==='speed'){render(c);draw()}
  tqTick(d);tachTick(d);
  if(window.labTick)window.labTick(d);
};
setInterval(()=>{if(Date.now()-lastMsg>1500)$('dot').classList.remove('ok')},500);
window.addEventListener('resize',()=>{draw();tqDraw();tDraw()});

const esc=x=>String(x).replace(/[&<>\x22\x27]/g,c=>'&#'+c.charCodeAt(0)+';');

// ---- Torque tests: spin-up method (torque = inertia x angular acceleration) ----
const TQN=4;                          // consecutive pulses used for each acceleration estimate
function loadJ(k,def){const o=Object.assign({},def);try{Object.assign(o,JSON.parse(localStorage.getItem(k)||'{}'))}catch(e){}return o}
function saveJ(k,o){try{localStorage.setItem(k,JSON.stringify(o))}catch(e){}}

// One engine per tab. sp = {pre, mode, idle, csv, minSpan, ppr(), gear(), inertia(), scale()}
//   minSpan  each acceleration estimate covers at least this many seconds of pulses (0 = just TQN pulses).
//            A longer window averages out timer noise, which matters at high pulse rates.
//   ppr()  pulses per revolution of the part the sensor watches (tyre or flywheel)
//   gear() motor turns per turn of that part (4.2 for a car, 1 for a flywheel on the shaft)
function mkTq(sp){
  const E={armed:false,started:false,pulseAt:0,prev:null,pts:[],curve:[],peak:0,peakR:0,top:0,msg:sp.idle};
  const el=s=>$(sp.pre+s);
  E.setMsg=k=>{E.msg=k;el('Msg').textContent=T(k)};
  E.clear=()=>{E.pts=[];E.curve=[];E.peak=0;E.peakR=0;E.top=0;E.prev=null};
  E.step=t=>{                          // one new pulse at time t (seconds)
    if(!E.armed){E.prev=t;return}
    if(E.prev!==null&&t>E.prev){
      const w=2*Math.PI/(sp.ppr()*(t-E.prev));          // rad/s of the watched part over this interval
      E.pts.push([(t+E.prev)/2,w]);
      if(E.pts.length>64)E.pts.shift();
      E.started=true;
      if(E.pts.length>=TQN){
        let k=TQN;
        while(k<E.pts.length&&E.pts[E.pts.length-1][0]-E.pts[E.pts.length-k][0]<sp.minSpan)k++;
        const win=E.pts.slice(-k),n=win.length,g=sp.gear();
        const mt=win.reduce((s,p)=>s+p[0],0)/n,mw=win.reduce((s,p)=>s+p[1],0)/n;
        let num=0,den=0;
        win.forEach(p=>{num+=(p[0]-mt)*(p[1]-mw);den+=(p[0]-mt)*(p[0]-mt)});
        const alpha=den>0?num/den:0;                    // rad/s^2
        const mrpm=mw*g*60/(2*Math.PI);                 // motor RPM
        const tqv=sp.inertia()*alpha/g*1e6;             // micro newton metres at the motor shaft
        if(alpha>0&&E.curve.length<5000){E.curve.push([mrpm,tqv]);if(tqv>E.peak){E.peak=tqv;E.peakR=mrpm}}
        if(mrpm>E.top)E.top=mrpm;
      }
    }
    E.prev=t;
  };
  E.show=()=>{
    const s=sp.scale();
    el('Tl').textContent=E.peak>0?Math.round(E.peak*s).toLocaleString():'--';
    el('Tlm').textContent=E.peak>0?(E.peak*s/1000).toFixed(2)+' mN·m':'--';
    el('PkR').textContent=E.peak>0?Math.round(E.peakR).toLocaleString()+' RPM':'--';
    el('Top').textContent=E.top>0?Math.round(E.top).toLocaleString()+' RPM':'--';
  };
  E.draw=()=>{
    if(cfg.mode!==sp.mode)return;
    const g=prep(sp.pre+'Chart');if(!g)return;const {x,w,h}=g;
    const s=sp.scale(),mxR=Math.max(5000,E.top*1.05),mxT=Math.max(500,E.peak*s*1.15);
    for(let i=0;i<=4;i++){
      const y=h-16-(h-26)*i/4;
      x.beginPath();x.moveTo(44,y);x.lineTo(w,y);x.stroke();
      x.fillText(Math.round(mxT*i/4),0,y+4);
    }
    x.fillText('RPM 0',44,h-2);x.fillText(Math.round(mxR).toLocaleString(),w-44,h-2);
    x.fillStyle='#3ddc97';
    E.curve.forEach(p=>{x.fillRect(44+(w-44)*p[0]/mxR-2,h-16-(h-26)*Math.max(0,p[1]*s)/mxT-2,5,5)});
  };
  E.tick=()=>{
    if(E.armed&&E.started&&Date.now()-E.pulseAt>600){   // pulses stopped: run is over
      E.armed=false;E.started=false;
      E.setMsg(E.curve.length?'qDone':'qFail');
    }
    if(cfg.mode!==sp.mode)return;
    E.show();E.draw();
  };
  el('Arm').onclick=()=>{E.clear();E.armed=true;E.started=false;E.setMsg('qArmed')};
  el('Clr').onclick=()=>{E.armed=false;E.started=false;E.clear();E.show();E.draw();E.setMsg(sp.idle)};
  el('Csv').onclick=()=>dl(sp.csv,'motor_rpm,torque_uNm\n'+E.curve.map(p=>p[0].toFixed(0)+','+(p[1]*sp.scale()).toFixed(0)).join('\n'));
  return E;
}

// Car torque test (speed tester tab): wheel inertia
const tq=loadJ('ptk_tq',{mass:4,wh:4,k:0.75,scale:1});
const tqSave=()=>saveJ('ptk_tq',tq);
function tqInertia(){const r=cfg.od/2000;return tq.wh*tq.k*(tq.mass/1000)*r*r}   // kg*m^2 of the driven wheels
$('qMass').value=tq.mass;
$('qMass').onchange=()=>{tq.mass=parseFloat($('qMass').value)||0;tqSave()};
$('qScale').value=tq.scale;
$('qScale').onchange=()=>{tq.scale=parseFloat($('qScale').value)>0?parseFloat($('qScale').value):1;$('qScale').value=tq.scale;tqSave();TQ.speed.show();TQ.speed.draw()};
$('qWh').value=String(tq.wh);$('qWh').onchange=()=>{tq.wh=parseInt($('qWh').value)||4;tqSave()};
$('qK').value=String(tq.k);$('qK').onchange=()=>{tq.k=parseFloat($('qK').value)||0.75;tqSave()};

const TQ={};
TQ.speed=mkTq({pre:'q',mode:'speed',idle:'qIdle',minSpan:0,csv:'toolkit_torque.csv',ppr:()=>cfg.lines,gear:()=>cfg.gear,inertia:tqInertia,scale:()=>tq.scale});
function tqShow(){TQ.speed.show()}
function tqDraw(){TQ.speed.draw()}

let tqLast=null,tqAcc=0;
function tqTsec(m){                   // unwrap 32-bit microseconds to seconds
  if(tqLast===null){tqLast=m;tqAcc=0}else{tqAcc+=((m-tqLast)>>>0);tqLast=m}
  return tqAcc/1e6;
}
function tqTick(d){
  (d.ts||[]).forEach(t=>{
    const now=Date.now();
    TQ.speed.pulseAt=now;
    TQ.speed.step(t);
  });
  TQ.speed.tick();
  if(cfg.mode==='speed')$('qRpm').textContent=Math.round((sensorOn?d.hz:0)/cfg.lines*60*cfg.gear).toLocaleString();
}

// ---- Motor RPM ----
let tc={ppr:1};
try{Object.assign(tc,JSON.parse(localStorage.getItem('ptk_tach')||'{}'))}catch(e){}
const tcSave=()=>{try{localStorage.setItem('ptk_tach',JSON.stringify(tc))}catch(e){}};
let tHist=[],tPeak=0,tRec=0,tSize=0;
$('tPpr').value=tc.ppr;
$('tPpr').onchange=()=>{tc.ppr=Math.max(1,parseFloat($('tPpr').value)||1);$('tPpr').value=tc.ppr;tcSave();tPeak=0;tHist=[]};
$('tPkRst').onclick=()=>{tPeak=0};
function tachTick(d){
  const hz=sensorOn?d.hz:0,rpm=hz*60/tc.ppr;
  if(rpm>tPeak)tPeak=rpm;
  tHist.push(rpm);if(tHist.length>HIST)tHist.shift();
  if(cfg.mode!=='tach')return;
  $('tRpm').textContent=Math.round(rpm).toLocaleString();
  $('tPk').textContent=Math.round(tPeak).toLocaleString();
  $('tHz').textContent=hz.toFixed(1)+' Hz';
  tDraw();
}
function tDraw(){
  if(cfg.mode!=='tach')return;
  let mx=1000;for(const v of tHist)if(v>mx)mx=v;mx=Math.ceil(mx*1.1/1000)*1000;
  lineChart('tChart',tHist,1,mx,44,v=>Math.round(v).toLocaleString());
}
$('tLogBtn').onclick=async()=>{
  if(!tRec&&tSize>0&&!confirm(T('cOver')))return;
  try{await fetch('/log?v='+(tRec?0:1)+'&ppr='+tc.ppr)}catch(e){}
  tLogPoll();
};
$('tClr').onclick=async()=>{
  if(!confirm(T('cDel')))return;
  try{await fetch('/logclear')}catch(e){}
  tLogPoll();
};
async function tLogPoll(){
  try{
    const t=(await (await fetch('/logstate')).text()).trim().split(',');
    tRec=+t[0];tSize=+t[1];const rows=+t[2],full=+t[3],fs=+t[4];
    const kb=(tSize/1024).toFixed(1),ls=$('tLs'),bl=$('tLogBtn');
    if(!fs)ls.textContent=T('lsNoFs');
    else if(tRec)ls.innerHTML='<b style="color:var(--bad)">&#9679; '+T('lsRec')+'</b> &nbsp;'+rows+' '+T('lsRows')+' &middot; '+kb+' KB';
    else if(full)ls.textContent=T('lsFull')+' ('+kb+' KB)';
    else ls.textContent=tSize>0?T('lsSaved')+' '+kb+' KB':T('lsNone');
    bl.textContent=tRec?T('logStop'):T('logStart');
    bl.className=tRec?'rec':'';
  }catch(e){}
}
setInterval(()=>{if(cfg.mode==='tach')tLogPoll()},1000);

// ---- Motor lab: torque test from inertia, calibration, break-in coach, history ----
(function(){
const $=id=>document.getElementById('m_'+id);

const TAU=2*Math.PI, GCM=10.197162; // mN·m -> g·cm
let cfg={ppr:1,am:8,ad:14,k:0.5,cm:0,cd:0,mr:100000,I:1.96e-7,hz:1e6,hw:0,max:0,ssid:''};
const N=7500; // 30 s of 4 ms frames
const tB=new Float64Array(N),rB=new Float32Array(N),qB=new Float32Array(N);
let head=0,cnt=0,lastSeq=-1,lost=0,fpsCnt=0,peak=0,paused=false,devState=0,sensorOn=true;
let rec=null,ws=null,lastRun=null,lastGlitch=0,gates=[],lastResult=null,calA=null,calB=null,calRes=null;

function toast(t){const e=$('toast');e.textContent=t;e.classList.add('show');clearTimeout(e._t);e._t=setTimeout(()=>e.classList.remove('show'),2600);}
function fmt(v,d){return typeof v==='number'&&isFinite(v)?v.toFixed(d):'—';}

// ---------------- Pulse feed (from the board stream) ----------------
// The board sends every pulse time (microseconds). Here they are turned into the
// same 4 ms samples (rpm and live torque) the motor tests need.
const STOP_S=0.6,RUN_END_S=0.8,FAST_REV_S=0.02,ERING=1024,EM=ERING-1,RUN_MAX=200000;
const ering=new Float64Array(ERING);
let eCnt=0,eLast=0,haveEdge=false,glitch=0;
let anchM=null,anchS=0,gridS=null,labN=0,msgCnt=0;
let pend=[],pi=0;
let testState=0,recBuf=[];
let liveRpm=0,lastSeen=0,lastOmega=0,lastOmegaT=0,haveOmega=false,torqueF=0;
let gTimer=0,gCnt=0,gT=0,gHave=false;
let boardOnline=null,lastMsgWall=0;

function minPeriodS(){return 60/(cfg.mr*(cfg.ppr|0||1));}

// One pulse: reject chatter (hard floor from Max rpm, then a smart filter above 3000 rpm)
function accept(s){
  const p=cfg.ppr|0||1;
  if(haveEdge&&(s-eLast)<STOP_S){
    const dt=s-eLast;
    let bad=dt<minPeriodS();
    if(!bad&&eCnt>p){
      const rev=eLast-ering[(eCnt-1-p)&EM];
      if(rev<FAST_REV_S&&dt*p<rev*0.45)bad=true;
    }
    if(bad){glitch++;return false;}
  }
  eLast=s;haveEdge=true;ering[eCnt&EM]=s;eCnt++;
  return true;
}
function ingest(g){
  while(pi<pend.length&&pend[pi]<=g){
    const s=pend[pi++];
    if(accept(s)){
      if(testState===1){testState=2;}
      if(testState===2&&recBuf.length<RUN_MAX)recBuf.push(s);
    }
  }
  if(pi>2000){pend=pend.slice(pi);pi=0;}
}
// One 4 ms sample: de-jittered rpm (median of 3 revolutions) and live torque I x alpha
function frameAt(g){
  const p=cfg.ppr|0||1,c=eCnt;
  let r1=0,r2=0,r3=0,eMid=0;
  if(c>3*p){
    const e0=ering[(c-1)&EM],e1=ering[(c-1-p)&EM],e2=ering[(c-1-2*p)&EM],e3=ering[(c-1-3*p)&EM];
    r1=e0-e1;r2=e1-e2;r3=e2-e3;eMid=e1;
  }
  let tRev=0;
  if(r1>0&&r2>0&&r3>0)tRev=[r1,r2,r3].sort((a,b)=>a-b)[1];
  let since=g-eLast;if(since<0)since=0;
  const valid=haveEdge&&tRev>0&&r1<STOP_S&&tRev<STOP_S&&since<STOP_S;
  let rpm=0;
  if(valid){
    rpm=60/tRev;
    if(since*p>1.5*tRev){const cap=60/(p*since);if(cap<rpm)rpm=cap;}
  }
  if(valid&&c!==lastSeen){
    const omega=TAU/tRev,tMid=eMid-r2/2;
    if(haveOmega){
      const dt=tMid-lastOmegaT;
      if(dt>0&&dt<0.2){const tq=cfg.I*(omega-lastOmega)/dt,a=dt/(0.016+dt);torqueF+=a*(tq-torqueF);}
    }
    lastOmega=omega;lastOmegaT=tMid;haveOmega=true;lastSeen=c;
  }else if(!valid){torqueF*=0.85;haveOmega=false;lastSeen=c;}
  return [rpm,torqueF*1000];
}
// Precision rpm: whole revolutions counted over a 1 s gate, divided by their exact time
function gate(){
  const pp=cfg.ppr|0||1,c=eCnt;
  let tb=0,cb=0,ok=false;
  if(gHave&&liveRpm>0&&c>gCnt+pp&&(c-gCnt)<1000000){
    const k=(((c-1-gCnt)/pp)|0)*pp;cb=gCnt+k;tb=ering[cb&EM];ok=true;
  }else if(c>0){cb=c-1;tb=ering[cb&EM];}
  let rp=0;
  if(ok&&tb!==gT){rp=60*((cb-gCnt)/pp)/(tb-gT);}
  onPrec(rp);
  gHave=(c>0&&liveRpm>0);gCnt=cb;gT=tb;
}
function pushFrame(t,rpm,tq){
  tB[head]=t;rB[head]=rpm;qB[head]=tq;head=(head+1)%N;if(cnt<N)cnt++;
  fpsCnt++;
  if(rpm>peak)peak=rpm;
  if(rec)rec.push(Math.round(t*1000)+','+rpm.toFixed(1)+','+(tq*1000).toFixed(2));
  if(BI.st!=='off')biFrame(t,rpm);
}
// Called by the page for every board message
function labTick(d){
  msgCnt++;lastMsgWall=Date.now();
  const x=(d.t*1000)>>>0;
  if(anchM===null){anchM=x;anchS=0;}
  sensorOn=!!d.on;
  if(d.n<labN||!sensorOn){haveEdge=false;pend=[];pi=0;}
  labN=d.n;
  if(sensorOn)(d.p||[]).forEach(m=>{pend.push(anchS+(((m-anchM)|0)/1e6));});
  const sNow=anchS+(((x-anchM)|0)/1e6);
  if(sNow>anchS){anchM=x;anchS=sNow;}
  if(gridS===null){gridS=sNow;gTimer=sNow;}
  const limit=sNow-0.003;
  let g=gridS;
  while(g+0.004<=limit){
    g+=0.004;
    ingest(g);
    const f=frameAt(g);
    liveRpm=f[0];
    pushFrame(g,f[0],f[1]);
    if(g-gTimer>=1){gTimer=g;gate();}
    if(testState===2&&(g-eLast>RUN_END_S||recBuf.length>=RUN_MAX))finishTest();
  }
  gridS=g;
  $('sGl').textContent=glitch;
  if(d.w!==undefined)$('pLost').textContent=d.w+' chatter trips';
}
window.labTick=labTick;

// ---------------- Test control ----------------
function armTest(){
  if(!sensorOn){toast('Turn the sensor ON first (top right).');return;}
  if(liveRpm>50){toast('Stop the motor before arming.');return;}
  recBuf=[];glitch=0;testState=1;
  setState(1,0);
}
function cancelTest(){testState=0;recBuf=[];setState(0,0);}
function finishTest(){
  testState=0;
  const ts=recBuf.map(s=>Math.round(s*1e6)>>>0);
  recBuf=[];
  lastGlitch=glitch;
  setState(0,0);
  lastRun=ts;
  lastResult=analyze(ts);
  showResult(lastResult,ts.length,true);
}

function onPrec(rp){
  biGate(rp);
  if(rp>0){gates.push(rp);if(gates.length>10)gates.shift();$('pRpm').textContent=rp.toFixed(1);}
  else{gates=[];$('pRpm').textContent='—';}
  if(gates.length>=2){const n=gates.length,mm=gates.reduce((a,b)=>a+b,0)/n,sd=Math.sqrt(gates.reduce((a,b)=>a+(b-mm)*(b-mm),0)/(n-1));
    $('pMean').textContent=mm.toFixed(1);$('pSd').textContent=sd.toFixed(1);}
  else{$('pMean').textContent='—';$('pSd').textContent='—';}
  // 4 ms ripple over the last second
  const k=Math.min(cnt,250);if(k>10){let s=0,s2=0;for(let j=1;j<=k;j++){const v=rB[(head-j+N)%N];s+=v;s2+=v*v;}const mu=s/k;$('pRip').textContent=mu>0?Math.sqrt(Math.max(0,s2/k-mu*mu)).toFixed(1):'—';}
}

function setState(s,run){
  const e=$('state');
  if(s===1){e.className='state armed';e.textContent='ARMED — switch the motor ON';}
  else if(s===2){e.className='state rec';e.textContent='Recording… '+run+' pulses. Hold full speed 3–5 s, then switch OFF and let it coast.';}
  else{e.className='state';e.textContent='Idle';}
  $('bArm').disabled=s!==0;
}

// ---------------- Live display ----------------
setInterval(()=>{
  $('pFps').textContent=fpsCnt+' samples/s';fpsCnt=0;
  const live=Date.now()-lastMsgWall<1500;
  $('pConn').className='pill '+(live?'on':'off');$('pConn').textContent=live?'live':'offline';
},1000);
setInterval(()=>{if(testState===2)setState(2,recBuf.length);},250);

setInterval(()=>{
  if(!cnt)return;
  const i=(head-1+N)%N;
  $('rpm').textContent=Math.round(rB[i]);
  $('sPeak').textContent=Math.round(peak);
  $('sTq').textContent=qB[i].toFixed(2);
  $('sRps').textContent=(rB[i]/60).toFixed(1);
  let s=0,k=Math.min(cnt,250);for(let j=1;j<=k;j++)s+=rB[(head-j+N)%N];
  $('sAvg').textContent=Math.round(s/k);
},100);

function drawLive(){
  requestAnimationFrame(drawLive);
  if(paused||!cnt||$('win').offsetParent===null)return;
  const win=+$('win').value, last=tB[(head-1+N)%N];
  let k=0;while(k<cnt&&last-tB[(head-1-k+N)%N]<=win)k++;
  const x=new Float64Array(k),y=new Float32Array(k),q=new Float32Array(k);
  let ymax=1000,qmax=0.1;
  for(let j=0;j<k;j++){const i=(head-k+j+N)%N;x[j]=tB[i]-last;y[j]=rB[i];q[j]=qB[i];if(y[j]>ymax)ymax=y[j];const a=Math.abs(q[j]);if(a>qmax)qmax=a;}
  const series=[{x,y,color:'#39d0ff',width:1.6,label:'rpm'}];
  const showTq=$('showTq').checked;
  if(showTq)series.push({x,y:q,color:'#ff7ad9',width:1.2,axis:2,label:'torque mN·m'});
  plot($('cLive'),{series,xMin:-win,xMax:0,xExact:true,yMin:0,yMax:ymax*1.08,
    y2:showTq,y2Min:-qmax*1.15,y2Max:qmax*1.15,xLabel:'seconds',yLabel:'rpm',y2Label:'mN·m'});
}

// ---------------- Plotting ----------------
function nice(min,max,n){
  if(!(max>min))max=min+1;
  const st0=(max-min)/n,mag=Math.pow(10,Math.floor(Math.log10(st0))),r=st0/mag;
  const step=(r<1.5?1:r<3?2:r<7?5:10)*mag;
  const lo=Math.floor(min/step)*step,hi=Math.ceil(max/step)*step,ticks=[];
  for(let v=lo;v<=hi+step*1e-6;v+=step)ticks.push(+v.toPrecision(10));
  return{lo,hi,step,ticks};
}
function tickTxt(v,step){const d=Math.max(0,-Math.floor(Math.log10(step)+1e-9));return Math.abs(v)>=10000?(v/1000).toFixed(d>0?1:0)+'k':v.toFixed(d);}
function plot(cv,o){
  const dpr=window.devicePixelRatio||1,W=cv.clientWidth,H=cv.clientHeight;
  if(!W||!H)return;
  if(cv.width!==Math.round(W*dpr)||cv.height!==Math.round(H*dpr)){cv.width=Math.round(W*dpr);cv.height=Math.round(H*dpr);}
  const c=cv.getContext('2d');c.setTransform(dpr,0,0,dpr,0,0);c.clearRect(0,0,W,H);
  const L=50,R=o.y2?48:12,T=22,B=30,pw=W-L-R,ph=H-T-B;
  const xa=nice(o.xMin,o.xMax,6);
  if(o.xExact){xa.lo=o.xMin;xa.hi=o.xMax;xa.ticks=xa.ticks.filter(v=>v>=o.xMin-1e-9&&v<=o.xMax+1e-9);}
  const ya=nice(o.yMin,o.yMax,5),y2a=o.y2?nice(o.y2Min,o.y2Max,5):null;
  const X=v=>L+(v-xa.lo)/(xa.hi-xa.lo)*pw;
  const Y=v=>T+ph-(v-ya.lo)/(ya.hi-ya.lo)*ph;
  const Y2=y2a?(v=>T+ph-(v-y2a.lo)/(y2a.hi-y2a.lo)*ph):Y;
  c.font='11px system-ui,sans-serif';c.lineWidth=1;
  c.strokeStyle='#222b36';c.fillStyle='#8b97a5';
  c.textAlign='right';c.textBaseline='middle';
  for(const v of ya.ticks){const py=Math.round(Y(v))+.5;c.beginPath();c.moveTo(L,py);c.lineTo(L+pw,py);c.stroke();c.fillText(tickTxt(v,ya.step),L-6,py);}
  if(y2a){c.textAlign='left';for(const v of y2a.ticks)c.fillText(tickTxt(v,y2a.step),L+pw+6,Y2(v));
    if(y2a.lo<0&&y2a.hi>0){c.strokeStyle='#3a2a3a';c.beginPath();c.moveTo(L,Y2(0));c.lineTo(L+pw,Y2(0));c.stroke();c.strokeStyle='#222b36';}}
  c.textAlign='center';c.textBaseline='top';
  for(const v of xa.ticks){const px=Math.round(X(v))+.5;c.beginPath();c.moveTo(px,T);c.lineTo(px,T+ph);c.stroke();c.fillText(tickTxt(v,xa.step),px,T+ph+5);}
  c.strokeStyle='#2a333f';c.strokeRect(L+.5,T+.5,pw,ph);
  if(o.xLabel){c.textAlign='right';c.fillText(o.xLabel,L+pw,T+ph+17);}
  c.save();c.beginPath();c.rect(L,T,pw,ph);c.clip();
  for(const s of o.series){
    const yf=s.axis===2?Y2:Y;c.strokeStyle=c.fillStyle=s.color;c.lineWidth=s.width||1.5;
    c.setLineDash(s.dash||[]);
    if(s.dots){for(let i=0;i<s.x.length;i++){const py=yf(s.y[i]);if(isFinite(py))c.fillRect(X(s.x[i])-1.6,py-1.6,3.2,3.2);}}
    else{c.beginPath();let f=true;for(let i=0;i<s.x.length;i++){const px=X(s.x[i]),py=yf(s.y[i]);if(!isFinite(py)){f=true;continue;}if(f){c.moveTo(px,py);f=false;}else c.lineTo(px,py);}c.stroke();}
  }
  c.restore();c.setLineDash([]);
  // legend
  let lx=L+4;c.textAlign='left';c.textBaseline='middle';
  for(const s of o.series){if(!s.label)continue;c.fillStyle=s.color;c.fillRect(lx,8,10,3);c.fillStyle='#c9d1d9';c.fillText(s.label,lx+14,10);lx+=c.measureText(s.label).width+28;}
  c.fillStyle='#8b97a5';c.textAlign='left';
  if(o.yLabel&&!o.series.some(s=>s.label)){c.fillText(o.yLabel,L+4,10);}
}

// ---------------- Analysis ----------------
function linreg(x,y){
  const n=x.length;if(n<2)return null;
  let sx=0,sy=0,sxx=0,sxy=0,syy=0;
  for(let i=0;i<n;i++){sx+=x[i];sy+=y[i];sxx+=x[i]*x[i];sxy+=x[i]*y[i];syy+=y[i]*y[i];}
  const d=n*sxx-sx*sx;if(d===0)return null;
  const m=(n*sxy-sx*sy)/d,c=(sy-m*sx)/n,st=syy-sy*sy/n;
  let se=0;for(let i=0;i<n;i++){const e=y[i]-(m*x[i]+c);se+=e*e;}
  const Sx=sxx0(x,sx/n);
  return{m,c,r2:st>0?1-se/st:1,sem:n>2&&Sx>0?Math.sqrt(se/(n-2)/Sx):NaN,n};
}
function sxx0(x,mx){let s=0;for(const v of x)s+=(v-mx)*(v-mx);return s;}
function median(a){const b=Array.from(a).sort((p,q)=>p-q),n=b.length;return n?(n%2?b[(n-1)/2]:(b[n/2-1]+b[n/2])/2):0;}
function smooth(a,k){const h=k>>1,o=new Array(a.length);for(let i=0;i<a.length;i++){let s=0,c=0;for(let j=Math.max(0,i-h);j<=Math.min(a.length-1,i+h);j++){s+=a[j];c++;}o[i]=s/c;}return o;}
function slopeAt(T,W,i,h,lo0,hi0){const lo=Math.max(lo0,i-h),hi=Math.min(hi0,i+h);if(hi-lo<2)return NaN;const r=linreg(T.slice(lo,hi+1),W.slice(lo,hi+1));return r?r.m:NaN;}

function analyze(ts){
  const P=cfg.ppr,I=cfg.I,warn=[],n=ts.length;
  if(n<P+12)return{err:'Only '+n+' pulses recorded. Check the sensor sees the tape, then try again.'};
  // timestamps are in ticks of cfg.hz (1 MHz interrupt or 80 MHz hardware); unwrap 32-bit
  const hz=cfg.hz||1e6,t=new Array(n);t[0]=0;for(let i=1;i<n;i++)t[i]=t[i-1]+((ts[i]-ts[i-1])>>>0)/hz;
  // angular speed over each full revolution
  const T=[],Wr=[];
  for(let i=P;i<n;i++){const dt=t[i]-t[i-P];if(dt>0){T.push((t[i]+t[i-P])/2);Wr.push(TAU/dt);}}
  // de-jitter: median of 3 neighbouring revolutions
  const Wraw=Wr.slice();for(let i=1;i<Wr.length-1;i++){const x=Wraw[i-1],y=Wraw[i],z=Wraw[i+1];Wr[i]=Math.max(Math.min(x,y),Math.min(Math.max(x,y),z));}
  const Ws=smooth(Wr,5);let max=0;for(const v of Ws)if(v>max)max=v;
  let a=-1,b=-1;for(let i=0;i<Ws.length;i++)if(Ws[i]>=0.98*max){if(a<0)a=i;b=i;}
  const w0=median(Wr.slice(a,b+1)),plateau=T[b]-T[a];
  const base={T,Wr,w0,a,b,n};
  if(plateau<0.3)warn.push('Full speed held only '+Math.round(plateau*1000)+' ms. Hold 3–5 s so the motor fully settles.');
  if(Wr[0]>0.3*w0)warn.push('First reading was already '+Math.round(Wr[0]/w0*100)+'% of full speed. Arm with the motor stopped.');
  // spin-up fit: w(t)=w0(1-e^-(t-t0)/tau)  ->  ln(1-w/w0) = c - t/tau
  const ux=[],uy=[];
  for(let i=0;i<a;i++){const r=Wr[i]/w0;if(r>0.1&&r<0.9){ux.push(T[i]);uy.push(Math.log(1-r));}}
  if(ux.length<4)return Object.assign(base,{err:'Only '+ux.length+' spin-up points (need 4+). Add more tape strips (PPR) or test at a lower voltage so the spin-up lasts longer.'});
  const fit=linreg(ux,uy),tau=-1/fit.m;
  if(!(tau>0))return Object.assign(base,{err:'Spin-up fit failed — the signal looks noisy.'});
  if(fit.r2<0.95)warn.push('Spin-up fit R² '+fit.r2.toFixed(3)+': noisy signal, sagging battery or power ramping up.');
  if(ux.length<8)warn.push('Only '+ux.length+' spin-up points. More tape strips will tighten the result.');
  const stall=I*w0/tau; // N·m (net, from acceleration)
  // measured torque points during spin-up
  const su={w:[],q:[]};
  for(let i=0;i<a;i++){const s=slopeAt(T,Wr,i,2,0,a);if(isFinite(s)){su.w.push(Wr[i]);su.q.push(I*s);}}
  // power-ramp check: a sudden switch-on gives the MOST torque at the start
  {let m=0,pr=0,c=0;for(let i=0;i<su.w.length;i++){if(su.w[i]>0.1*w0&&su.w[i]<0.35*w0){m+=su.q[i];pr+=I*(w0-su.w[i])/tau;c++;}}
   if(c>=3&&m<0.8*pr)warn.push('Power seems to come on as a RAMP (soft-start / PWM / current limit): torque at low rpm is '+Math.round(100*m/pr)+'% of what a sudden switch-on gives. Stall torque will read LOW. Use a battery + switch, or turn off soft-start.');
   base.rampPct=c>=3?Math.round(100*m/pr):null;}
  // coast-down: friction torque = -I*alpha
  const cw=[],cq=[],cdec=[];
  for(let i=b+1;i<Wr.length;i++){const r=Wr[i]/w0;if(r<0.95&&r>0.05){const s=slopeAt(T,Wr,i,4,b+1,Wr.length-1);if(isFinite(s)&&s<0){cw.push(Wr[i]);cq.push(-I*s);cdec.push(-s);}}}
  let fr=null;
  if(cw.length>=8)fr=linreg(cw,cq);
  else warn.push('No coast-down captured. Switch the motor OFF and let it spin down freely to measure friction.');
  const c0=fr?Math.max(0,fr.c):0,c1=fr?fr.m:0;
  const fricFull=fr?Math.max(0,c0+c1*w0):NaN;
  const gross=stall+c0;
  let pGross=0;for(let j=0;j<=200;j++){const w=w0*j/200,p=(I*(w0-w)/tau+c0+c1*w)*w;if(p>pGross)pGross=p;}
  // uncertainty (95%): inertia + spin-up fit + no-load speed
  const relI=inertiaRelUnc(), relTau=isFinite(fit.sem)?fit.sem/Math.abs(fit.m):0;
  const relW0=Wr.length>a?sdRel(Wr.slice(a,b+1))/Math.sqrt(Math.max(1,b-a+1)):0;
  const unc=2*Math.sqrt(relI*relI+relTau*relTau+relW0*relW0);
  return Object.assign(base,{warn,fit,tau,stall,su,cw,cq,cdec,fr,c0,c1,fricFull,gross,unc,relI,
    pNet:stall*w0/4,pGross,noLoad:w0*60/TAU});
}

function sdRel(a){const n=a.length;if(n<2)return 0;let m=0;for(const v of a)m+=v;m/=n;let s=0;for(const v of a)s+=(v-m)*(v-m);return Math.sqrt(s/(n-1))/m;}
// 1-sigma relative uncertainty of the inertia
function inertiaRelUnc(){
  const c=getCal();
  if(c&&Math.abs(c.k-cfg.k)<1e-3&&Math.abs(c.am-cfg.am)<1e-3&&Math.abs(c.ad-cfg.ad)<1e-3)return c.rel;
  // not calibrated: scale ±0.05 g, caliper ±0.03 mm, shape factor guess ±15%
  const rm=0.05/Math.max(0.1,cfg.am),rd=2*0.03/Math.max(1,cfg.ad);
  return Math.sqrt(rm*rm+rd*rd+0.15*0.15);
}
function getCal(){try{return JSON.parse(localStorage.getItem('ptk_cal')||'null');}catch(e){return null;}}

function showResult(r,np,save){
  const set=(id,v)=>$(id).textContent=v;
  ['rStall','rStallG','rUnc','rNoLoad','rPow','rFric','rGross','rTau','rT90','rR2'].forEach(id=>set(id,'—'));
  set('rPul',np+' / '+lastGlitch);
  let h='';
  if(r.err)h+='<p class="err">'+r.err+'</p>';
  if(r.warn)for(const w of r.warn)h+='<p class="warn">⚠ '+w+'</p>';
  $('resMsg').innerHTML=h;
  // rpm vs time chart
  if(r.T&&r.T.length){
    const rpm=r.Wr.map(w=>w*60/TAU);
    const series=[{x:r.T,y:rpm,color:'#39d0ff',dots:true,label:'measured rpm'}];
    if(!r.err){
      const t0=r.fit.c*r.tau,t1=r.T[r.b],fx=[],fy=[];
      for(let j=0;j<=120;j++){const tt=t0+(t1-t0)*j/120;fx.push(tt);fy.push(r.noLoad*(1-Math.exp(r.fit.c-tt/r.tau)));}
      series.push({x:fx,y:fy,color:'#ffd166',width:2,label:'spin-up fit'});
    }
    let ymax=0;for(const v of rpm)if(v>ymax)ymax=v;
    plot($('cRun'),{series,xMin:0,xMax:r.T[r.T.length-1],yMin:0,yMax:ymax*1.08,xLabel:'seconds',yLabel:'rpm'});
  }
  if(r.err){plot($('cTq'),{series:[],xMin:0,xMax:1,yMin:0,yMax:1});return;}
  const mN=v=>v*1000;
  set('rUnc',fmt(r.unc*100,1)+'%');
  if(r.relI>0.1)$('resMsg').innerHTML+='<p class="note">Most of the uncertainty is the guessed shape factor. Run the <b>Inertia calibration</b> once to bring it down to a few %.</p>';
  set('rStall',fmt(mN(r.stall),3));set('rStallG',fmt(mN(r.stall)*GCM,2));
  set('rNoLoad',Math.round(r.noLoad));set('rPow',fmt(r.pNet,3));
  set('rFric',fmt(mN(r.fricFull),3));set('rGross',r.fr?fmt(mN(r.gross),3):'—');
  set('rTau',fmt(r.tau*1000,1));set('rT90',fmt(r.tau*Math.LN10*1000,0));set('rR2',fmt(r.fit.r2,4));
  // torque & power vs rpm chart
  const k=60/TAU,series=[];
  series.push({x:r.su.w.map(w=>w*k),y:r.su.q.map(mN),color:'#ff7ad9',dots:true,label:'measured'});
  series.push({x:[0,r.noLoad],y:[mN(r.stall),0],color:'#ff7ad9',width:2,label:'torque'});
  if(r.fr){
    series.push({x:r.cw.map(w=>w*k),y:r.cq.map(mN),color:'#a78bfa',dots:true});
    series.push({x:[0,r.noLoad],y:[mN(r.c0),mN(r.fricFull)],color:'#a78bfa',width:1.5,dash:[5,4],label:'friction'});
  }
  const px=[],py=[];for(let j=0;j<=100;j++){const w=r.w0*j/100;px.push(w*k);py.push(r.stall*(1-w/r.w0)*w);}
  series.push({x:px,y:py,color:'#ffd166',width:2,axis:2,label:'power W'});
  let qmax=mN(r.stall);for(const v of r.su.q)if(mN(v)>qmax)qmax=mN(v);
  plot($('cTq'),{series,xMin:0,xMax:r.noLoad*1.05,yMin:0,yMax:qmax*1.12,y2:true,y2Min:0,y2Max:r.pNet*1.25,xLabel:'rpm',yLabel:'mN·m',y2Label:'W'});
  if(save)addHist({motor:$('label').value||'—',time:new Date().toLocaleString(),noLoad:Math.round(r.noLoad),
    stall:+mN(r.stall).toFixed(4),stallG:+(mN(r.stall)*GCM).toFixed(3),pw:+r.pNet.toFixed(4),
    fric:r.fr?+mN(r.fricFull).toFixed(4):'',unc:+(r.unc*100).toFixed(1),tau:+(r.tau*1000).toFixed(2),r2:+r.fit.r2.toFixed(4),
    ppr:cfg.ppr,am:cfg.am,ad:cfg.ad,k:cfg.k});
}

// ---------------- History ----------------
let hist=[];
try{hist=JSON.parse(localStorage.getItem('ptk_rpm_runs')||'[]');}catch(e){hist=[];}
function saveHist(){try{localStorage.setItem('ptk_rpm_runs',JSON.stringify(hist));}catch(e){}}
function addHist(h){hist.push(h);if(hist.length>200)hist.shift();saveHist();drawHist();}
function drawHist(){
  const tb=$('hist').tBodies[0];tb.innerHTML='';
  hist.slice().reverse().forEach((h,ri)=>{
    const i=hist.length-1-ri,tr=document.createElement('tr');
    tr.innerHTML='<td>'+(i+1)+'</td><td>'+esc(h.motor)+'</td><td>'+esc(h.time)+'</td><td>'+h.noLoad+'</td><td>'+h.stall+'</td><td>'+h.stallG+'</td><td>'+h.pw+'</td><td>'+h.fric+'</td><td>'+(h.unc!==undefined?h.unc+'%':'')+'</td><td>'+h.tau+'</td><td>'+h.r2+'</td><td><button data-i="'+i+'" style="padding:2px 8px">✕</button></td>';
    tb.appendChild(tr);
  });
  tb.querySelectorAll('button').forEach(b=>b.onclick=()=>{hist.splice(+b.dataset.i,1);saveHist();drawHist();});
  drawSumm();
}
// t-values for 95% confidence of a mean (n-1 degrees of freedom)
const TV=[0,12.71,4.30,3.18,2.78,2.57,2.45,2.36,2.31,2.26,2.23];
function drawSumm(){
  const g={};for(const h of hist){(g[h.motor]=g[h.motor]||[]).push(h);}
  const tb=$('summ').tBodies[0];tb.innerHTML='';
  const ms=a=>{const n=a.length,m=a.reduce((x,y)=>x+y,0)/n;const sd=n>1?Math.sqrt(a.reduce((x,y)=>x+(y-m)*(y-m),0)/(n-1)):NaN;return{n,m,sd};};
  for(const k in g){
    const s=ms(g[k].map(h=>+h.stall)),w=ms(g[k].map(h=>+h.noLoad)),fr=g[k].filter(h=>h.fric!=='').map(h=>+h.fric);
    const tv=s.n>1?(s.n-1<TV.length?TV[s.n-1]:1.96):NaN,ci=tv*s.sd/Math.sqrt(s.n);
    const tr=document.createElement('tr');
    tr.innerHTML='<td>'+esc(k)+'</td><td>'+s.n+'</td><td>'+s.m.toFixed(4)+'</td><td>'+fmt(s.sd,4)+'</td><td>'+fmt(100*s.sd/s.m,2)+'</td><td>'+fmt(ci,4)+'</td><td>'+Math.round(w.m)+'</td><td>'+fmt(w.sd,0)+'</td><td>'+(fr.length?ms(fr).m.toFixed(4):'—')+'</td>';
    tb.appendChild(tr);
  }
}
function download(name,text){const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([text],{type:'text/csv'}));a.download=name;document.body.appendChild(a);a.click();setTimeout(()=>{URL.revokeObjectURL(a.href);a.remove();},500);}
function stamp(){return new Date().toISOString().slice(0,19).replace(/[:T]/g,'-');}

// ---------------- Settings ----------------
function calcI(){const am=+$('fAm').value,ad=+$('fAd').value,k=+$('fK').value,cm=+$('fCm').value,cd=+$('fCd').value;
  return k*am/1000*Math.pow(ad/2000,2)+0.5*cm/1000*Math.pow(cd/2000,2);}
function showI(){$('fI').textContent='I = '+(calcI()*1e7).toFixed(3)+' g·cm²';}
function fillCfg(){
  $('fPpr').value=cfg.ppr;$('fMr').value=cfg.mr;$('fAm').value=cfg.am;$('fAd').value=cfg.ad;$('fK').value=cfg.k;$('fCm').value=cfg.cm;$('fCd').value=cfg.cd;
  if(document.activeElement!==$('wS'))$('wS').value=cfg.ssid||'';
  showI();
  $('iNote').textContent='Using I = '+(cfg.I*1e7).toFixed(3)+' g·cm², '+cfg.ppr+' strip'+(cfg.ppr>1?'s':'')+'/rev · pulses timed on the board';
  $('netInfo').textContent=(boardOnline===null?'':(boardOnline?'Board is on your WiFi network':'Board is running its own network'))+' · address '+location.host;
}
['fAm','fAd','fK','fCm','fCd'].forEach(id=>$(id).addEventListener('input',showI));

// ---------------- Buttons ----------------
$('bPeak').onclick=()=>{peak=0;};
$('bPause').onclick=()=>{paused=!paused;$('bPause').textContent=paused?'Resume':'Pause';};
$('bRec').onclick=()=>{
  if(!rec){rec=['t_ms,rpm,torque_uNm'];$('bRec').textContent='■ Stop & save';$('bRec').className='dan';}
  else{download('live-'+stamp()+'.csv',rec.join('\n'));toast((rec.length-1)+' samples saved');rec=null;$('bRec').textContent='● Record CSV';$('bRec').className='';}
};
$('bArm').onclick=armTest;
$('bCancel').onclick=cancelTest;
$('bHistCsv').onclick=()=>{
  if(!hist.length){toast('No runs yet');return;}
  const keys=['motor','time','noLoad','stall','stallG','pw','fric','unc','tau','r2','ppr','am','ad','k'];
  const head='motor,time,no_load_rpm,stall_mNm,stall_gcm,peak_W,friction_mNm,uncertainty95_pct,tau_ms,r2,ppr,armature_g,armature_mm,shape_k';
  download('torque-runs-'+stamp()+'.csv',[head].concat(hist.map(h=>keys.map(k=>'\x22'+String(h[k]).replace(/\x22/g,'\x22\x22')+'\x22').join(','))).join('\n'));
};
$('bRunCsv').onclick=()=>{
  if(!lastRun||!lastRun.length){toast('No run yet');return;}
  const P=cfg.ppr,hz=cfg.hz||1e6,k=1e6/hz,out=['pulse,t_us,rev_period_us,rpm'];let tt=0;
  for(let i=0;i<lastRun.length;i++){if(i>0)tt+=((lastRun[i]-lastRun[i-1])>>>0)*k;let per='',rpm='';if(i>=P){const pt=((lastRun[i]-lastRun[i-P])>>>0)*k;per=pt.toFixed(3);rpm=(60e6/pt).toFixed(2);}out.push(i+','+tt.toFixed(3)+','+per+','+rpm);}
  download('run-pulses-'+stamp()+'.csv',out.join('\n'));
};
$('bHistClr').onclick=()=>{if(confirm('Clear all saved runs?')){hist=[];saveHist();drawHist();}};
const clampN=(v,lo,hi,d)=>{v=parseFloat(v);if(!isFinite(v))v=d;return Math.min(hi,Math.max(lo,v));};
window.ptkJ=()=>cfg.I;
function computeI(){return cfg.k*cfg.am/1000*Math.pow(cfg.ad/2000,2)+0.5*cfg.cm/1000*Math.pow(cfg.cd/2000,2);}
function parseCfg(o){
  for(const k of ['ppr','am','ad','k','cm','cd','mr']){if(o[k]!==undefined&&o[k]!==null&&o[k]!==''&&isFinite(+o[k]))cfg[k]=+o[k];}
  cfg.ppr=Math.max(1,Math.min(16,Math.round(cfg.ppr)));
  cfg.I=computeI();
}
function syncPpr(){
  try{tc.ppr=cfg.ppr;tcSave();document.getElementById('tPpr').value=tc.ppr;}catch(e){}
}
function storeCfg(){
  const blob=JSON.stringify({ppr:cfg.ppr,am:cfg.am,ad:cfg.ad,k:cfg.k,cm:cfg.cm,cd:cfg.cd,mr:cfg.mr});
  try{localStorage.setItem('ptk_motor',blob);}catch(e){}
  syncPpr();
  return fetch('/labsave?m='+encodeURIComponent(blob));
}
function loadBoard(){
  try{parseCfg(JSON.parse(localStorage.getItem('ptk_motor')||'{}'));}catch(e){}
  fillCfg();
  fetch('/lab').then(r=>r.text()).then(t=>{
    const i=t.indexOf('\n');
    cfg.ssid=i<0?t:t.slice(0,i);
    const m=i<0?'':t.slice(i+1).trim();
    if(m){try{parseCfg(JSON.parse(m));syncPpr();}catch(e){}}
    fillCfg();
  }).catch(()=>{});
  fetch('/cfg').then(r=>r.text()).then(t=>{boardOnline=(t.trim()==='1');fillCfg();}).catch(()=>{});
}
$('bSave').onclick=()=>{
  if(testState!==0){toast('Finish the test first');return;}
  cfg.ppr=Math.round(clampN($('fPpr').value,1,16,cfg.ppr));
  cfg.mr=clampN($('fMr').value,1000,300000,cfg.mr);
  cfg.am=clampN($('fAm').value,0.1,500,cfg.am);
  cfg.ad=clampN($('fAd').value,1,200,cfg.ad);
  cfg.k=clampN($('fK').value,0.05,1.5,cfg.k);
  cfg.cm=clampN($('fCm').value,0,200,cfg.cm);
  cfg.cd=clampN($('fCd').value,0,200,cfg.cd);
  cfg.I=computeI();fillCfg();
  storeCfg().then(()=>toast('Saved to board')).catch(()=>toast('Saved in this browser only (board not reached)'));
};
$('bWifi').onclick=()=>{
  const s=$('wS').value.trim();if(!s){toast('Enter the WiFi name');return;}
  if(!confirm('Save and restart the board? It will join: '+s))return;
  fetch('/wifi?'+new URLSearchParams({ssid:s,pass:$('wP').value})).then(()=>toast('Restarting. Reconnect your phone to the same network')).catch(()=>toast('Restarting...'));
};

// ---------------- Update over WiFi ----------------
let upSlot='',upRoom=0,upBusy=false;
async function getVer(){
  const ab=new AbortController(),tm=setTimeout(()=>ab.abort(),3000);
  try{const r=await fetch('/ver',{signal:ab.signal,cache:'no-store'});if(!r.ok)throw 0;return (await r.text()).trim().split(',');}
  finally{clearTimeout(tm);}
}
function showVer(v){upSlot=v[1];upRoom=+v[3];$('upVer').textContent='Program built '+v[0];}
function upSay(t,c){$('upMsg').textContent=t;$('upMsg').style.color=c?'var(--'+c+')':'';}
getVer().then(showVer).catch(()=>{});
const upWait=ms=>new Promise(r=>setTimeout(r,ms));
async function upWatch(old){
  const t0=Date.now();
  while(Date.now()-t0<90000){
    await upWait(2000);
    let v;try{v=await getVer();}catch(e){continue;}
    if(v[1]===old){if(Date.now()-t0<8000)continue;showVer(v);upSay('The new program could not start, so the board went back to the old one.','er');return;}
    if(v[2]==='1'){upSay('New program is running. Checking it for a few seconds, keep the power on...','wa');continue;}
    showVer(v);upSay('Update finished. Reloading the page...','ok');setTimeout(()=>location.reload(),1500);return;
  }
  upSay('The board has not come back on this address. Check your phone is on the same network, then reload the page.','wa');
}
$('bUp').onclick=async()=>{
  if(upBusy)return;
  const f=$('upFile').files[0];
  if(!f){upSay('Choose the .ino.bin file first','wa');return;}
  if(/(bootloader|partitions|merged)\.bin$/i.test(f.name)){upSay('Wrong file. Choose the one ending in .ino.bin','er');return;}
  try{showVer(await getVer());}catch(e){upSay('The board is not answering. Check the WiFi.','er');return;}
  if(!upRoom){upSay('This partition scheme has no room for WiFi updates. Pick one with two app slots and upload by USB once.','er');return;}
  if(f.size>upRoom){upSay('That file is too big for the board ('+Math.round(f.size/1024)+' KB, limit '+Math.round(upRoom/1024)+' KB).','er');return;}
  if(liveRpm>50){upSay('Stop the motor first','wa');return;}
  if(!confirm('Update the board with '+f.name+'?'))return;
  upBusy=true;$('bUp').disabled=true;$('upBar').style.display='';$('upFill').style.width='0';
  const old=upSlot,fd=new FormData(),x=new XMLHttpRequest();
  fd.append('f',f,'program.bin');
  const end=()=>{upBusy=false;$('bUp').disabled=false;$('upBar').style.display='none';};
  x.open('POST','/update');x.setRequestHeader('X-Update-Pass',$('upPass').value.replace(/[^\x20-\x7e]/g,'?'));
  x.upload.onprogress=e=>{if(!e.lengthComputable)return;const p=Math.round(100*e.loaded/e.total);$('upFill').style.width=p+'%';upSay(p<100?'Sending '+p+'%. Keep this page open.':'Checking the file...');};
  x.onload=async()=>{
    if(x.status!==200){upSay('Not updated: '+(x.responseText||'error '+x.status),'er');end();return;}
    upSay('Installed. The board is restarting...','wa');await upWatch(old);end();
  };
  x.onerror=async()=>{upSay('Connection dropped. Checking the board...','wa');await upWait(4000);
    let v=null;for(let i=0;i<8&&!v;i++){try{v=await getVer();}catch(e){await upWait(2000);}}
    if(v&&v[1]!==old)await upWatch(old);
    else upSay('Not updated: the connection dropped. The old program is still on the board, so just try again.','er');
    end();};
  x.send(fd);
};

// ---------------- Inertia calibration ----------------
function washerI(){const m=+$('cWm').value/1000,ro=+$('cWo').value/2000,ri=+$('cWi').value/2000;return 0.5*m*(ro*ro+ri*ri);}
function showWI(){$('cWI').textContent='ΔI = '+(washerI()*1e7).toFixed(3)+' g·cm²';}
['cWm','cWo','cWi'].forEach(id=>$(id).addEventListener('input',showWI));showWI();
function grabRun(){
  if(!lastResult||lastResult.err){toast('Do a torque test first');return null;}
  if(!lastResult.fr){toast('That run has no coast-down. Switch OFF and let it coast.');return null;}
  return {w:lastResult.cw.slice(),d:lastResult.cdec.slice(),w0:lastResult.w0,tau:lastResult.tau,ramp:lastResult.warn.some(x=>x.indexOf('RAMP')>=0)};
}
$('bCalA').onclick=()=>{const r=grabRun();if(r){calA=r;$('calOut').textContent='Run A stored ('+r.w.length+' coast points). Now fit the washer and do run B.';}};
$('bCalB').onclick=()=>{const r=grabRun();if(r){calB=r;$('calOut').textContent='Run B stored ('+r.w.length+' coast points). Press Calculate.';}};
$('bCalc').onclick=()=>{
  if(!calA||!calB){toast('Store run A and run B first');return;}
  const dI=washerI();if(!(dI>0)){toast('Enter the washer size');return;}
  const fA=linreg(calA.w,calA.d),fB=linreg(calB.w,calB.d);
  if(!fA||!fB){toast('Not enough coast data');return;}
  // compare decelerations at the same speeds, low-speed band where air drag is small
  const w0m=Math.min(calA.w0,calB.w0),mn=x=>x.reduce((a,b)=>Math.min(a,b)),mx=x=>x.reduce((a,b)=>Math.max(a,b));
  const wLo=Math.max(0.1*w0m,mn(calA.w),mn(calB.w)),wHi=Math.min(mx(calA.w),mx(calB.w),Math.max(0.5*w0m,wLo+0.2*w0m)),est=[];
  if(!(wHi>wLo)){$('calOut').textContent='Runs A and B do not share a coast-down speed range. Let both coast right down to a stop.';return;}
  for(let j=0;j<=20;j++){const w=wLo+(wHi-wLo)*j/20,dA=fA.m*w+fA.c,dB=fB.m*w+fB.c;if(dA>dB&&dB>0)est.push(dI*dB/(dA-dB));}
  if(est.length<5){$('calOut').textContent='Run B did not slow down more gently than run A. Is the washer on, and big enough (ΔI at least half the armature)?';return;}
  const Ic=median(est),sp=sdRel(est);
  let line='Coast-down method: I = '+(Ic*1e7).toFixed(3)+' g·cm²  (spread ±'+(sp*100).toFixed(1)+'%)';
  let Is=NaN;
  if(!calA.ramp&&!calB.ramp&&calB.tau>calA.tau){Is=dI*calA.tau/(calB.tau-calA.tau);line+='\nSpin-up method:    I = '+(Is*1e7).toFixed(3)+' g·cm²';}
  else line+='\nSpin-up method skipped (power ramp detected or runs out of order).';
  const rC=cfg.cd/2000,Icap=0.5*cfg.cm/1000*rC*rC,rA=cfg.ad/2000;
  const kNew=(Ic-Icap)/(cfg.am/1000*rA*rA);
  // relative 1-sigma: spread of estimates + washer measurement (scale/caliper)
  const relW=Math.sqrt(Math.pow(0.05/+$('cWm').value,2)+Math.pow(2*0.03/+$('cWo').value,2));
  const rel=Math.sqrt(sp*sp/Math.max(1,est.length/4)+relW*relW+0.02*0.02);
  calRes={k:kNew,rel,I:Ic};
  line+='\nArmature shape factor k = '+kNew.toFixed(3)+'  (guess was '+cfg.k.toFixed(3)+')';
  line+='\nInertia uncertainty after calibration ≈ ±'+(rel*100).toFixed(1)+'% (1σ)';
  if(kNew<0.2||kNew>1.0)line+='\n⚠ k looks unrealistic — check the washer numbers and repeat.';
  $('calOut').style.whiteSpace='pre-wrap';$('calOut').textContent=line;$('bCalApply').disabled=false;
};
$('bCalApply').onclick=()=>{
  if(!calRes)return;
  cfg.k=+calRes.k.toFixed(4);cfg.I=computeI();fillCfg();
  try{localStorage.setItem('ptk_cal',JSON.stringify({k:cfg.k,am:cfg.am,ad:cfg.ad,rel:calRes.rel,date:new Date().toISOString()}));}catch(e){}
  storeCfg().catch(()=>{});
  toast('Calibration applied. Remove the washer!');$('bCalApply').disabled=true;
};

// ======================= Break-in coach (self-learning) =======================
// Model: settled rpm vs cumulative run time  R(t) = Rinf - A*exp(-t/tau)
// fitted by least squares (grid over tau, exact linear solve for Rinf and A),
// separately for FWD and REV. Progress = 1 - exp(-t/tau). Done at 95% or when
// the last 3 cycles gained less than the set threshold.
const BI={plan:null,fz:null,st:'off',cyc:[],cur:null,cool0:0,beepT:0,model:{},audio:null};
try{const s=JSON.parse(localStorage.getItem('ptk_breakin')||'null');if(s&&s.cyc)BI.cyc=s.cyc.map(k=>{if(!(k.cool>=0&&k.cool<1e6))k.cool=null;for(const f of ['heat','fric','wob','rs','re','v'])if(typeof k[f]!=='number')k[f]=NaN;return k;});if(s&&s.plan)BI.plan=s.plan;if(s&&s.name)$('biName').value=s.name;}catch(e){}
function biSave(){try{localStorage.setItem('ptk_breakin',JSON.stringify({cyc:BI.cyc,plan:BI.plan,name:$('biName').value}));}catch(e){}}
function biSay(t,cls){const e=$('biCoach');e.textContent=t;e.className='state'+(cls?' '+cls:'');}
function biBeep(n,f){
  if(!$('biSnd').checked)return;
  try{if(!BI.audio)BI.audio=new (window.AudioContext||window.webkitAudioContext)();const a=BI.audio;
    for(let i=0;i<n;i++){const o=a.createOscillator(),g=a.createGain();o.frequency.value=f||880;o.connect(g);g.connect(a.destination);
      const t=a.currentTime+i*0.25;g.gain.setValueAtTime(0.0001,t);g.gain.exponentialRampToValueAtTime(0.3,t+0.02);g.gain.exponentialRampToValueAtTime(0.0001,t+0.18);o.start(t);o.stop(t+0.2);}}catch(e){}
  try{navigator.vibrate&&navigator.vibrate(n>1?[200,100,200]:200);}catch(e){}
}
// Settled rpm corrected to the session's first voltage (rpm rises about in step with volts)
function biVref(){const k=BI.cyc.find(c=>isFinite(c.v)&&c.v>0.3);return k?k.v:NaN;}
function biR(k){const vr=biVref();return isFinite(vr)&&isFinite(k.v)&&k.v>0.3?k.rpm*vr/k.v:k.rpm;}
const biUse=k=>!k.skip&&k.rpm>0;
function biDir(){return $('biAlt').checked&&(BI.cyc.length%2===1)?'REV':'FWD';}
function biFitSat(x,y){
  const n=x.length;if(n<3)return null;
  const xl=x[n-1]||1;let best=null;
  for(let j=0;j<80;j++){
    const tau=xl*0.05*Math.pow(400,j/79); // 5%..20x of run time so far
    const e=x.map(v=>Math.exp(-v/tau)),r=linreg(e,y);if(!r)continue;
    let sse=0;for(let i=0;i<n;i++){const d=y[i]-(r.c+r.m*e[i]);sse+=d*d;}
    if(!best||sse<best.sse)best={tau,R:r.c,A:-r.m,sse,r2:r.r2};
  }
  return best;
}
function biModel(){
  const out={};
  for(const d of ['FWD','REV']){
    const c=BI.cyc.filter(k=>k.dir===d&&biUse(k));if(!c.length)continue;
    const x=c.map(k=>k.tCum/60),y=c.map(k=>biR(k));
    const f=biFitSat(x,y),last3=c.slice(-4);
    let recent=NaN;if(last3.length>=4)recent=100*(last3[3].rpm-last3[0].rpm)/last3[0].rpm;
    let prog=NaN,eta=NaN,pred=NaN;
    if(f&&f.A>0){prog=1-Math.exp(-x[x.length-1]/f.tau);eta=Math.max(0,f.tau*Math.log(20)-x[x.length-1]);pred=f.R;}
    out[d]={c,x,y,f,recent,prog,eta,pred,gain:100*(y[y.length-1]-y[0])/y[0]};
  }
  BI.model=out;return out;
}
function biUpdateUI(){
  biShowFz();
  const m=biModel(),ds=Object.keys(m),all=BI.cyc;
  $('biCyc').textContent=all.length;
  $('biMin').textContent=(all.reduce((a,k)=>a+k.run,0)/60).toFixed(1);
  if(ds.length){
    const p=ds.map(d=>m[d].prog).filter(isFinite),e=ds.map(d=>m[d].eta).filter(isFinite);
    $('biProg').textContent=p.length?Math.round(100*Math.min(...p))+'%':'learning…';
    $('biEta').textContent=e.length?Math.ceil(Math.max(...e))+' min':'—';
    $('biGain').textContent=ds.map(d=>d[0]+' '+(m[d].gain>=0?'+':'')+m[d].gain.toFixed(2)+'%').join(' ');
    $('biPred').textContent=ds.map(d=>isFinite(m[d].pred)?d[0]+' '+Math.round(m[d].pred):'').filter(Boolean).join(' ')||'—';
    $('biFit').textContent=ds.map(d=>m[d].f?m[d].f.r2.toFixed(3):'').filter(Boolean).join(' / ')||'—';
  }
  const fr=all.filter(k=>isFinite(k.fric));
  $('biFric').textContent=fr.length>=2?((fr[fr.length-1].fric-fr[0].fric)/fr[0].fric*100).toFixed(1)+'%':(fr.length?fr[0].fric.toFixed(4):'—');
  // table
  const tb=$('biTab').tBodies[0];tb.innerHTML='';const first={};
  all.forEach((k,i)=>{if(!(k.dir in first)&&!k.skip)first[k.dir]=biR(k);const tr=document.createElement('tr');
    tr.innerHTML='<td>'+(i+1)+'</td><td>'+k.dir+'</td><td>'+Math.round(k.run)+'</td><td>'+fmt(k.v,2)+'</td><td>'+Math.round(k.rpm)+(k.skip?'*':'')+'</td><td>'+(100*(biR(k)-first[k.dir])/first[k.dir]).toFixed(2)+'</td><td>'+fmt(k.heat,2)+'</td><td>'+fmt(k.fric,4)+'</td><td>'+fmt(k.wob,3)+'</td><td>'+(k.cool!=null?Math.round(k.cool):'')+'</td><td style="text-align:left">'+esc(k.note||'')+'</td>';tb.appendChild(tr);});
  // chart
  const series=[];let ymin=1e9,ymax=0,xmax=1,fmax=0;
  const col={FWD:'#39d0ff',REV:'#3fb950'};
  for(const d of ds){const md=m[d];series.push({x:md.x,y:md.y,color:col[d],dots:true,label:d+' rpm'});
    md.y.forEach(v=>{ymin=Math.min(ymin,v);ymax=Math.max(ymax,v);});xmax=Math.max(xmax,md.x[md.x.length-1]);
    if(md.f&&md.f.A>0){const T=Math.max(xmax,md.f.tau*3.2),fx=[],fy=[];for(let j=0;j<=80;j++){const t=T*j/80;fx.push(t);fy.push(md.f.R-md.f.A*Math.exp(-t/md.f.tau));}
      series.push({x:fx,y:fy,color:col[d],width:1.5,dash:[5,4],label:d+' model'});ymax=Math.max(ymax,md.f.R);xmax=Math.max(xmax,T);}}
  if(fr.length){series.push({x:fr.map(k=>k.tCum/60),y:fr.map(k=>k.fric),color:'#a78bfa',dots:true,axis:2,label:'friction mN·m'});fr.forEach(k=>fmax=Math.max(fmax,k.fric));}
  if(series.length){const pad=Math.max(50,(ymax-ymin)*0.15);
    plot($('cBi'),{series,xMin:0,xMax:xmax*1.05,yMin:ymin-pad,yMax:ymax+pad,y2:fr.length>0,y2Min:0,y2Max:fmax*1.3||1,xLabel:'run minutes',yLabel:'rpm'});}
}
// ---- Fuzzy coach ----
// Each reading is turned into a degree from 0 (not at all) to 1 (fully), rules combine the
// degrees, and the answers are blended, so there are no sudden jumps at a cut-off.
// The user's run and rest times are the starting point; the coach moves away from them
// a bit at a time, within limits. The heat alarm stays a hard limit on top of this.
const ramp=(v,a,b)=>Math.max(0,Math.min(1,(v-a)/(b-a)));
const biBase=()=>({run:clampN($('biRun').value,10,900,60),cool:clampN($('biCool').value,0,1800,120)});
const biSmart=()=>$('biFz').checked;
function biPlan(){const b=biBase();return biSmart()&&BI.plan?BI.plan:b;}
function biFeatures(){
  const k=BI.cyc[BI.cyc.length-1],same=BI.cyc.filter(c=>c.dir===k.dir&&biUse(c)),p=same.slice(0,-1),last=p[p.length-1],before=BI.cyc[BI.cyc.length-2];
  const lim=Math.max(0.2,+$('biHeat').value||1.5),f={n:same.length,heat:isFinite(k.heat)?-k.heat/lim:0,gain:NaN,rec:1,fric:NaN,wob:NaN,cut:false};
  const g=same.slice(-4);
  if(g.length>=3){const l=linreg(g.map((c,i)=>i),g.map(c=>biR(c)));f.gain=100*l.m/biR(g[0]);}          // % rpm per cycle
  else if(g.length===2)f.gain=100*(biR(g[1])-biR(g[0]))/biR(g[0]);
  if(last&&isFinite(last.rs)&&isFinite(last.re)&&isFinite(k.rs)){                                     // did the last rest bring the rpm back?
    const sag=last.rs-last.re;if(sag>0.003*last.rs)f.rec=Math.max(0,Math.min(1,(k.rs-last.re)/sag));
  }
  // RPM gained from wearing in hides RPM lost to heat, so take the wear-in rate (start of run to
  // start of run, both rested) back out of the slope seen during the run
  if(last&&isFinite(last.rs)&&isFinite(k.rs)&&isFinite(k.heat)&&last.run>0){
    // wear-in rate now, from the fitted bedding-in curve (steadier than two single readings)
    const md=BI.model[k.dir],ft=md&&md.f;let wear=0;
    if(ft&&ft.A>0&&ft.r2>0.5){const xm=k.tCum/60-k.run/120;wear=100*(ft.A/ft.tau)*Math.exp(-xm/ft.tau)/ft.R;}
    f.heat=(Math.min(wear,8)-k.heat)/lim;
  }
  f.heat=Math.min(f.heat,f.heat*lim*k.run/60/1.2);   // a loss well under 1% over the run is nothing to worry about
  f.cut=!!(before&&before.cool!=null&&before.pc>0&&before.cool<0.8*before.pc);
  const base=q=>{const v=p.slice(-4).map(c=>c[q]).filter(x=>isFinite(x)&&x>0);return v.length>=2?median(v):NaN;};
  const bf=base('fric'),bw=base('wob');
  if(isFinite(bf)&&isFinite(k.fric))f.fric=100*(k.fric-bf)/bf;
  if(isFinite(bw)&&isFinite(k.wob))f.wob=k.wob/bw;
  return f;
}
function biFuzzy(f,thr){
  const g=isFinite(f.gain)?f.gain:null,min=Math.min,max=Math.max;
  const known=g===null?0:1,gainHi=known*ramp(g,thr,4*thr),gainLo=known-gainHi,falling=g===null||f.n<4?0:ramp(-g,2*thr,6*thr);
  const cold=1-ramp(f.heat,0.15,0.5),hot=ramp(f.heat,0.5,1),warm=max(0,1-cold-hot);
  const tired=(1-ramp(f.rec,0.6,0.95))*(f.cut?0.3:1);
  const fr=isFinite(f.fric)?f.fric:0,wb=isFinite(f.wob)?f.wob:1;
  const jump=ramp(fr,15,35),rough=ramp(wb,2,4);
  const fault=max(jump,rough,min(ramp(fr,10,25),ramp(wb,1.4,2.2)),min(falling,ramp(fr,8,20)),falling*0.7);
  // [strength, run x, rest x, reason]
  const rules=[
    [min(1-known,1-hot),1,1,'Still learning this motor'],
    [min(gainHi,cold),1.15,0.85,'RPM still climbing and the motor stays cool'],
    [min(gainHi,warm),0.9,1.15,'RPM still climbing but it is warming up'],
    [min(gainLo,cold),1,1,'Gains are getting small, motor is cool'],
    [min(gainLo,warm),0.75,1.3,'Small gains and it is warming up'],
    [hot,0.6,1.7,'RPM sagged a lot during the run: getting hot'],
    [tired,0.85,1.6,'RPM had not recovered after the last rest'],
    [fault,0.5,1.8,'Something changed in the motor']];
  let w=0,a=0,b=0;for(const r of rules){w+=r[0];a+=r[0]*r[1];b+=r[0]*r[2];}
  const why=rules.filter(r=>r[0]>=0.25).sort((x,y)=>y[0]-x[0]).slice(0,2).map(r=>r[3]);
  let warn='';
  if(fault>=0.6)warn=jump>=0.6||fr>20?'Friction jumped '+Math.round(fr)+'%. Check the oil, the shaft and that nothing is rubbing.':
    rough>=0.6||wb>1.4&&falling<0.6?'The speed is '+wb.toFixed(1)+' times rougher than before. Check the brushes, the leads and the sensor mark.':
    'RPM is falling from run to run. Check the voltage is steady, then the motor.';
  return{calm:min(gainLo,cold,1-tired,1-fault),run:w?a/w:1,cool:w?b/w:1,fault,why,warn};
}
// How sure (0 to 1) that the motor is finished: levelled off in every direction, and healthy
function biSure(m,thr,fault){
  const need=$('biAlt').checked&&BI.cyc.length>1?['FWD','REV']:Object.keys(m);if(!need.length||BI.cyc.length<4)return 0;
  let s=1;
  for(const d of need){const md=m[d];if(!md)return 0;
    const c=md.recent,flat=isFinite(c)?Math.min(1-ramp(c,0.8*thr,2.5*thr),1-ramp(-c,2*thr,6*thr)):0;
    const near=isFinite(md.prog)&&md.f&&isFinite(c)?Math.min(ramp(md.prog,0.85,0.97),ramp(md.f.r2,0.6,0.9),1-ramp(-c,2*thr,6*thr)):0;
    s=Math.min(s,Math.max(flat,near));}
  return Math.min(s,1-fault);
}
function biThink(){                       // after every cycle
  if(!biSmart()){BI.fz=null;return;}
  if(BI.cyc[BI.cyc.length-1].skip&&BI.fz)return;          // a short run teaches nothing: keep the plan
  const b=biBase(),cur=BI.plan||b,thr=Math.max(0.02,+$('biDone').value||0.3),k=BI.cyc[BI.cyc.length-1];
  biModel();const z=biFuzzy(biFeatures(),thr/3);
  const pull=0.3*z.calm,runNow=cur.run+(b.run-cur.run)*pull,coolNow=cur.cool+(b.cool-cur.cool)*pull;   // calm: drift back to the user's times
  BI.plan={run:Math.round(clampN(runNow*z.run,Math.min(b.run,Math.max(20,0.5*b.run)),1.5*b.run,b.run)),
           cool:Math.round(clampN(Math.max(coolNow,20)*z.cool,0.6*b.cool,Math.max(120,4*b.cool),b.cool))};
  z.sure=biSure(biModel(),thr,z.fault);if(z.sure>=0.75)z.why=['RPM has levelled off and nothing looks wrong'];BI.fz=z;
  const vr=biVref();
  if(!z.warn&&isFinite(vr)&&isFinite(k.v)&&k.v<0.95*vr)z.warn='Supply dropped from '+vr.toFixed(2)+' V to '+k.v.toFixed(2)+' V. Charge or swap the battery: RPM is corrected, but a steady supply is best.';
  if(z.warn)k.note=(k.note?k.note+' · ':'')+z.warn;
}
function biShowFz(){
  const p=biPlan(),z=BI.fz,k=BI.cyc[BI.cyc.length-1];
  $('biNext').textContent=Math.round(p.run)+' / '+Math.round(p.cool);
  $('biConf').textContent=z?Math.round(100*z.sure)+'%':'—';
  {const vr=biVref(),vn=window.boardV;$('biV').textContent=isFinite(vr)?vr.toFixed(2)+' → '+(isFinite(vn)?vn.toFixed(2):'—'):isFinite(vn)?vn.toFixed(2)+' V':'—';}
  $('biWob').textContent=k&&isFinite(k.wob)?'±'+k.wob.toFixed(3)+'%':'—';
  const e=$('biWhy');e.textContent=z?(z.warn?'CHECK: '+z.warn+' ':'')+'Why: '+z.why.join('. ')+'.':'';e.style.color=z&&z.warn?'var(--wa)':'';
}
['biRun','biCool','biFz'].forEach(id=>$(id).addEventListener('change',()=>{BI.plan=null;BI.fz=null;biShowFz();}));
// Turn-to-turn speed wobble in %, from the latest pulses
function biWobble(){
  const p=cfg.ppr|0||1,m=Math.min(eCnt-2*p-1,ERING-2*p-2,400),d=[];if(m<30)return NaN;
  for(let i=1;i<m;i+=p){const a=ering[(eCnt-i)&EM],b=ering[(eCnt-i-p)&EM],c=ering[(eCnt-i-2*p)&EM],t=a-b,u=b-c;if(t>0&&u>0&&t<STOP_S&&u<STOP_S)d.push(Math.abs(t-u)/((t+u)/2));}
  return d.length>=15?median(d)*100*1.05:NaN;     // median difference to 1 sigma of one turn
}

function biDoneCheck(){
  if(biSmart())return BI.fz&&BI.fz.sure>=0.75?'Break-in COMPLETE — rpm has levelled off ('+Math.round(100*BI.fz.sure)+'% sure). Stop now to save the brushes.':null;
  const m=BI.model,ds=Object.keys(m);if(!ds.length)return null;
  const thr=+$('biDone').value;
  const ok=ds.every(d=>{const md=m[d];return (isFinite(md.recent)&&md.recent<thr)||(isFinite(md.prog)&&md.prog>=0.95);});
  if(ok&&BI.cyc.length>=4)return 'Break-in COMPLETE — rpm has levelled off. Stop now to save the brushes.';
  return null;
}
// called for every 4 ms frame
function biFrame(t,rpm){
  if(BI.st==='off')return;
  const now=t;
  if(BI.st==='wait'||BI.st==='cool'){
    if(rpm>800){
      if(BI.st==='cool'&&BI.cyc.length&&BI.cool0!==null){const k=BI.cyc[BI.cyc.length-1];k.cool=(now-BI.cool0);k.pc=biPlan().cool;if(k.cool<0.8*k.pc&&!/started early/.test(k.note||''))k.note=(k.note?k.note+' · ':'')+'next run started early';}
      BI.cur={t0:now,wob:[],vs:[],bad:0,gates:[],dir:biDir(),coast:[],peak:0,warned:false,offSaid:false};BI.st='run';biBeep(1,660);
    } else if(BI.st==='cool'){
      const left=BI.cool0===null?0:Math.ceil(biPlan().cool-(now-BI.cool0));
      if(left>0)biSay((BI.fz&&BI.fz.warn?'CHECK THE MOTOR. '+BI.fz.warn+' ':'')+'Cooling… '+left+' s. Next: '+biDir()+($('biAlt').checked?' (swap the motor leads)':''),BI.fz&&BI.fz.warn?'armed':'');
      else{biSay('Ready — switch ON for run '+(BI.cyc.length+1)+' ('+biDir()+')','armed');if(now-BI.beepT>15){biBeep(2,990);BI.beepT=now;}}
    }
    return;
  }
  if(BI.st==='run'){
    const c=BI.cur,el=now-c.t0,runS=biPlan().run;
    if(rpm>c.peak)c.peak=rpm;
    if(c.peak>2000&&rpm<0.9*(c.gates.length?c.gates[c.gates.length-1][1]:c.peak)){BI.st='coast';c.tOff=now;c.coast=[];return;}
    if(el>=runS){biSay('Switch OFF now — run '+(BI.cyc.length+1)+' done','rec');if(!c.offSaid||now-BI.beepT>5){biBeep(3,880);BI.beepT=now;c.offSaid=true;}}
    else if(!c.warned)biSay('Running '+c.dir+' · '+Math.round(runS-el)+' s left'+(el<15?' (settling)':''),'rec');
    return;
  }
  if(BI.st==='coast'){
    const c=BI.cur;c.coast.push([now,rpm]);
    if(rpm<300||now-c.tOff>30)biFinishCycle(now);
  }
}
// called every 1 s precision gate
function biGate(rpm){
  if(BI.st!=='run'||!BI.cur)return;
  const c=BI.cur,el=(tB[(head-1+N)%N])-c.t0;
  if(el>4&&rpm>0){c.gates.push([el,rpm]);const w=biWobble();if(isFinite(w))c.wob.push(w);}
  // heat watch: slope over the last 10 gates
  if(isFinite(window.boardV)&&el>2)c.vs.push(window.boardV);
  // heat watch: ignore the first 15 s, look at 30 s, and only alarm after 5 bad seconds in a row
  const hg=c.gates.filter(v=>v[0]>=15);
  if(hg.length>=20){
    const g=hg.slice(-30),r=linreg(g.map(v=>v[0]),g.map(v=>v[1]));
    const pm=r.m*60/g[g.length-1][1]*100; c.heatNow=pm;
    c.bad=pm<-+$('biHeat').value?c.bad+1:0;
    if(c.bad>=5&&!c.warned){c.warned=true;biSay('HOT — rpm falling '+pm.toFixed(1)+'%/min. Switch OFF and cool','rec');biBeep(4,520);c.note='heat alarm';}
  }
}
function biFinishCycle(now){
  const c=BI.cur;BI.cur=null;
  const g=c.gates,run=(c.tOff||now)-c.t0;
  // settled rpm: median of the last 60% of gates
  const tail=g.slice(Math.floor(g.length*0.4)).map(v=>v[1]);
  const rpm=tail.length?median(tail):NaN;
  let heat=NaN;{const hg=g.filter(v=>v[0]>=15);if(hg.length>=8){const r=linreg(hg.map(v=>v[0]),hg.map(v=>v[1]));heat=r.m*60/rpm*100;}}
  // friction from coast: decel between 70% and 30% of settled speed
  let fric=NaN;const pts=c.coast.filter(p=>p[1]<0.7*rpm&&p[1]>0.3*rpm);
  if(pts.length>=8){const r=linreg(pts.map(p=>p[0]),pts.map(p=>p[1]*TAU/60));if(r&&r.m<0)fric=-r.m*cfg.I*1000;}
  if(!isFinite(rpm)||run<8){biSay('Run too short to learn from — run at least 20 s','armed');BI.st='cool';BI.cool0=now;return;}
  const skip=run<20;
  // friction must look like the others: drop wild coast-downs (cut short or bumped)
  {const fv=BI.cyc.filter(k=>isFinite(k.fric)&&k.fric>0).slice(-6).map(k=>k.fric);
   if(isFinite(fric)&&(fric<=0||fv.length>=2&&(fric<0.5*median(fv)||fric>2*median(fv)))){fric=NaN;c.note=(c.note?c.note+' · ':'')+'friction reading ignored (coast-down looked wrong)';}}
  const vAvg=c.vs.length>=3?median(c.vs):NaN;
  if(skip)c.note=(c.note?c.note+' · ':'')+'short run, not used for learning';
  const avg=a=>a.length?a.reduce((x,y)=>x+y[1],0)/a.length:NaN,settled=g.filter(v=>v[0]<=run-1);
  BI.cyc.push({dir:c.dir,run,rpm,heat,fric,rs:avg(settled.filter(v=>v[0]>=15).slice(0,3)),re:avg(settled.slice(-3)),wob:c.wob.length?median(c.wob):NaN,tCum:BI.cyc.filter(k=>k.dir===c.dir).reduce((a,k)=>a+k.run,0)+run,skip,v:vAvg,cool:null,note:c.note||'',time:new Date().toISOString()});
  biThink();biSave();biUpdateUI();
  if(skip)biSay('Short run ('+Math.round(run)+' s), not used. Next time run at least 20 s.','armed');
  if(BI.fz&&BI.fz.warn)biBeep(4,520);
  const done=biDoneCheck();
  if(done){biSay(done,'rec');biBeep(5,1200);BI.st='off';return;}
  BI.st='cool';BI.cool0=now;
}
$('biStart').onclick=()=>{
  try{if(!BI.audio)BI.audio=new (window.AudioContext||window.webkitAudioContext)();BI.audio.resume();}catch(e){}
  try{navigator.wakeLock&&navigator.wakeLock.request('screen').catch(()=>{});}catch(e){}
  BI.st=BI.cyc.length?'cool':'wait';BI.cool0=null;
  biSay(BI.cyc.length?'Session resumed — switch ON for run '+(BI.cyc.length+1)+' ('+biDir()+')':'Switch the motor ON ('+biDir()+') to start run 1','armed');
};
$('biEnd').onclick=()=>{BI.st='off';BI.cur=null;biSay('Session paused. Press Start to continue.','');};
$('biReset').onclick=()=>{if(!confirm('Clear this break-in session?'))return;BI.cyc=[];BI.plan=null;BI.fz=null;BI.st='off';BI.cur=null;biSave();biUpdateUI();biSay('Not started','');
  ['biProg','biEta','biGain','biPred','biFric','biFit'].forEach(id=>$(id).textContent='—');plot($('cBi'),{series:[],xMin:0,xMax:1,yMin:0,yMax:1});};
$('biCsv').onclick=()=>{if(!BI.cyc.length){toast('No cycles yet');return;}
  const out=['motor,voltage,cycle,dir,time,run_s,volts,settled_rpm,rpm_at_start_volts,used,heat_pct_per_min,friction_mNm,wobble_pct,cool_s,note'];
  BI.cyc.forEach((k,i)=>out.push(['\x22'+$('biName').value.replace(/\x22/g,'\x22\x22')+'\x22','\x22'+$('biVolt').value.replace(/\x22/g,'\x22\x22')+'\x22',i+1,k.dir,k.time,k.run.toFixed(1),fmt(k.v,3),k.rpm.toFixed(1),biR(k).toFixed(1),k.skip?0:1,fmt(k.heat,3),fmt(k.fric,5),fmt(k.wob,4),k.cool!=null?k.cool.toFixed(0):'','\x22'+k.note+'\x22'].join(',')));
  download('breakin-'+stamp()+'.csv',out.join('\n'));};
biUpdateUI();

window.labShow=function(){drawHist();biUpdateUI();if(lastRun)showResult(analyze(lastRun),lastRun.length,false);};
drawHist();loadBoard();requestAnimationFrame(drawLive);
window.addEventListener('resize',()=>{if(lastRun&&$('win').offsetParent!==null)showResult(analyze(lastRun),lastRun.length,false);});

})();

applyLang();
setMode(['tach','lab','speed'].includes(cfg.mode)?cfg.mode:'auto');

// Dial gauges: one above each big readout, following its number
(function(){
  const A0=-120,A1=120,NS='http://www.w3.org/2000/svg';
  function nice(v){const p=Math.pow(10,Math.floor(Math.log10(v)));for(const m of [1,1.5,2,2.5,3,4,5,6,8,10])if(m*p>=v)return m*p;return 10*p;}
  function el(t,a,p){const e=document.createElementNS(NS,t);for(const k in a)e.setAttribute(k,a[k]);if(p)p.appendChild(e);return e;}
  function pt(a,r){const t=(a-90)*Math.PI/180;return[100+r*Math.cos(t),100+r*Math.sin(t)];}
  function arc(r,a,b){const p=pt(a,r),q=pt(b,r);return`M${p[0]} ${p[1]}A${r} ${r} 0 ${b-a>180?1:0} 1 ${q[0]} ${q[1]}`;}
  function make(id,min){
    const src=document.getElementById(id); if(!src)return;
    const big=src.closest('.big'); if(!big)return;
    const svg=el('svg',{class:'gauge',viewBox:'0 0 200 130'}); big.parentNode.insertBefore(svg,big);
    el('path',{d:arc(80,A0,A1),fill:'none',stroke:'rgba(255,255,255,.12)','stroke-width':12,'stroke-linecap':'round'},svg);
    const val=el('path',{d:arc(80,A0,A0+.01),fill:'none',stroke:'#2ee59d','stroke-width':12,'stroke-linecap':'round'},svg);
    const pk=el('line',{stroke:'#e5484d','stroke-width':3},svg);
    const tk=el('g',{},svg);
    const nd=el('g',{class:'nd',style:'transform-origin:100px 100px'},svg);
    el('polygon',{points:'97,100 103,100 100,26',fill:'#fff'},nd);
    el('circle',{cx:100,cy:100,r:7,fill:'#fff'},svg);
    let max=0,peak=0;
    function scale(m){max=m;tk.innerHTML='';
      for(let i=0;i<=10;i++){const a=A0+(A1-A0)*i/10,p=pt(a,68),q=pt(a,i%2?62:58);
        el('line',{x1:p[0],y1:p[1],x2:q[0],y2:q[1],stroke:'currentColor','stroke-width':i%2?1:2,opacity:.7},tk);
        if(i%2===0){const t=pt(a,46),v=m*i/10;el('text',{x:t[0],y:t[1]+3,'text-anchor':'middle','font-size':9,opacity:.8},tk).textContent=v>=1000?(v/1000)+'k':v;}}}
    scale(min);
    function upd(){const v=Math.max(0,parseFloat(src.textContent.replace(/[^0-9.\-]/g,''))||0);
      if(v>max*0.95)scale(nice(v*1.1));
      peak=Math.max(peak,v);
      const a=A0+(A1-A0)*Math.min(v/max,1);
      nd.style.transform=`rotate(${a}deg)`;
      val.setAttribute('d',arc(80,A0,Math.max(a,A0+.01)));
      const c=v/max;const cs=getComputedStyle(document.documentElement);val.setAttribute('stroke',(c>.85?cs.getPropertyValue('--g3'):c>.65?cs.getPropertyValue('--g2'):cs.getPropertyValue('--g1')).trim()||'#2ee59d');
      const pa=A0+(A1-A0)*Math.min(peak/max,1),p=pt(pa,88),q=pt(pa,72);
      pk.setAttribute('x1',p[0]);pk.setAttribute('y1',p[1]);pk.setAttribute('x2',q[0]);pk.setAttribute('y2',q[1]);}
    svg.addEventListener('click',()=>{peak=0;scale(min);upd();});
    new MutationObserver(upd).observe(src,{childList:true,characterData:true,subtree:true});
    upd();
  }
  make('aRpm',30000); make('spd',40); make('tRpm',30000); make('m_rpm',30000);
})();

// ===== Garage: motor profiles, leaderboard, pairs, race check, fade, wear, calculators, share, backup
(function(){
const G={m:[],sel:0,sort:'best'};
try{const x=JSON.parse(localStorage.getItem('ptk_garage')||'null');if(x&&x.m)Object.assign(G,x);}catch(e){}
const gs=()=>{try{localStorage.setItem('ptk_garage',JSON.stringify(G))}catch(e){}};
const E=id=>document.getElementById(id);
const num=id=>{const e=E(id);if(!e)return NaN;return parseFloat(e.textContent.replace(/[^0-9.\-]/g,''))};
const cur=()=>G.m[G.sel];
window.ptkG={G,save:gs,cur};
const rpmNow=()=>{if(window.ptkRpm)return window.ptkRpm();const a=typeof liveRpm==='number'?liveRpm:0;const b=num('tRpm')||0;return Math.max(a,b)};
const best=m=>Math.max(0,...m.t.filter(t=>t.rpm).map(t=>t.rpm));
const lastOf=(m,k)=>{for(let i=m.t.length-1;i>=0;i--)if(m.t[i][k]!=null&&!isNaN(m.t[i][k]))return m.t[i][k];return null};
const say=t=>{if(E('gVoice').checked&&window.speechSynthesis){const u=new SpeechSynthesisUtterance(t);speechSynthesis.cancel();speechSynthesis.speak(u)}};
const f0=v=>v==null||isNaN(v)?'—':Math.round(v).toLocaleString();
const f2=v=>v==null||isNaN(v)?'—':(+v).toFixed(2);
function ensure(){if(!G.m.length){G.m.push({name:'Motor 1',t:[]});G.sel=0}if(G.sel>=G.m.length)G.sel=0}
function add(rec){ensure();rec.d=Date.now();const n=E('gNote').value.trim();if(n)rec.note=n;E('gNote').value='';cur().t.push(rec);gs();show()}
E('gNew').onclick=()=>{const n=prompt('Motor name','Motor '+(G.m.length+1));if(!n)return;G.m.push({name:n,t:[]});G.sel=G.m.length-1;gs();show()};
E('gDel').onclick=()=>{if(!cur())return;if(!confirm('Delete '+cur().name+' and all its results?'))return;G.m.splice(G.sel,1);G.sel=0;gs();show()};
E('gMot').onchange=e=>{G.sel=+e.target.value;gs();show()};
E('gSaveRpm').onclick=()=>{const p=Math.max(num('tPk')||0,num('m_pRpm')||0,rpmNow());if(!p)return alert('No rpm reading yet: spin the motor on Motor RPM first.');add({rpm:p});say(cur().name+' '+Math.round(p)+' rpm saved')};
E('gSaveLab').onclick=()=>{const r={stall:num('m_rStall'),rpm:num('m_rNoLoad'),pow:num('m_rPow'),fric:num('m_rFric')};if(isNaN(r.stall)&&isNaN(r.rpm))return alert('Run a torque test on Motor lab first.');for(const k in r)if(isNaN(r[k]))delete r[k];add(r);say('Lab result saved')};
E('gSaveSpd').onclick=()=>{const k=(typeof peakV==='number'?peakV:0)*3.6;if(!k)return alert('No top speed yet: do a run on the Speed tester first.');add({kmh:k,gear:cfg.gear,od:cfg.od});say(k.toFixed(1)+' kilometres per hour saved')};
function board(){
 const rows=G.m.map((m,i)=>({i,name:m.name,best:best(m)||null,stall:lastOf(m,'stall'),fric:lastOf(m,'fric'),fade:lastOf(m,'fade'),kmh:Math.max(0,...m.t.filter(t=>t.kmh).map(t=>t.kmh))||null,n:m.t.length}));
 const k=G.sort,asc=k==='fric'||k==='fade';
 rows.sort((a,b)=>(a[k]==null)-(b[k]==null)||(asc?a[k]-b[k]:b[k]-a[k]));
 const H=[['name','Motor'],['best','Best rpm'],['stall','Stall mN·m'],['fric','Friction'],['fade','Fade %'],['kmh','Top km/h'],['n','Tests']];
 E('gBoard').innerHTML='<table><tr>'+H.map(h=>`<th data-k="${h[0]}">${h[1]}${G.sort===h[0]?' ▾':''}</th>`).join('')+'</tr>'+
  rows.map((r,j)=>`<tr data-r="${r.i}"><td>${j===0&&r[k]!=null?'🏆 ':''}${esc(r.name)}</td><td>${f0(r.best)}</td><td>${f2(r.stall)}</td><td>${f2(r.fric)}</td><td>${r.fade==null?'—':r.fade.toFixed(1)}</td><td>${r.kmh?r.kmh.toFixed(1):'—'}</td><td>${r.n}</td></tr>`).join('')+'</table>';
 E('gBoard').querySelectorAll('th').forEach(t=>t.onclick=()=>{if(t.dataset.k!=='name'){G.sort=t.dataset.k;gs();board()}});
 E('gBoard').querySelectorAll('tr[data-r]').forEach(t=>t.onclick=()=>{G.sel=+t.dataset.r;gs();show()});
}
function pairs(){
 const a=G.m.map(m=>({n:m.name,r:best(m)})).filter(x=>x.r>0).sort((x,y)=>y.r-x.r);
 if(a.length<2){E('gPairs').innerHTML='<small>Save rpm for at least two motors.</small>';return}
 const used=new Set(),out=[];const c=[];
 for(let i=0;i<a.length;i++)for(let j=i+1;j<a.length;j++)c.push([Math.abs(a[i].r-a[j].r)/Math.max(a[i].r,a[j].r)*100,i,j]);
 c.sort((x,y)=>x[0]-y[0]);
 for(const [d,i,j] of c){if(used.has(i)||used.has(j))continue;used.add(i);used.add(j);out.push(`${esc(a[i].n)} + ${esc(a[j].n)}: <b>${d.toFixed(1)}%</b> apart ${d<1?'(excellent)':d<3?'(good)':'(loose)'}`)}
 a.forEach((x,i)=>{if(!used.has(i))out.push(`${esc(x.n)}: no partner`)});
 E('gPairs').innerHTML=out.join('<br>');
}
E('gCheck').onclick=()=>{const m=cur();if(!m)return;const b=best(m),r=rpmNow();
 if(!b){E('gVerdict').textContent='—';E('gWhy').textContent='Save an rpm result for this motor first.';return}
 if(!r){E('gVerdict').textContent='—';E('gWhy').textContent='No live rpm: spin the motor on the Motor RPM tab.';return}
 const p=r/b*100;let v,c;
 if(p>=97){v='READY TO RACE';c='var(--ok)'}else if(p>=92){v='OK, slightly down';c='var(--wa)'}else{v='CHECK IT';c='var(--er)'}
 E('gVerdict').textContent=v;E('gVerdict').style.color=c;
 E('gWhy').innerHTML=`${esc(m.name)}: <b>${p.toFixed(1)}%</b> of its best (${f0(r)} vs ${f0(b)} rpm).`+(p<92?' Check the supply voltage first, then brushes, bushings and dirt.':'');
 say(m.name+' '+Math.round(p)+' percent. '+v.toLowerCase());
};
let fade=null;
E('gFade').onclick=()=>{
 if(fade){clearInterval(fade.iv);fade=null;E('gFade').textContent='Start fade test';return}
 ensure();const T=+E('gFadeT').value;fade={T,s:[],t0:Date.now()};E('gFade').textContent='Stop';E('gFadeR').textContent='Recording...';
 fade.iv=setInterval(()=>{const t=(Date.now()-fade.t0)/1000;fade.s.push([t,rpmNow()]);drawFade(fade.s,T);
  if(t>=T){clearInterval(fade.iv);finishFade();}},500);
};
function avg(a){return a.reduce((x,y)=>x+y,0)/(a.length||1)}
function finishFade(){const s=fade.s,T=fade.T;fade=null;E('gFade').textContent='Start fade test';
 const st=s.filter(p=>p[0]>3&&p[0]<=13&&p[1]>0).map(p=>p[1]),en=s.filter(p=>p[0]>T-10&&p[1]>0).map(p=>p[1]);
 if(st.length<5||en.length<5){E('gFadeR').textContent='Not enough rpm data: was the motor spinning?';return}
 const a=avg(st),b=avg(en),f=(a-b)/a*100;
 const v=f<2?'Holds its speed very well':f<5?'Normal fade':f<10?'Fades a lot: check heat and supply':'Heavy fade: motor or supply struggling';
 E('gFadeR').innerHTML=`Start <b>${f0(a)}</b> → end <b>${f0(b)}</b> rpm. Fade <b>${f.toFixed(1)}%</b>. ${v}.`;
 add({fade:f,fadeT:T,rpmStart:a});say('Fade '+f.toFixed(1)+' percent. '+v);}
function drawFade(s,T){const c=E('gFadeC'),x=c.getContext('2d'),w=c.width=c.clientWidth*devicePixelRatio,h=c.height=c.clientHeight*devicePixelRatio;
 x.clearRect(0,0,w,h);const mx=Math.max(1000,...s.map(p=>p[1]))*1.05;x.strokeStyle='#2a323e';x.lineWidth=1;
 for(let i=1;i<4;i++){x.beginPath();x.moveTo(0,h*i/4);x.lineTo(w,h*i/4);x.stroke()}
 x.strokeStyle='#39d0ff';x.lineWidth=2*devicePixelRatio;x.beginPath();s.forEach((p,i)=>{const X=p[0]/T*w,Y=h-p[1]/mx*h;i?x.lineTo(X,Y):x.moveTo(X,Y)});x.stroke();
 x.fillStyle='#8b96a5';x.font=11*devicePixelRatio+'px system-ui';x.fillText(Math.round(mx/1.05).toLocaleString()+' rpm',4,12*devicePixelRatio)}
function hist(){const m=cur(),c=E('gHistC');if(!m){E('gHist').innerHTML='';return}
 E('gHist').innerHTML=m.t.length?m.t.slice(-6).reverse().map(t=>`<div>${new Date(t.d).toLocaleDateString()} · `+[t.rpm&&f0(t.rpm)+' rpm',t.stall&&f2(t.stall)+' mN·m',t.fric!=null&&'friction '+f2(t.fric),t.kmh&&t.kmh.toFixed(1)+' km/h',t.fade!=null&&'fade '+t.fade.toFixed(1)+'%'].filter(Boolean).join(' · ')+(t.note?` <small>(${esc(t.note)})</small>`:'')+'</div>').join(''):'<small>No results yet.</small>';
 const p=m.t.filter(t=>t.rpm),x=c.getContext('2d'),w=c.width=c.clientWidth*devicePixelRatio,h=c.height=c.clientHeight*devicePixelRatio;x.clearRect(0,0,w,h);
 if(p.length<2)return;const lo=Math.min(...p.map(t=>t.rpm))*.98,hi=Math.max(...p.map(t=>t.rpm))*1.02;
 x.strokeStyle='#3ddc97';x.lineWidth=2*devicePixelRatio;x.beginPath();p.forEach((t,i)=>{const X=i/(p.length-1)*(w-20)+10,Y=h-10-(t.rpm-lo)/(hi-lo)*(h-20);i?x.lineTo(X,Y):x.moveTo(X,Y)});x.stroke();
 x.fillStyle='#3ddc97';p.forEach((t,i)=>{const X=i/(p.length-1)*(w-20)+10,Y=h-10-(t.rpm-lo)/(hi-lo)*(h-20);x.beginPath();x.arc(X,Y,3*devicePixelRatio,0,7);x.fill();if(t.note){x.fillStyle='#e3b341';x.fillText('●',X-3,Y-6);x.fillStyle='#3ddc97'}})}
function wear(){const m=cur();const p=m?m.t.filter(t=>t.rpm):[];if(p.length<3){E('gWear').innerHTML='<small>Needs 3 or more saved rpm results for this motor.</small>';return}
 const n=p.length,xs=p.map((_,i)=>i),ys=p.map(t=>t.rpm),mx=avg(xs),my=avg(ys);let a=0,b=0;xs.forEach((x,i)=>{a+=(x-mx)*(ys[i]-my);b+=(x-mx)*(x-mx)});const sl=a/b;
 const bi=ys.indexOf(Math.max(...ys)),fromPeak=(ys[n-1]-ys[bi])/ys[bi]*100;let msg;
 if(sl>ys[n-1]*0.002)msg=`Still improving: about <b>+${f0(sl)}</b> rpm per test. Keep running it in.`;
 else if(fromPeak>-3)msg=`At its peak. Now <b>${fromPeak.toFixed(1)}%</b> from its best. This is the time to race it.`;
 else if(fromPeak<=-10)msg=`<b>${fromPeak.toFixed(1)}%</b> below its best. It is past the usual retire point for racing: use it for practice, or try new brushes and a clean.`;
 else{const left=sl<0?Math.max(0,Math.round((ys[n-1]-ys[bi]*0.9)/-sl)):null;msg=`Past its peak: <b>${fromPeak.toFixed(1)}%</b> below its best.`+(left!=null?` About <b>${left}</b> more tests until it is 10% down, a common point to retire a race motor.`:'')}
 E('gWear').innerHTML=msg}
function calc(){const r=+E('cRpm').value,g=+E('cGear').value,o=+E('cOd').value,k=+E('cKmh').value,L=+E('cLen').value,n=+E('cLaps').value||1;
 const out=[];let th=0;
 if(r&&g&&o){th=r/g*Math.PI*o/1e6*60;out.push(`Theory top speed <b>${th.toFixed(1)}</b> km/h`)}
 if(th&&k&&k>th*1.02)out.push('Measured speed is above theory: check the gear ratio and tyre OD boxes.');
 else if(th&&k){const loss=Math.max(0,(1-k/th)*100);out.push(`Drivetrain loss <b>${loss.toFixed(1)}%</b> ${loss<5?'(very free)':loss<12?'(normal)':loss<20?'(check gears and bearings)':'(something is binding)'}`)}
 const sp=k||th;if(sp&&L){const t=L/(sp/3.6);out.push(`Lap time about <b>${t.toFixed(2)}</b> s, ${n} laps <b>${(t*n).toFixed(2)}</b> s ${k?'':'(theory speed)'}`)}
 if(L&&k&&r&&g&&o){const need=k/(Math.PI*o/1e6*60)*g;out.push(`Motor rpm needed for ${k.toFixed(1)} km/h on this gearing: ${f0(need)}`)}
 E('cOut').innerHTML=out.join('<br>')||'<small>Fill in the boxes.</small>'}
['cRpm','cGear','cOd','cKmh','cLen','cLaps'].forEach(id=>E(id).addEventListener('input',calc));
E('cFill').onclick=()=>{const m=cur();E('cRpm').value=Math.round((m&&best(m))||rpmNow()||0)||'';E('cGear').value=cfg.gear;E('cOd').value=cfg.od;const k=(typeof peakV==='number'?peakV:0)*3.6;if(k)E('cKmh').value=k.toFixed(1);calc()};
E('gShare').onclick=async()=>{const m=cur();if(!m||!m.t.length)return alert('Save a result for this motor first.');
 const c=E('gCard'),x=c.getContext('2d');c.style.display='block';const g=x.createLinearGradient(0,0,0,1080);g.addColorStop(0,'#0d1b2a');g.addColorStop(1,'#123b52');x.fillStyle=g;x.fillRect(0,0,1080,1080);
 const logo=document.querySelector('.logo');const img=new Image();img.src='data:image/svg+xml;utf8,'+encodeURIComponent(new XMLSerializer().serializeToString(logo).replace('<svg','<svg xmlns="http://www.w3.org/2000/svg" width="160" height="160"'));
 await new Promise(r=>{img.onload=r;img.onerror=r});try{x.drawImage(img,70,60,160,160)}catch(e){}
 x.fillStyle='#e8edf3';x.font='bold 54px system-ui';x.fillText("People's Toolkit Mega",260,130);x.fillStyle='#8b96a5';x.font='34px system-ui';x.fillText('by Pappagallo Labo',260,180);
 x.fillStyle='#3ddc97';x.font='bold 80px system-ui';x.fillText(m.name,70,340);
 const b=best(m),items=[['Best rpm',f0(b)],['Stall torque',lastOf(m,'stall')!=null?f2(lastOf(m,'stall'))+' mN·m':'—'],['Friction',lastOf(m,'fric')!=null?f2(lastOf(m,'fric'))+' mN·m':'—'],['Fade',lastOf(m,'fade')!=null?lastOf(m,'fade').toFixed(1)+' %':'—'],['Top speed',m.t.some(t=>t.kmh)?Math.max(...m.t.filter(t=>t.kmh).map(t=>t.kmh)).toFixed(1)+' km/h':'—'],['Tests',m.t.length]];
 items.forEach((it,i)=>{const X=70+(i%2)*480,Y=440+Math.floor(i/2)*170;x.fillStyle='rgba(255,255,255,.06)';x.fillRect(X,Y,450,145);x.fillStyle='#8b96a5';x.font='32px system-ui';x.fillText(it[0],X+24,Y+48);x.fillStyle='#e8edf3';x.font='bold 56px system-ui';x.fillText(it[1],X+24,Y+115)});
 x.fillStyle='#8b96a5';x.font='28px system-ui';x.fillText(new Date().toLocaleDateString()+' · optical rpm, real turns counted',70,1030);
 c.toBlob(async bl=>{const f=new File([bl],m.name.replace(/[^\w]+/g,'_')+'_result.png',{type:'image/png'});
  if(navigator.canShare&&navigator.canShare({files:[f]})){try{await navigator.share({files:[f],title:m.name})}catch(e){}}
  else{const a=document.createElement('a');a.href=URL.createObjectURL(bl);a.download=f.name;a.click()}},'image/png')};
E('gExp').onclick=()=>{const data={garage:G,breakin:JSON.parse(localStorage.getItem('ptk_breakin')||'null'),v:1};const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([JSON.stringify(data)],{type:'application/json'}));a.download='peoples_toolkit_backup_'+new Date().toISOString().slice(0,10)+'.json';a.click()};
E('gImpB').onclick=()=>E('gImp').click();
E('gImp').onchange=e=>{const f=e.target.files[0];if(!f)return;f.text().then(t=>{try{const d=JSON.parse(t);if(!d.garage||!d.garage.m)throw 0;if(!confirm('Replace your garage with this backup?'))return;Object.assign(G,d.garage);gs();if(d.breakin)localStorage.setItem('ptk_breakin',JSON.stringify(d.breakin));show();alert('Restored.')}catch(x){alert('That file is not a toolkit backup.')}})};
function show(){ensure();E('gMot').innerHTML=G.m.map((m,i)=>`<option value="${i}"${i===G.sel?' selected':''}>${esc(m.name)}</option>`).join('');hist();board();pairs();wear()}
window.garShow=show;
})();

// ===== Batch 2: health score, smoothness, multi-board, shop mode, language
(function(){
const E=id=>document.getElementById(id);
const GJ={hMine:'マイモーター',hHealth:'モーター健康スコア',hTrue:'タイヤ・ローターの振れ',hMulti:'全ボード表示',hKiosk:'ショップ／イベントモード',hApp:'アプリとして使う',
 bAdd:'追加',bKiosk:'ショップモード開始',lLang:'言語',kUnit:'回転/分',kGo:'計測 (5秒)',kCard:'結果カード',kBoard:'本日のトップ10',kExit:'← ツールに戻る（終了コード）',
 nTrue:'タイヤ（スピードテスター）またはモーター（モーター回転数）を回すと、1回転ごとのばらつきをリアルタイムで測ります。シャフト曲がり・タイヤの偏心・ホイールのガタは数値が高くなります。',
 nMulti:'同じWiFi上の各ツールキットのアドレスを追加すると、ここでまとめて表示できます（クラブで4台同時に慣らしなど）。',
 nKiosk:'ショップのカウンターやレース当日用の全画面モーターテスト。名前を入れて5秒計測すると、スコアと結果カードが出ます。終了には4桁のコードが必要です。',
 nApp:'ChromeやSafariで「ホーム画面に追加」を選ぶと、オウムのアイコンで全画面で開きます。ライブデータにはボードのWiFiが必要です。',
 Garage:'ガレージ','Speed tester':'スピードテスター','Motor RPM':'モーター回転数','Motor lab':'モーターラボ','My motors':'マイモーター',Leaderboard:'ランキング','Matched pairs':'ペア選び','Race-day check':'レース前チェック','Fade test':'垂れテスト','Brush wear forecast':'ブラシ摩耗予測',Calculators:'計算機','Share and backup':'共有とバックアップ',
 'Check now':'今すぐチェック','Start fade test':'垂れテスト開始','+ New motor':'+ 新しいモーター',Delete:'削除','Save live/peak RPM':'回転数を保存','Save Motor lab result':'ラボ結果を保存','Save top speed':'最高速を保存','Make result card':'結果カード作成','Back up all (file)':'全データをバックアップ','Restore from file':'ファイルから復元','Fill from my readings':'計測値を入力'};
const orig=new Map();
function lang(l){try{localStorage.setItem('ptk_lang',l)}catch(e){}
 document.querySelectorAll('#modes button,#viewGar h3,#viewGar button,#viewGar small,#kiosk [data-g]').forEach(el=>{
  if(el.children.length)return;if(!orig.has(el))orig.set(el,el.textContent);const o=orig.get(el),k=el.dataset.g||o;
  el.textContent=l==='ja'&&GJ[k]?GJ[k]:o});}

// shared tap on the live stream
const taps=[];es.addEventListener('message',e=>{let d;try{d=JSON.parse(e.data)}catch(x){return}taps.forEach(f=>f(d))});
let tapRpm=0,tapT=0,rq=[];
const rpmNow=()=>{const a=typeof liveRpm==='number'?liveRpm:0;const t=parseFloat((E('tRpm').textContent||'').replace(/[^0-9.]/g,''))||0;return Math.max(a,t,Date.now()-tapT<1500?tapRpm:0)};
window.ptkRpm=rpmNow;
taps.push(d=>{(d.p||[]).forEach(t=>rq.push(t));if(rq.length>400)rq=rq.slice(-400);
 const ppr=(typeof tc!=='undefined'&&tc.ppr)||1;
 if((d.p||[]).length){tapT=Date.now();const k=rq.slice(-Math.min(rq.length,ppr*20));if(k.length>ppr){const per=(k[k.length-1]-k[0])/(k.length-1)*ppr;tapRpm=per>0?60e6/per:0}}});
// --- health score
function health(){let G;try{G=JSON.parse(localStorage.getItem('ptk_garage')||'null')}catch(e){}
 const m=G&&G.m&&G.m[G.sel];if(!m){E('gHealth').innerHTML='<small>Save some results first.</small>';return}
 const rp=m.t.filter(t=>t.rpm).map(t=>t.rpm),fr=m.t.filter(t=>t.fric!=null).map(t=>t.fric),fd=m.t.filter(t=>t.fade!=null).map(t=>t.fade);
 const parts=[];let sc=0,w=0;
 if(rp.length){const p=rp[rp.length-1]/Math.max(...rp);const v=Math.max(0,Math.min(1,(p-0.85)/0.15));sc+=v*50;w+=50;parts.push(`speed vs best ${(p*100).toFixed(0)}%`)}
 if(fr.length>=1){const f=fr[fr.length-1],f0=Math.min(...fr);const v=Math.max(0,Math.min(1,1-(f/f0-1)/1));sc+=v*30;w+=30;parts.push(`friction ${fr.length>1?((f/f0-1)*100).toFixed(0)+'% above its lowest':'baseline set'}`)}
 if(fd.length){const v=Math.max(0,Math.min(1,1-fd[fd.length-1]/12));sc+=v*20;w+=20;parts.push(`fade ${fd[fd.length-1].toFixed(1)}%`)}
 if(!w){E('gHealth').innerHTML='<small>Save rpm, a Motor lab result or a fade test for this motor.</small>';return}
 const S=Math.round(sc/w*100),c=S>=85?'var(--ok)':S>=65?'var(--wa)':'var(--er)';
 E('gHealth').innerHTML=`<div class="verdict" style="color:${c}">${S} / 100</div>${esc(m.name)}: ${parts.join(' · ')}`}
const gs0=window.garShow;window.garShow=()=>{gs0&&gs0();health()};
// --- smoothness from per-pulse timing
let tq=[],last=0;
taps.push(d=>{const p=d.p||[];
 const ppr=(typeof cfg!=='undefined'&&cfg.mode==='speed')?(cfg.lines||1):((typeof tc!=='undefined'&&tc.ppr)||1);
 p.forEach(t=>{tq.push(t)});if(tq.length>4000)tq=tq.slice(-4000);
 const now=Date.now();if(now-last<500||E('viewGar').style.display==='none')return;last=now;
 const n=tq.length;if(n<ppr*12){E('gTrue').textContent='—';return}
 const per=[];for(let i=ppr;i<n;i+=ppr)per.push(tq[i]-tq[i-ppr]);const rec=per.slice(-60);
 const m=rec.reduce((a,b)=>a+b,0)/rec.length;if(!(m>0)||m>2e6){E('gTrue').textContent='—';return}
 const sd=Math.sqrt(rec.reduce((a,b)=>a+(b-m)*(b-m),0)/rec.length),cv=sd/m*100;
 const c=cv<0.5?'var(--ok)':cv<1.5?'var(--wa)':'var(--er)';
 E('gTrue').innerHTML=`<span style="color:${c}">±${cv.toFixed(2)}%</span>`;
 let extra='';
 if(ppr>=2){const seg=Array(ppr).fill(0),cnt=Array(ppr).fill(0);for(let i=Math.max(1,n-ppr*40);i<n;i++){seg[i%ppr]+=tq[i]-tq[i-1];cnt[i%ppr]++}
  const sm=seg.map((v,k)=>v/cnt[k]),mm=sm.reduce((a,b)=>a+b,0)/ppr,sk=(Math.max(...sm)-Math.min(...sm))/mm*100;extra=` One side of the turn is ${sk.toFixed(1)}% slower than the other${sk>3?': likely out of round or off centre.':'.'}`}
 E('gTrueW').textContent=(cv<0.5?'Very smooth.':cv<1.5?'Some wobble: check shaft, wheel fit and tyre.':'Rough: bent shaft, loose wheel or out-of-round tyre.')+extra;
 if(n>4000)tq=tq.slice(-2000);});
// --- multi-board
let MB=[];try{MB=JSON.parse(localStorage.getItem('ptk_boards')||'[]')}catch(e){}
const mbS=()=>{try{localStorage.setItem('ptk_boards',JSON.stringify(MB.map(b=>({ip:b.ip,name:b.name,ppr:b.ppr}))))}catch(e){}};
function mbOpen(b){try{b.es&&b.es.close()}catch(e){}b.rpm=0;b.pk=0;b.ok=false;
 try{b.es=new EventSource('http://'+b.ip+':81/events');b.es.onopen=()=>{b.ok=true;mbDraw()};b.es.onerror=()=>{b.ok=false;mbDraw()};
  b.es.onmessage=e=>{try{const d=JSON.parse(e.data);b.rpm=(+d.hz||0)*60/(b.ppr||1);b.pk=Math.max(b.pk,b.rpm);b.ok=true;b.t=Date.now()}catch(x){}}}catch(e){}}
function mbDraw(){E('mbList').innerHTML=MB.length?'<table>'+MB.map((b,i)=>`<tr><td><span class="dot${b.ok?' ok':''}"></span> ${esc(b.name||b.ip)}</td><td><b>${Math.round(b.rpm).toLocaleString()}</b> rpm</td><td>peak ${Math.round(b.pk).toLocaleString()}</td><td><button data-x="${i}">✕</button></td></tr>`).join('')+'</table>':'<small>No boards added.</small>';
 E('mbList').querySelectorAll('button').forEach(x=>x.onclick=()=>{const b=MB.splice(+x.dataset.x,1)[0];try{b.es.close()}catch(e){}mbS();mbDraw()})}
E('mbAdd').onclick=()=>{const ip=E('mbIp').value.trim().replace(/^https?:\/\//,'').replace(/\/.*$/,'');if(!ip)return;const b={ip,name:E('mbName').value.trim(),ppr:+E('mbPpr').value||1};MB.push(b);mbOpen(b);mbS();mbDraw();E('mbIp').value='';E('mbName').value=''};
let mbOn=false;const mbG=window.garShow;window.garShow=()=>{mbG&&mbG();if(!mbOn){mbOn=true;MB.forEach(mbOpen)}mbDraw()};
setInterval(()=>{if(E('viewGar').style.display!=='none'&&MB.length){MB.forEach(b=>{if(b.t&&Date.now()-b.t>2000)b.rpm=0});mbDraw()}},500);
// --- shop / event mode
let K={pin:null,top:[]};try{K=Object.assign(K,JSON.parse(localStorage.getItem('ptk_kiosk')||'{}'))}catch(e){}
const kS=()=>{try{localStorage.setItem('ptk_kiosk',JSON.stringify(K))}catch(e){}};
const today=()=>new Date().toDateString();
function kTop(){const t=K.top.filter(x=>x.day===today()).sort((a,b)=>b.rpm-a.rpm).slice(0,10);
 E('kTop').innerHTML=t.map((x,i)=>`<tr><td>${['🥇','🥈','🥉'][i]||i+1}</td><td style="text-align:left">${esc(x.name)}</td><td><b>${Math.round(x.rpm).toLocaleString()}</b></td></tr>`).join('')||'<tr><td>—</td></tr>'}
let kIv=null,kLast=null;
E('kOpen').onclick=()=>{if(!K.pin){const p=prompt('Choose a 4-digit exit code');if(!p||!/^\d{4}$/.test(p))return alert('Use 4 digits.');K.pin=p;kS()}
 E('kiosk').querySelector('.logo').outerHTML=document.querySelector('header .logo').outerHTML;
 E('kiosk').style.display='block';try{document.documentElement.requestFullscreen&&document.documentElement.requestFullscreen()}catch(e){}
 kTop();kIv=setInterval(()=>{E('kRpm').textContent=Math.round(rpmNow()).toLocaleString()},150)};
E('kExit').onclick=()=>{const p=prompt('Exit code');if(p!==K.pin)return;clearInterval(kIv);E('kiosk').style.display='none';try{document.exitFullscreen&&document.exitFullscreen()}catch(e){}};
E('kGo').onclick=()=>{const name=E('kName').value.trim()||'Guest';let pk=0,n=0,sum=0;E('kGo').disabled=true;E('kCard').style.display='none';
 const t0=Date.now();const iv=setInterval(()=>{const r=rpmNow();if(r>0){pk=Math.max(pk,r);if(Date.now()-t0>2000){sum+=r;n++}}
  E('kRes').textContent=Math.max(0,5-Math.floor((Date.now()-t0)/1000))+' ...';
  if(Date.now()-t0>=5000){clearInterval(iv);E('kGo').disabled=false;
   if(!n){E('kRes').textContent='No rpm seen: is the motor spinning on the sensor?';return}
   const avg=sum/n,steady=Math.max(0,100-(pk-avg)/pk*400);
   const tday=K.top.filter(x=>x.day===today()),rank=tday.filter(x=>x.rpm>avg).length+1;
   K.top.push({name,rpm:avg,day:today()});if(K.top.length>500)K.top=K.top.slice(-500);kS();kTop();
   kLast={name,avg,pk,steady,rank};
   E('kRes').innerHTML=`<b style="color:var(--acc)">${Math.round(avg).toLocaleString()} rpm</b> · steadiness ${steady.toFixed(0)}% · <b>#${rank}</b> today`;
   E('kCard').style.display='';
   if(window.speechSynthesis){speechSynthesis.cancel();speechSynthesis.speak(new SpeechSynthesisUtterance(name+', '+Math.round(avg)+' rpm. Number '+rank+' today.'))}}},200)};
E('kCard').onclick=()=>{if(!kLast)return;const c=document.createElement('canvas');c.width=c.height=1080;const x=c.getContext('2d');
 const g=x.createLinearGradient(0,0,0,1080);g.addColorStop(0,'#0d1b2a');g.addColorStop(1,'#123b52');x.fillStyle=g;x.fillRect(0,0,1080,1080);
 const img=new Image();img.onload=()=>{x.drawImage(img,440,70,200,200);fin()};img.onerror=fin;img.src='/icon.svg';
 function fin(){x.textAlign='center';x.fillStyle='#e8edf3';x.font='bold 50px system-ui';x.fillText("People's Toolkit Mega",540,340);
  x.fillStyle='#3ddc97';x.font='bold 84px system-ui';x.fillText(kLast.name,540,480);
  x.fillStyle='#e8edf3';x.font='bold 170px system-ui';x.fillText(Math.round(kLast.avg).toLocaleString(),540,700);
  x.fillStyle='#8b96a5';x.font='44px system-ui';x.fillText('rpm · steadiness '+kLast.steady.toFixed(0)+'% · #'+kLast.rank+' today',540,790);
  x.font='32px system-ui';x.fillText(new Date().toLocaleDateString()+' · by Pappagallo Labo',540,1010);
  c.toBlob(bl=>{const a=document.createElement('a');a.href=URL.createObjectURL(bl);a.download=kLast.name.replace(/[^\w]+/g,'_')+'_motor.png';a.click()})}};
})();

// ===== Full Japanese / English switch for the whole page
(function(){
const JA={"by Pappagallo Labo": "by Pappagallo Labo", "Sensor ON": "センサー ON", "Sensor OFF": "センサー OFF", "Speed tester": "スピードテスター", "Motor RPM": "モーター回転数", "Motor lab": "モーターラボ", "Autopilot": "慣らし", "Garage": "ガレージ", "Sensor signal is chattering. Adjust the sensor height or the module's sensitivity knob.": "センサー信号がチャタリングしています。センサーの高さか、モジュールの感度つまみを調整してください。", "Tire RPM": "タイヤ回転数", "Motor RPM (from gearing)": "モーター回転数（ギア比から）", "Peak speed": "最高速度", "Peak motor RPM": "最高モーター回転数", "Line pulse rate": "ライン検出レート", "Rolled distance": "走行距離", "Speed, last 10 s": "速度（直近10秒）", "Sensor": "センサー", "Line signal": "ライン信号", "Mount the QRE1113 1 to 3 mm from the tire and roll the white line past it. It learns the black and white levels by itself. If the signal is weak, move it closer or shade it from sunlight. This choice applies to all three tabs.": "QRE1113をタイヤから1〜3mmの位置に取り付け、白線を通過させてください。黒と白のレベルは自動で学習します。信号が弱い場合は近づけるか、日光を遮ってください。この設定は3つのタブすべてに適用されます。", "Tire OD (mm)": "タイヤ径（mm）", "Custom...": "カスタム…", "Gear ratio": "ギア比", "White lines on tire": "タイヤの白線の数", "Reset run": "計測リセット", "Speed is the free-spinning tire speed (OD x tire RPM), not on-track speed under load. Measure your real OD with calipers. Changing OD, gearing or line count resets the run.": "速度は空転時のタイヤ速度（径×タイヤ回転数）で、負荷のかかったコース上の速度ではありません。実際の径はノギスで測ってください。径・ギア比・白線の数を変えると計測がリセットされます。", "Torque test (car on a stand, wheels free, sensor on the tire line)": "トルクテスト（マシンを台に載せ、タイヤを浮かせ、センサーをタイヤの白線に）", "Enter the wheel details, press Arm, then power the motor": "ホイールの情報を入力し、「準備」を押してからモーターに通電してください", "Peak torque (mN·m)": "最大トルク（mN·m）", "Live motor RPM": "現在のモーター回転数", "Peak torque happened at": "最大トルク時の回転数", "Top motor RPM reached": "到達した最高モーター回転数", "Mass of one wheel + tire (g)": "ホイール＋タイヤ1個の重さ（g）", "Driven wheels": "駆動輪の数", "Wheel shape": "ホイールの形状", "Solid disc": "中実ディスク", "Mostly rim and tire": "ほぼリムとタイヤ", "Thin ring": "薄いリング", "Calibration factor (1.00 = none)": "補正係数（1.00＝補正なし）", "Arm": "準備", "Clear": "クリア", "Uses the tire OD, gear ratio and white-line count set above. Torque is shown at the motor shaft, and the card reports the peak of the run. Only the wheels' inertia is counted, so expect it to read low: raise the calibration factor if you know the true value. 1 mN·m = 1000 µN·m. Use fresh batteries or a 2.4-3.0 V supply.": "上で設定したタイヤ径・ギア比・白線の数を使います。トルクはモーター軸での値で、計測中の最大値を表示します。ホイールの慣性しか計算しないので低めに出ます。正しい値が分かる場合は補正係数を上げてください。1 mN·m = 1000 µN·m。新しい電池か2.4〜3.0Vの電源を使ってください。", "Peak RPM": "最高回転数", "Pulse rate": "パルス数", "RPM, last 10 s": "回転数（直近10秒）", "Pulses per revolution": "1回転あたりのパルス数", "Idle · no log saved": "待機中・ログなし", "Start log": "ログ開始", "Download CSV": "CSVをダウンロード", "Reset peak": "最高値リセット", "Delete log": "ログ削除", "Put one strip of white tape (or an evenly spaced set) on the motor shaft, point the sensor at it and set the pulses per revolution. The log is saved on the board (t_ms,rpm at 100 Hz), so a WiFi dropout can't lose data. Starting a new log overwrites the saved one.": "モーター軸に白いテープを1本（または等間隔に複数）貼り、センサーを向けて1回転あたりのパルス数を設定してください。ログはボードに保存される（t_ms,rpm、100Hz）ので、WiFiが切れてもデータは失われません。新しいログを始めると前のログは上書きされます。", "Motor torque test: open the": "モーターのトルクテスト：", "tab. It uses the armature weight and diameter, fits the spin-up and the coast-down, and draws torque and power curves.": "タブを開いてください。アーマチュアの重さと径を使い、回転上昇と惰性停止を解析して、トルクと出力のカーブを描きます。", "offline": "オフライン", "live": "ライブ", "Live": "ライブ", "Peak rpm": "最高回転数", "Avg 1 s": "1秒平均", "Torque mN·m": "トルク mN·m", "rev / s": "回転/秒", "Glitches": "ノイズ", "Precision rpm (1 s gate)": "高精度回転数（1秒ゲート）", "Mean of last 10 gates": "直近10ゲートの平均", "± 1σ (gate to gate)": "± 1σ（ゲート間）", "Ripple ± 1σ (4 ms)": "脈動 ± 1σ（4ms）", "● Record CSV": "● CSV記録", "Torque here is live I·α: positive while speeding up, negative while slowing down. Use the torque test for stall torque.": "ここのトルクはリアルタイムのI·αです。加速中はプラス、減速中はマイナスになります。ストールトルクはトルクテストで測ってください。", "Live chart · 4 ms samples": "ライブグラフ・4msサンプル", "torque": "トルク", "Pause": "一時停止", "Torque test · from armature inertia": "トルクテスト・アーマチュアの慣性から", "Motor stopped, battery fresh, nothing on the shaft but the RPM cap.": "モーター停止、新しい電池、軸には回転数キャップ以外何も付けない。", "Press": "押す：", "Switch the motor": "モーターを", "ON": "ON", ", let it reach full speed and hold it 3–5 s (fast motors need longer).": "にして最高回転まで上げ、3〜5秒保持（速いモーターは長めに）。", "Switch it": "", "OFF": "OFFにして", "and let it coast to a stop. Don't touch it.": "惰性で止まるまで待つ。触らないでください。", "Motor name / note": "モーター名／メモ", "Cancel": "キャンセル", "Idle": "待機中", "Stall torque mN·m": "ストールトルク mN·m", "Stall torque g·cm": "ストールトルク g·cm", "Uncertainty ± (95%)": "誤差 ±（95%）", "No-load rpm": "無負荷回転数", "Peak output W": "最大出力 W", "Friction @ full speed mN·m": "最高回転時の摩擦 mN·m", "Stall incl. friction mN·m": "摩擦込みストール mN·m", "Time constant ms": "時定数 ms", "0→90% time ms": "0→90% 到達時間 ms", "Fit R²": "フィット R²", "Pulses / glitches": "パルス／ノイズ", "Break-in coach · fuzzy logic and self-learning model": "慣らしコーチ・ファジー論理と自己学習モデル", "Runs shorter than 20 s are kept but not learned from. Use a steady low voltage (a bench power supply is ideal here). With the smart coach on, your run and rest times are only the starting point: it lengthens or shortens them from how the motor behaves, tells you why, and warns you if friction or roughness jumps. The coach times each run, watches for heat (rpm falling while running), measures friction on every coast-down, and learns the bedding-in curve to tell you when the motor is done.": "20秒未満の回は記録しますが学習には使いません。安定した低電圧（安定化電源が理想）を使ってください。スマートコーチをオンにすると、設定した運転・休止時間は出発点にすぎません。モーターの状態に応じて時間を延ばしたり縮めたりし、その理由を伝え、摩擦や回転の荒れが急に増えると警告します。各回の時間を計り、熱（運転中の回転低下）を監視し、惰性停止のたびに摩擦を測定し、なじみのカーブを学習して慣らし完了を知らせます。", "Motor name": "モーター名", "Voltage (note)": "電圧（メモ）", "Run each cycle, s": "1回の運転 秒", "Cool between, s": "休止 秒", "Heat alarm, % drop/min": "熱アラーム 低下%/分", "Done when gain over 3 cycles < %": "3回の伸びが何%未満で完了", "smart coach (adjusts run and rest)": "スマートコーチ（運転・休止を自動調整）", "alternate FWD / REV": "正転／逆転を交互に", "sound + vibrate": "音＋振動", "Start session": "セッション開始", "End session": "セッション終了", "Reset": "リセット", "Not started": "未開始", "Break-in progress": "慣らしの進み具合", "Run time left (est.)": "残り運転時間（推定）", "Cycles": "回数", "Total run min": "合計運転 分", "RPM gain so far": "これまでの回転数の伸び", "Predicted final rpm": "予測最終回転数", "Friction trend": "摩擦の傾向", "Model fit (R²)": "モデル適合度（R²）", "Next run / rest, s": "次の運転／休止 秒", "Sure it is finished": "完了の確からしさ", "Speed wobble, turn to turn": "1回転ごとの回転ムラ", "Supply volts (start → now)": "電源電圧（開始→現在）", "Dir": "方向", "Run s": "運転 秒", "Volts": "電圧", "Settled rpm": "安定回転数", "Δ vs first %": "初回比 %", "Heat %/min": "熱 %/分", "Friction mN·m": "摩擦 mN·m", "Wobble %": "ムラ %", "Cool s": "休止 秒", "Coach": "コーチ", "Run history": "計測履歴", "Motor": "モーター", "Time": "時刻", "Stall mN·m": "ストール mN·m", "Stall g·cm": "ストール g·cm", "Peak W": "最大 W", "τ ms": "τ ms", "Repeatability · by motor": "再現性・モーター別", "Runs": "回数", "Stall mN·m mean": "ストール平均 mN·m", "± SD": "± 標準偏差", "CV %": "変動係数 %", "±95% of mean": "平均の±95%", "No-load rpm mean": "無負荷回転数 平均", "Lab practice: 5+ runs per motor, same battery state, motor warmed up 30 s first. CV under 2% = very repeatable.": "測定のコツ：1モーター5回以上、同じ電池状態で、最初に30秒暖機。変動係数2%未満なら再現性はとても良好です。", "Last run raw pulses CSV": "直近の生パルスCSV", "Clear history": "履歴を消去", "Settings · armature": "設定・アーマチュア", "Strips per rev (PPR)": "1回転あたりの白線数（PPR）", "Max rpm (hard ceiling)": "最大回転数（上限）", "Armature weight g": "アーマチュア重量 g", "Armature diameter mm": "アーマチュア径 mm", "Shape factor (0.5 = solid)": "形状係数（0.5＝中実）", "RPM cap weight g": "回転数キャップ重量 g", "RPM cap diameter mm": "回転数キャップ径 mm", "Save to board": "ボードに保存", "Weigh the armature on its own (kitchen scale is fine) and measure the iron stack with calipers. Torque scales directly with inertia, so a 10% error in weight or diameter² gives a 10% error in torque. Max rpm is only a hard ceiling (default 100000). Above 3000 rpm a smart filter rejects any pulse that arrives sooner than 45% of the normal spacing, at any speed.": "アーマチュア単体の重さを量り（キッチンスケールで可）、鉄心をノギスで測ってください。トルクは慣性に比例するので、重さや径²の10%の誤差はトルクの10%の誤差になります。最大回転数は上限値にすぎません（初期値100000）。3000rpm以上では、通常間隔の45%より早く来たパルスをスマートフィルターが除外します。", "Inertia calibration · lab method": "慣性の校正・ラボ方式", "Removes the guesswork in the shape factor. You measure the armature's real inertia by adding a known one (a flat steel washer glued or pressed onto the RPM cap) and comparing how fast it coasts down. Coast-down doesn't depend on the power supply, so a bench supply is fine here.": "形状係数の推測をなくします。既知の慣性（回転数キャップに接着または圧入した平ワッシャー）を加え、惰性停止の速さを比べてアーマチュアの実際の慣性を測ります。惰性停止は電源に左右されないので、安定化電源で問題ありません。", "Run a torque test as normal (switch OFF and let it coast). Press": "通常どおりトルクテストを行い（OFFにして惰性で止める）、押す：", "Use last run as A": "直近の計測をAにする", "Fit the washer. Weigh it and measure it. Run again, press": "ワッシャーを付け、重さと寸法を測る。もう一度計測して押す：", "Use last run as B": "直近の計測をBにする", "Calculate": "計算", ", then": "、次に", "Apply": "適用", ". Remove the washer.": "。ワッシャーを外す。", "Washer weight g": "ワッシャー重量 g", "Outer diameter mm": "外径 mm", "Hole diameter mm": "穴径 mm", "Settings · WiFi login": "設定・WiFiログイン", "WiFi or hotspot name": "WiFiまたはテザリング名", "Password": "パスワード", "Save & restart": "保存して再起動", "Tip: keep the phone close to the board and the screen on while a test runs.": "ヒント：計測中はスマホをボードの近くに置き、画面をつけたままにしてください。", "Update over WiFi": "WiFiでアップデート", "Program built ok": "プログラムは正常", "Program file (.ino.bin)": "プログラムファイル（.ino.bin）", "Update password": "アップデート用パスワード", "Update board": "ボードを更新", "In the Arduino IDE: Sketch, Export Compiled Binary, then Sketch, Show Sketch Folder. Look in the build folder for the file ending in .ino.bin (not bootloader, partitions or merged). Stop the motor and keep the board powered until this says it is finished. Your settings and history are kept.": "Arduino IDEで「スケッチ → コンパイルしたバイナリを出力」、次に「スケッチ → スケッチのフォルダを表示」。buildフォルダ内の .ino.bin で終わるファイルを選んでください（bootloader・partitions・mergedではないもの）。完了と表示されるまでモーターを止め、ボードの電源を切らないでください。設定と履歴は保持されます。", "People's Toolkit Mega v6.0 · free and open source · written with AI and inputs by Pappagallo Labo": "People's Toolkit Mega v6.0・無料のオープンソース・AIとPappagallo Laboのアイデアで作成", "My motors": "マイモーター", "+ New motor": "+ 新しいモーター", "Delete": "削除", "Save live/peak RPM": "回転数を保存", "Save Motor lab result": "ラボ結果を保存", "Save top speed": "最高速を保存", "Leaderboard": "ランキング", "Tap a heading to sort.": "見出しをタップで並べ替え。", "Matched pairs": "ペア選び", "Motors paired by best rpm, closest first. Handy for picking a matched set or a spare.": "最高回転数が近い順にモーターをペアにします。揃ったセットや予備選びに便利です。", "Race-day check": "レース前チェック", "Spin the chosen motor on the Motor RPM tab, then press Check. It compares the live rpm with that motor's best.": "選んだモーターを回して「チェック」を押すと、現在の回転数をそのモーターの最高記録と比べます。", "Check now": "今すぐチェック", "Fade test": "垂れテスト", "Run the motor at a steady supply. The test records rpm and shows how much it drops off over the run, like a race distance.": "安定した電源でモーターを回します。回転数を記録し、レース距離のように時間とともにどれだけ垂れるかを表示します。", "1 minute": "1分", "2 minutes": "2分", "3 minutes": "3分", "Start fade test": "垂れテスト開始", "Stop": "停止", "Brush wear forecast": "ブラシ摩耗予測", "Needs 3 or more saved rpm results for this motor.": "このモーターの回転数記録が3件以上必要です。", "Calculators": "計算機", "Motor rpm": "モーター回転数", "Tyre OD mm": "タイヤ径 mm", "Measured top km/h": "実測最高速 km/h", "Course length m": "コース長 m", "Laps": "周回数", "Fill from my readings": "計測値を入力", "Theory speed = motor rpm ÷ gear × tyre circumference. Drivetrain loss compares it with your measured speed. Lap times assume the car holds top speed, so treat them as a best case.": "理論速度＝モーター回転数÷ギア比×タイヤ外周。駆動ロスはこれと実測速度を比べたものです。ラップタイムは最高速を維持した場合の計算なので、最速の目安としてください。", "Share and backup": "共有とバックアップ", "Make result card": "結果カード作成", "Back up all (file)": "全データをバックアップ", "Restore from file": "ファイルから復元", "Speak results": "結果を読み上げる", "Motor health score": "モーター健康スコア", "Tyre and rotor smoothness": "タイヤ・ローターの振れ", "Spin the tyre (Speed tester) or motor (Motor RPM). It measures how evenly each turn takes, live. A bent shaft, out-of-round tyre or loose wheel shows as a high number.": "タイヤ（スピードテスター）またはモーター（モーター回転数）を回すと、1回転ごとのばらつきをリアルタイムで測ります。シャフト曲がり・タイヤの偏心・ホイールのガタは数値が高くなります。", "All my boards": "全ボード表示", "Add the address of each toolkit on your WiFi to watch them all here, e.g. a club running in 4 motors at once.": "同じWiFi上の各ツールキットのアドレスを追加すると、ここでまとめて表示できます（クラブで4台同時に慣らしなど）。", "Add": "追加", "Shop / event mode": "ショップ／イベントモード", "A full-screen motor test for a shop counter or race day: anyone types a name, tests a motor for 5 seconds and gets a score and a result card. Exit needs your 4-digit code.": "ショップのカウンターやレース当日用の全画面モーターテスト。名前を入れて5秒計測すると、スコアと結果カードが出ます。終了には4桁のコードが必要です。", "Start shop mode": "ショップモード開始", "Use it like an app": "アプリとして使う", "In Chrome or Safari choose \"Add to Home screen\". It opens full screen with the parrot icon. It still needs the board's WiFi to show live data.": "ChromeやSafariで「ホーム画面に追加」を選ぶと、オウムのアイコンで全画面で開きます。ライブデータにはボードのWiFiが必要です。", "Language": "言語", "Test (5 s)": "計測（5秒）", "Result card": "結果カード", "Today's top 10": "本日のトップ10", "exit": "終了", "OD in mm": "径（mm）", "ratio, e.g. 4.2": "ギア比 例：4.2", "e.g. Motor A, 2.4 V": "例：モーターA、2.4V", "e.g. Motor B #2": "例：モーターB #2", "e.g. 1.5 V": "例：1.5V", "Note for the next save, e.g. new brushes, oiled bushings": "次の保存用メモ 例：ブラシ交換、軸受に注油", "Name": "名前", "pulses per rev": "1回転のパルス数", "Your name / motor": "名前／モーター", "Best rpm": "最高回転数", "Stall mN·m ": "ストール mN·m", "Friction": "摩擦", "Fade %": "垂れ %", "Top km/h": "最高速 km/h", "Tests": "計測数", "No results yet.": "まだ記録がありません。", "Save some results first.": "先に記録を保存してください。", "Save rpm for at least two motors.": "2台以上のモーターの回転数を保存してください。", "READY TO RACE": "レース準備OK", "OK, slightly down": "OK、やや低下", "CHECK IT": "要チェック", "No boards added.": "ボードが追加されていません。", "Recording...": "記録中…"};
const keep=new WeakMap();let cur='en';
function tr(root){
 const w=document.createTreeWalker(root,NodeFilter.SHOW_TEXT);let n;const list=[];while(n=w.nextNode())list.push(n);
 list.forEach(n=>{const p=n.parentElement;if(!p||p.closest('script,style,svg,#gLang,#viewAuto'))return;
  if(!keep.has(n))keep.set(n,n.textContent);const o=keep.get(n),k=o.trim();
  if(cur==='ja'&&JA[k]!==undefined){const v=o.replace(k,JA[k]);if(n.textContent!==v)n.textContent=v}
  else if(cur==='en'&&n.textContent!==o&&JA[k]!==undefined)n.textContent=o});
 root.querySelectorAll&&root.querySelectorAll('[placeholder]').forEach(e=>{if(!e.dataset.ph)e.dataset.ph=e.placeholder;const o=e.dataset.ph;e.placeholder=cur==='ja'&&JA[o]?JA[o]:o});}
let busy=false;const mo=new MutationObserver(ms=>{if(busy||cur!=='ja')return;busy=true;ms.forEach(m=>{const t=m.target.nodeType===3?m.target.parentElement:m.target;if(t&&!t.closest('#gLang')){m.addedNodes.forEach(a=>{if(a.nodeType===3)keep.delete(a)});if(m.type==='characterData')keep.delete(m.target);tr(t)}});busy=false});
mo.observe(document.body,{subtree:true,childList:true,characterData:true});
function set(l){cur=l;try{localStorage.setItem('ptk_lang',l)}catch(e){}document.documentElement.lang=l;busy=true;tr(document.body);busy=false}
window.ptkLang=set;const sel=document.getElementById('gLang');sel.value=localStorage.getItem('ptk_lang')||'en';sel.onchange=e=>set(e.target.value);
setTimeout(()=>set(sel.value),20);
})();

(function(){const t=document.getElementById('gTheme');t.value=localStorage.getItem('ptk_theme')||'sw';
 t.onchange=()=>{document.documentElement.classList.toggle('sw',t.value==='sw');try{localStorage.setItem('ptk_theme',t.value)}catch(e){}};})();

// ===== Autopilot: the page side. The session itself runs on the board. =====
(function(){
const E=id=>document.getElementById(id),ja=()=>E('gLang').value==='ja',L=(e,j)=>ja()?j:e;
const LS=(k,d)=>{try{return JSON.parse(localStorage.getItem(k))||d}catch(e){return d}},SS=(k,v)=>{try{localStorage.setItem(k,JSON.stringify(v))}catch(e){}};
const n0=v=>isFinite(v)?Math.round(v).toLocaleString():'—',nf=(v,d)=>isFinite(v)?(+v).toFixed(d):'—',sg=(v,d)=>(v>=0?'+':'')+nf(v,d);
const mm=s=>{s=Math.max(0,Math.round(s));return Math.floor(s/60)+':'+String(s%60).padStart(2,'0')};
const med=a=>{const b=a.filter(isFinite).sort((x,y)=>x-y),n=b.length;return n?(b[(n-1)>>1]+b[n>>1])/2:NaN},mean=a=>a.reduce((x,y)=>x+y,0)/a.length;
const big=v=>v>=1e6?(v/1e6).toFixed(2)+'M':v>=1e4?Math.round(v/1e3)+'k':n0(v);
// Tamiya's published figures at the recommended load, 2.4-3.0 V: rpm, mN·m, A. C carbon, M metal brushes, 1 = not allowed in official Tamiya races in Japan
const TY={hd3:['Hyper-Dash 3','ハイパーダッシュ3',17200,21200,1.4,1.9,1.6,3,'C'],pd:['Power-Dash','パワーダッシュ',19900,23600,1.5,2,2.5,3.3,'C'],sd:['Sprint-Dash','スプリントダッシュ',20700,27200,1.3,1.8,2.8,3.8,'C'],
 ld:['Light-Dash','ライトダッシュ',14600,17800,1.3,1.9,1.5,2.2,'M'],tt:['Torque-Tuned 2','トルクチューン2',12300,14700,1.6,2,1.7,2,'M'],at:['Atomic-Tuned 2','アトミックチューン2',12700,14900,1.5,1.8,1.8,2.2,'M'],rt:['Rev-Tuned 2','レブチューン2',13400,15200,1.2,1.5,1.6,2,'M'],
 hdp:['Hyper-Dash PRO','ハイパーダッシュPRO',17200,21200,1.4,1.9,1.6,3,'C'],mdp:['Mach-Dash PRO','マッハダッシュPRO',20000,24500,1.3,1.8,2.6,3.5,'C'],ldp:['Light-Dash PRO','ライトダッシュPRO',14600,17800,1.3,1.9,1.5,2.2,'M'],
 ttp:['Torque-Tuned 2 PRO','トルクチューン2 PRO',12200,14400,1.7,2.1,1.7,2,'M'],atp:['Atomic-Tuned 2 PRO','アトミックチューン2 PRO',12300,14500,1.6,1.8,1.5,1.7,'M'],rtp:['Rev-Tuned 2 PRO','レブチューン2 PRO',13200,14900,1.2,1.5,1.5,1.8,'M'],
 ud:['Ultra-Dash','ウルトラダッシュ',24000,27500,1.4,1.9,4,5,'C',1],pl:['Plasma-Dash','プラズマダッシュ',25000,28000,1.4,1.9,4.1,5.2,'C',1],x:['Other motor','その他',0,0,0,0,0,0,'C']};
// steps: volts, amp limit, F/R/A(uto), seconds, rest seconds
const RC=[
 {k:'one',en:'One knob',ja:'ワンノブ',br:'C',s:[[1,2,'A',3600,600]],c:3,p:.3,we:'Set the charger once and walk away. Auto flips direction every 30 seconds, and the board uses each flip as a small test. It tells you to stop when the gain dries up.',wj:'充電器の設定は1回だけ。オートは30秒ごとに正逆が切り替わり、ボードは毎回の切り替えを小さなテストとして使います。伸びが止まったら知らせます。'},
 {k:'stair',en:'Staircase',ja:'階段',br:'C',s:[[.8,2,'A',900,120],[1.2,2,'A',900,120],[1.5,2,'A',600,180],[3,2,'F',60,300]],c:4,p:.3,we:'Seats gently at 0.8 V, then climbs. Each stage ends early once it goes flat. One minute at 3 V clears the dust and gives a race-voltage reading.',wj:'0.8Vでやさしく当たりを付けてから段階的に上げます。伸びが止まった段は早めに終了。最後の3V・1分でカーボン粉を飛ばし、レース電圧の回転数も測ります。'},
 {k:'slow',en:'Low and slow',ja:'低電圧じっくり',br:'C',s:[[1,2,'F',1200,300],[1,2,'R',1200,300],[3,2,'F',60,300]],c:5,p:.4,we:'The classic: 20 minutes each way at 1 V with rests, then a 3 V check.',wj:'定番：1Vで正転・逆転を20分ずつ、休憩をはさんで3Vで確認。'},
 {k:'cu',en:'Copper quick',ja:'銅ブラシ短時間',br:'M',s:[[1.5,1.5,'A',120,180],[2.4,2,'F',60,180]],c:5,p:.5,cap:150000,we:'Metal brushes seat fast and wear fast. Short runs, frequent checks, and a hard limit on total turns.',wj:'金属ブラシはなじむのも減るのも早いので、短時間でこまめに確認し、総回転数に上限を設けます。'},
 {k:'fresh',en:'Freshen up',ja:'リフレッシュ',br:'*',s:[[1,2,'A',600,60],[3,2,'F',60,0]],c:1,p:0,we:'After a race or a clean: ten easy minutes, then a 3 V check.',wj:'レース後や清掃後に：やさしく10分、その後3Vで確認。'},
 {k:'warm',en:'Race warm-up',ja:'レース前暖機',br:'*',s:[[2.4,2,'F',180,0]],c:1,p:0,we:'Tells you the moment the rpm levels off, so you stop warming and go.',wj:'回転数が安定した瞬間に知らせます。暖めすぎずにスタートへ。'},
 {k:'dna',en:'Motor DNA',ja:'モーターDNA',br:'*',s:[[1,2,'F',60,0],[2,2,'F',60,0],[3,2,'F',60,0],[2,2,'F',60,0],[1,2,'F',60,0]],c:1,p:0,we:'Five one-minute runs, up and back down so that warming and bedding-in cancel out. Do it before and after break-in, with the motor cold.',wj:'1分×5回。電圧を上げて下げることで、発熱やなじみの影響を打ち消します。慣らしの前と後に、冷えた状態で行います。'},
 {k:'my',en:'My own',ja:'自作',br:'*',s:[[1,2,'F',600,120],[1,2,'R',600,120]],c:3,p:.3,we:'Up to 12 steps, any mix. Tap a number to change it.',wj:'最大12ステップ、自由に組めます。数字をタップして変更。'}];
let rk='one',P=null,S=null,segs=[],tr=[],stride=1,prog=null,sid=0,lastSt=-1,off=0,busy=false,edit=false,warmSaid=0;
const sv=LS('ptk_ap',{});let BR=LS('ptk_brain',{s:[]});if(!Array.isArray(BR.s))BR={s:[]};
const clone=r=>({k:r.k,name:r.name||r.en,s:r.s.map(x=>x.slice()),c:r.c,p:r.p||0,t:r.t||0,cap:r.cap||0});
const rec=k=>RC.find(r=>r.k===k)||RC[0];
if(sv.my&&Array.isArray(sv.my.s))Object.assign(rec('my'),{s:sv.my.s,c:sv.my.c,p:sv.my.p,cap:sv.my.cap,t:sv.my.t,name:sv.my.name});
const live=()=>S&&S.id&&S.st>0&&S.st!==5;
// ---- garage link
const g=()=>window.ptkG,cur=()=>{const m=g().cur();if(m&&!m.ty){m.ty='hd3';m.br='C'}return m};
function motSel(){const G=g().G;if(!G.m.length){G.m.push({name:'Motor 1',t:[]});G.sel=0;g().save()}
 E('aMot').innerHTML=G.m.map((m,i)=>`<option value="${i}">${esc(m.name)}</option>`).join('')+`<option value="+">${L('+ New motor','+ 新しいモーター')}</option>`;E('aMot').value=G.sel;
 E('aTy').innerHTML=Object.keys(TY).map(k=>`<option value="${k}">${TY[k][ja()?1:0]}</option>`).join('');const m=cur();E('aTy').value=TY[m.ty]?m.ty:'x';E('aBr').value=m.br||'C';}
E('aMot').onchange=e=>{const G=g().G;if(e.target.value==='+'){const n=prompt(L('Name this motor','モーターの名前'),TY[cur().ty][0]+' #'+(G.m.length+1));if(n){G.m.push({name:n.slice(0,38),t:[],ty:cur().ty,br:cur().br});G.sel=G.m.length-1}}else G.sel=+e.target.value;g().save();motSel();pickBrush();all()};
E('aTy').onchange=e=>{const m=cur();m.ty=e.target.value;m.br=TY[m.ty][8];g().save();motSel();pickBrush();all()};
E('aBr').onchange=e=>{cur().br=e.target.value;g().save();pickBrush();all()};
function pickBrush(){const r=rec(rk),b=cur().br||'C';if(r.br!=='*'&&r.br!==b)setRec(b==='M'?'cu':'one');else recs()}
// ---- programme editor
function setRec(k){rk=k;P=clone(rec(k));edit=k==='my';recs();steps()}
function recs(){const b=cur().br||'C';E('aRec').innerHTML=RC.filter(r=>r.br==='*'||r.br===b).map(r=>`<button data-k="${r.k}" class="${r.k===rk?'on':''}">${esc(r.name&&r.k==='my'?r.name:L(r.en,r.ja))}</button>`).join('');
 E('aRec').querySelectorAll('button').forEach(x=>x.onclick=()=>{if(!live())setRec(x.dataset.k)});const r=rec(rk);E('aWhy').textContent=L(r.we,r.wj)}
const dn=d=>({F:L('Forward','正転'),R:L('Reverse','逆転'),A:L('Auto','オート')})[d];
function steps(){const now=live()&&S.step;const src=live()&&prog?prog.s:P.s;
 E('aSteps').innerHTML='<table><tr><th>#</th><th>V</th><th>A</th><th>'+L('Direction','方向')+'</th><th>'+L('Run min','運転 分')+'</th><th>'+L('Rest min','休憩 分')+'</th><th></th></tr>'+src.map((x,i)=>`<tr class="${now===i?'now':''}"><td>${i+1}</td>`+(edit&&!live()?`<td><input type="number" step="0.1" min="0.5" max="6" value="${x[0]}" data-i="${i}" data-f="0"></td><td><input type="number" step="0.1" min="0.1" max="2" value="${x[1]}" data-i="${i}" data-f="1"></td><td><select data-i="${i}" data-f="2">${['F','R','A'].map(d=>`<option value="${d}"${d===x[2]?' selected':''}>${dn(d)}</option>`).join('')}</select></td><td><input type="number" min="1" max="60" value="${x[3]/60}" data-i="${i}" data-f="3"></td><td><input type="number" min="0" max="120" step="0.5" value="${x[4]/60}" data-i="${i}" data-f="4"></td><td><button data-d="${i}">✕</button></td>`:`<td>${x[0].toFixed(1)}</td><td>${x[1].toFixed(1)}</td><td>${dn(x[2])}</td><td>${+(x[3]/60).toFixed(1)}</td><td>${+(x[4]/60).toFixed(1)}</td><td></td>`)+'</tr>').join('')+'</table>'+(live()?'':edit?`<button id="aAdd">${L('+ Add step','+ ステップ追加')}</button>`:`<button id="aEd">${L('Edit a copy','コピーして編集')}</button>`);
 const T=E('aSteps');T.querySelectorAll('[data-f]').forEach(e=>e.onchange=()=>{const i=+e.dataset.i,f=+e.dataset.f;let v=e.value;if(f===2)P.s[i][2]=v;else{v=+v||0;const lim=[[.5,6],[.1,2],0,[1,60],[0,120]][f];v=Math.min(lim[1],Math.max(lim[0],v));P.s[i][f]=f<2?Math.round(v*10)/10:Math.round(v*60)}keep();steps()});
 T.querySelectorAll('[data-d]').forEach(e=>e.onclick=()=>{if(P.s.length>1)P.s.splice(+e.dataset.d,1);keep();steps()});
 if(E('aAdd'))E('aAdd').onclick=()=>{if(P.s.length<12)P.s.push(P.s[P.s.length-1].slice());keep();steps()};
 if(E('aEd'))E('aEd').onclick=()=>{const c=clone(P);Object.assign(rec('my'),{s:c.s,c:c.c,p:c.p,cap:c.cap,t:c.t,name:undefined});setRec('my');keep()};
 if(!live()){E('aCyc').value=P.c;E('aPlat').value=P.p;E('aTar').value=P.t||'';E('aCap').value=P.cap||''}
 const hi=Math.max(...src.map(x=>x[0]));if(!live()&&hi>3)E('aSteps').insertAdjacentHTML('beforeend',say('wa',L('Tamiya rates these motors for 2.4 to 3.0 V. Above 3 V they arc, overheat and lose life.','タミヤの指定電圧は2.4〜3.0Vです。3Vを超えると火花・発熱が増え、寿命が縮みます。')))}
function keep(){if(rk!=='my')return;Object.assign(rec('my'),{s:P.s,c:P.c,p:P.p,cap:P.cap,t:P.t});sv.my={s:P.s,c:P.c,p:P.p,cap:P.cap,t:P.t,name:P.name==='My own'?undefined:P.name};SS('ptk_ap',sv)}
[['aCyc','c',1,99],['aPlat','p',0,20],['aTar','t',0,99999],['aCap','cap',0,4e9]].forEach(([id,f,lo,hi])=>E(id).onchange=e=>{P[f]=Math.min(hi,Math.max(lo,+e.target.value||0));keep()});
const enc=x=>x.map(q=>[q[0],q[1],q[2],q[3],q[4]].join(',')).join(';');
function dec(t){const o=String(t).split(';').map(q=>{const a=q.split(',');return[+a[0],+a[1],a[2],+a[3],+a[4]]});return o.length&&o.length<=12&&o.every(a=>a[0]>=.1&&a[0]<=6&&a[1]>0&&a[1]<=5&&/^[FRA]$/.test(a[2])&&a[3]>=5&&a[3]<=36000&&a[4]>=0&&a[4]<=36000)?o:null}
E('aCopy').onclick=()=>{const c=['PTK5',P.name.replace(/~/g,'-'),enc(P.s),P.c,P.p,P.t||0,P.cap||0].join('~');const f=()=>prompt(L('Copy this code','このコードをコピー'),c);try{navigator.clipboard.writeText(c).then(()=>alert(L('Copied. Paste it to a friend.','コピーしました。友達に送れます。')),f)}catch(e){f()}};
E('aPaste').onclick=()=>{if(live())return;const a=(prompt(L('Paste the recipe code','レシピコードを貼り付け'))||'').trim().split('~'),s=a[0]==='PTK5'&&dec(a[2]);if(!s)return alert(L('That is not a recipe code.','レシピコードではありません。'));
 Object.assign(rec('my'),{name:a[1].slice(0,30),s,c:Math.min(99,+a[3]||1),p:+a[4]||0,t:+a[5]||0,cap:+a[6]||0});setRec('my');keep()};
E('aDnaGo').onclick=()=>{if(live())return;setRec('dna');E('viewAuto').scrollIntoView()};
// ---- talking to the board
E('aStart').onclick=async()=>{unlock();if(live())return;const m=cur();let nm=P.k==='my'?P.name:P.k;
 const b=new URLSearchParams({name:nm.slice(0,38),motor:m.name.slice(0,38),steps:enc(P.s),ppr:(typeof tc!=='undefined'&&tc.ppr)||1,target:P.t||0,plat:P.p||0,cyc:P.c,cap:P.cap||0,now:Math.floor(Date.now()/1000)});
 try{const r=await fetch('/ap/prog',{method:'POST',body:b});if(!r.ok)throw 0;sid=0;poll()}catch(e){alert(L('The board did not answer. Check the WiFi.','ボードが応答しません。WiFiを確認してください。'))}};
const ctl=d=>fetch('/ap/ctl',{method:'POST',body:new URLSearchParams({do:d})}).then(()=>poll()).catch(()=>{});
E('aNext').onclick=()=>{if(live())ctl('n')};
E('aEnd').onclick=()=>{if(S&&S.st===5)return ctl('c');if(live()&&confirm(L('Finish now and keep the results?','ここで終了して結果を残しますか？')))ctl('x')};
async function poll(){if(busy)return;busy=true;try{
 const s=await(await fetch('/ap')).json();if(!s||s.api!==1)throw 0;off=0;
 if(s.id!==sid){segs=[];tr=[];stride=1;prog=null;warmSaid=0;sid=s.id;
  if(s.id){const t=(await(await fetch('/ap/prog')).text()).split('\n'),q=(t[2]||'').split(',');prog={k:t[0],motor:t[1],t:+q[0],p:+q[1],c:+q[2],cap:+q[3],s:dec(t[3])||[]};
   if(s.st&&s.st!==5){const i=g().G.m.findIndex(m=>m.name.slice(0,38)===prog.motor);if(i>=0){g().G.sel=i;motSel()}}}}
 S=s;
 if(s.id&&s.segs!==segs.length){if(s.segs<segs.length)segs=[];segs=segs.concat(await(await fetch('/ap/segs?from='+segs.length)).json())}
 if(s.id&&(cfg.mode==='auto'||s.st===5)&&(s.tr!==tr.length||s.stride!==stride)){if(s.stride!==stride||s.tr<tr.length)tr=[];
  const t=(await(await fetch('/ap/trace?from='+tr.length)).text()).split(';');if(+t[0]===s.stride||!tr.length){stride=+t[0]||1;for(let i=1;i<t.length;i++){const a=t[i].split(',');tr.push([+a[0],+a[1]/20])}}}
 if(s.st!==lastSt){const was=lastSt;lastSt=s.st;if(was>=0)announce();if(s.st===5)bank();steps();drawAll()}
 render();}catch(e){off++;if(off>3)render()}busy=false}
setInterval(()=>{if(cfg.mode==='auto'||live()||!S)poll()},1000);
setInterval(()=>{if(cfg.mode!=='auto')return;const r=(window.ptkRpm&&window.ptkRpm())||(S?S.rpm:0);E('aRpm').textContent=n0(r)},200);
setInterval(()=>{if(cfg.mode==='auto'&&S&&S.id)drawAll()},4000);
// ---- alerts
let ac=null;function unlock(){try{ac=ac||new(window.AudioContext||window.webkitAudioContext)();ac.resume()}catch(e){}}
document.addEventListener('pointerdown',unlock,{once:true});
function beep(n,f){try{for(let i=0;i<n;i++){const o=ac.createOscillator(),v=ac.createGain();o.frequency.value=f;o.connect(v);v.connect(ac.destination);const t=ac.currentTime+i*.25;v.gain.setValueAtTime(.25,t);v.gain.exponentialRampToValueAtTime(.001,t+.2);o.start(t);o.stop(t+.2)}}catch(e){}try{navigator.vibrate&&navigator.vibrate(Array(n).fill(150).flatMap(x=>[x,100]))}catch(e){}}
function speak(t){if(!E('gVoice').checked||!window.speechSynthesis)return;const u=new SpeechSynthesisUtterance(t);u.lang=ja()?'ja-JP':'en-US';speechSynthesis.cancel();speechSynthesis.speak(u)}
function announce(){const s=S.st;if(s===1)beep(2,880);if(s===3)beep(3,660);if(s===5)beep(4,1040);if(s===6)beep(6,440);if([1,3,5,6].includes(s))speak(msg()[0])}
// ---- status
const cst=()=>prog&&prog.s[S.step]||P.s[0];
function msg(){if(off>3)return[L('Board not reached','ボードに接続できません'),L('The session carries on without the phone. This page reconnects by itself.','スマホがなくてもセッションは続いています。自動で再接続します。')];
 if(!S||!S.id||!S.st)return[L('Pick a programme, then press Start','プログラムを選んで「開始」'),L('Your charger gives the power. This board does the thinking.','電源は充電器、頭脳はこのボードです。')];
 const x=cst(),c=S.cycles>1?L(`Cycle ${S.cyc+1} of up to ${S.cycles} · `,`サイクル ${S.cyc+1}／最大${S.cycles}・`):'';
 switch(S.st){case 1:return[L('Set the charger like this, then press START on it','充電器をこの設定にして、STARTを押してください'),c+L(`Step ${S.step+1} of ${S.steps}. The board notices when the motor starts.`,`ステップ ${S.step+1}/${S.steps}。モーターが回り始めると自動で認識します。`)];
 case 2:return[L(`Running ${mm(S.runS)} of ${mm(S.stepS)}`,`運転中 ${mm(S.runS)} / ${mm(S.stepS)}`),c+L('You can lock your phone. The board keeps going.','スマホを閉じても、ボードが続けます。')];
 case 3:return[L('Press STOP on the charger','充電器のSTOPを押してください'),S.why===4?L('The turn limit has been reached.','総回転数の上限に達しました。'):S.why===2?L('The gain has dried up. More running only wears the brushes.','伸びが止まりました。これ以上はブラシが減るだけです。'):L('This step is done.','このステップは完了です。')];
 case 4:return[L(`Cooling, ${mm(S.restS)} left`,`冷却中 残り ${mm(S.restS)}`),L(`Next: ${x[0].toFixed(1)} V, ${dn(x[2])}, ${x[3]/60} min. Set it now if you like.`,`次は ${x[0].toFixed(1)}V・${dn(x[2])}・${x[3]/60}分。今のうちに設定できます。`)];
 case 5:return[[L('Finished','完了'),L('Target rpm reached','目標回転数に到達'),L('Finished: the motor has nothing more to gain','完了：これ以上の伸びはありません'),L('Finished: all cycles done','完了：全サイクル終了'),L('Finished: turn limit reached','完了：総回転数の上限'),L('Finished early','途中で終了')][S.why]||'',L('Results are saved to this motor in the Garage.','結果はガレージのこのモーターに保存されました。')];
 case 6:return S.hold===2?[L('The board lost power, but the session is safe','ボードの電源が切れましたが、記録は無事です'),L('Press START on the charger to carry on from here.','充電器のSTARTを押すと続きから再開します。')]:[L(`The motor stopped early, at ${mm(S.runS)} of ${mm(S.stepS)}`,`モーターが途中で止まりました（${mm(S.runS)} / ${mm(S.stepS)}）`),L('Switch the charger off. Look for OVERLOAD, a loose clip or a stiff shaft. Then press START to carry on.','充電器を止め、OVERLOAD表示・クリップの外れ・軸の固さを確認してください。その後STARTで続けます。')]}return['','']}
const say=(c,t)=>`<div class="say ${c}">${t}</div>`;
function render(){if(cfg.mode!=='auto')return;const[a,b]=msg();E('aMsg').textContent=a;E('aSub').textContent=b;const l=live(),x=l?cst():P.s[0],st=l?S.st:0;
 E('lV').textContent=x[0].toFixed(1)+'V';E('lA').textContent=x[1].toFixed(1)+'A';E('lD').textContent={F:'FWD',R:'REV',A:'AUTO'}[x[2]];E('lT').textContent=Math.max(1,Math.ceil(x[3]/60))+'min';
 E('aLcd').className='lcd'+(st===1||st===6?' go':st===2||st===3?' dim':'');
 E('aBar').style.width=(st===2||st===3||st===6?Math.min(100,S.runS/S.stepS*100):st===4?100-S.restS/Math.max(1,S.stepS)*0-Math.min(100,S.restS/Math.max(1,(prog.s[(S.step+S.steps-1)%S.steps]||x)[4])*100):S&&S.st===5?100:0)+'%';
 E('aStart').style.display=l?'none':'';E('aStart').textContent=S&&S.st===5?L('Start a new session','新しいセッション'):L('Start','開始');E('aNext').style.display=l?'':'none';E('aEnd').style.display=l||S&&S.st===5?'':'none';E('aEnd').textContent=S&&S.st===5?L('Clear','消去'):L('Finish','終了');
 warn(x);tiles()}
const predict=v=>{const d=(cur().dna||[]).slice(-1)[0];return d?d.k*(v-d.v0):NaN};
function warn(x){let o='';if(live()&&S.st===2&&S.runS>8&&S.rpm>300){const q=segs.filter(s=>s[10]===S.step&&s[1]>10),ex=q.length?med(q.slice(-4).map(s=>s[2])):predict(x[0]);
  if(ex>0&&Math.abs(S.rpm/ex-1)>.25){const d=(cur().dna||[]).slice(-1)[0],v=d?S.rpm/d.k+d.v0:x[0]*S.rpm/ex;o+=say('er',L(`The motor's speed says the charger is near ${v.toFixed(1)} V, but this step wants ${x[0].toFixed(1)} V. Check the setting.`,`回転数から見ると充電器は約${v.toFixed(1)}Vですが、このステップは${x[0].toFixed(1)}Vです。設定を確認してください。`))}
  if(prog&&prog.k==='warm'&&tr.length>45){const a=mean(tr.slice(-15).map(t=>t[0])),b=mean(tr.slice(-30,-15).map(t=>t[0]));if(b>500&&Math.abs(a/b-1)<.003){o+=say('ok',L('<b>Warm.</b> The rpm has levelled off. Stop the charger and go race.','<b>暖機完了。</b>回転数が安定しました。充電器を止めてスタートへ。'));if(!warmSaid){warmSaid=1;beep(4,1040);speak(L('Motor is warm. Go race.','暖機完了です。'))}}}}
 const m=cur();if(TY[m.ty]&&TY[m.ty][9]&&!live())o+=say('wa',L('This motor is not allowed in official Tamiya races in Japan.','このモーターはタミヤ公式大会（日本）では使用できません。'));
 if(live()&&S.sessS>60&&S.glitch/S.sessS>5)o+=say('wa',L('The sensor is picking up stray pulses. Move it closer, shade it, or keep its wires away from the motor leads. Results are still filtered.','センサーが余分なパルスを拾っています。近づける・遮光する・モーター線から離すなどしてください。測定値はフィルターしています。'));
 if(E('aWarn').innerHTML!==o)E('aWarn').innerHTML=o}
// ---- maths
function solve3(A,b){const n=b.length;for(let i=0;i<n;i++){let p=i;for(let r=i+1;r<n;r++)if(Math.abs(A[r][i])>Math.abs(A[p][i]))p=r;if(Math.abs(A[p][i])<1e-12)return null;[A[i],A[p]]=[A[p],A[i]];[b[i],b[p]]=[b[p],b[i]];for(let r=i+1;r<n;r++){const f=A[r][i]/A[i][i];for(let c=i;c<n;c++)A[r][c]-=f*A[i][c];b[r]-=f*b[i]}}const x=Array(n);for(let i=n-1;i>=0;i--){let s=b[i];for(let c=i+1;c<n;c++)s-=A[i][c]*x[c];x[i]=s/A[i][i]}return x}
// rpm = A - B·exp(-turns/r) ± D (direction): how far the brushes have bedded in
function seat(){if(!prog||!prog.s.length)return null;const cnt={};segs.forEach(s=>{if(s[1]>=8)cnt[s[10]]=(cnt[s[10]]||0)+1});const st=+Object.keys(cnt).sort((a,b)=>cnt[b]-cnt[a])[0];let cum=0;const d=[];segs.forEach(s=>{cum+=s[9];if(s[10]===st&&s[1]>=8&&s[2]>0)d.push([cum-s[9]/3,s[2],s[12]?-1:1])});
 if(d.length<6)return null;const both=d.some(q=>q[2]<0)&&d.some(q=>q[2]>0),n=d.length,fits=[],xm=d[n-1][0];
 for(let i=0;i<36;i++){const r=xm*Math.pow(10,-1.6+i*.068);const X=d.map(q=>{const v=[1,-Math.exp(-q[0]/r)];if(both)v.push(q[2]);return v}),k=X[0].length,A=[...Array(k)].map(()=>Array(k).fill(0)),b=Array(k).fill(0);X.forEach((v,j)=>{for(let a=0;a<k;a++){b[a]+=v[a]*d[j][1];for(let c=0;c<k;c++)A[a][c]+=v[a]*v[c]}});const p=solve3(A,b);if(!p||p[1]<=0)continue;let e=0;X.forEach((v,j)=>{let y=0;v.forEach((z,q)=>y+=z*p[q]);e+=(y-d[j][1])**2});fits.push({r,A:p[0],B:p[1],D:both?p[2]:0,e})}
 if(!fits.length)return{d,st,flat:1};const f=fits.reduce((a,b)=>b.e<a.e?b:a),ok=fits.filter(q=>q.e<=f.e*(1+4/Math.max(1,n-4)));const y=q=>q.A-q.B*Math.exp(-xm/q.r),Y=y(f),l=q=>Math.max(0,(q.A-y(q))/y(q)*100);
 return{d,st,f,xm,Y,done:(1-Math.exp(-xm/f.r))*100,left:l(f),lo:Math.min(...ok.map(l)),hi:Math.max(...ok.map(l)),next:f.B*Math.exp(-xm/f.r)*(1-Math.exp(-1e5/f.r))/Y*100}}
// straight line through rpm against volts: slope = rpm per volt, crossing = volts lost
function line(p){const n=p.length;if(n<2)return null;const mx=mean(p.map(q=>q[0])),my=mean(p.map(q=>q[1]));let a=0,b=0;p.forEach(q=>{a+=(q[0]-mx)*(q[1]-my);b+=(q[0]-mx)**2});if(b<.05)return null;const k=a/b,v0=mx-my/k;let e=0;p.forEach(q=>e+=(q[1]-k*(q[0]-v0))**2);
 const sd=n>2?Math.sqrt(e/(n-2)):my*.004,sk=sd/Math.sqrt(b),sv=sd/k*Math.sqrt(1/n+(mx-v0)**2/b);return k>0?{k,v0,sk:Math.max(sk,k*.003),sv:Math.max(sv,.005),p}:null}
function dnaOf(c){if(!prog)return null;const by={};segs.forEach(s=>{if(s[11]===c&&s[1]>=8&&prog.s[s[10]]&&s[2]>0)(by[s[10]]=by[s[10]]||[]).push(s[2])});const p=Object.keys(by).map(i=>[prog.s[i][0],mean(by[i].slice(-4))]);return p.length>1&&Math.max(...p.map(q=>q[0]))-Math.min(...p.map(q=>q[0]))>=.8?line(p):null}
function dnaNow(){for(let c=S?S.cyc:0;c>=0;c--){const d=dnaOf(c);if(d)return d}return null}
// true spin-up constant even when the charger's amp limit holds the motor back.
// x = share of full speed still to go when the current drops below the limit
function spin(s){const t=s[6]*.7123,q=s[7];if(!(t>0&&q>.72&&q<2.6))return null;if(q>1.255)return{tau:t*q/1.3029,x:0};let a=.1001,b=.368;const f=x=>((.368-x)/x+Math.log(x/.1))*x/.382;for(let i=0;i<40;i++){const m=(a+b)/2;f(m)<q?a=m:b=m}return{tau:t*a/.382,x:a}}
function xray(){const d=dnaNow();if(!d||!prog)return null;const K=9.5493/d.k,J=window.ptkJ?window.ptkJ():1.96e-7,sp=segs.map(s=>({s,q:spin(s)})).filter(z=>z.q&&!(z.s[13]&1&&z.s[12]));if(!sp.length)return{d};const tau=med(sp.map(z=>z.q.tau)),R=tau*K*K/J;
 const co=segs.filter(s=>s[8]>.2&&s[2]>0).map(s=>J*.4*s[2]/9.5493/s[8]),Tf=med(co),I0=isFinite(Tf)?Tf/K:NaN,Vb=Math.max(0,d.v0-(I0||0)*R);
 const lm=sp.filter(z=>z.q.x>0&&prog.s[z.s[10]]).map(z=>{const p=prog.s[z.s[10]],V=p[0]-Vb;return z.q.x*V/Math.max(.05,p[1]-(1-z.q.x)*(I0||0))}),R2=med(lm),J2=tau*K*K/R2;
 const V=3-Vb,Is=V/R,Ts=K*(Is-(I0||0)),w=d.k*(3-d.v0);return{d,K,J,tau,R,Tf,I0,Vb,R2,J2,Is,Ts,w,Pk:Ts*w/9.5493/4,ef:I0>0?(1-Math.sqrt(I0/Is))**2*100:NaN,n:sp.length}}
const atLoad=(x,V,T)=>{const I=T/1000/x.K+(x.I0||0);return{I,rpm:Math.max(0,(V-x.Vb-I*x.R)*x.d.k)}};
// ---- drawing
function cv(id,h){const c=E(id),x=c.getContext('2d'),r=devicePixelRatio||1;if(!c.clientWidth)return null;c.style.height=h+'px';c.width=c.clientWidth*r;c.height=h*r;x.scale(r,r);x.font='11px system-ui';return[x,c.clientWidth,h]}
const col=v=>getComputedStyle(document.documentElement).getPropertyValue('--'+v).trim();
function chart(f){const q=cv('aCh',190);if(!q)return;const[x,w,h]=q,T=Math.max(60,tr.length*stride),ys=segs.map(s=>s[2]).concat(tr.map(t=>t[0]));if(!ys.length){x.fillStyle=col('mut');x.fillText(L('The chart fills in once a session runs.','セッションが始まるとグラフが表示されます。'),12,h/2);return}
 const zs=segs.filter(s=>s[1]>=8).map(s=>s[2]),zoom=zs.length>1&&Math.min(...zs)>.7*Math.max(...zs),pd=zoom?Math.max(Math.max(...zs)-Math.min(...zs),Math.max(...zs)*.02):0,lo=zoom?Math.min(...zs)-pd*.5:0,hi=zoom?Math.max(...zs)+pd*.5:Math.max(...ys)*1.06,X=t=>40+t/T*(w-48),Y=v=>h-18-(v-lo)/(hi-lo)*(h-28);x.strokeStyle=col('line');x.fillStyle=col('mut');for(let i=0;i<=4;i++){const v=lo+(hi-lo)*i/4;x.beginPath();x.moveTo(40,Y(v));x.lineTo(w-6,Y(v));x.stroke();x.fillText(v>=1000?(v/1000).toFixed(zoom?2:1)+'k':n0(v),2,Y(v)+4)}x.save();x.beginPath();x.rect(38,4,w-40,h-20);x.clip();
 for(let i=0;i<0;i++);x.strokeStyle=col('ac');x.globalAlpha=.6;x.beginPath();tr.forEach((t,i)=>{i?x.lineTo(X(i*stride),Y(t[0])):x.moveTo(X(0),Y(t[0]))});x.stroke();x.globalAlpha=1;
 segs.forEach(s=>{if(s[1]<8)return;x.fillStyle=col(s[12]?'tq':'ok');x.beginPath();x.arc(X(s[0]+s[1]),Y(s[2]),3.5,0,7);x.fill()});
 if(f&&f.f){x.strokeStyle=col('pw');x.lineWidth=2;x.setLineDash([5,4]);x.beginPath();let cum=0,k=0;segs.forEach(s=>{cum+=s[9];if(s[10]!==f.st||s[1]<8)return;const y=f.f.A-f.f.B*Math.exp(-(cum-s[9]/3)/f.f.r);k++?x.lineTo(X(s[0]+s[1]),Y(y)):x.moveTo(X(s[0]+s[1]),Y(y))});x.stroke()}
 x.restore();x.fillStyle=col('mut');for(let i=0;i<=4;i++)x.fillText(Math.round(T*i/4/60)+'m',Math.min(w-26,X(T*i/4)),h-4)}
const tile=(l,v)=>`<div><i>${l}</i><b>${v}</b></div>`;
function tiles(){if(!S||!S.id){E('aTiles').innerHTML='';return}const f=seat._f,m=cur(),len=Math.PI*(sv.cd||4.6)/1000*S.revs;
 E('aTiles').innerHTML=tile(L('Turns this session','今回の総回転数'),big(S.revs))+tile(L('Brush travel','ブラシ走行距離'),len>1000?(len/1000).toFixed(2)+' km':n0(len)+' m')+tile(L('Bedded in','なじみ度'),f&&f.f?Math.min(99,Math.round(f.done))+'%':'—')+tile(L('Still to gain','残りの伸びしろ'),f&&f.f?(f.hi-f.lo>3?'≤':'')+nf(f.hi-f.lo>3?f.hi:f.left,1)+'%':'—')+tile(L('Unevenness','回転ムラ'),S.jit>0?nf(S.jit,2)+'%':'—')+tile(L('Lifetime turns','生涯回転数'),big((m.life||0)+(m.ap===S.id?0:S.revs)))}
function coach(f){const o=[];if(!S||!S.id||!prog)return'';const good=segs.filter(s=>s[1]>=8);
 if(f&&f.f){const v=prog.s[f.st][0];o.push(say(f.left<.5?'ok':'',L(`<b>${Math.min(99,Math.round(f.done))}% bedded in.</b> Best estimate: ${nf(f.left,1)}% more rpm to come (range ${nf(f.lo,1)} to ${nf(f.hi,1)}%). The next 100,000 turns are worth about ${sg(f.next,2)}% at ${v.toFixed(1)} V.`,`<b>なじみ度 ${Math.min(99,Math.round(f.done))}%。</b>あと約${nf(f.left,1)}%の伸びが見込めます（範囲 ${nf(f.lo,1)}〜${nf(f.hi,1)}%）。次の10万回転の価値は${v.toFixed(1)}Vで約${sg(f.next,2)}%です。`)));
  if(f.f.D){const n=Math.min(6,f.d.length>>1),gap=a=>{const p=a.filter(q=>q[2]>0).map(q=>q[1]),r=a.filter(q=>q[2]<0).map(q=>q[1]);return p.length&&r.length?(mean(p)-mean(r))/mean(p)*100:NaN},a=gap(f.d.slice(0,n)),b=gap(f.d.slice(-n));if(isFinite(a)&&isFinite(b))o.push(say(Math.abs(b)<.5?'ok':'',L(`First direction is ${sg(b,1)}% against the other (started at ${sg(a,1)}%). ${Math.abs(b)<Math.abs(a)?'The brushes are wearing evenly.':'The gap is not closing: the brushes favour one way.'}`,`最初の回転方向は反対方向より${sg(b,1)}%（開始時 ${sg(a,1)}%）。${Math.abs(b)<Math.abs(a)?'ブラシは均等になじんでいます。':'差が縮まっていません。片側に偏っています。'}`)))}}
 if(live()&&f&&f.f&&f.hi<.4&&f.d.length>15&&prog.k!=='dna')o.push(say('ok',L('<b>You could stop here.</b> There is almost nothing left to win, and brushes are not free. Press Finish, or let the programme end by itself.','<b>ここで終えても大丈夫です。</b>伸びしろはほぼありません。ブラシの節約のため「終了」を押すか、プログラムの完了を待ってください。')));
 if(!(f&&f.f)&&live())o.push(say('',f&&f.flat?L('No clear gain in this session yet. The motor may already be bedded in.','まだはっきりした伸びはありません。すでになじんでいる可能性があります。'):L('Learning. The forecast appears after about six runs or flips.','学習中です。6回ほどの運転・切り替えで予測が出ます。')));
 if(good.length>7){const a=med(good.slice(0,4).map(s=>s[5])),b=med(good.slice(-4).map(s=>s[5]));if(a>0&&b>0)o.push(b>a*1.6&&b>.5?say('wa',L(`Rotation is getting rougher (${nf(a,2)} to ${nf(b,2)}%). Carbon dust or arcing is likely. Clean the commutator and add a tiny drop of oil.`,`回転が荒れてきました（${nf(a,2)}→${nf(b,2)}%）。カーボン粉か火花の可能性があります。コミュテーターを清掃し、ごく少量注油してください。`)):b<a*.8?say('ok',L(`Rotation is smoother than at the start (${nf(a,2)} to ${nf(b,2)}% unevenness).`,`開始時よりなめらかに回っています（ムラ ${nf(a,2)}→${nf(b,2)}%）。`)):'')}
 const lg=good.filter(s=>s[1]>60).slice(-1)[0];if(lg&&lg[4]<-.7)o.push(say('wa',L(`It lost ${nf(-lg[4],1)}% rpm per minute in the last run: that is heat. Use a longer rest, a fan or a lower voltage.`,`直近の運転で1分あたり${nf(-lg[4],1)}%低下しました。熱の影響です。休憩を延ばす・ファンを当てる・電圧を下げるなどしてください。`)));
 const m=cur(),lf=(m.life||0)+(m.ap===S.id?0:S.revs)-(m.svc||0);if(lf>3e6)o.push(say('wa',L(`${big(lf)} turns since the last clean. Racers who log this see rpm sag around 3 million: clean and oil it.`,`前回の清掃から${big(lf)}回転。約300万回転で回転数が落ちるという記録があります。清掃と注油をどうぞ。`)));
 return o.join('')}
function dnaDraw(){const m=cur(),q=cv('aDna',190),now=S&&S.id&&prog&&prog.k==='dna'&&prog.motor===m.name.slice(0,38)?dnaNow():null,h=(m.dna||[]).slice(),a=h[0],b=now||h[h.length-1];if(q){const[x,w,H]=q;
  if(!b){x.fillStyle=col('mut');x.fillText(L('Run the DNA test to see this motor.','DNAテストを実行してください。'),12,H/2)}else{const hi=Math.max(b.k*(3.2-b.v0),a?a.k*(3.2-a.v0):0),X=v=>34+v/3.2*(w-42),Y=r=>H-18-r/hi*(H-28);x.strokeStyle=col('line');x.fillStyle=col('mut');[0,1,2,3].forEach(v=>{x.beginPath();x.moveTo(X(v),8);x.lineTo(X(v),H-18);x.stroke();x.fillText(v+'V',X(v)-5,H-4)});for(let i=1;i<5;i++)x.fillText((hi*i/4/1000).toFixed(0)+'k',4,Y(hi*i/4)+4);
   [[a,'mut'],[b,'ac']].forEach(([d,c])=>{if(!d)return;x.strokeStyle=x.fillStyle=col(c);x.lineWidth=2;x.beginPath();x.moveTo(X(Math.max(0,d.v0)),Y(0));x.lineTo(X(3.2),Y(d.k*(3.2-d.v0)));x.stroke();(d.p||[]).forEach(p=>{x.beginPath();x.arc(X(p[0]),Y(p[1]),4,0,7);x.fill()})})}}
 let o='';if(b){o=`<table class="t"><tr><th></th><th>${L('Rpm per volt','1Vあたり回転数')}</th><th>${L('Volts lost','失われる電圧')}</th><th>${L('Rpm at 2.8 V','2.8Vでの回転数')}</th></tr>`+[[a!==b?a:null,L('First','最初')],[b,L('Now','現在')]].filter(z=>z[0]).map(([d,t])=>`<tr><td>${t}</td><td>${n0(d.k)} ±${n0(2*d.sk)}</td><td>${nf(d.v0*1000,0)} ±${nf(2000*d.sv,0)} mV</td><td>${n0(d.k*(2.8-d.v0))}</td></tr>`).join('')+'</table>';
  if(a&&a!==b){const V=2.8,br=a.k*(a.v0-b.v0),mg=(b.k-a.k)*(V-b.v0),sb=2*a.k*Math.hypot(a.sv,b.sv),sm=2*V*Math.hypot(a.sk,b.sk);o+=say('',L(`Change at 2.8 V: <b>${sg(br,0)} rpm</b> from brushes and friction (±${n0(sb)}), <b>${sg(mg,0)} rpm</b> from winding and magnet (±${n0(sm)}).`,`2.8Vでの変化：ブラシと摩擦で<b>${sg(br,0)}回転</b>（±${n0(sb)}）、巻線と磁石で<b>${sg(mg,0)}回転</b>（±${n0(sm)}）。`));
   o+=mg>sm&&mg>br?say('er',L('<b>False gain.</b> The motor spins faster mainly because its magnet got weaker, so it has lost torque. Too hot or too many volts can do this. Test again cold to be sure.','<b>見かけの伸びです。</b>主に磁力が弱まって回転が上がっており、トルクは落ちています。熱や過電圧が原因になります。冷えた状態で再測定してください。')):br>sb?say('ok',L('<b>Real gain.</b> The speed came from better brush contact and less friction, and the magnet is intact.','<b>本物の伸びです。</b>ブラシの当たりと摩擦の改善によるもので、磁力は保たれています。')):say('',L('The change is within measuring error. No proven gain yet.','変化は測定誤差の範囲です。まだ伸びは証明されていません。'))}}
 E('aDnaT').innerHTML=o}
function xDraw(){const m=cur(),mine=S&&S.id&&prog&&prog.motor===m.name.slice(0,38),x=(mine&&xray())||null,X=x&&x.R?x:m.xr;if(!X||!X.R){E('aXr').innerHTML=`<div class="note">${L('After a DNA test this shows the winding resistance, stall torque, current and efficiency. No current sensor is needed: it comes from how the motor spins up and coasts down.','DNAテスト後、巻線抵抗・ストールトルク・電流・効率を表示します。電流センサーは不要。回転の立ち上がりと惰性停止から計算します。')}</div>`;return}
 const t=TY[m.ty],r=(a,b)=>`<tr><td>${a}</td><td><b>${b}</b></td></tr>`;let o='<table class="t">'+r(L('Winding resistance','巻線抵抗'),nf(X.R,2)+' Ω')+r(L('Brush voltage drop','ブラシ電圧降下'),nf(X.Vb*1000,0)+' mV')+r(L('No-load current','無負荷電流'),nf(X.I0,2)+' A')+r(L('Friction','摩擦'),nf(X.Tf*1000,3)+' mN·m')+r(L('Stall torque at 3 V','ストールトルク（3V）'),nf(X.Ts*1000,1)+' mN·m')+r(L('Stall current at 3 V','ストール電流（3V）'),nf(X.Is,1)+' A')+r(L('Peak power at 3 V','最大出力（3V）'),nf(X.Pk,1)+' W')+r(L('Best efficiency','最高効率'),nf(X.ef,0)+' %');
 if(t&&t[2]){const T=(t[4]+t[5])/2,a=atLoad(X,2.4,T),b=atLoad(X,3,T);o+=r(L(`On track load (${T.toFixed(2)} mN·m), 2.4 to 3.0 V`,`推奨負荷（${T.toFixed(2)} mN·m）2.4〜3.0V`),`${n0(a.rpm)}–${n0(b.rpm)} rpm`)+r(L("Tamiya's figure",'タミヤ公表値'),`${n0(t[2])}–${n0(t[3])} rpm`)}
 o+='</table>';if(X.J2>0&&isFinite(X.J2)){const p=(X.J2/X.J-1)*100;o+=say(Math.abs(p)<15?'ok':'wa',Math.abs(p)<15?L(`Cross-check passed: the charger's amp limit gives the same answer within ${nf(Math.abs(p),0)}%.`,`クロスチェック合格：充電器の電流制限から求めた値と${nf(Math.abs(p),0)}%以内で一致しました。`):L(`Cross-check: the charger's amp limit suggests the armature inertia is ${(X.J2*1e7).toFixed(2)} g·cm², but Motor lab says ${(X.J*1e7).toFixed(2)}. Weigh the armature or run the washer calibration.`,`クロスチェック：充電器の電流制限からは慣性 ${(X.J2*1e7).toFixed(2)} g·cm²、モーターラボの設定は ${(X.J*1e7).toFixed(2)} です。アーマチュアを量るか、ワッシャー校正をしてください。`))}
 E('aXr').innerHTML=o+`<div class="note">${L('Estimates. Resistance, torque and current depend on the armature weight and diameter set in Motor lab.','推定値です。抵抗・トルク・電流は、モーターラボで設定したアーマチュアの重さと径に左右されます。')}</div>`}
function drawAll(){const f=seat._f=seat();chart(f);E('aCoach').innerHTML=coach(f);dnaDraw();xDraw();if(E('ppD').open)pass()}
// ---- when a session ends: file it with the motor, and teach the recipe brain
function gain(){if(!prog)return NaN;const L0=S.steps-1,by=c=>{const a=segs.filter(s=>s[10]===L0&&s[11]===c&&s[1]>=8).map(s=>s[2]);return a.length?mean(a):NaN};if(S.cyc>0)return(by(S.cyc)/by(0)-1)*100;for(let k=0;k<S.steps;k++){const a=segs.filter(s=>s[10]===k&&s[1]>=8);if(a.length>=8)return(mean(a.slice(-4).map(s=>s[2]))/mean(a.slice(0,2).map(s=>s[2]))-1)*100}return NaN}
function bank(){if(!prog||!segs.length)return;const G=g().G,m=G.m.find(q=>q.name.slice(0,38)===prog.motor);if(!m||m.ap===S.id)return;const fresh=(m.life||0)<3e5;m.ap=S.id;m.life=(m.life||0)+S.revs;const gn=gain(),r={d:Date.now(),revs:S.revs,note:(rec(prog.k).k===prog.k?rec(prog.k).en:prog.k)+(isFinite(gn)?' '+sg(gn,1)+'%':'')};
 const hv=segs.filter(s=>prog.s[s[10]]&&prog.s[s[10]][0]===3&&s[1]>=8).slice(-1)[0];if(hv)r.rpm=hv[2];m.t.push(r);const d=prog.k==='dna'&&S.why===3?dnaNow():null;if(d){m.dna=m.dna||[];m.dna.push({...d,d:Date.now()});if(m.dna.length>20)m.dna.splice(1,1)}const x=xray();if(x&&x.R)m.xr=x;g().save();
 if(isFinite(gn)&&!['warm','dna','fresh'].includes(prog.k)){BR.s=BR.s.filter(q=>q.id!==S.id);BR.s.push({id:S.id,d:Date.now(),ty:m.ty,br:m.br||'C',r:prog.k,s:enc(prog.s),g:+gn.toFixed(2),n:S.revs,f:fresh?1:0});SS('ptk_brain',BR)}brain()}
function gauss(){return Math.sqrt(-2*Math.log(1-Math.random()))*Math.cos(6.2832*Math.random())}
function brain(){const b=cur().br||'C',d=BR.s.filter(q=>q.br===b&&q.f),by={};RC.filter(r=>(r.br===b)&&r.k!=='my').forEach(r=>by[r.k]=[]);d.forEach(q=>(by[q.r]=by[q.r]||[]).push(q.g));const all_=d.map(q=>q.g),m0=all_.length>1?mean(all_):5,P0=1/16,N=1/9;
 const o=Object.keys(by).map(k=>{const a=by[k],w=P0+a.length*N;return{k,n:a.length,m:(m0*P0+a.reduce((x,y)=>x+y,0)*N)/w,s:1/Math.sqrt(w),w:0}});for(let i=0;i<3000;i++){let q=null,z=-1e9;o.forEach(r=>{const v=r.m+gauss()*r.s;if(v>z){z=v;q=r}});q&&q.w++}o.sort((x,y)=>y.w-x.w);const nm=k=>esc(rec(k).k===k?L(rec(k).en,rec(k).ja):k),t=o[0];
 E('brT').innerHTML=`<div class="note">${L('Learns from every finished session on a new motor. A few results are only a hint, so it keeps trying the less-tested ones too. Merge results from friends and it learns faster.','新品モーターのセッションが終わるたびに学習します。件数が少ないうちは目安なので、試していないレシピも候補に出します。仲間の結果を足すと早く賢くなります。')}</div><table class="t"><tr><th>${L('Recipe','レシピ')}</th><th>${L('Motors','台数')}</th><th>${L('Average gain','平均の伸び')}</th><th>${L('Chance it is best','最良の確率')}</th></tr>`+o.map(r=>`<tr><td>${nm(r.k)}</td><td>${r.n}</td><td>${r.n?sg(mean(by[r.k]),1)+'%':'—'}</td><td>${Math.round(r.w/30)}%</td></tr>`).join('')+'</table>'+(t?say(d.length>=6&&t.w>2400?'ok':'',d.length>=6&&t.w>2400?L(`<b>${nm(t.k)}</b> is the best so far for these brushes.`,`このブラシでは今のところ<b>${nm(t.k)}</b>が最良です。`):L(`Next new motor, try <b>${nm(t.k)}</b>. ${d.length} results so far.`,`次の新品モーターでは<b>${nm(t.k)}</b>を試してください。現在の結果は${d.length}件です。`)):'')}
function save(n,t){const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([t],{type:'application/octet-stream'}));a.download=n;a.click()}
E('brE').onclick=()=>save('toolkit_recipe_results.json',JSON.stringify({ptkBrain:1,s:BR.s}));
E('brI').onclick=()=>E('brF').click();
E('brF').onchange=e=>{const f=e.target.files[0];if(!f)return;f.text().then(t=>{const j=JSON.parse(t);if(j.ptkBrain!==1||!Array.isArray(j.s))throw 0;let n=0;j.s.slice(0,5000).forEach(q=>{const c={id:+q.id,d:+q.d||0,ty:String(q.ty).slice(0,6),br:q.br==='M'?'M':'C',r:String(q.r).slice(0,30),s:String(q.s).slice(0,400),g:+q.g,n:+q.n||0,f:q.f?1:0};if(c.id&&isFinite(c.g)&&Math.abs(c.g)<80&&!BR.s.some(z=>z.id===c.id)){BR.s.push(c);n++}});SS('ptk_brain',BR);brain();alert(L(n+' results added.',n+'件追加しました。'))}).catch(()=>alert(L('That is not a results file.','結果ファイルではありません。')));e.target.value=''};
// ---- A/B proof
let AB=LS('ptk_ab',{A:[],B:[]}),cap=0;const t95=n=>[0,12.71,4.3,3.18,2.78,2.57,2.45,2.36,2.31,2.26,2.23][Math.max(1,Math.floor(n))]||1.96+2.6/n;
function abGo(k){unlock();if(cap)return;const v=[];cap=1;const iv=setInterval(()=>{const r=(window.ptkRpm&&window.ptkRpm())||(S?S.rpm:0);if(r>300)v.push(r);E('abT').textContent=L('Measuring, hold the voltage steady...','計測中…電圧を一定に保ってください');},200);setTimeout(()=>{clearInterval(iv);cap=0;if(v.length<15)alert(L('No steady rpm seen.','安定した回転が検出できません。'));else{AB[k].push(med(v));SS('ptk_ab',AB);beep(1,880)}abDraw()},5000)}
function abDraw(){const{A,B}=AB,o=[];const nx='ABBABAAB'[(A.length+B.length)%8];o.push(`<div>A: ${A.map(n0).join(', ')||'—'}<br>B: ${B.map(n0).join(', ')||'—'}</div>`);
 if(A.length>1&&B.length>1){const v=a=>{const m=mean(a);return a.reduce((s,x)=>s+(x-m)**2,0)/(a.length-1)/a.length},d=mean(B)-mean(A),a=v(A),b=v(B),se=Math.sqrt(a+b)||1e-9,df=(a+b)**2/((a*a)/(A.length-1)+(b*b)/(B.length-1)||1e-9),h=t95(df)*se,p=x=>sg(x/mean(A)*100,2);o.push(Math.abs(d)>h?say(d>0?'ok':'er',L(`<b>${d>0?'Proven better':'Proven worse'}:</b> ${p(d)}% (95% sure it is between ${p(d-h)} and ${p(d+h)}%).`,`<b>${d>0?'効果あり':'逆効果'}：</b>${p(d)}%（95%の確率で${p(d-h)}〜${p(d+h)}%）。`)):say('wa',L(`<b>Not proven.</b> Measured ${p(d)}%, but it could be anywhere from ${p(d-h)} to ${p(d+h)}%. Take more readings.`,`<b>まだ証明できません。</b>測定値は${p(d)}%ですが、${p(d-h)}〜${p(d+h)}%の可能性があります。計測を増やしてください。`)))}
 o.push(`<div class="note">${L(`Next reading: ${nx}. This order cancels out warming and battery drift.`,`次は${nx}を計測。この順番にすると、発熱や電源の変化の影響が打ち消されます。`)}</div>`);E('abT').innerHTML=o.join('')}
E('abA').onclick=()=>abGo('A');E('abB').onclick=()=>abGo('B');E('abX').onclick=()=>{AB={A:[],B:[]};SS('ptk_ab',AB);abDraw()};
// ---- QR code (byte mode, level L, up to 134 characters)
function qr(txt){const by=[...new TextEncoder().encode(txt)].slice(0,134),V=[[19,7,1],[34,10,1],[55,15,1],[80,20,1],[108,26,1],[136,18,2]];let v=V.findIndex(q=>q[0]>=by.length+2)+1;const[dc,ec,nb]=V[v-1],n=17+4*v;let bits='0100'+by.length.toString(2).padStart(8,'0')+by.map(b=>b.toString(2).padStart(8,'0')).join('')+'0000';bits=bits.slice(0,dc*8);while(bits.length%8)bits+='0';const D=bits.match(/.{8}/g).map(b=>parseInt(b,2));for(let i=0;D.length<dc;i++)D.push(i%2?17:236);
 const ex=[],lg=[];let x=1;for(let i=0;i<255;i++){ex[i]=x;lg[x]=i;x<<=1;if(x>255)x^=285}const mul=(a,b)=>a&&b?ex[(lg[a]+lg[b])%255]:0;let gp=[1];for(let i=0;i<ec;i++){const r=Array(gp.length+1).fill(0);gp.forEach((c,j)=>{r[j]^=c;r[j+1]^=mul(c,ex[i])});gp=r}
 const bl=[],eb=[],sz=dc/nb;for(let b=0;b<nb;b++){const d=D.slice(b*sz,b*sz+sz),r=d.concat(Array(ec).fill(0));for(let i=0;i<sz;i++){const c=r[i];if(c)gp.forEach((q,j)=>r[i+j]^=mul(q,c))}bl.push(d);eb.push(r.slice(sz))}const out=[];for(let i=0;i<sz;i++)bl.forEach(b=>out.push(b[i]));for(let i=0;i<ec;i++)eb.forEach(b=>out.push(b[i]));
 const M=[...Array(n)].map(()=>Array(n).fill(null)),set=(r,c,q)=>{if(r>=0&&c>=0&&r<n&&c<n)M[r][c]=q};[[0,0],[0,n-7],[n-7,0]].forEach(([r,c])=>{for(let i=-1;i<8;i++)for(let j=-1;j<8;j++)set(r+i,c+j,(i>=0&&i<7&&(j===0||j===6))||(j>=0&&j<7&&(i===0||i===6))||(i>1&&i<5&&j>1&&j<5)?1:0)});
 for(let i=8;i<n-8;i++){M[6][i]=M[i][6]=i%2?0:1}if(v>1){const a=n-7;for(let i=-2;i<3;i++)for(let j=-2;j<3;j++)M[a+i][a+j]=Math.max(Math.abs(i),Math.abs(j))===1?0:1}
 const F='111011111000100';for(let i=0;i<15;i++){const b=+F[i];if(i<6)M[8][i]=b;else if(i<8)M[8][i+1]=b;else if(i<9)M[7][8]=b;else M[14-i][8]=b;if(i<7)M[n-1-i][8]=b;else M[8][n-15+i]=b}M[n-8][8]=1;
 let k=0,up=true;const st=out.map(b=>b.toString(2).padStart(8,'0')).join('');for(let c=n-1;c>0;c-=2){if(c===6)c--;for(let i=0;i<n;i++){const r=up?n-1-i:i;for(let j=0;j<2;j++){const cc=c-j;if(M[r][cc]===null){let b=k<st.length?+st[k]:0;k++;if((r+cc)%2===0)b^=1;M[r][cc]=b}}}up=!up}return M}
function pass(){const m=cur(),x=E('ppC').getContext('2d'),d=(m.dna||[]).slice(-1)[0],X=m.xr,t=TY[m.ty]||TY.x,b=Math.max(0,...m.t.filter(q=>q.rpm).map(q=>q.rpm)),dt=new Date().toISOString().slice(0,10);
 x.fillStyle='#fff';x.fillRect(0,0,1000,560);x.fillStyle='#0d1b2a';x.fillRect(0,0,1000,96);x.fillStyle='#fff';x.font='bold 40px system-ui';x.fillText(L('Motor passport','モーターパスポート'),32,62);x.font='22px system-ui';x.textAlign='right';x.fillText("People's Toolkit Mega · Pappagallo Labo",968,60);x.textAlign='left';
 x.fillStyle='#0d1b2a';x.font='bold 52px system-ui';x.fillText(m.name.slice(0,22),32,170);x.font='26px system-ui';x.fillText(t[ja()?1:0]+' · '+dt,32,210);const row=[[L('Rpm at 3.0 V','3.0V回転数'),b?n0(b):d?n0(d.k*(3-d.v0)):'—'],[L('Rpm per volt','1Vあたり'),d?n0(d.k):'—'],[L('Volts lost','失われる電圧'),d?nf(d.v0*1000,0)+' mV':'—'],[L('Stall torque','ストールトルク'),X&&X.Ts?nf(X.Ts*1000,1)+' mN·m':'—'],[L('Lifetime turns','生涯回転数'),big(m.life||0)]];row.forEach((q,i)=>{const y=268+i*56;x.fillStyle='#5a6b80';x.font='24px system-ui';x.fillText(q[0],32,y);x.fillStyle='#0d1b2a';x.font='bold 32px system-ui';x.fillText(q[1],300,y)});
 const tx=['PTK5 '+m.name.slice(0,24),t[0],b?Math.round(b)+'rpm@3.0V':'',d?'Kv'+Math.round(d.k)+' loss'+Math.round(d.v0*1000)+'mV':'',X&&X.Ts?'stall'+nf(X.Ts*1000,1)+'mNm':'',big(m.life||0)+' turns',dt].filter(Boolean).join('\n'),M=qr(tx),s=Math.floor(350/(M.length+8)),o=968-s*(M.length+4);x.fillStyle='#000';M.forEach((r,i)=>r.forEach((v,j)=>{if(v)x.fillRect(o+j*s,130+s*4+i*s,s,s)}))}
window.ptkQr=qr;E('ppD').ontoggle=()=>{if(E('ppD').open)pass()};E('ppS').onclick=()=>{pass();E('ppC').toBlob(b=>{const a=document.createElement('a');a.href=URL.createObjectURL(b);a.download=cur().name.replace(/[^\w]+/g,'_')+'_passport.png';a.click()})};
E('aCsv').onclick=()=>{if(segs.length)save('session_'+new Date().toISOString().slice(0,16).replace(/[:T]/g,'-')+'.csv','start_s,duration_s,rpm,peak_rpm,drift_pct_per_min,unevenness_pct,spinup_tau_s,spinup_shape,coast_s,turns,step,cycle,direction_flip,flag,set_volts\n'+segs.map(s=>s.join(',')+','+(prog&&prog.s[s[10]]?prog.s[s[10]][0]:'')).join('\n'))};
E('aSvc').onclick=()=>{const m=cur();m.svc=(m.life||0)+(live()?S.revs:0);m.t.push({d:Date.now(),note:L('cleaned and oiled','清掃・注油')});g().save();drawAll();alert(L('Noted. The service counter starts again.','記録しました。清掃カウンターをリセットします。'))};
const TIPS=[['Made for the SkyRC NC2500 Pro and the G-Force Record Buster: 0.5 to 6 V, 0.1 to 2 A, 1 to 60 minutes. Any steady supply works too.','SkyRC NC2500 ProとG-FORCEレコードバスター用（0.5〜6V、0.1〜2A、1〜60分）。安定した電源なら他の機種でも使えます。'],['The charger powers the motor only. Power this board from its own USB supply or a power bank, and do not join the charger leads to the board GND.','充電器はモーター専用です。ボードは別のUSB電源かモバイルバッテリーで動かし、充電器の線をボードのGNDにつながないでください。'],['Charging batteries too? Start MOTOR RUN first, then the battery slots.','電池も充電する場合は、先にモーターブレークインを始めてから電池側を始めてください。'],['OVERLOAD on the charger: raise the amp limit one step. If it still trips at 2.0 A, check for a stiff motor or a short.','OVERLOADが出たら電流制限を1段上げてください。2.0Aでも出る場合は、モーターの固着やショートを確認してください。'],['AUTO on the charger changes direction every 30 seconds. The coloured dots on the chart are the two directions.','オートは30秒ごとに正転・逆転が切り替わります。グラフの2色の点がそれぞれの方向です。'],['Do not leave a running motor alone. This board can warn you, but it cannot switch the charger off.','運転中のモーターから離れないでください。このボードは警告できますが、充電器を止めることはできません。']];
function stat(){document.querySelectorAll('#viewAuto [data-en]').forEach(e=>{e.textContent=ja()?e.dataset.ja:e.dataset.en});E('aTips').innerHTML=TIPS.map(t=>`<li>${L(t[0],t[1])}</li>`).join('')}
function all(){stat();recs();steps();render();drawAll();abDraw();brain()}
E('gLang').addEventListener('change',()=>{motSel();all()});window.addEventListener('resize',()=>{if(cfg.mode==='auto')drawAll()});
window.autoShow=()=>{motSel();all();poll()};
motSel();setRec(cur().br==='M'?'cu':'one');if(cfg.mode==='auto')all();else stat();
})();
</script></body></html>
)rawliteral";
