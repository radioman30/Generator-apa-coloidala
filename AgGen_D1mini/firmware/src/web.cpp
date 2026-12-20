#include "web.h"
#include "config.h"
#include "settings.h"
#include "gen.h"
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>
#include <ESP8266mDNS.h>

static ESP8266WebServer server(80);
static ESP8266HTTPUpdateServer updater;

static const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="ro"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Generator argint coloidal</title>
<style>
:root{color-scheme:light dark;--bg:light-dark(#EEF1F3,#14181B);--card:light-dark(#fff,#1E2429);--ink:light-dark(#1B2329,#DDE4E9);
--mut:light-dark(#5E6A73,#93A0A9);--rule:light-dark(#D3DADF,#2F373E);--acc:light-dark(#3D6F8E,#8CC4E6);--bad:light-dark(#B3261E,#FF8A7A);--ok:light-dark(#2E7D32,#7CCB82)}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.5 system-ui,"Segoe UI",sans-serif}
main{max-width:860px;margin:0 auto;padding:16px}h1{font-size:1.5rem;margin:4px 0 2px}h2{font-size:1.1rem;margin:22px 0 8px}
.card{background:var(--card);border:1px solid var(--rule);border-radius:8px;padding:14px}
.msg{font-weight:600;margin-top:10px}.bad{color:var(--bad)}.ok{color:var(--ok)}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:10px;margin-top:12px}
.k{color:var(--mut);font-size:13px}.v{font:600 1.35rem/1.2 ui-monospace,Consolas,monospace}
.bar{height:14px;border-radius:7px;background:var(--rule);overflow:hidden;margin-top:12px}.bar i{display:block;height:100%;width:0;background:var(--acc)}
.btns{display:flex;gap:10px;flex-wrap:wrap;margin-top:14px}
button{font:600 15px system-ui,sans-serif;padding:10px 18px;min-height:44px;border-radius:6px;border:1px solid var(--rule);background:var(--bg);color:var(--ink);cursor:pointer}
button.go{background:var(--acc);color:var(--card);border-color:var(--acc)}button.stop{background:var(--bad);color:var(--card);border-color:var(--bad)}
button:disabled{opacity:.45;cursor:default}
canvas{width:100%;height:220px;display:block}
label{display:grid;grid-template-columns:1fr 130px;gap:10px;align-items:center;padding:6px 0;border-bottom:1px solid var(--rule)}
label small{display:block;color:var(--mut)}input{font:15px system-ui;padding:6px 8px;border:1px solid var(--rule);border-radius:5px;background:var(--bg);color:var(--ink);width:100%}
input[type=checkbox]{width:22px;height:22px;justify-self:start}
table{width:100%;border-collapse:collapse;font-size:14px}td,th{padding:5px 8px;border-bottom:1px solid var(--rule);text-align:left}th{color:var(--mut);font-weight:600}
.hint{color:var(--mut);font-size:14px;margin-top:8px}
</style></head><body><main>
<h1>Generator de argint coloidal</h1>
<div class="hint">Wemos D1 mini · INA226 · sursă ~60 V cu limitare de curent</div>

<div class="card" style="margin-top:14px">
  <div class="v" id="name">…</div>
  <div class="grid">
    <div><div class="k">Concentrație</div><div class="v" id="ppm">–</div></div>
    <div><div class="k">Curent</div><div class="v" id="mA">–</div></div>
    <div><div class="k">Tensiune</div><div class="v" id="V">–</div></div>
    <div><div class="k">Timp</div><div class="v" id="sec">–</div></div>
    <div><div class="k">Rămas (estimat)</div><div class="v" id="rem">–</div></div>
    <div><div class="k">Argint / sarcină</div><div class="v" id="mg">–</div></div>
  </div>
  <div class="bar"><i id="bar"></i></div>
  <div class="msg" id="msg"></div>
  <div class="btns">
    <button class="go" id="start" type="button">Start</button>
    <button id="force" type="button">Start fără test de apă</button>
    <button class="stop" id="stop" type="button">Stop</button>
  </div>
</div>

<h2>Curent și tensiune</h2>
<div class="card"><canvas id="cv"></canvas><div class="hint">Albastru: curentul (mA, scara din stânga). Gri: tensiunea după limitator (V, scara din dreapta).</div></div>

<h2>Setări</h2>
<div class="card" id="set">
<label>Cantitate de apă (L)<input type="number" step="0.01" min="0.05" max="5" id="liters"></label>
<label>Concentrație țintă (ppm = mg/L)<input type="number" step="0.5" min="1" max="100" id="ppm_t"></label>
<label><span>Inversare polaritate (s)<small>0 = fără inversare</small></span><input type="number" step="1" min="0" max="600" id="polSec"></label>
<label><span>Test de apă la pornire<small>apa distilată conduce foarte slab</small></span><input type="checkbox" id="waterTest"></label>
<label>Prag test de apă (mA)<input type="number" step="0.1" id="waterMaxmA"></label>
<label><span>Alarmă supracurent (mA)<small>oprește după 2 s peste prag</small></span><input type="number" step="0.5" id="maxmA"></label>
<label><span>Curent minim (mA)<small>sub el 60 s = electrozi scoși</small></span><input type="number" step="0.01" id="minmA"></label>
<label>Timp maxim (minute)<input type="number" step="5" id="maxMin"></label>
<label><span>Șunt INA226 (Ω)<small>rezistorul montat pe modul</small></span><input type="number" step="0.001" id="shuntOhm"></label>
<label><span>Calibrare tensiune (V)<small>scrie ce arată multimetrul pe ieșire</small></span><input type="number" step="0.1" id="vMeas" placeholder="V reali"></label>
<div class="hint">Cantitatea și concentrația se aplică la următorul Start. Setările se salvează imediat.</div>
</div>

<h2>Ultimele ture</h2>
<div class="card"><table><thead><tr><th>Durată</th><th>Apă</th><th>Țintă</th><th>Atins</th><th>Sarcină</th><th>Final</th></tr></thead><tbody id="log"></tbody></table></div>

<h2>WiFi de acasă (opțional)</h2>
<div class="card"><label>Rețea<input type="text" id="ssid" autocomplete="off"></label><label>Parolă<input type="password" id="pass"></label>
<div class="btns"><button id="wsave" type="button">Salvează și repornește</button></div>
<div class="hint">Punctul de acces „AgGen” (192.168.4.1) rămâne pornit. Pe rețeaua de acasă: http://aggen.local. Firmware nou: <a href="/update">/update</a></div></div>
</main>
<script>
{
const $=i=>document.getElementById(i);
const fmtT=s=>s<0?'–':`${Math.floor(s/3600)}:${String(Math.floor(s/60)%60).padStart(2,'0')}:${String(s%60).padStart(2,'0')}`;
const set=(k,v)=>fetch('/set?'+k+'='+encodeURIComponent(v)).then(r=>r.json()).then(fill).catch(()=>{});
const ids={liters:'liters',ppm_t:'ppm',polSec:'polSec',waterMaxmA:'waterMaxmA',maxmA:'maxmA',minmA:'minmA',maxMin:'maxMin',shuntOhm:'shuntOhm'};
function fill(S){for(const [id,k] of Object.entries(ids)){const e=$(id);if(document.activeElement!==e)e.value=S[k]}$('waterTest').checked=!!S.waterTest;if(document.activeElement!==$('ssid'))$('ssid').value=S.ssid||''}
for(const [id,k] of Object.entries(ids))$(id).addEventListener('change',e=>set(k,e.target.value));
$('waterTest').addEventListener('change',e=>set('waterTest',e.target.checked?1:0));
$('vMeas').addEventListener('change',e=>{set('vMeas',e.target.value);e.target.value=''});
$('start').onclick=()=>fetch('/start').then(tick);$('force').onclick=()=>fetch('/start?force=1').then(tick);$('stop').onclick=()=>fetch('/stop').then(tick);
$('wsave').onclick=()=>fetch('/wifi?ssid='+encodeURIComponent($('ssid').value)+'&pass='+encodeURIComponent($('pass').value)).then(()=>{$('msg').textContent='repornește…'});
fetch('/settings').then(r=>r.json()).then(fill);
const NAMES=['Pregătit','Test de apă','Rulează','Inversare polaritate','Inversare polaritate','Gata','Eroare'];
let lastSt=-1;
async function tick(){
  try{const s=await (await fetch('/status')).json();
    const run=s.st>=1&&s.st<=4;
    $('name').textContent=NAMES[s.st]+(run?` · polaritate ${s.pol?'B':'A'}`:'');
    $('ppm').textContent=`${s.ppm.toFixed(2)} / ${s.tgt} ppm`;
    $('mA').textContent=s.mA.toFixed(3)+' mA';$('V').textContent=s.V.toFixed(1)+' V';
    $('sec').textContent=fmtT(s.sec);$('rem').textContent=run?fmtT(s.rem):'–';
    $('mg').textContent=`${s.mg.toFixed(2)} mg · ${s.Q.toFixed(2)} C`;
    $('bar').style.width=Math.min(100,s.ppm/s.tgt*100)+'%';
    $('msg').textContent=s.msg+(s.test>=0?` · test apă: ${s.test.toFixed(2)} mA`:'');$('msg').className='msg '+(s.st==6?'bad':s.st==5?'ok':'');
    $('start').disabled=$('force').disabled=run||!s.ina;$('stop').disabled=!run;
    if(s.st!==lastSt){lastSt=s.st;loadLog();hist()}
  }catch(e){$('msg').textContent='fără legătură';$('msg').className='msg bad'}
}
async function hist(){
  try{const h=await (await fetch('/hist')).json();const cv=$('cv'),cx=cv.getContext('2d'),W=cv.width=cv.clientWidth*devicePixelRatio,H=cv.height=cv.clientHeight*devicePixelRatio;
    const css=getComputedStyle(document.body),ink=css.color;cx.clearRect(0,0,W,H);const n=h.i.length;if(n<2){cx.fillStyle=ink;cx.font=`${14*devicePixelRatio}px system-ui`;cx.fillText('fără date încă',20,30);return}
    const pad=40*devicePixelRatio,mi=Math.max(0.5,...h.i.map(x=>x/1000))*1.1,mv=Math.max(10,...h.v.map(x=>x/10))*1.1;
    const X=k=>pad+(W-2*pad)*k/(n-1);cx.lineWidth=2*devicePixelRatio;
    cx.strokeStyle='#8C969E';cx.beginPath();h.v.forEach((v,k)=>{const y=H-pad-(H-2*pad)*(v/10)/mv;k?cx.lineTo(X(k),y):cx.moveTo(X(k),y)});cx.stroke();
    cx.strokeStyle='#3D8FC4';cx.beginPath();h.i.forEach((v,k)=>{const y=H-pad-(H-2*pad)*(v/1000)/mi;k?cx.lineTo(X(k),y):cx.moveTo(X(k),y)});cx.stroke();
    cx.fillStyle=ink;cx.font=`${12*devicePixelRatio}px system-ui`;cx.fillText(mi.toFixed(1)+' mA',4,pad);cx.fillText('0',4,H-pad);
    cx.textAlign='right';cx.fillText(mv.toFixed(0)+' V',W-4,pad);cx.fillText(fmtT(Math.round((n-1)*h.step/1000)),W-pad,H-8);
  }catch(e){}
}
async function loadLog(){
  try{const t=await (await fetch('/log')).text();const L=t.trim()?t.trim().split('\n').slice(-10).reverse():[];
    $('log').innerHTML=L.length?L.map(l=>{const c=l.split(';');return `<tr><td>${fmtT(+c[0])}</td><td>${c[1]} L</td><td>${c[2]} ppm</td><td>${(+c[3]).toFixed(1)} ppm</td><td>${(+c[4]).toFixed(2)} C</td><td>${c[5]}</td></tr>`}).join(''):'<tr><td colspan="6">nicio tură încă</td></tr>';
  }catch(e){}
}
setInterval(tick,1000);setInterval(()=>{if(lastSt>=1&&lastSt<=4)hist()},10000);tick();
}
</script></body></html>)HTML";

void webBegin() {
  WiFi.persistent(false);
  WiFi.mode(cfg.ssid[0] ? WIFI_AP_STA : WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  if (cfg.ssid[0]) WiFi.begin(cfg.ssid, cfg.pass);
  MDNS.begin("aggen");

  server.on("/", [] { server.send_P(200, "text/html", PAGE); });
  server.on("/status", [] { server.send(200, "application/json", genStatusJson()); });
  server.on("/settings", [] { server.send(200, "application/json", settingsJson()); });
  server.on("/hist", [] { server.send(200, "application/json", genHistoryJson()); });
  server.on("/log", [] { server.send(200, "text/plain", genLog()); });
  server.on("/start", [] {
    bool ok = genStart(server.hasArg("force"));
    server.send(ok ? 200 : 409, "application/json", genStatusJson());
  });
  server.on("/stop", [] { genStop(); server.send(200, "application/json", genStatusJson()); });
  server.on("/set", [] {
    bool changed = false;
    for (int i = 0; i < server.args(); i++) changed |= settingsSet(server.argName(i), server.arg(i));
    if (changed) settingsSave();
    server.send(200, "application/json", settingsJson());
  });
  server.on("/wifi", [] {
    strlcpy(cfg.ssid, server.arg("ssid").c_str(), sizeof(cfg.ssid));
    strlcpy(cfg.pass, server.arg("pass").c_str(), sizeof(cfg.pass));
    settingsSave();
    server.send(200, "text/plain", "ok");
    if (!genRunning()) { delay(300); ESP.restart(); }
  });
  updater.setup(&server, "/update");
  server.onNotFound([] { server.send(404, "text/plain", "nu exista"); });
  server.begin();
  MDNS.addService("http", "tcp", 80);
  Serial.printf("[web] AP %s / http://%s\n", AP_SSID, WiFi.softAPIP().toString().c_str());
}

void webLoop() {
  server.handleClient();
  MDNS.update();
}
