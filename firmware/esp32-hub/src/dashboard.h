// Web dashboard served by the hub at http://sentinel.local
#pragma once
#include <pgmspace.h>

static const char DASHBOARD_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Sentinel</title>
<style>
:root{--bg:#0b0f14;--panel:#121820;--line:#233040;--text:#e7edf3;--muted:#8a99a8;--accent:#22d3ee;--red:#f43f5e;--amber:#f59e0b;--green:#22c55e}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:14px/1.45 system-ui,Segoe UI,Roboto,sans-serif}
header{display:flex;align-items:center;gap:10px;padding:14px 18px;border-bottom:1px solid var(--line)}
header h1{font-size:17px;margin:0}.dot{width:10px;height:10px;border-radius:50%;background:var(--green);box-shadow:0 0 10px var(--green)}
main{display:grid;gap:14px;padding:14px;grid-template-columns:repeat(auto-fit,minmax(300px,1fr))}
section{background:var(--panel);border:1px solid var(--line);border-radius:10px;padding:14px}
h2{font-size:11px;letter-spacing:.08em;text-transform:uppercase;color:var(--muted);margin:0 0 10px}
.state{font:700 22px ui-monospace,Consolas,monospace;color:var(--accent)}
.grid3{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;text-align:center;margin-top:10px}
.grid3 div{background:#0d131a;border:1px solid var(--line);border-radius:8px;padding:8px}.grid3 b{display:block;font:600 16px ui-monospace,monospace}
.bar{display:grid;grid-template-columns:96px 1fr 44px;gap:8px;align-items:center;margin:5px 0;font-size:13px}
.track{height:8px;background:#0d131a;border-radius:4px;overflow:hidden}.fill{height:100%;background:var(--accent);width:0}
button{background:#1b2530;color:var(--text);border:1px solid var(--line);border-radius:8px;padding:9px 12px;font-weight:600;cursor:pointer;margin:3px}
button.go{background:var(--green);color:#04130a;border:0}button.stop{background:var(--red);border:0}
img{width:100%;border-radius:8px;background:#0d131a;min-height:120px;object-fit:cover}
ul{list-style:none;margin:0;padding:0;max-height:300px;overflow:auto}li{padding:7px 0;border-bottom:1px solid var(--line);font-size:13px}
li .t{color:var(--muted);font-family:ui-monospace,monospace;margin-right:8px}.person{color:var(--red)}.sound{color:var(--amber)}
</style></head><body>
<header><span class="dot" id="dot"></span><h1>Sentinel</h1><span style="color:var(--muted)" id="up"></span></header>
<main>
<section><h2>Robot</h2><div class="state" id="state">-</div>
<div class="grid3"><div>Left<b id="l">-</b></div><div>Front<b id="f">-</b></div><div>Right<b id="r">-</b></div></div>
<div style="margin-top:12px"><button class="go" onclick="cmd('START')">Start patrol</button><button class="stop" onclick="cmd('STOP')">Stop</button><button onclick="cmd('INVESTIGATE')">Look around</button></div></section>
<section><h2>Hearing (on-device AI)</h2><div id="probs"></div></section>
<section><h2>Camera</h2><img id="photo" alt="Last detection photo"><div style="color:var(--muted);margin-top:6px" id="cam">waiting for camera...</div></section>
<section><h2>Events</h2><ul id="events"><li>No events yet</li></ul></section>
</main>
<script>
const $=id=>document.getElementById(id);
function mm(v){return v>=65535?'—':v+' mm'}
async function cmd(c){await fetch('/api/cmd?c='+c)}
let lastPhoto=0;
async function tick(){
 try{const s=await (await fetch('/api/status')).json();
  $('dot').style.background='var(--green)';$('up').textContent='up '+Math.floor(s.uptime_s/60)+' min';
  $('state').textContent=s.robot.state;$('f').textContent=mm(s.robot.front);$('l').textContent=mm(s.robot.left);$('r').textContent=mm(s.robot.right);
  $('probs').innerHTML=s.audio.classes.map((c,i)=>`<div class="bar"><span>${c}</span><div class="track"><div class="fill" style="width:${Math.round(s.audio.probs[i]*100)}%"></div></div><span>${Math.round(s.audio.probs[i]*100)}%</span></div>`).join('');
  $('events').innerHTML=s.events.length?s.events.map(e=>`<li><span class="t">${e.time}</span><span class="${e.kind}">${e.text}</span></li>`).join(''):'<li>No events yet</li>';
  if(s.cam_ip){$('cam').textContent='camera at '+s.cam_ip+' · detections: '+s.person_count;
   if(s.person_count!==lastPhoto){lastPhoto=s.person_count;$('photo').src='http://'+s.cam_ip+'/photo.jpg?t='+Date.now()}}
 }catch(e){$('dot').style.background='var(--red)'}}
setInterval(tick,1000);tick();
</script></body></html>)HTML";
