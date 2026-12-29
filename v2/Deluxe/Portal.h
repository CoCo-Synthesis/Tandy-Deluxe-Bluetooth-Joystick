#pragma once
const char PAGE[] PROGMEM=R"TDJ(<!doctype html>
<html lang=en><meta charset=utf-8><meta name=viewport content="width=device-width, initial-scale=1">
<title>Deluxe Joystick | CoCo-Synthesis</title>
<style>
*{box-sizing:border-box}body{background:#f3f0e7;color:#162634;font:16px/1.45 system-ui;margin:0 auto;max-width:620px;padding:18px}
header{border-top:7px solid #c44532;padding-top:14px}h1,h2{margin:6px 0;line-height:1.2}h2{font-size:20px}
section{margin:16px 0;padding:18px;background:#fff;border-radius:10px;border:1px solid #d7d3c9}
button,select,input{padding:9px;max-width:100%;font:inherit;margin:5px 0}button{background:#164756;color:white;border:0;border-radius:6px}button:disabled{opacity:.4}
output{display:block;font:15px/1.5 monospace;white-space:pre-line}#msg{position:sticky;bottom:0;padding:10px;background:#ffe4a8}
meter{display:block;width:100%;height:22px}small{letter-spacing:.06em}
</style>
<header><small>COCO-SYNTHESIS &nbsp; / &nbsp; @VERSION@</small><h1>Deluxe Joystick</h1>Setup closes after 10 minutes. Bluetooth resumes on restart.</header>
<section><h2>Live input</h2><p>Startup profile &mdash; @PROFILE@</p><button id=detect>Detect again and restart</button><p>Manual profile override</p>
<select id=mode aria-label="Wiring"><option value=0>Tandy · three terminals</option><option value=1>PCjr · two terminals (experimental)</option></select>
<output id=raw>Reading inputs…</output>
<meter id=x max=32767 aria-label="X axis"></meter><meter id=y max=32767 aria-label="Y axis"></meter>
<p>Hold each position steady and capture it. For a free axis, center it by hand. Save applies the selected wiring and calibration together.</p>
<button id=take>1. Capture upper left</button> <button id=reset>Start over</button>
<output id=points></output>
<label>Center dead zone (%) <input type=number min=0 max=10 value=@DEAD@ id=dead></label><br>
<button id=save disabled>Save and restart</button></section>
<section><h2>Firmware update</h2><p>Connect charging power. Choose a trusted CoCo-Synthesis Deluxe.ino.bin application. Keep this page open until the restart message.</p>
<input type=file id=image accept=".bin"><button id=upload>Install update</button></section>
<button id=exit>Exit without saving</button><p id=msg role=status>Changes are temporary until saved.</p>
<script>
const $=id=>document.getElementById(id), base='@PATH@', note=s=>$('msg').textContent=s;
let samples=[],busy=false;
$('detect').onclick=()=>{if(confirm('Clear calibration and restart? Center the stick first.'))post('detect','')};
$('mode').value='@MODE@';
async function raw(){
 const r=await fetch(base+'raw'); if(!r.ok)throw Error();return r.json()
}
async function poll(){
 if(busy)return;
 try{const [x,y,a,b,k,v]=await raw();
 $('raw').textContent='X '+x+'   Y '+y+'   (raw)\nX '+a+'   Y '+b+'   (mapped)\nFire 1 '+(k&1?'down':'up')+'   Fire 2 '+(k&2?'down':'up')+'   Battery ~'+v+'%';
 $('x').value=a;$('y').value=b;
 }catch{$('raw').textContent='Device disconnected'}
}
async function post(path,body){
 if(busy)return;busy=true;
 try{let r=await fetch(base+path,{method:'POST',body});note(await r.text());busy=r.ok&&path!='mode';return r.ok}
 catch{note('Connection lost. Reconnect and check the version.');busy=false;return false}
}
function refresh(){
 $('take').textContent=['1. Capture upper left','2. Capture center','3. Capture lower right','Captured'][samples.length];
 $('take').disabled=samples.length===3;$('save').disabled=samples.length!==3;
 $('points').textContent=samples.map(s=>s.join(' / ')).join(' / ');
}
$('reset').onclick=()=>{samples=[];refresh()};
$('mode').onchange=async()=>{samples=[];refresh();if(!await post('mode',new URLSearchParams({jr:$('mode').value})))location.reload()};
$('take').onclick=async()=>{if(busy)return;busy=true;try{samples.push((await raw()).slice(0,2));refresh()}catch{note('No reading. Try again.')}finally{busy=false}};
$('save').onclick=()=>post('save',new URLSearchParams([...samples.map(s=>s[0]),...samples.map(s=>s[1]),$('dead').value].map((v,i)=>[i,v])));
$('exit').onclick=()=>post('exit','');
$('upload').onclick=()=>{let file=$('image').files[0];if(!file||file.size>1966080||!file.name.endsWith('.bin'))return note('Choose a compatible application .bin');
 if(!confirm('Install '+file.name+' and discard any unsaved calibration?'))return;
 const f=new FormData();f.append('image',file);note('Installing… Keep power connected.');post('flash',f)};
poll();setInterval(poll,350);
</script></html>)TDJ";
