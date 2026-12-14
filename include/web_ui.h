#pragma once
#include <pgmspace.h>

// Single-Page-UI der Waage (dunkel, responsiv). Keine externen Ressourcen.
static const char WEB_UI_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Filament-Waage</title>
<style>
body{font-family:system-ui,sans-serif;background:#111;color:#eee;margin:0;padding:1rem;max-width:760px;margin:auto}
h1{font-size:1.3rem}h2{font-size:1rem;margin:0 0 .6rem}
.card{background:#1c1c1c;border-radius:8px;padding:1rem;margin-bottom:1rem}
.big{font-size:2.4rem;font-weight:600}.muted{color:#999;font-size:.85rem}
label{display:block;margin:.5rem 0 .2rem;font-size:.85rem}
input,select,textarea{width:100%;box-sizing:border-box;padding:.5rem;background:#111;color:#eee;border:1px solid #333;border-radius:4px}
input[type=color]{padding:0;height:2.2rem}
button{margin:.6rem .4rem 0 0;padding:.5rem 1rem;border:0;border-radius:4px;background:#2d7ff9;color:#fff;cursor:pointer}
button.s{background:#444}button.d{background:#b33}
pre{background:#111;padding:.6rem;overflow:auto;font-size:.8rem}
.row{display:flex;gap:.5rem;align-items:center}.dot{width:1.4rem;height:1.4rem;border-radius:50%;border:1px solid #666}
#msg{position:sticky;top:0;padding:.5rem;border-radius:4px;display:none}
</style></head><body>
<h1>Filament-Waage</h1>
<div id="msg"></div>
<div class="card"><h2>Waage</h2>
<div class="big"><span id="net">–</span> g <span class="muted">netto</span></div>
<div class="muted">Brutto <span id="gross">–</span> g · <span id="stable"></span> · <span id="tag">kein Tag</span></div>
<button class="s" onclick="post('/api/scale/tare').then(ok=>ok&&toast('Tara ok'))">Tara</button></div>

<div class="card"><h2>Tag lesen</h2>
<button onclick="readTag()">Tag lesen</button>
<div id="readout" style="display:none"><div class="row" style="margin-top:.6rem"><span class="dot" id="rdot"></span><span id="rsum"></span></div>
<pre id="rhex"></pre></div></div>

<div class="card"><h2>Tag schreiben</h2>
<label>Filament-Typ (max. 12 Zeichen)</label>
<input id="ft" list="types" value="PLA" maxlength="12"><datalist id="types"><option>PLA<option>PETG<option>ABS<option>ASA<option>TPU<option>PA<option>PC</datalist>
<label>Farbe</label><input type="color" id="col" value="#ff0000">
<label>Hersteller (max. 16 Zeichen)</label><input id="ven" value="Creality" maxlength="16">
<label>Leergewicht Spule (g)</label><input id="emp" type="number" value="200" min="0" max="65535">
<button onclick="writeTag()">Auf Tag schreiben</button>
<button class="s" onclick="saveDb()">In Datenbank</button>
<div class="muted" style="margin-top:.5rem">Tag vorher auflegen. Block 0 und Sector-Trailer werden nie beschrieben.</div></div>

<div class="card"><h2>Tag-Datenbank</h2><div id="db" class="muted">leer</div></div>

<div class="card"><h2>Parser</h2>
<textarea id="hex" rows="4" placeholder="Hex-Dump (1024 Byte) einfügen"></textarea>
<button class="s" onclick="parseHex()">Analysieren</button><pre id="pout" style="display:none"></pre></div>

<script>
const $=id=>document.getElementById(id);
function toast(t,err){const m=$('msg');m.textContent=t;m.style.background=err?'#722':'#274';m.style.display='block';setTimeout(()=>m.style.display='none',4000)}
async function api(u,m,b){const r=await fetch(u,{method:m||'GET',body:b?JSON.stringify(b):undefined});const j=await r.json();if(!r.ok){toast(j.error||'Fehler',1);return null}return j}
async function post(u,b){return api(u,'POST',b)}
function form(){return{filament_type:$('ft').value,color_hex:$('col').value,vendor:$('ven').value,spool_empty_g:+$('emp').value}}
function fill(s){$('ft').value=s.filament_type;if(/^#[0-9a-f]{6}$/i.test(s.color_hex))$('col').value=s.color_hex;$('ven').value=s.vendor;$('emp').value=s.spool_empty_g}
async function poll(){try{const s=await api('/api/status');if(s){$('net').textContent=s.net_g.toFixed(1);$('gross').textContent=s.gross_g.toFixed(1);
$('stable').textContent=s.stable?'stabil':'schwankt';$('tag').textContent=!s.nfc_available?'NFC fehlt':s.tag_present?'Tag '+(s.spool?s.spool.uid:''):'kein Tag'}}catch(e){}}
async function readTag(){const j=await post('/api/nfc/read');if(!j)return;const s=j.spool;fill(s);$('readout').style.display='block';
$('rdot').style.background=s.color_hex;$('rsum').textContent=j.known_format?`${s.filament_type} · ${s.vendor} · ${s.spool_empty_g} g · UID ${s.uid}`:`Unbekanntes Format · UID ${s.uid}`;
$('rhex').textContent=j.hex;toast('Tag gelesen')}
async function writeTag(){if(await post('/api/nfc/write',form()))toast('Tag geschrieben')}
async function loadDb(){const d=await api('/api/tags');if(!d)return;const k=Object.keys(d);$('db').innerHTML=k.length?'':'leer';
k.forEach(u=>{const t=d[u],r=document.createElement('div');r.className='row';r.innerHTML=`<span class=dot style="background:${t.color_hex}"></span><span style="flex:1">${u} · ${t.filament_type} · ${t.vendor}</span>`;
const a=document.createElement('button');a.className='s';a.textContent='Laden';a.onclick=()=>fill(t);const x=document.createElement('button');x.className='d';x.textContent='×';x.onclick=async()=>{await api('/api/tags?uid='+u,'DELETE');loadDb()};r.append(a,x);$('db').append(r)})}
async function saveDb(){const s=await api('/api/status');const uid=s&&s.spool?s.spool.uid:prompt('UID/Name für Eintrag');if(!uid)return;await post('/api/tags',{uid,...form()});loadDb();toast('Gespeichert')}
async function parseHex(){const j=await post('/api/parse',{hex:$('hex').value});if(j){$('pout').style.display='block';$('pout').textContent=JSON.stringify(j,null,1)}}
poll();setInterval(poll,1000);loadDb();
</script></body></html>)HTML";
