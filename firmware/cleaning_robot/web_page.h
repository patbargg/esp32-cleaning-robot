#pragma once

const char WEB_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<meta name="theme-color" content="#0f1115"><title>Cleaning Robot</title>
<style>
:root{--bg:#0f1115;--card:#1a1d24;--line:#2a2f3a;--txt:#e8eaed;--mut:#8b93a1;--acc:#4f8cff;--ok:#2ecc71;--warn:#f1c40f;--bad:#e74c3c}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;background:var(--bg);color:var(--txt);font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
.wrap{max-width:920px;margin:0 auto;padding:12px 12px 28px}
header{display:flex;justify-content:space-between;align-items:center;padding:4px 2px 12px}
h1{font-size:19px;margin:0;font-weight:650;letter-spacing:.01em}
.conn{font-size:13px;color:var(--mut);display:flex;gap:7px;align-items:center}
.dot{width:9px;height:9px;border-radius:50%;background:var(--bad);box-shadow:0 0 0 3px rgba(231,76,60,.18)}
.on .dot{background:var(--ok);box-shadow:0 0 0 3px rgba(46,204,113,.18)}
.card{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:14px}
.lab{font-size:11.5px;color:var(--mut);text-transform:uppercase;letter-spacing:.08em;font-weight:600}
.val{font-size:30px;font-weight:700;margin-top:6px;font-variant-numeric:tabular-nums;line-height:1.1}
.val small{font-size:14px;color:var(--mut);font-weight:500;margin-left:3px}
.sub{font-size:12.5px;color:var(--mut);margin-top:4px;min-height:16px}
.bat{display:grid;grid-template-columns:auto 1fr auto;align-items:center;gap:14px;margin-bottom:12px}
.bat .val{margin:0;font-size:26px}
.bar{height:12px;background:#0b0d11;border-radius:6px;overflow:hidden;border:1px solid var(--line)}
.bar i{display:block;height:100%;width:0;background:var(--ok);transition:width .5s,background .5s}
.alert{display:none;background:#3b1d1d;border:1px solid var(--bad);color:#ffb3b3;border-radius:12px;padding:10px 14px;margin-bottom:12px;font-weight:600}
.tiles{display:grid;grid-template-columns:repeat(2,1fr);gap:12px;margin-bottom:12px}
@media(min-width:720px){.tiles{grid-template-columns:repeat(4,1fr)}}
.meter{height:5px;background:#0b0d11;border-radius:3px;margin-top:8px;overflow:hidden}
.meter i{display:block;height:100%;width:0;background:var(--ok);transition:width .2s}
.compass{display:flex;align-items:center;gap:10px}
.compass svg{width:34px;height:34px;flex:none;transition:transform .2s}
.hit{animation:hit .7s}
@keyframes hit{0%{background:#7a2620;border-color:var(--bad)}100%{background:var(--card)}}
.clean{margin-bottom:12px}
.cleanTop{display:flex;justify-content:space-between;align-items:flex-end;gap:10px}
.cleanStatus{font-size:19px;font-weight:650;margin-top:6px}
.cleanTime{font-size:22px;font-weight:700;font-variant-numeric:tabular-nums;color:var(--mut)}
.clean .meter{margin:12px 0}
.clean .seg{margin-bottom:10px}
.clean.running{border-color:var(--ok);box-shadow:0 0 0 1px rgba(46,204,113,.35) inset}
.clean.running .cleanTime{color:var(--txt)}
button.go{width:100%;background:var(--ok);border-color:var(--ok);color:#06210f;font-size:19px}
button.go.halt{background:transparent;border:2px solid var(--bad);color:#ff8a80}
.sticks{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-bottom:12px}
.pad{position:relative;height:230px;touch-action:none;user-select:none;-webkit-user-select:none;display:flex;align-items:center;justify-content:center;padding:0}
.pad .lab{position:absolute;top:12px;left:14px}
.pad .amt{position:absolute;top:10px;right:14px;font-size:13px;color:var(--mut);font-variant-numeric:tabular-nums}
.track{position:absolute;background:#0b0d11;border:1px solid var(--line);border-radius:40px}
.pad.y .track{width:78px;top:38px;bottom:16px;left:50%;transform:translateX(-50%)}
.pad.x .track{height:78px;left:16px;right:16px;top:calc(50% + 11px);transform:translateY(-50%)}
.knob{position:relative;top:11px;width:66px;height:66px;border-radius:50%;background:radial-gradient(circle at 35% 30%,#7aa9ff,#2f6be0);
box-shadow:0 6px 18px rgba(0,0,0,.55),inset 0 -3px 6px rgba(0,0,0,.25);transition:transform .18s ease-out;pointer-events:none}
.pad.active .knob{transition:none;background:radial-gradient(circle at 35% 30%,#9cc0ff,#4f8cff)}
.arr{position:absolute;color:#3a4150;font-size:18px;pointer-events:none}
.seg{display:flex;background:#0b0d11;border:1px solid var(--line);border-radius:12px;padding:4px;gap:4px;margin-bottom:12px}
.seg button{flex:1;padding:10px 4px;font-size:15px;background:none;border:none;border-radius:9px;color:var(--mut)}
.seg button.sel{background:#262b35;color:var(--txt)}
.seg button:disabled{opacity:.35}
.btns{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-bottom:12px}
button{font:inherit;font-size:17px;font-weight:650;color:var(--txt);background:#262b35;border:1px solid var(--line);border-radius:14px;padding:17px 10px;cursor:pointer}
button:active{filter:brightness(1.25)}
button.stop{background:var(--bad);border-color:var(--bad);color:#fff}
button.on{background:var(--ok);border-color:var(--ok);color:#06210f}
details{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:0 14px;margin-bottom:12px}
summary{padding:15px 0;cursor:pointer;font-weight:650;list-style:none;display:flex;justify-content:space-between}
summary::after{content:"›";color:var(--mut);transform:rotate(90deg);transition:transform .2s}
details[open] summary::after{transform:rotate(-90deg)}
.row{display:flex;justify-content:space-between;align-items:center;padding:11px 0;border-top:1px solid var(--line);gap:12px;font-size:15px}
.row span:first-child{color:var(--mut)}
.row>span:last-child:not(:first-child){display:flex;gap:8px;flex:none;align-items:center}
.row b{font-weight:600;text-align:right;font-variant-numeric:tabular-nums}
.row input[type=range]{flex:1;max-width:55%;accent-color:var(--acc)}
.row input[type=number]{width:90px;font:inherit;background:#0b0d11;color:var(--txt);border:1px solid var(--line);border-radius:9px;padding:8px}
.row button{font-size:14px;padding:9px 14px;border-radius:10px}
.row a{color:var(--acc);text-decoration:none}
.toast{position:fixed;left:50%;bottom:22px;transform:translate(-50%,20px);background:#2b313d;border:1px solid var(--line);padding:11px 18px;border-radius:12px;opacity:0;transition:.25s;pointer-events:none;font-size:14px;max-width:90vw}
.toast.show{opacity:1;transform:translate(-50%,0)}
</style></head><body><div class="wrap">
<header><h1>Cleaning Robot</h1><div class="conn" id="conn"><span class="dot"></span><span id="connT">connecting…</span></div></header>

<div class="card bat"><div class="lab">Battery</div><div class="bar"><i id="batBar"></i></div><div class="val" id="batV">–</div></div>
<div class="alert" id="alert"></div>

<div class="tiles">
 <div class="card"><div class="lab">Obstacle</div><div class="val" id="dist">–</div><div class="meter"><i id="distBar"></i></div></div>
 <div class="card"><div class="lab">Heading</div><div class="val compass"><svg id="needle" viewBox="0 0 40 40"><circle cx="20" cy="20" r="18" fill="none" stroke="#2a2f3a" stroke-width="2"/><path d="M20 5 L27 26 L20 22 L13 26 Z" fill="#4f8cff"/></svg><span id="head">–</span></div><div class="sub" id="gz"></div></div>
 <div class="card" id="bumpTile"><div class="lab">Bumps</div><div class="val" id="bumps">0</div><div class="sub" id="bumpSub"></div></div>
 <div class="card"><div class="lab">Brush</div><div class="val" id="brush">–</div><div class="sub" id="wheels"></div></div>
</div>

<div class="card clean" id="clean">
 <div class="cleanTop"><div><div class="lab">Cleaning</div><div class="cleanStatus" id="cleanStatus">–</div></div><div class="cleanTime" id="cleanTime"></div></div>
 <div class="meter"><i id="cleanBar"></i></div>
 <div class="seg" id="segTime"><button data-t="5">5 min</button><button data-t="10">10 min</button><button data-t="20">20 min</button><button data-t="30">30 min</button></div>
 <button class="go" id="bClean">Start cleaning</button>
</div>

<div class="sticks">
 <div class="card pad y" id="padDrive"><span class="lab">Drive</span><span class="amt" id="amtDrive">0%</span><div class="track"></div>
  <span class="arr" style="top:44px">▲</span><span class="arr" style="bottom:20px">▼</span><div class="knob"></div></div>
 <div class="card pad x" id="padTurn"><span class="lab">Turn</span><span class="amt" id="amtTurn">0%</span><div class="track"></div>
  <span class="arr" style="left:24px;top:calc(50% + 1px)">◀</span><span class="arr" style="right:24px;top:calc(50% + 1px)">▶</span><div class="knob"></div></div>
</div>

<div class="seg" id="segSpeed"><button data-m="40">Slow</button><button data-m="70">Medium</button><button data-m="100">Fast</button></div>
<div class="btns"><button id="bBrush">Brush</button><button class="stop" id="bStop">STOP</button></div>

<details><summary>Settings</summary>
 <div class="row"><span>Straight-line trim</span><input type="range" id="trim" min="-25" max="25" step="1"><b id="trimT">–</b></div>
 <div class="row"><span>Bump sensitivity</span><input type="range" id="bump" min="0.2" max="2" step="0.05"><b id="bumpT">–</b></div>
 <div class="row"><span>Battery (V)</span><span><input type="number" id="batIn" step="0.01" min="5" max="9" placeholder="V"> <button id="bBat">Save</button></span></div>
 <div class="row"><span>Gyro</span><span><button id="bCal">Calibrate</button> <button id="bZero">Reset heading</button></span></div>
</details>

<details><summary>Info</summary>
 <div class="row"><span>Firmware</span><b id="iVer">–</b></div>
 <div class="row"><span>WiFi</span><b id="iWifi">–</b></div>
 <div class="row"><span>Address</span><b id="iIp">–</b></div>
 <div class="row"><span>Signal</span><b id="iRssi">–</b></div>
 <div class="row"><span>Uptime</span><b id="iUp">–</b></div>
 <div class="row"><span>Wheel power</span><b id="iWheels">–</b></div>
 <div class="row"><span>Control dropouts</span><b id="iDrop">–</b></div>
 <div class="row"><span>Acceleration</span><b id="iAcc">–</b></div>
 <div class="row"><span>Battery calibration</span><b id="iCal">–</b></div>
 <div class="row"><span>Free memory</span><b id="iHeap">–</b></div>
 <div class="row"><span>Last boot</span><b id="iBoot" style="font-size:13px;font-weight:500">–</b></div>
 <div class="row"><span>Reset history</span><a href="/diag">open</a></div>
</details>
</div><div class="toast" id="toast"></div>
<script>
const $=id=>document.getElementById(id);
let minutes=+(localStorage.minutes||10),cleaning=0,drive=0,turn=0,brush=0,maxPct=+(localStorage.maxPct||70);
let busy=false,dirty=true,lastSend=0,lastOk=0,lastBumps=-1,loaded=false,steering=false,brushOff=false;

function toast(t){const e=$('toast');e.textContent=t;e.classList.add('show');clearTimeout(e._t);e._t=setTimeout(()=>e.classList.remove('show'),2200)}
function get(url){return fetch(url).then(r=>r.text()).then(toast).catch(()=>toast('No connection'))}
function uptime(s){const h=Math.floor(s/3600),m=Math.floor(s%3600/60);return h?h+' h '+m+' min':m?m+' min '+(s%60)+' s':s+' s'}
function mmss(s){return Math.floor(s/60)+':'+String(s%60).padStart(2,'0')}
function trimText(v){v=+v;return v==0?'0':v>0?'R +'+v+'%':'L +'+(-v)+'%'}

function stick(el,axis,cb){
 const knob=el.querySelector('.knob'),track=el.querySelector('.track');let id=null;
 function move(e){
  const r=track.getBoundingClientRect(),range=(axis=='y'?r.height:r.width)/2-36;
  let v=axis=='y'?((r.top+r.height/2)-e.clientY)/range:(e.clientX-(r.left+r.width/2))/range;
  v=Math.max(-1,Math.min(1,v));
  knob.style.transform=axis=='y'?`translateY(${-v*range}px)`:`translateX(${v*range}px)`;
  cb(Math.round(v*100));
 }
 el.addEventListener('pointerdown',e=>{if(id!==null)return;id=e.pointerId;el.setPointerCapture(id);el.classList.add('active');move(e);e.preventDefault()});
 el.addEventListener('pointermove',e=>{if(e.pointerId===id)move(e)});
 const end=e=>{if(e.pointerId!==id)return;id=null;el.classList.remove('active');knob.style.transform='';cb(0)};
 ['pointerup','pointercancel','lostpointercapture'].forEach(t=>el.addEventListener(t,end));
}
stick($('padDrive'),'y',v=>{if(v!=drive){drive=v;steering=true;dirty=true;$('amtDrive').textContent=v+'%'}});
stick($('padTurn'),'x',v=>{if(v!=turn){turn=v;steering=true;dirty=true;$('amtTurn').textContent=v+'%'}});

function paintTime(){document.querySelectorAll('#segTime button').forEach(b=>{b.classList.toggle('sel',+b.dataset.t==minutes);b.disabled=!!cleaning})}
document.querySelectorAll('#segTime button').forEach(b=>b.onclick=()=>{minutes=+b.dataset.t;localStorage.minutes=minutes;paintTime()});
paintTime();
$('bClean').onclick=()=>{get(cleaning?'/clean?stop=1':'/clean?start='+minutes);dirty=true};

function paintSpeed(){document.querySelectorAll('#segSpeed button').forEach(b=>b.classList.toggle('sel',+b.dataset.m==maxPct))}
document.querySelectorAll('#segSpeed button').forEach(b=>b.onclick=()=>{maxPct=+b.dataset.m;localStorage.maxPct=maxPct;paintSpeed();dirty=true});
paintSpeed();

function paintBrush(){$('bBrush').classList.toggle('on',!!brush);$('bBrush').textContent=brush?'Brush: on':'Brush: off'}
paintBrush();
$('bBrush').onclick=()=>{brush=brush?0:1;if(!brush)brushOff=true;paintBrush();dirty=true};
$('bStop').onclick=()=>{drive=turn=brush=0;steering=true;brushOff=true;paintBrush();dirty=true;busy=false;send()};

$('trim').oninput=e=>$('trimT').textContent=trimText(e.target.value);
$('trim').onchange=e=>get('/settings?trim='+e.target.value);
$('bump').oninput=e=>$('bumpT').textContent=(+e.target.value).toFixed(2)+' g';
$('bump').onchange=e=>get('/settings?bump='+e.target.value);
$('bBat').onclick=()=>get('/settings?battery='+$('batIn').value);
$('bCal').onclick=()=>get('/settings?calibrate=1');
$('bZero').onclick=()=>get('/settings?zero=1');

function show(d){
 lastOk=Date.now();$('conn').classList.add('on');$('connT').textContent='connected';
 const p=d.batPct;
 $('batV').innerHTML=d.vbat<1?'–':d.vbat.toFixed(2)+'<small>V'+(p>=0?' · '+p+'%':'')+'</small>';
 const bb=$('batBar');bb.style.width=Math.max(0,p)+'%';bb.style.background=p<15?'var(--bad)':p<35?'var(--warn)':'var(--ok)';

 const alerts=[];if(d.tilted)alerts.push('Robot is tilted');if(!d.imu)alerts.push('Gyro not responding');
 $('alert').style.display=alerts.length?'block':'none';$('alert').textContent=alerts.join(' · ');

 const cm=d.dist;
 $('dist').innerHTML=!d.sonar?'<small>no echo</small>':cm<0?'&gt; 4<small>m</small>':cm+'<small>cm</small>';
 const db=$('distBar'),f=cm<0?1:Math.min(1,cm/150);
 db.style.width=(d.sonar?f*100:0)+'%';db.style.background=cm>=0&&cm<15?'var(--bad)':cm>=0&&cm<40?'var(--warn)':'var(--ok)';

 $('head').textContent=d.calibrating?'…':d.heading.toFixed(0)+'°';
 $('needle').style.transform='rotate('+(-d.heading)+'deg)';
 $('gz').textContent=d.calibrating?'calibrating':d.gz.toFixed(0)+' °/s';

 $('bumps').textContent=d.bumps;$('bumpSub').textContent=d.bumps?'last '+d.bumpForce.toFixed(2)+' g':'';
 if(lastBumps>=0&&d.bumps>lastBumps){const t=$('bumpTile');t.classList.remove('hit');void t.offsetWidth;t.classList.add('hit')}
 lastBumps=d.bumps;

 $('brush').innerHTML=d.brush?'ON<small>'+d.brushPct+'%</small>':'OFF';
 $('wheels').textContent='wheels L '+d.wl+'% · R '+d.wr+'%';

 cleaning=d.cleaning;$('clean').classList.toggle('running',!!cleaning);$('cleanStatus').textContent=d.cleanStatus;
 $('cleanTime').textContent=cleaning?mmss(d.cleanTime)+' / '+mmss(d.cleanLimit):'';
 $('cleanBar').style.width=(cleaning&&d.cleanLimit?Math.min(100,d.cleanTime*100/d.cleanLimit):0)+'%';
 const bc=$('bClean');bc.textContent=cleaning?'Stop cleaning':'Start cleaning';bc.classList.toggle('halt',!!cleaning);paintTime();

 $('iRssi').textContent=d.rssi+' dBm';$('iUp').textContent=uptime(d.uptime);$('iWheels').textContent='L '+d.wl+'% · R '+d.wr+'%';
 $('iAcc').textContent='x '+d.ax.toFixed(2)+' · y '+d.ay.toFixed(2)+' · z '+d.az.toFixed(2)+' g';
 $('iCal').textContent='×'+d.batCal.toFixed(3);$('iDrop').textContent=d.dropouts;
 if(!loaded){loaded=true;$('trim').value=d.trim;$('trimT').textContent=trimText(d.trim);$('bump').value=d.bumpThr;$('bumpT').textContent=d.bumpThr.toFixed(2)+' g'}
}

function send(){
 if(busy)return;busy=true;dirty=false;lastSend=Date.now();
 const ac=new AbortController(),to=setTimeout(()=>ac.abort(),1500);
 const q=[];
 if(steering){q.push('d='+drive,'t='+turn,'m='+maxPct);if(!drive&&!turn)steering=false}
 if(brush)q.push('b=1');else if(brushOff){q.push('b=0');brushOff=false}
 fetch('/control?'+q.join('&'),{signal:ac.signal}).then(r=>r.json()).then(show).catch(()=>{}).finally(()=>{clearTimeout(to);busy=false});
}

setInterval(()=>{
 const t=Date.now();
 if(dirty||((drive||turn)&&t-lastSend>=100)||t-lastSend>=350)send();
 if(t-lastOk>2000){$('conn').classList.remove('on');$('connT').textContent='offline'}
},40);

document.addEventListener('visibilitychange',()=>{if(document.hidden&&(drive||turn||steering)){drive=turn=0;steering=true;dirty=true;busy=false;send()}});

fetch('/info.json').then(r=>r.json()).then(d=>{$('iVer').textContent=d.version;$('iWifi').textContent=d.wifi;$('iIp').textContent=d.ip;$('iHeap').textContent=d.heap+' KB';$('iBoot').textContent=d.boot}).catch(()=>{});
</script></body></html>)HTML";
