// web_pages.h  -  Desk Buddy v4.3 dashboard (mobile first)   http://buddy.local
#ifndef WEB_PAGES_H
#define WEB_PAGES_H
#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#0e0f1f"><title>Desk Buddy</title>
<style>
:root{--bg:#0e0f1f;--card:#191b34;--c2:#242850;--tx:#f1f2ff;--mu:#9a9dc4;--pk:#ff4d8d;--pk2:#ff9cc2;--cy:#4fd8ff;--gr:#3ddc97;--rd:#ff5d5d}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;background:radial-gradient(900px 500px at 50% -10%,#3a1d57 0,var(--bg) 62%) fixed;color:var(--tx);font:15px/1.4 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;padding:0 14px calc(88px + env(safe-area-inset-bottom));min-height:100vh}
header{display:flex;justify-content:space-between;align-items:center;padding:calc(14px + env(safe-area-inset-top)) 2px 8px}
.logo{font-size:20px;font-weight:800}.logo small{display:block;font-size:11px;font-weight:500;color:var(--mu)}
.pill{padding:5px 11px;border-radius:99px;background:var(--card);font-size:12px;color:var(--mu)}
.pill.ok{color:var(--gr)}
h3{margin:18px 2px 8px;font-size:12px;letter-spacing:.09em;text-transform:uppercase;color:var(--mu)}
.card{background:var(--card);border-radius:20px;padding:14px;margin-bottom:12px;border:1px solid #ffffff0d}
.tab{display:none;animation:fi .25s}.tab.on{display:block}
@keyframes fi{from{opacity:0;transform:translateY(8px)}to{opacity:1;transform:none}}
.hero{display:flex;align-items:center;gap:16px;background:linear-gradient(135deg,#2b1f58,#3b1c4a)}
#face{font-size:64px;line-height:1;cursor:pointer;transition:transform .15s}#face:active{transform:scale(1.2) rotate(-6deg)}
#mname{font-size:22px;font-weight:800;text-transform:capitalize}
.mu{color:var(--mu);font-size:13px}
.grid{display:grid;gap:9px}.g2{grid-template-columns:repeat(2,1fr)}.g3{grid-template-columns:repeat(3,1fr)}.g4{grid-template-columns:repeat(4,1fr)}
.btn{border:0;border-radius:15px;background:var(--c2);color:var(--tx);padding:12px 6px;font:inherit;font-weight:600;cursor:pointer;transition:transform .1s,background .2s;text-align:center}
.btn:active{transform:scale(.94);background:#323a78}
.btn.big{padding:15px 8px}.btn .e{display:block;font-size:26px;margin-bottom:2px}
.btn.pk{background:linear-gradient(135deg,var(--pk),#ff7a5c)}.btn.gr{background:#1f8f66}.btn.rd{background:#a83a3a}
.btn.on{outline:2px solid var(--pk)}
.stat{text-align:center}.stat b{display:block;font-size:22px}.stat span{font-size:11px;color:var(--mu)}
.chips{display:flex;gap:8px;flex-wrap:wrap}.chip{padding:8px 13px;border-radius:99px;background:var(--c2);font-size:13px;cursor:pointer;border:0;color:var(--tx);font-family:inherit}
.chip:active{background:#323a78}
input,select,textarea{width:100%;background:#12132b;border:1px solid #ffffff1a;border-radius:13px;color:var(--tx);padding:12px;font:inherit;font-size:16px!important;line-height:1.35;margin:4px 0}
input:focus,select:focus,textarea:focus{outline:2px solid var(--pk);border-color:transparent}
label{font-size:12px;color:var(--mu)}
.row{display:flex;gap:9px;align-items:center}.row>*{flex:1}.row>.fx{flex:0 0 auto}
.tg{display:flex;justify-content:space-between;align-items:center;padding:10px 0;border-bottom:1px solid #ffffff0d}.tg:last-child{border:0}
.sw{width:46px;height:27px;border-radius:99px;background:#3a3d6b;position:relative;transition:.2s;flex:0 0 auto}
.sw:after{content:"";position:absolute;top:3px;left:3px;width:21px;height:21px;border-radius:50%;background:#fff;transition:.2s}
.sw.on{background:var(--pk)}.sw.on:after{left:22px}
nav{position:fixed;left:0;right:0;bottom:0;display:flex;background:#12132bee;backdrop-filter:blur(14px);padding:6px 6px calc(6px + env(safe-area-inset-bottom));border-top:1px solid #ffffff12;z-index:9}
nav button{flex:1;background:none;border:0;color:var(--mu);font:inherit;font-size:11px;padding:6px 0;cursor:pointer}
nav button i{display:block;font-style:normal;font-size:22px}
nav button.on{color:var(--pk)}
#toast{position:fixed;left:50%;bottom:calc(86px + env(safe-area-inset-bottom));transform:translate(-50%,20px);background:#fff;color:#111;padding:9px 18px;border-radius:99px;font-weight:600;opacity:0;transition:.25s;z-index:20;pointer-events:none}
#toast.on{opacity:1;transform:translate(-50%,0)}
/* love preview */
.pv{position:relative;height:130px;border-radius:18px;background:#05060f;border:2px solid #2d3070;overflow:hidden;display:flex;align-items:center;justify-content:center;margin-bottom:10px}
.pv .nm{font:800 34px/1 monospace;color:#9be8ff;text-shadow:0 0 12px #4fd8ff;letter-spacing:2px}
.pv .nm span{display:inline-block;animation:bn 1s ease-in-out infinite}
@keyframes bn{50%{transform:translateY(-9px)}}
.pv .h{position:absolute;bottom:-20px;color:var(--pk);animation:fl 3.6s linear infinite;opacity:.9}
@keyframes fl{to{transform:translateY(-170px);opacity:0}}
.pv .top{position:absolute;top:8px;font:11px monospace;color:#9be8ff;opacity:.8}
.cd{display:flex;gap:9px}.cd div{flex:1;background:var(--c2);border-radius:14px;padding:10px;text-align:center;font-size:12px;color:var(--mu)}.cd b{display:block;font-size:20px;color:var(--tx)}
#pad{position:relative;width:min(70vw,250px);aspect-ratio:1;margin:8px auto;border-radius:50%;background:radial-gradient(#2c3070,#171a3d);border:2px solid #3a3f8a;touch-action:none}
#knob{position:absolute;left:50%;top:50%;width:56px;height:56px;margin:-28px;border-radius:50%;background:linear-gradient(135deg,var(--pk),#ff7a5c);box-shadow:0 4px 18px #ff4d8d66;transition:transform .08s}
.rem{display:flex;align-items:center;gap:10px;padding:9px 0;border-bottom:1px solid #ffffff0d}.rem b{font-size:18px}.rem span{flex:1}
.x{background:none;border:0;color:var(--rd);font-size:20px;cursor:pointer}
a{color:var(--cy)}
input,select,textarea{font-size:16px!important;line-height:1.35}
/* v4.8 look */
:root{--bg:#07110f;--card:#10211d;--c2:#1a332d;--tx:#f3fbf8;--mu:#93b5aa;--pk:#f42a41;--pk2:#ff8d9a}
body{background:radial-gradient(700px 420px at 50% -8%,#006a4e 0,var(--bg) 70%) fixed;max-width:560px;margin:auto}
.card{border-radius:24px;box-shadow:0 10px 30px #0005;border-color:#ffffff14}
.hero{background:linear-gradient(135deg,#006a4e,#0b3b30)}
#face{width:92px;height:92px;display:flex;align-items:center;justify-content:center;border-radius:50%;background:#ffffff14;font-size:56px}
.btn{min-height:50px;border:1px solid #ffffff10}.btn:active{background:#265047}.chip:active{background:#265047}
.chip.on{background:var(--pk)}
nav{background:#0b1a17ee;max-width:560px;margin:auto;border-radius:22px 22px 0 0}
nav button{border-radius:14px}nav button.on{background:#f42a4122;color:#fff}
input,select,textarea{background:#0a1714}
.anthem{background:linear-gradient(160deg,#006a4e,#00432f);text-align:center}
.flag{width:150px;height:90px;margin:4px auto 12px;border-radius:8px;background:radial-gradient(circle at 45% 50%,#f42a41 0 30px,#00865f 31px);box-shadow:0 8px 24px #0007;transform-origin:left;animation:wv 3s ease-in-out infinite}
@keyframes wv{50%{transform:perspective(400px) rotateY(12deg) skewY(2deg)}}
.anthem b{display:block;font-size:19px}
/* motion */
.tab.on>*{animation:up .5s cubic-bezier(.2,.8,.2,1) backwards}
.tab.on>:nth-child(2){animation-delay:.05s}.tab.on>:nth-child(3){animation-delay:.1s}.tab.on>:nth-child(4){animation-delay:.15s}.tab.on>:nth-child(5){animation-delay:.2s}.tab.on>:nth-child(n+6){animation-delay:.25s}
@keyframes up{from{opacity:0;transform:translateY(18px) scale(.98)}}
.btn,.chip{position:relative;overflow:hidden;transition:transform .25s cubic-bezier(.3,1.8,.5,1),background .25s}
.rip{position:absolute;width:20px;height:20px;margin:-10px;border-radius:50%;background:#fff5;pointer-events:none;animation:rp .6s ease-out forwards}
@keyframes rp{to{transform:scale(12);opacity:0}}
#face{animation:fl2 3s ease-in-out infinite}
@keyframes fl2{50%{translate:0 -7px}}
#face.pop{animation:pop .5s}
@keyframes pop{40%{scale:1.25;rotate:-10deg}70%{scale:.95;rotate:6deg}}
nav:before{content:"";position:absolute;top:0;left:6px;width:calc((100% - 12px)/5);height:3px;border-radius:9px;background:var(--pk);transform:translateX(calc(var(--i,0)*100%));transition:transform .4s cubic-bezier(.3,1.4,.5,1)}
nav button i{transition:transform .3s cubic-bezier(.3,1.8,.5,1)}nav button.on i{transform:translateY(-3px) scale(1.18)}
#toast{transition:.4s cubic-bezier(.3,1.6,.5,1)}
@media(prefers-reduced-motion:reduce){*{animation:none!important;transition:none!important}}
</style></head><body>
<header><div class="logo">🤖 Desk Buddy<small id="sub">connecting...</small></div><div class="pill" id="wifi">offline</div></header>

<!-- HOME -->
<section class="tab on" id="t0">
 <div class="card hero"><div id="face" onclick="api('/pet')">😊</div>
  <div><div id="mname">happy</div><div class="mu" id="pers">-</div></div></div>
 <div class="grid g3"><div class="card stat"><b id="sPets">0</b><span>pats</span></div><div class="card stat"><b id="sShk">0</b><span>shakes</span></div><div class="card stat"><b id="sFoc">0</b><span>focus done</span></div></div>
 <div class="card"><b id="scrName">Buddy</b><div class="mu" id="scrHint">-</div></div>
 <h3>✨ Animation</h3><div class="grid g4" id="scenes"></div>
 <h3>How is Buddy feeling?</h3><div class="grid g4" id="moods"></div>
 <h3>Character &amp; personality</h3><div class="mu">প্রতিটি character-এর আলাদা personality ও emotion animation আছে।</div><div class="grid g3" id="pers4"></div>
 <h3>Quick fun</h3>
 <div class="grid g3">
  <button class="btn" onclick="api('/pet','Pat pat!')"><span class="e">🤗</span>Pet</button>
  <button class="btn" onclick="api('/random')"><span class="e">🎲</span>Surprise</button>
  <button class="btn" onclick="api('/joke','Joke time!')"><span class="e">😂</span>Joke</button>
 </div>
 <h3>Songs &amp; sound</h3><div class="grid g2" id="songs"></div>
 <div class="grid g2" style="margin-top:8px">
  <button class="btn" onclick="api('/beep','Sound test')">🔔 Sound test</button>
  <button class="btn rd" onclick="api('/song?id=-1','Song stopped')">⏹ Stop sound</button>
 </div>
 <h3>🇧🇩 Bangla culture</h3>
 <div class="card">
  <div class="mu" style="margin-bottom:9px">বাংলাদেশের উৎসব, ভাষা, ঐতিহ্য ও দৈনন্দিন আড্ডা</div>
  <div class="grid g2" id="banglaCulture"></div>
  <button class="btn" style="width:100%;margin-top:9px" onclick="api('/culture','একটি বাংলা মুহূর্ত!')">🎲 Random Bangla moment</button>
 </div>
 <h3>🎵 Bangla songs &amp; patriotic ringtones</h3>
 <div class="card">
  <div class="mu" style="margin-bottom:9px">বাজারের ছোট buzzer-এর জন্য সংক্ষিপ্ত সুর</div>
  <div class="grid g2" id="banglaSongs"></div>
  <button class="btn rd" style="width:100%;margin-top:9px" onclick="api('/song?id=-1','Ringtone stopped')">⏹ Stop ringtone</button>
 </div>
 <h3>OLED screen</h3><div class="chips" id="screens"></div>
</section>

<!-- LOVE -->
<section class="tab" id="t1">
 <div class="card">
  <div class="pv" id="pv"><div class="top">I LOVE YOU</div><div class="nm" id="pvn"></div></div>
  <label>Her name (shows on the OLED)</label>
  <input id="gf" maxlength="16" placeholder="Type her name..." oninput="pvName()">
  <div class="row"><div><label>Her birthday</label><input type="date" id="bd"></div><div><label>Anniversary</label><input type="date" id="an"></div></div>
  <button class="btn pk big" style="width:100%;margin-top:8px" onclick="saveGf()">💾 Save name &amp; dates</button>
  <div class="mu" style="margin-top:8px">On her birthday / anniversary Buddy surprises her by himself after 8 AM.</div>
 </div>
 <div class="cd" id="cd"></div>
 <h3>Send to her screen</h3>
 <div class="grid g3" id="lv"></div>
 <h3>Type a sweet message</h3>
 <div class="card">
  <textarea id="msg" rows="2" maxlength="78" placeholder="Use {name} to insert her name"></textarea>
  <div class="chips" id="qm" style="margin:6px 0 10px"></div>
  <div class="row"><select id="mm"></select><button class="btn pk fx" style="padding:12px 22px" onclick="sendMsg()">Send 💌</button></div>
 </div>
</section>

<section class="tab" id="t2" style="display:none"></section>

<!-- TOOLS -->
<section class="tab" id="t3">
 <h3>Focus timer</h3>
 <div class="card">
  <div class="chips" id="tp"></div>
  <div class="grid g3" style="margin-top:10px">
   <button class="btn" onclick="api('/stop','Paused')">⏸ Pause</button>
   <button class="btn" onclick="api('/resume')">▶ Resume</button>
   <button class="btn" onclick="api('/reset','Reset')">↺ Reset</button>
  </div>
 </div>
 <h3>Stopwatch</h3>
 <div class="card"><div class="grid g2">
  <button class="btn" onclick="api('/sw?cmd=toggle')">⏱ Start / Stop</button>
  <button class="btn" onclick="api('/sw?cmd=reset')">↺ Reset</button></div></div>
 <h3>Say something BIG</h3>
 <div class="card"><input id="say" maxlength="78" placeholder="Hello!"><div class="row"><select id="sm"></select><button class="btn pk fx" style="padding:12px 22px" onclick="saySay()">Send</button></div></div>
 <h3>⏰ Alarm &amp; reminders</h3>
 <div class="card"><div class="mu" style="margin-bottom:8px">Set a daily alarm or a one-time reminder. Buddy will animate and play an alert sound at the selected time.</div><div id="rl"></div>
  <div class="row"><input type="time" id="rt" value="07:00"><input id="rx" maxlength="20" placeholder="Wake up! / Reminder"></div>
  <div class="row"><label class="fx"><input type="checkbox" id="rd" style="width:auto" checked> Repeat every day</label><button class="btn pk fx" style="padding:11px 22px" onclick="addRem()">＋ Add alarm</button></div>
 </div>
</section>

<!-- SETTINGS -->
<section class="tab" id="t4">
 <h3>Default Screen Animation</h3>
 <div class="card">
  <div class="mu" style="margin-bottom:8px">Choose an animation to keep playing continuously on Buddy's home screen. It stays selected after reboot.</div>
  <select id="defaultAnim" style="width:100%;margin-bottom:8px">
   <option value="-1">Off — show normal emotion face</option>
   <option value="0">🐦 Birds</option><option value="1">🐱 Cat</option><option value="2">🌅 Sunrise</option><option value="3">🌇 Sunset</option><option value="4">🌙 Moon</option><option value="5">😂 Laugh</option><option value="6">🤩 Star eyes</option><option value="7">😋 Yummy</option><option value="8">🚀 Rocket</option><option value="9">🐠 Fish</option><option value="10">🎈 Balloon</option><option value="11">🤪 Silly</option><option value="12">🍌 Banana</option><option value="13">⭐ Twinkle</option><option value="14">🎂 Birthday</option><option value="15">🤖 Cozmo eyes</option><option value="16">🪀 Toys</option><option value="17">🚂 Toy train</option><option value="18">👻 Dancing ghost</option><option value="19">🕺 Robot dance</option>
  </select>
  <button class="btn pk" style="width:100%" onclick="saveDefaultAnim()">💾 Set as my default screen</button>
  <div class="mu" id="defaultAnimHint" style="margin-top:8px">Current: normal emotion face</div>
 </div>
 <h3>🤖 Character appearance</h3>
 <div class="card"><div class="mu" style="margin-bottom:9px">Choose the character body. Emotions and their animations/sounds stay available for every character.</div>
  <div class="grid g2" id="charSelect">
   <button class="btn" id="ch0" onclick="api('/character?value=0','Buddy character selected')">🤖 Buddy</button>
   <button class="btn" id="ch1" onclick="api('/character?value=1','Ghost selected')">👻 Ghost</button>
   <button class="btn" id="ch2" onclick="api('/character?value=2','Cozmo robot selected')">🧡 Cozmo robot</button>
   <button class="btn" id="ch3" onclick="api('/character?value=3','Female character selected')">🎀 Female</button>
  </div>
 </div>
 <h3>Behaviour</h3><div class="card" id="tgs"></div>
 <h3>Power &amp; reset</h3>
 <div class="grid g2">
  <button class="btn rd" onclick="if(confirm('Buddy বন্ধ করবেন? আবার চালু করতে RESET বাটন বা পাওয়ার লাগবে।'))api('/shutdown','Bye bye!')">⏻ Shut down</button>
  <button class="btn rd" onclick="if(confirm('সব সেটিং মুছে যাবে (WiFi, নাম, রিমাইন্ডার)। নিশ্চিত?'))api('/factory?confirm=YES','Reset হচ্ছে...')">🧹 Factory reset</button>
 </div>
 <h3>Device</h3>
 <div class="grid g3">
  <button class="btn" onclick="api('/beep','Beep!')">🔔 Beep</button>
  <button class="btn" onclick="syncTime(1)">🕒 Sync time</button>
  <button class="btn rd" onclick="if(confirm('Restart Buddy?'))api('/restart')">⟳ Restart</button>
 </div>
 <div class="card mu" style="margin-top:12px" id="info">-</div>
 <div class="mu" style="text-align:center">Desk Buddy v6.0 ❤</div>
</section>

<nav>
 <button class="on" onclick="tab(0)"><i>🏠</i>Home</button>
 <button onclick="tab(1)"><i>💖</i>Love</button>
 <button onclick="tab(3)"><i>🧰</i>Tools</button>
 <button onclick="tab(4)"><i>⚙️</i>Settings</button>
</nav>
<div id="toast"></div>

<script>
const $=i=>document.getElementById(i),enc=i=>encodeURIComponent($(i).value.trim());
const E={happy:'😊',sad:'😢',love:'😍',angry:'😠',sleepy:'😴',cool:'😎',dance:'🕺',dizzy:'😵',surprised:'😲',bored:'😑',scared:'😱',silly:'🤪',wink:'😉',cry:'😭',shy:'🥰',iloveyou:'💖'};
const SCR=['Buddy','Clock','Focus','','','', 'Alarm & reminders','Stopwatch','Sensors','','','Mini Buddy','Buddy Select','Game Hub'];
const LOVE=[['love','💖','I love you'],['bday','🎂','Birthday'],['miss','🥺','Miss you'],['kiss','😘','Kiss'],['hug','🤗','Hug'],['sorry','😢','Sorry'],['night','🌙','Good night'],['morning','☀️','Good morning'],['anniv','🎉','Anniversary'],['line','💌','Funny line']];
const SONGS=['🎂 Happy Birthday','⭐ Twinkle Twinkle','🔔 Jingle Bells','🎶 Ode to Joy','✨ Neon Bounce','🤖 Robot March','🫧 Bubble Pop'];
const CULTURE=[['শুভ নববর্ষ','🌺'],['একুশে ফেব্রুয়ারি','🌼'],['বিজয় দিবস','🇧🇩'],['ঈদ মোবারক','🌙'],['চা আর আড্ডা','☕'],['ভাত খেয়েছেন?','🍚'],['বাংলাদেশ ক্রিকেট','🏏'],['ঢাকার ট্রাফিক','🛺']];
const QM=['Good morning {name}!','Did you eat, {name}?','Miss you {name}!','{name}, you are beautiful','Call me when free','{name} = my world'];
const TG=[['sound','Sound'],['tick','Focus tick-tock'],['swing','Auto mood swing'],['cycle','Auto screen cycle'],['night','Night mode (23:00-06:00)'],['t24','24-hour clock'],['health','Water &amp; stretch alerts']];
let S={},init=0;
function toast(m){const t=$('toast');t.textContent=m;t.classList.add('on');clearTimeout(toast.h);toast.h=setTimeout(()=>t.classList.remove('on'),1700)}
async function api(p,m){try{const r=await fetch(p);const t=await r.text();if(m)toast(m);setTimeout(poll,250);return t}catch(e){toast('Buddy offline');return''}}
function tab(n){document.querySelectorAll('.tab').forEach((e,i)=>e.classList.toggle('on',i==n));const map=[0,1,3,4];document.querySelectorAll('nav button').forEach((e,i)=>e.classList.toggle('on',map[i]===n));scrollTo(0,0)}
function el(h){const d=document.createElement('div');d.innerHTML=h;return d.firstChild}
// ---- build UI
Object.keys(E).forEach(k=>{$('moods').append(el(`<button class="btn" onclick="api('/mood?value=${k}')"><span class="e">${E[k]}</span><small>${k=='iloveyou'?'love u':k}</small></button>`));$('mm').add(new Option(E[k]+' '+k,k));$('sm').add(new Option(E[k]+' '+k,k))});
$('mm').value='iloveyou';$('sm').value='happy';
['😄 Cheery','😏 Sassy','🥱 Lazy','🤓 Nerdy','🤡 Funny','🦸 Hero','👶 Baby','👻 Ghost','🤖 Ozmo'].forEach((n,i)=>$('pers4').append(el(`<button class="btn" id="p${i}" onclick="api('/persona?value=${i}')">${n}</button>`)));
SONGS.forEach((n,i)=>$('songs').append(el(`<button class="btn" onclick="api('/song?id=${i}')">${n}</button>`)));
$('songs').append(el(`<button class="btn rd" style="grid-column:span 2" onclick="api('/song?id=-1')">⏹ Stop song</button>`));
CULTURE.forEach((c,i)=>$('banglaCulture').append(el(`<button class="btn" onclick="api('/culture?id=${i}','${c[0]}')"><span class="e">${c[1]}</span>${c[0]}</button>`)));
[['🎼 আমার সোনার বাংলা',7],['📯 জয় বাংলা! রিংটোন',8]].forEach(s=>$('banglaSongs').append(el(`<button class="btn" onclick="api('/song?id=${s[1]}','${s[0]}')">${s[0]}</button>`)));
SCR.forEach((n,i)=>{if(n)$('screens').append(el(`<button class="chip" id="sc${i}" onclick="api('/screen?value=${i}')">${n}</button>`))});
LOVE.forEach(l=>$('lv').append(el(`<button class="btn big" onclick="api('/gfshow?k=${l[0]}','${l[1]} sent!')"><span class="e">${l[1]}</span>${l[2]}</button>`)));
QM.forEach(q=>$('qm').append(el(`<button class="chip" onclick="$('msg').value='${q}'">${q.replace('{name}','..')}</button>`)));
[10,15,25,45,60].forEach(m=>$('tp').append(el(`<button class="chip" onclick="api('/start?minutes=${m}','Focus ${m} min')">${m} min</button>`)));
TG.forEach(t=>$('tgs').append(el(`<div class="tg" onclick="tog('${t[0]}')"><span>${t[1]}</span><div class="sw" id="sw_${t[0]}"></div></div>`)));

// ---- actions
const HINT=['১ ট্যাপ: আদর · ৩: গান · ৪: ভালোবাসা · ৫: জোক','ট্যাপ: ১২/২৪ ঘণ্টা','ট্যাপ: টাইমার চালু/থামান · ধরে রাখুন: রিসেট','ট্যাপ: আবহাওয়া রিফ্রেশ','ট্যাপ: আবহাওয়া রিফ্রেশ','ট্যাপ: ১২/২৪ ঘণ্টা','ট্যাপ: পরের রিমাইন্ডার','ট্যাপ: চালু/থামান · ধরে রাখুন: রিসেট','ট্যাপ: বড় লেভেল ভিউ','','ট্যাপ: ড্রাইভ মোড · ধরে রাখুন: লক/আনলক','ট্যাপ: জায়গা বদল','Character selection','Tilt: game select · Tap: play'];
document.addEventListener('pointerdown',e=>{const b=e.target.closest('.btn,.chip');if(!b)return;const r=b.getBoundingClientRect(),s=document.createElement('span');s.className='rip';s.style.left=e.clientX-r.left+'px';s.style.top=e.clientY-r.top+'px';b.append(s);setTimeout(()=>s.remove(),600)});
async function findCity(){const q=$('city').value.trim(),box=$('cities'),btn=$('cbtn');if(!q)return toast('শহরের নাম লিখুন');btn.disabled=true;box.textContent='খোঁজা হচ্ছে...';
 try{const j=await(await fetch('https://geocoding-api.open-meteo.com/v1/search?count=5&language=en&name='+encodeURIComponent(q))).json();box.textContent=j.results?'':'পাওয়া যায়নি, ইংরেজিতে বানান লিখে দেখুন';
 (j.results||[]).forEach(c=>{const b=document.createElement('button');b.className='chip';b.textContent=[c.name,c.admin1,c.country_code].filter(Boolean).join(', ');b.onclick=()=>useCity(c);box.append(b)})}
 catch(e){box.textContent='ফোনে ইন্টারনেট আছে কিনা দেখুন'}btn.disabled=false}
async function useCity(c){const n=c.name.normalize('NFD').replace(/[^ -~]/g,'').slice(0,11);
 const r=await api('/setloc?lat='+c.latitude.toFixed(4)+'&lon='+c.longitude.toFixed(4)+'&name='+encodeURIComponent(n));if(r!='OK')return toast('Save হয়নি');
 $('cities').textContent='';$('city').value='';toast('✓ '+n+' সেট হয়েছে')}
['🐦 পাখি','🐱 বিড়াল','🌅 সূর্যোদয়','🌇 সূর্যাস্ত','🌙 চাঁদ','😂 হাসি','🤩 ওয়াও','😋 মজা','🚀 রকেট','🐠 মাছ','🎈 বেলুন','🤪 ভেংচি','🍌 ধপাস','⭐ টুইঙ্কল','🎂 জন্মদিন','🤖 Cozmo','🪀 খেলনা','🚂 ট্রেন','👻 ভূত','🕺 রোবট নাচ'].forEach((n,i)=>{const[e,t]=n.split(' ');$('scenes').append(el(`<button class="btn" onclick="api('/scene?id=${i}')"><span class="e">${e}</span><small>${t}</small></button>`))});
function greet(){const h=new Date().getHours();document.querySelector('.logo').firstChild.textContent=h>=5&&h<12?'🌅 Good morning':h>=12&&h<17?'☀️ Good afternoon':h>=17&&h<19?'🌇 Good evening':'🌙 Good night'}
greet();setInterval(greet,60000);
function tog(n){api('/toggle?name='+n)}
function saveDefaultAnim(){const id=+$('defaultAnim').value;api('/defaultanim?id='+id,id<0?'Default emotion face restored':'Default animation saved').then(r=>{if(r==='OK')poll()})}
function nm(){return(S.gf||$('gf').value||'Love').trim()}
function pvName(){const n=$('gf').value||'Name';const p=$('pvn');p.innerHTML='';[...n].forEach((c,i)=>{const s=document.createElement('span');s.textContent=c==' '?'\u00a0':c;s.style.animationDelay=(i*.09)+'s';p.append(s)});}
setInterval(()=>{const p=$('pv'),h=document.createElement('div');h.className='h';h.textContent='♥';h.style.left=Math.random()*92+'%';h.style.fontSize=(10+Math.random()*12)+'px';p.append(h);setTimeout(()=>h.remove(),3600)},500);
function saveGf(){const n=$('gf').value.trim();if(!n)return toast('Type her name first');
 api('/gf?name='+encodeURIComponent(n)+'&bd='+($('bd').value.slice(5))+'&an='+($('an').value.slice(5)),'Saved 💖 ');}
function sendMsg(){let t=$('msg').value.trim();if(!t)return;t=t.split('{name}').join(nm());api('/say?text='+encodeURIComponent(t)+'&mood='+$('mm').value,'Sent 💌');}
function saySay(){const t=$('say').value.trim();if(t)api('/say?text='+encodeURIComponent(t)+'&mood='+$('sm').value,'Sent');}
function setLoc(){api('/setloc?lat='+enc('la')+'&lon='+enc('lo')+'&name='+enc('ln'),'Location saved')}
function setZone(i){api('/setzone?i='+i+'&name='+enc('zn'+i)+'&min='+Math.round(($('zo'+i).value||0)*60),'Saved')}
function syncTime(f){api('/settime?epoch='+Math.floor(Date.now()/1000)+(f?'':'&soft=1'),f?'Time synced':'')}
function dd(md){if(!md)return null;const[m,d]=md.split('-').map(Number),n=new Date(),t0=new Date(n.getFullYear(),n.getMonth(),n.getDate());let t=new Date(n.getFullYear(),m-1,d);if(t<t0)t.setFullYear(n.getFullYear()+1);return Math.round((t-t0)/864e5)}
// reminders
async function loadRem(){try{const a=await(await fetch('/rem/list')).json();$('rl').innerHTML=a.length?'':'<div class="mu" style="padding:6px 0">No reminders yet</div>';a.forEach(r=>{const t=String(r.h).padStart(2,'0')+':'+String(r.m).padStart(2,'0');$('rl').append(el(`<div class="rem"><b>${t}</b><span>${r.t} <small class="mu">${r.once?'once':'daily'}</small></span><div class="sw ${r.on?'on':''}" onclick="api('/rem/toggle?i=${r.i}').then(loadRem)"></div><button class="x" onclick="api('/rem/del?i=${r.i}').then(loadRem)">✕</button></div>`))})}catch(e){}}
async function addRem(){const v=$('rt').value.split(':'),t=$('rx').value.trim()||'Reminder';const r=await api('/rem/add?h='+(+v[0])+'&m='+(+v[1])+'&days=127&once='+($('rd').checked?0:1)+'&text='+encodeURIComponent(t));toast(r=='OK'?'Reminder added':'All 8 slots used');$('rx').value='';loadRem()}
// ---- status
function render(s){S=s;
 $('sub').textContent=s.ip+'  ·  buddy.local';$('wifi').textContent=s.wifi=='Connected'?'● '+s.rssi+' dBm':'offline';$('wifi').className='pill'+(s.wifi=='Connected'?' ok':'');
 $('scrName').textContent='📟 '+(SCR[s.screen]||'Hidden')+' screen';$('scrHint').textContent=(HINT[s.screen]||'')+' · ২ ট্যাপ: পরের স্ক্রিন';SCR.forEach((n,i)=>{const b=$('sc'+i);if(b)b.classList.toggle('on',i==s.screen)});
 const f=E[s.mood]||'😊',fc=$('face');if(fc.textContent!=f){fc.textContent=f;fc.classList.add('pop');setTimeout(()=>fc.classList.remove('pop'),500)}
 $('mname').textContent=s.mood=='iloveyou'?'in love':s.mood;$('pers').textContent=s.persona+' personality';
 $('sPets').textContent=s.pets;$('sShk').textContent=s.shakes;$('sFoc').textContent=s.sessions;
 for(let i=0;i<9;i++){const p=$('p'+i);if(p)p.classList.toggle('on',['CHEERY','SASSY','LAZY','NERDY','FUNNY','HERO','BABY','GHOST','OZMO'][i]==s.persona);}
 TG.forEach(t=>$('sw_'+t[0]).classList.toggle('on',!!s[t[0]]));
 for(let i=0;i<4;i++){const b=$('ch'+i);if(b)b.classList.toggle('on',i===s.character);}
 if($('defaultAnim')){$('defaultAnim').value=s.defaultAnimOn?String(s.defaultAnimScene):'-1';$('defaultAnimHint').textContent=s.defaultAnimOn?'Current: '+$('defaultAnim').selectedOptions[0].text:'Current: normal emotion face';}
 if(!init){init=1;$('gf').value=s.gf;pvName();if(s.bd)$('bd').value='2000-'+s.bd;if(s.an)$('an').value='2000-'+s.an;$('sp').value=s.maxspd;$('spv').textContent=s.maxspd;
}
 const c=[],b=dd(s.bd),a=dd(s.an);
 if(s.bd)c.push(`<div>🎂 Birthday<b>${b==0?'TODAY!':b+' days'}</b></div>`);if(s.an)c.push(`<div>💞 Anniversary<b>${a==0?'TODAY!':a+' days'}</b></div>`);
 $('cd').innerHTML=c.join('');
 $('info').innerHTML=`Heap ${(s.heap/1024).toFixed(0)} KB · Tilt ${s.tx}/${s.ty} · Chip ${s.mt}°C<br>Sunrise ${s.sr} · Sunset ${s.ss}<br>Uptime ${Math.floor(s.up/3600)}h ${Math.floor(s.up/60)%60}m`;
}
let busy=0;async function poll(){if(document.hidden||busy)return;busy=1;try{render(await(await fetch('/status')).json())}catch(e){$('wifi').textContent='offline';$('wifi').className='pill'}busy=0}
setInterval(poll,2500);poll();loadRem();syncTime(0);
</script><style>
/* v6 themes */
body[data-t=blue]{--bg:#eef4ff;--card:#fff;--c2:#e6efff;--tx:#10213f;--mu:#5b6b8c;--pk:#2563eb;--pk2:#1d4ed8}
body[data-t=green]{--bg:#04201c;--card:#0c332c;--c2:#14483e;--tx:#effffa;--mu:#9fd3c3;--pk:#10b981;--pk2:#6ee7b7}
body[data-t=black]{--bg:#000;--card:#101014;--c2:#1c1c24;--tx:#f5f5f7;--mu:#8e8e9a;--pk:#4f8cff;--pk2:#8db5ff}
body[data-t]{background:var(--bg);color:var(--tx);transition:background .5s,color .5s}
body[data-t]:before{content:"";position:fixed;inset:-30%;z-index:-1;pointer-events:none;background:radial-gradient(circle at 30% 30%,var(--pk),transparent 35%),radial-gradient(circle at 70% 65%,#14d3a0,transparent 33%);opacity:.18;animation:drift 14s ease-in-out infinite alternate}
@keyframes drift{to{transform:translate(9%,-7%) rotate(25deg)}}
body[data-t] .card{background:var(--card);border-color:#8883;box-shadow:0 10px 28px #0002}
body[data-t] .btn,body[data-t] .chip{background:var(--c2);color:var(--tx)}
body[data-t] .pk,body[data-t] .chip.on,body[data-t] .rd{background:var(--pk);color:#fff}
body[data-t] .rd{background:#e5484d}
body[data-t] .hero{background:linear-gradient(120deg,var(--pk),#0fae8a,var(--pk));background-size:250% 100%;animation:flow 7s linear infinite;color:#fff}
body[data-t] .hero .mu{color:#fff}
@keyframes flow{to{background-position:-250% 0}}
body[data-t] nav{background:var(--card);box-shadow:0 -6px 24px #0002}
body[data-t] nav button.on{background:var(--c2);color:var(--pk2)}
body[data-t] input,body[data-t] select,body[data-t] textarea{background:var(--c2);color:var(--tx)}
#themes{display:flex;gap:8px;justify-content:flex-end;margin:6px 0}
#themes button{width:30px;height:30px;border-radius:50%;border:2px solid #8886;transition:transform .3s}
#themes button:active{transform:scale(1.3)}
.big{font-size:56px;text-align:center;margin:8px;animation:pop .5s}
@media(prefers-reduced-motion:reduce){*,body:before{animation:none!important}}
</style>
<script>
(()=>{
const main=$('t0'),T={blue:'linear-gradient(135deg,#fff 50%,#2563eb 50%)',green:'linear-gradient(135deg,#10b981,#04201c)',black:'#000'};
const setT=t=>{document.body.dataset.t=t;try{localStorage.theme=t}catch(e){}};
const bar=el('<div id="themes"></div>');
for(const k in T){const b=document.createElement('button');b.style.background=T[k];b.setAttribute('aria-label',k+' theme');b.onclick=()=>setT(k);bar.append(b)}
main.prepend(bar);
let t='blue';try{t=localStorage.theme||t}catch(e){}setT(T[t]?t:'blue');

const smart=el('<div class="card"><b>💡 Smart suggestion</b><div class="mu" id="sTxt">...</div><button class="btn pk" id="sBtn" style="width:100%;margin-top:10px">▶</button></div>');
bar.after(smart);
const old=render;
render=s=>{old(s);const h=new Date().getHours();
 const [txt,label,url]=h>=22||h<5?['অনেক রাত, এবার ঘুমান 🌙','চাঁদ দেখান','/scene?id=4']
 :h<11?['শুভ সকাল! দিন শুরু করুন 🌅','সূর্যোদয় দেখান','/scene?id=2']
 :h<17?['একটু বিরতি নিন, চোখকে আরাম দিন 👀','Cozmo চোখ','/scene?id=15']
 :['সন্ধ্যাটা মজা করে কাটান 🎉','নাচ দেখান','/scene?id=19'];
 $('sTxt').textContent=txt;$('sBtn').textContent=label;$('sBtn').onclick=()=>api(url,'✓')};
})();
</script>
</body></html>)rawliteral";

const char WIFI_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><meta name="theme-color" content="#0e0f1f"><title>Buddy WiFi Setup</title>
<style>
*{box-sizing:border-box}body{margin:0;padding:22px;background:#0e0f1f;color:#f1f2ff;font:16px system-ui,sans-serif;max-width:560px;margin:auto}
.card{background:#191b34;border:1px solid #ffffff18;border-radius:18px;padding:18px;margin:16px 0}
h2{margin:0 0 6px}p,.muted{color:#aeb1d0;line-height:1.5}select,input,button{width:100%;padding:14px;margin:7px 0;border-radius:13px;border:1px solid #ffffff28;background:#101226;color:#fff;font:inherit;font-size:16px!important;line-height:1.35}
button{background:linear-gradient(135deg,#ff4d8d,#ff7a5c);border:0;font-weight:700;cursor:pointer}button:disabled{opacity:.55}
#status{padding:12px;border-radius:12px;background:#101226;line-height:1.5;white-space:pre-wrap}a{color:#67ddff;word-break:break-all}.good{color:#77edb2}.bad{color:#ff9caa}
</style></head><body>
<h2>🤖 Buddy WiFi Setup</h2><p>Connect Buddy to your 2.4 GHz home WiFi. Keep this page open while it connects.</p>
<div class="card">
<label>Choose your home WiFi</label><select id="s"><option value="">Loading networks…</option></select>
<label>Or type WiFi name (SSID) manually</label><input id="manual" maxlength="32" placeholder="Exact WiFi name">
<label>WiFi password</label><input id="p" type="password" maxlength="64" autocomplete="current-password" placeholder="Password (leave blank for open WiFi)">
<button id="connect" onclick="go()">Save &amp; Connect</button>
<button type="button" onclick="sc(1)" style="background:#303452">↻ Scan networks again</button>
<div id="status">Ready. Select your home WiFi.</div><a id="homeLink" href="/" style="display:none;margin-top:12px;font-weight:700">Open Buddy Home Dashboard →</a>
</div>
<div class="muted">Important: ESP8266 supports 2.4 GHz WiFi only, not 5 GHz. After connection, switch your phone back to the same home WiFi and open the Buddy IP shown below. Setup hotspot: <b>DeskBuddy-Setup</b> · Password: <b>buddy1234</b>.</div>
<script>
const $=id=>document.getElementById(id);let pollTimer=null;
function note(t,c){$('status').className=c||'';$('status').textContent=t}
async function sc(force){$('s').innerHTML='<option value="">Scanning…</option>';try{const r=await fetch('/wifi/scan'+(force?'?rescan=1':''),{cache:'no-store'});if(!r.ok)throw Error('scan failed');const a=await r.json();$('s').innerHTML='<option value="">Select a network…</option>';a.forEach(n=>$('s').add(new Option(n,n)));note(a.length?'Found '+a.length+' network(s).':'No networks found. Type the WiFi name manually.')}catch(e){$('s').innerHTML='<option value="">Scan unavailable</option>';note('Could not scan. You can still type your WiFi name manually.','bad')}}
async function go(){const ssid=$('manual').value.trim()||$('s').value;const pass=$('p').value;if(!ssid){note('Select a WiFi or type its exact name.','bad');return}if(pass.length>0&&pass.length<8){note('WiFi password must be at least 8 characters (or blank for an open network).','bad');return}
$('connect').disabled=true;note('Saving WiFi details and connecting… Please wait.');try{const body=new URLSearchParams({ssid:ssid,pass:pass});const r=await fetch('/wifi/save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:body.toString()});const t=await r.text();if(!r.ok)throw Error(t);note('Credentials saved. Connecting to '+ssid+'…');if(pollTimer)clearInterval(pollTimer);pollTimer=setInterval(check,1500);check()}catch(e){note('Could not save: '+e.message,'bad');$('connect').disabled=false}}
async function check(){try{const r=await fetch('/wifi/status',{cache:'no-store'});const j=await r.json();if(j.state==='connected'){clearInterval(pollTimer);note('CONNECTED!\nHome WiFi IP: '+j.ip+'\n\nOpening Buddy Home dashboard…\nFor normal use, switch your phone to the same home WiFi and open: http://'+j.ip+'/', 'good');$('homeLink').style.display='block';$('connect').disabled=false;setTimeout(()=>{location.href='/'},3500);return}if(j.state==='failed'){clearInterval(pollTimer);note('CONNECTION FAILED. Check the password and make sure this is a 2.4 GHz WiFi. Your setup hotspot is still active; edit the details and try again.','bad');$('connect').disabled=false}else if(j.state==='connecting'){note('Connecting… keep this page open.')}}catch(e){note('Waiting for Buddy… keep this page open.')}}
sc(false);
</script></body></html>)rawliteral";

#endif
