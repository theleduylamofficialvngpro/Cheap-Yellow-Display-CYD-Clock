#pragma once
// Remote-desktop + Wi-Fi setup web page (served by the CYD). Edit freely.
#include <Arduino.h>
const char PAGE_HTML[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>CYD Clock Remote</title>
<style>
:root{--bg:#0a0e1a;--card:#131a2b;--card2:#1c2640;--line:#26324d;--txt:#f1f5f9;--mut:#8493ad;--acc:#22d3ee;--ok:#4ade80;--bad:#f87171}
@media(prefers-color-scheme:light){:root{--bg:#e9eef6;--card:#fff;--card2:#eef2f8;--line:#d3dbe8;--txt:#0f172a;--mut:#64748b;--acc:#0891b2;--ok:#16a34a;--bad:#dc2626}}
*{box-sizing:border-box}
html,body{margin:0;background:var(--bg);color:var(--txt);font:15px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
.top{display:flex;align-items:center;gap:12px;padding:18px 20px;max-width:1120px;margin:0 auto}
.logo{width:36px;height:36px;border-radius:11px;background:linear-gradient(135deg,var(--acc),#8b5cf6);display:grid;place-items:center;font-weight:800;color:#06121a;font-size:15px}
h1{font-size:18px;margin:0;font-weight:700;letter-spacing:-.01em}
.sub{color:var(--mut);font-size:13px}
.pill{margin-left:auto;display:flex;align-items:center;gap:8px;background:var(--card);border:1px solid var(--line);padding:6px 13px;border-radius:99px;font-size:13px;color:var(--mut)}
.dot{width:9px;height:9px;border-radius:50%;background:var(--bad)}
.dot.on{background:var(--ok);box-shadow:0 0 0 4px rgba(74,222,128,.22)}
.wrap{max-width:1120px;margin:0 auto;padding:0 20px 44px;display:grid;grid-template-columns:minmax(0,1fr) 360px;gap:20px;align-items:start}
@media(max-width:900px){.wrap{grid-template-columns:1fr}}
.card{background:var(--card);border:1px solid var(--line);border-radius:18px;padding:16px;margin-bottom:16px}
.card:last-child{margin-bottom:0}
.card h2{font-size:12px;letter-spacing:.08em;text-transform:uppercase;color:var(--mut);margin:0 0 12px;font-weight:600}
.dev{padding:22px;background:linear-gradient(160deg,#222c4a,#0f1528);border-radius:28px;border:1px solid #2c3759;box-shadow:0 24px 60px rgba(0,0,0,.35)}
canvas{display:block;width:100%;aspect-ratio:4/3;background:#000;border-radius:10px;touch-action:none;cursor:pointer;box-shadow:0 0 0 3px #05070d}
.bar{display:flex;gap:8px;flex-wrap:wrap;margin-top:16px;align-items:center}
.hint{color:#8d99b5;font-size:12.5px;margin-left:auto}
button{font:inherit;font-size:14px;color:var(--txt);background:var(--card2);border:1px solid var(--line);padding:8px 14px;border-radius:10px;cursor:pointer;transition:border-color .15s,transform .05s}
button:hover{border-color:var(--acc)}
button:active{transform:translateY(1px)}
button.pri{background:var(--acc);color:#04141a;border-color:transparent;font-weight:600}
button:disabled{opacity:.5;cursor:default}
.dev button{color:#e6ecf8;background:#1a2340;border-color:#2c3759}
input{font:inherit;width:100%;color:var(--txt);background:var(--card2);border:1px solid var(--line);padding:10px 12px;border-radius:10px;outline:none}
input:focus{border-color:var(--acc)}
.row{display:flex;gap:8px;margin-top:10px}
.row>*{flex:1}
.row>button{flex:0 0 auto}
.kv{display:grid;grid-template-columns:auto 1fr;gap:6px 14px;font-size:14px}
.kv span:nth-child(odd){color:var(--mut)}
.kv span:nth-child(even){text-align:right;word-break:break-all}
.nets{max-height:236px;overflow:auto;margin:10px -6px 0}
.net{display:flex;align-items:center;gap:10px;padding:9px 10px;border-radius:10px;cursor:pointer}
.net:hover,.net.sel{background:var(--card2)}
.net b{font-weight:600;flex:1;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.bars{display:flex;gap:2px;align-items:flex-end;height:14px}
.bars i{width:3px;background:var(--line);border-radius:1px}
.bars i.on{background:var(--acc)}
.msg{margin-top:10px;font-size:13.5px;min-height:20px;color:var(--mut)}
.msg.ok{color:var(--ok)} .msg.bad{color:var(--bad)}
.banner{display:none;background:rgba(251,146,60,.12);border:1px solid rgba(251,146,60,.4);color:#fdba74;border-radius:12px;padding:10px 12px;font-size:13.5px;margin-bottom:16px}
.banner.show{display:block}
.lock{font-size:12px;color:var(--mut)}
</style>
</head>
<body>
<div class="top">
  <div class="logo">CY</div>
  <div><h1>CYD Clock</h1><div class="sub">Remote screen &amp; Wi-Fi setup</div></div>
  <div class="pill"><span class="dot" id="dot"></span><span id="live">connecting…</span></div>
</div>

<div class="wrap">
  <div>
    <div class="dev">
      <canvas id="scr"></canvas>
      <div class="bar">
        <button id="bSync">Refresh view</button>
        <button id="bShot">Screenshot</button>
        <button id="bFull">Fullscreen</button>
        <span class="hint">Click / drag = touch on the CYD</span>
      </div>
    </div>
  </div>

  <div>
    <div class="banner" id="apBanner">The CYD is not connected to Wi-Fi. Pick a network below, or use the keys on the CYD (Settings &rarr; Wi-Fi).</div>

    <div class="card">
      <h2>Wi-Fi</h2>
      <div class="kv">
        <span>Status</span><span id="stState">…</span>
        <span>Network</span><span id="stSsid">—</span>
        <span>Address</span><span id="stIp">—</span>
      </div>
      <div class="row"><button id="bScan" class="pri">Scan networks</button></div>
      <div class="nets" id="nets"></div>
      <div class="row"><input id="fSsid" placeholder="Network name (SSID)" autocomplete="off" autocapitalize="off" spellcheck="false"></div>
      <div class="row"><input id="fPass" type="password" placeholder="Password" autocomplete="off"><button id="bEye">Show</button></div>
      <div class="row"><button id="bConn" class="pri" style="width:100%">Connect</button></div>
      <div class="msg" id="wMsg"></div>
    </div>

    <div class="card">
      <h2>Hotspot</h2>
      <div class="kv">
        <span>Name</span><span id="apName">—</span>
        <span>Password</span><span id="apPass">—</span>
        <span>Address</span><span id="apIp">—</span>
      </div>
      <div class="row"><input id="fAp" placeholder="New hotspot password (8+ characters)" autocomplete="off"><button id="bAp">Save</button></div>
      <div class="msg" id="aMsg"></div>
    </div>

    <div class="card">
      <h2>Device</h2>
      <div class="kv">
        <span>Signal</span><span id="dRssi">—</span>
        <span>Free memory</span><span id="dHeap">—</span>
        <span>Uptime</span><span id="dUp">—</span>
      </div>
    </div>
  </div>
</div>

<script>
const $ = s => document.querySelector(s);
const cv = $('#scr'), ctx = cv.getContext('2d');
const SC = 2;
cv.width = 320 * SC; cv.height = 240 * SC;
ctx.scale(SC, SC);
let pal = {bg:'#0a0e1a',card:'#131a2b',card2:'#1c2640',ghost:'#1a2338',track:'#26324d',text:'#f1f5f9',muted:'#7c8aa5',ok:'#4ade80',bad:'#f87171',shadow:'#080b14',acc:'#22d3ee',accdim:'#22d3ee'};

/* ---------- replay of the CYD drawing commands ---------- */
const col = v => { v = parseInt(v, 16) || 0; const r = (v >> 11) & 31, g = (v >> 5) & 63, b = v & 31; return 'rgb(' + ((r * 255 / 31) | 0) + ',' + ((g * 255 / 63) | 0) + ',' + ((b * 255 / 31) | 0) + ')'; };
function rr(x, y, w, h, r) { r = Math.max(0, Math.min(r, w / 2, h / 2)); ctx.beginPath(); ctx.moveTo(x + r, y); ctx.arcTo(x + w, y, x + w, y + h, r); ctx.arcTo(x + w, y + h, x, y + h, r); ctx.arcTo(x, y + h, x, y, r); ctx.arcTo(x, y, x + w, y, r); ctx.closePath(); }
function circ(x, y, r, c) { ctx.fillStyle = c; ctx.beginPath(); ctx.arc(x, y, r, 0, 7); ctx.fill(); }
function wedge(x0, y0, x1, y1, r0, r1, c) {
  const dx = x1 - x0, dy = y1 - y0, L = Math.hypot(dx, dy) || 1, nx = -dy / L, ny = dx / L;
  ctx.fillStyle = c; ctx.beginPath();
  ctx.moveTo(x0 + nx * r0, y0 + ny * r0); ctx.lineTo(x1 + nx * r1, y1 + ny * r1);
  ctx.lineTo(x1 - nx * r1, y1 - ny * r1); ctx.lineTo(x0 - nx * r0, y0 - ny * r0); ctx.closePath(); ctx.fill();
  circ(x0, y0, r0, c); circ(x1, y1, r1, c);
}
const FONTS = {1: [19, ''], 2: [19, 'bold '], 3: [25, 'bold '], 4: [36, 'bold '], 5: [48, 'bold ']};
function text(a) {
  const f = +a[1], sz = +a[2], d = +a[3], c = col(a[4]), x = +a[5], y = +a[6], t = a.slice(7).join(' ');
  const fo = FONTS[f] || FONTS[1];
  ctx.font = fo[1] + (fo[0] * sz).toFixed(1) + 'px Arial, Helvetica, sans-serif';
  ctx.fillStyle = c;
  const h = d & 3, v = d >> 2;
  ctx.textAlign = h === 0 ? 'left' : h === 1 ? 'center' : 'right';
  ctx.textBaseline = v === 0 ? 'top' : v === 1 ? 'middle' : v === 2 ? 'bottom' : 'alphabetic';
  ctx.fillText(t, x, y);
}
const SEG = {'0':'abcdef','1':'bc','2':'abdeg','3':'abcdg','4':'bcfg','5':'acdfg','6':'acdefg','7':'abc','8':'abcdefg','9':'abcdfg','-':'g'};
function seg(ch, x, y, w, h, c) {
  ctx.fillStyle = c;
  if (ch === ':') { for (const yy of [0.33, 0.67]) circ(x + w / 2, y + h * yy, Math.max(2, h * 0.07), c); return; }
  if (ch === '.') { circ(x + w / 2, y + h * 0.92, Math.max(2, h * 0.06), c); return; }
  const s = SEG[ch]; if (!s) return;
  const m = w * 0.12, t = Math.max(2, h * 0.1), L = x + m, R = x + w - m, T = y + h * 0.03, B = y + h * 0.97, M = (T + B) / 2;
  const hb = yy => { rr(L + t * 0.5, yy - t / 2, R - L - t, t, t / 2); ctx.fill(); };
  const vb = (xx, y1, y2) => { rr(xx - t / 2, y1 + t * 0.55, t, y2 - y1 - t * 1.1, t / 2); ctx.fill(); };
  if (s.includes('a')) hb(T + t / 2); if (s.includes('g')) hb(M); if (s.includes('d')) hb(B - t / 2);
  if (s.includes('f')) vb(L + t / 2, T, M); if (s.includes('b')) vb(R - t / 2, T, M);
  if (s.includes('e')) vb(L + t / 2, M, B); if (s.includes('c')) vb(R - t / 2, M, B);
}
function seg7(a) {
  const c = col(a[2]), x = +a[3], y = +a[4], h = +a[5], ws = a[6].split(',').filter(Boolean).map(Number), t = a.slice(7).join(' ');
  let cx = x;
  for (let i = 0; i < t.length; i++) { const w = ws[i] || h * 0.6; seg(t[i], cx, y, w, h, c); cx += w; }
}
function dial(hd, md, sd, showSec) {
  const C = 86, P = pal;
  const pt = (r, deg) => { const a = deg * Math.PI / 180; return [C + r * Math.sin(a), C - r * Math.cos(a)]; };
  ctx.save(); ctx.translate(8, 49);
  ctx.fillStyle = P.bg; ctx.fillRect(0, 0, 172, 172);
  circ(C + .5, C + .5, 85.5, P.accdim); circ(C + .5, C + .5, 83.5, P.card);
  for (let i = 0; i < 60; i++) {
    const maj = i % 5 === 0, p1 = pt(maj ? 68 : 74, i * 6), p2 = pt(79, i * 6), w = maj ? 1.8 : 0.7;
    wedge(p1[0], p1[1], p2[0], p2[1], w, w, maj ? P.acc : P.muted);
  }
  ctx.font = 'bold 19px Arial, Helvetica, sans-serif'; ctx.fillStyle = P.text; ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
  for (let n = 1; n <= 12; n++) { const p = pt(54, n * 30); ctx.fillText(String(n), p[0], p[1]); }
  for (let pass = 0; pass < 2; pass++) {
    const o = pass === 0 ? 2 : 0, ch = pass === 0 ? P.shadow : P.text, cs = pass === 0 ? P.shadow : P.acc;
    const hand = (deg, r1, r2, w1, w2, c) => {
      const a = (deg * Math.PI) / 180, s = Math.sin(a), k = -Math.cos(a);
      wedge(C + o + s * r1, C + o + k * r1, C + o + s * r2, C + o + k * r2, w1, w2, c);
    };
    hand(hd, -8, 38, 3.4, 2.0, ch); hand(md, -10, 58, 2.8, 1.4, ch);
    if (showSec) hand(sd, -16, 70, 1.4, 0.8, cs);
  }
  circ(C + .5, C + .5, 5.5, P.acc); circ(C + .5, C + .5, 2.5, P.card);
  ctx.restore();
}
function apply(line) {
  const a = line.split(' ');
  switch (a[0]) {
    case 'P': pal = {bg:col(a[1]),card:col(a[2]),card2:col(a[3]),ghost:col(a[4]),track:col(a[5]),text:col(a[6]),muted:col(a[7]),ok:col(a[8]),bad:col(a[9]),shadow:col(a[10]),acc:col(a[11]),accdim:col(a[12])}; break;
    case 'C': ctx.fillStyle = col(a[1]); ctx.fillRect(0, 0, 320, 240); break;
    case 'R': ctx.fillStyle = col(a[5]); ctx.fillRect(+a[1], +a[2], +a[3], +a[4]); break;
    case 'Q': ctx.fillStyle = col(a[6]); rr(+a[1], +a[2], +a[3], +a[4], +a[5]); ctx.fill(); break;
    case 'O': ctx.strokeStyle = col(a[6]); ctx.lineWidth = 1; rr(+a[1] + .5, +a[2] + .5, +a[3] - 1, +a[4] - 1, +a[5]); ctx.stroke(); break;
    case 'E': circ(+a[1] + .5, +a[2] + .5, +a[3] + .5, col(a[4])); break;
    case 'K': ctx.strokeStyle = col(a[4]); ctx.lineWidth = 1; ctx.beginPath(); ctx.arc(+a[1] + .5, +a[2] + .5, +a[3], 0, 7); ctx.stroke(); break;
    case 'T': ctx.fillStyle = col(a[7]); ctx.beginPath(); ctx.moveTo(+a[1], +a[2]); ctx.lineTo(+a[3], +a[4]); ctx.lineTo(+a[5], +a[6]); ctx.closePath(); ctx.fill(); break;
    case 'H': ctx.fillStyle = col(a[4]); ctx.fillRect(+a[1], +a[2], +a[3], 1); break;
    case 'V': ctx.fillStyle = col(a[4]); ctx.fillRect(+a[1], +a[2], 1, +a[3]); break;
    case 'W': wedge(+a[1] + .5, +a[2] + .5, +a[3] + .5, +a[4] + .5, +a[5], +a[6], col(a[7])); break;
    case 'S': text(a); break;
    case '7': seg7(a); break;
    case 'D': dial(+a[1], +a[2], +a[3], +a[4] === 1); break;
  }
}

/* ---------- live link ---------- */
let off = 0, errs = 0, busy = false, fr = 0, frT = Date.now(), fps = 0, linked = false;
function setLive(on) {
  linked = on;
  $('#dot').classList.toggle('on', on);
  $('#live').textContent = on ? 'live · ' + fps + ' updates/s' : 'reconnecting…';
}
async function sync() {
  const j = await (await fetch('/sync', {cache: 'no-store'})).json();
  off = j.o; ctx.fillStyle = '#000'; ctx.fillRect(0, 0, 320, 240);
}
async function poll() {
  let got = false;
  try {
    const t = await (await fetch('/ops?o=' + off, {cache: 'no-store'})).text();
    if (t === 'X') await sync();
    else if (t[0] === '#') {
      const nl = t.indexOf('\n'); off = +t.slice(1, nl);
      const body = t.slice(nl + 1);
      if (body) { got = true; fr++; for (const l of body.split('\n')) if (l) apply(l); }
    } else throw new Error('bad');
    errs = 0;
    if (!linked) setLive(true);
  } catch (e) {
    if (++errs > 2 && linked) setLive(false);
    if (errs > 2) { try { await sync(); } catch (_) {} }
  }
  const now = Date.now();
  if (now - frT > 1500) { fps = Math.round(fr * 1000 / (now - frT)); fr = 0; frT = now; if (linked) $('#live').textContent = 'live · ' + fps + ' updates/s'; }
  setTimeout(poll, got ? 60 : 180);
}
sync().then(poll).catch(() => setTimeout(() => sync().then(poll).catch(() => 0), 1500));

/* ---------- touch ---------- */
let down = false, tx = 0, ty = 0, sending = false;
function pt(e) { const r = cv.getBoundingClientRect(); return [Math.max(0, Math.min(319, Math.round((e.clientX - r.left) * 320 / r.width))), Math.max(0, Math.min(239, Math.round((e.clientY - r.top) * 240 / r.height)))]; }
async function sendT(s) { if (sending && s) return; sending = true; try { await fetch('/t?x=' + tx + '&y=' + ty + '&s=' + s, {cache: 'no-store'}); } catch (e) {} sending = false; }
function keep() { if (down) { sendT(1); setTimeout(keep, 160); } }
cv.addEventListener('pointerdown', e => { e.preventDefault(); cv.setPointerCapture(e.pointerId); down = true; [tx, ty] = pt(e); sendT(1); setTimeout(keep, 160); });
cv.addEventListener('pointermove', e => { if (down) { [tx, ty] = pt(e); sendT(1); } });
['pointerup', 'pointercancel'].forEach(n => cv.addEventListener(n, e => { if (!down) return; down = false; [tx, ty] = pt(e); sending = false; sendT(0); }));

$('#bSync').onclick = () => sync();
$('#bShot').onclick = () => cv.toBlob(b => { const a = document.createElement('a'); a.href = URL.createObjectURL(b); a.download = 'cyd-screen.png'; a.click(); });
$('#bFull').onclick = () => { const d = document.querySelector('.dev'); (d.requestFullscreen || d.webkitRequestFullscreen).call(d); };

/* ---------- Wi-Fi + device ---------- */
const bars = r => { const n = r > -55 ? 4 : r > -65 ? 3 : r > -75 ? 2 : 1; let h = ''; for (let i = 0; i < 4; i++) h += '<i class="' + (i < n ? 'on' : '') + '" style="height:' + (4 + i * 3) + 'px"></i>'; return '<span class="bars">' + h + '</span>'; };
const esc = s => s.replace(/[&<>"]/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
let wBusy = false;
function wmsg(t, k) { const m = $('#wMsg'); m.textContent = t; m.className = 'msg ' + (k || ''); }
async function status() {
  try {
    const j = await (await fetch('/status', {cache: 'no-store'})).json();
    $('#stState').textContent = j.st === 1 ? 'Connecting…' : j.sta ? 'Connected' : 'Not connected';
    $('#stSsid').textContent = j.sta ? j.ssid : '—';
    $('#stIp').textContent = j.sta ? j.ip : '—';
    $('#apName').textContent = j.ap ? j.apSsid : 'off';
    $('#apPass').textContent = j.apPass || (j.ap ? '(shown only on the hotspot)' : '—');
    $('#apIp').textContent = j.ap ? j.apIp : '—';
    $('#dRssi').textContent = j.sta ? j.rssi + ' dBm' : '—';
    $('#dHeap').textContent = Math.round(j.heap / 1024) + ' KB';
    const u = j.up, h = Math.floor(u / 3600), m = Math.floor(u % 3600 / 60);
    $('#dUp').textContent = h + 'h ' + m + 'm';
    $('#apBanner').classList.toggle('show', !j.sta);
    if (wBusy) {
      if (j.st === 2) { wBusy = false; wmsg('Connected to ' + j.ssid + '. CYD address: ' + j.ip + (j.via ? ' — reconnect your computer to your normal Wi-Fi and open http://' + j.ip : ''), 'ok'); $('#bConn').disabled = false; }
      else if (j.st === 3) { wBusy = false; wmsg('Could not connect. Check the password and try again.', 'bad'); $('#bConn').disabled = false; }
    }
  } catch (e) {}
}
setInterval(status, 2000); status();
async function scan() {
  $('#bScan').disabled = true; $('#nets').innerHTML = '<div class="msg">Scanning…</div>';
  for (let i = 0; i < 20; i++) {
    try {
      const j = await (await fetch('/scan', {cache: 'no-store'})).json();
      if (!j.s) {
        $('#nets').innerHTML = j.n.length ? '' : '<div class="msg">No networks found.</div>';
        for (const n of j.n) {
          const d = document.createElement('div'); d.className = 'net';
          d.innerHTML = '<b>' + esc(n.n) + '</b>' + (n.e ? '<span class="lock">🔒</span>' : '') + bars(n.r);
          d.onclick = () => { $('#fSsid').value = n.n; $('#fPass').focus(); document.querySelectorAll('.net').forEach(x => x.classList.remove('sel')); d.classList.add('sel'); };
          $('#nets').appendChild(d);
        }
        break;
      }
    } catch (e) {}
    await new Promise(r => setTimeout(r, 900));
  }
  $('#bScan').disabled = false;
}
$('#bScan').onclick = scan;
$('#bEye').onclick = () => { const p = $('#fPass'); p.type = p.type === 'password' ? 'text' : 'password'; $('#bEye').textContent = p.type === 'password' ? 'Show' : 'Hide'; };
$('#bConn').onclick = async () => {
  const s = $('#fSsid').value.trim(); if (!s) { wmsg('Enter or pick a network first.', 'bad'); return; }
  wBusy = true; $('#bConn').disabled = true; wmsg('Connecting to ' + s + '…');
  try { await fetch('/connect?ssid=' + encodeURIComponent(s) + '&pass=' + encodeURIComponent($('#fPass').value), {cache: 'no-store'}); }
  catch (e) { wmsg('Lost the link while connecting. If the CYD joined the network it now has a new address — check its screen.', ''); }
};
$('#bAp').onclick = async () => {
  const p = $('#fAp').value; const m = $('#aMsg');
  if (p.length < 8 || p.length > 63) { m.textContent = 'Use 8 to 63 characters.'; m.className = 'msg bad'; return; }
  try { await fetch('/appass?p=' + encodeURIComponent(p), {cache: 'no-store'}); m.textContent = 'Saved. If you are on the hotspot, reconnect with the new password.'; m.className = 'msg ok'; $('#fAp').value = ''; }
  catch (e) { m.textContent = 'Could not save.'; m.className = 'msg bad'; }
};
</script>
</body>
</html>
)rawliteral";#pragma once
// Remote-desktop + Wi-Fi setup web page (served by the CYD). Edit freely.
#include <Arduino.h>
const char PAGE_HTML[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>CYD Clock Remote</title>
<style>
:root{--bg:#0a0e1a;--card:#131a2b;--card2:#1c2640;--line:#26324d;--txt:#f1f5f9;--mut:#8493ad;--acc:#22d3ee;--ok:#4ade80;--bad:#f87171}
@media(prefers-color-scheme:light){:root{--bg:#e9eef6;--card:#fff;--card2:#eef2f8;--line:#d3dbe8;--txt:#0f172a;--mut:#64748b;--acc:#0891b2;--ok:#16a34a;--bad:#dc2626}}
*{box-sizing:border-box}
html,body{margin:0;background:var(--bg);color:var(--txt);font:15px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
.top{display:flex;align-items:center;gap:12px;padding:18px 20px;max-width:1120px;margin:0 auto}
.logo{width:36px;height:36px;border-radius:11px;background:linear-gradient(135deg,var(--acc),#8b5cf6);display:grid;place-items:center;font-weight:800;color:#06121a;font-size:15px}
h1{font-size:18px;margin:0;font-weight:700;letter-spacing:-.01em}
.sub{color:var(--mut);font-size:13px}
.pill{margin-left:auto;display:flex;align-items:center;gap:8px;background:var(--card);border:1px solid var(--line);padding:6px 13px;border-radius:99px;font-size:13px;color:var(--mut)}
.dot{width:9px;height:9px;border-radius:50%;background:var(--bad)}
.dot.on{background:var(--ok);box-shadow:0 0 0 4px rgba(74,222,128,.22)}
.wrap{max-width:1120px;margin:0 auto;padding:0 20px 44px;display:grid;grid-template-columns:minmax(0,1fr) 360px;gap:20px;align-items:start}
@media(max-width:900px){.wrap{grid-template-columns:1fr}}
.card{background:var(--card);border:1px solid var(--line);border-radius:18px;padding:16px;margin-bottom:16px}
.card:last-child{margin-bottom:0}
.card h2{font-size:12px;letter-spacing:.08em;text-transform:uppercase;color:var(--mut);margin:0 0 12px;font-weight:600}
.dev{padding:22px;background:linear-gradient(160deg,#222c4a,#0f1528);border-radius:28px;border:1px solid #2c3759;box-shadow:0 24px 60px rgba(0,0,0,.35)}
canvas{display:block;width:100%;aspect-ratio:4/3;background:#000;border-radius:10px;touch-action:none;cursor:pointer;box-shadow:0 0 0 3px #05070d}
.bar{display:flex;gap:8px;flex-wrap:wrap;margin-top:16px;align-items:center}
.hint{color:#8d99b5;font-size:12.5px;margin-left:auto}
button{font:inherit;font-size:14px;color:var(--txt);background:var(--card2);border:1px solid var(--line);padding:8px 14px;border-radius:10px;cursor:pointer;transition:border-color .15s,transform .05s}
button:hover{border-color:var(--acc)}
button:active{transform:translateY(1px)}
button.pri{background:var(--acc);color:#04141a;border-color:transparent;font-weight:600}
button:disabled{opacity:.5;cursor:default}
.dev button{color:#e6ecf8;background:#1a2340;border-color:#2c3759}
input{font:inherit;width:100%;color:var(--txt);background:var(--card2);border:1px solid var(--line);padding:10px 12px;border-radius:10px;outline:none}
input:focus{border-color:var(--acc)}
.row{display:flex;gap:8px;margin-top:10px}
.row>*{flex:1}
.row>button{flex:0 0 auto}
.kv{display:grid;grid-template-columns:auto 1fr;gap:6px 14px;font-size:14px}
.kv span:nth-child(odd){color:var(--mut)}
.kv span:nth-child(even){text-align:right;word-break:break-all}
.nets{max-height:236px;overflow:auto;margin:10px -6px 0}
.net{display:flex;align-items:center;gap:10px;padding:9px 10px;border-radius:10px;cursor:pointer}
.net:hover,.net.sel{background:var(--card2)}
.net b{font-weight:600;flex:1;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.bars{display:flex;gap:2px;align-items:flex-end;height:14px}
.bars i{width:3px;background:var(--line);border-radius:1px}
.bars i.on{background:var(--acc)}
.msg{margin-top:10px;font-size:13.5px;min-height:20px;color:var(--mut)}
.msg.ok{color:var(--ok)} .msg.bad{color:var(--bad)}
.banner{display:none;background:rgba(251,146,60,.12);border:1px solid rgba(251,146,60,.4);color:#fdba74;border-radius:12px;padding:10px 12px;font-size:13.5px;margin-bottom:16px}
.banner.show{display:block}
.lock{font-size:12px;color:var(--mut)}
</style>
</head>
<body>
<div class="top">
  <div class="logo">CY</div>
  <div><h1>CYD Clock</h1><div class="sub">Remote screen &amp; Wi-Fi setup</div></div>
  <div class="pill"><span class="dot" id="dot"></span><span id="live">connecting…</span></div>
</div>

<div class="wrap">
  <div>
    <div class="dev">
      <canvas id="scr"></canvas>
      <div class="bar">
        <button id="bSync">Refresh view</button>
        <button id="bShot">Screenshot</button>
        <button id="bFull">Fullscreen</button>
        <span class="hint">Click / drag = touch on the CYD</span>
      </div>
    </div>
  </div>

  <div>
    <div class="banner" id="apBanner">The CYD is not connected to Wi-Fi. Pick a network below, or use the keys on the CYD (Settings &rarr; Wi-Fi).</div>

    <div class="card">
      <h2>Wi-Fi</h2>
      <div class="kv">
        <span>Status</span><span id="stState">…</span>
        <span>Network</span><span id="stSsid">—</span>
        <span>Address</span><span id="stIp">—</span>
      </div>
      <div class="row"><button id="bScan" class="pri">Scan networks</button></div>
      <div class="nets" id="nets"></div>
      <div class="row"><input id="fSsid" placeholder="Network name (SSID)" autocomplete="off" autocapitalize="off" spellcheck="false"></div>
      <div class="row"><input id="fPass" type="password" placeholder="Password" autocomplete="off"><button id="bEye">Show</button></div>
      <div class="row"><button id="bConn" class="pri" style="width:100%">Connect</button></div>
      <div class="msg" id="wMsg"></div>
    </div>

    <div class="card">
      <h2>Hotspot</h2>
      <div class="kv">
        <span>Name</span><span id="apName">—</span>
        <span>Password</span><span id="apPass">—</span>
        <span>Address</span><span id="apIp">—</span>
      </div>
      <div class="row"><input id="fAp" placeholder="New hotspot password (8+ characters)" autocomplete="off"><button id="bAp">Save</button></div>
      <div class="msg" id="aMsg"></div>
    </div>

    <div class="card">
      <h2>Device</h2>
      <div class="kv">
        <span>Signal</span><span id="dRssi">—</span>
        <span>Free memory</span><span id="dHeap">—</span>
        <span>Uptime</span><span id="dUp">—</span>
      </div>
    </div>
  </div>
</div>

<script>
const $ = s => document.querySelector(s);
const cv = $('#scr'), ctx = cv.getContext('2d');
const SC = 2;
cv.width = 320 * SC; cv.height = 240 * SC;
ctx.scale(SC, SC);
let pal = {bg:'#0a0e1a',card:'#131a2b',card2:'#1c2640',ghost:'#1a2338',track:'#26324d',text:'#f1f5f9',muted:'#7c8aa5',ok:'#4ade80',bad:'#f87171',shadow:'#080b14',acc:'#22d3ee',accdim:'#22d3ee'};

/* ---------- replay of the CYD drawing commands ---------- */
const col = v => { v = parseInt(v, 16) || 0; const r = (v >> 11) & 31, g = (v >> 5) & 63, b = v & 31; return 'rgb(' + ((r * 255 / 31) | 0) + ',' + ((g * 255 / 63) | 0) + ',' + ((b * 255 / 31) | 0) + ')'; };
function rr(x, y, w, h, r) { r = Math.max(0, Math.min(r, w / 2, h / 2)); ctx.beginPath(); ctx.moveTo(x + r, y); ctx.arcTo(x + w, y, x + w, y + h, r); ctx.arcTo(x + w, y + h, x, y + h, r); ctx.arcTo(x, y + h, x, y, r); ctx.arcTo(x, y, x + w, y, r); ctx.closePath(); }
function circ(x, y, r, c) { ctx.fillStyle = c; ctx.beginPath(); ctx.arc(x, y, r, 0, 7); ctx.fill(); }
function wedge(x0, y0, x1, y1, r0, r1, c) {
  const dx = x1 - x0, dy = y1 - y0, L = Math.hypot(dx, dy) || 1, nx = -dy / L, ny = dx / L;
  ctx.fillStyle = c; ctx.beginPath();
  ctx.moveTo(x0 + nx * r0, y0 + ny * r0); ctx.lineTo(x1 + nx * r1, y1 + ny * r1);
  ctx.lineTo(x1 - nx * r1, y1 - ny * r1); ctx.lineTo(x0 - nx * r0, y0 - ny * r0); ctx.closePath(); ctx.fill();
  circ(x0, y0, r0, c); circ(x1, y1, r1, c);
}
const FONTS = {1: [19, ''], 2: [19, 'bold '], 3: [25, 'bold '], 4: [36, 'bold '], 5: [48, 'bold ']};
function text(a) {
  const f = +a[1], sz = +a[2], d = +a[3], c = col(a[4]), x = +a[5], y = +a[6], t = a.slice(7).join(' ');
  const fo = FONTS[f] || FONTS[1];
  ctx.font = fo[1] + (fo[0] * sz).toFixed(1) + 'px Arial, Helvetica, sans-serif';
  ctx.fillStyle = c;
  const h = d & 3, v = d >> 2;
  ctx.textAlign = h === 0 ? 'left' : h === 1 ? 'center' : 'right';
  ctx.textBaseline = v === 0 ? 'top' : v === 1 ? 'middle' : v === 2 ? 'bottom' : 'alphabetic';
  ctx.fillText(t, x, y);
}
const SEG = {'0':'abcdef','1':'bc','2':'abdeg','3':'abcdg','4':'bcfg','5':'acdfg','6':'acdefg','7':'abc','8':'abcdefg','9':'abcdfg','-':'g'};
function seg(ch, x, y, w, h, c) {
  ctx.fillStyle = c;
  if (ch === ':') { for (const yy of [0.33, 0.67]) circ(x + w / 2, y + h * yy, Math.max(2, h * 0.07), c); return; }
  if (ch === '.') { circ(x + w / 2, y + h * 0.92, Math.max(2, h * 0.06), c); return; }
  const s = SEG[ch]; if (!s) return;
  const m = w * 0.12, t = Math.max(2, h * 0.1), L = x + m, R = x + w - m, T = y + h * 0.03, B = y + h * 0.97, M = (T + B) / 2;
  const hb = yy => { rr(L + t * 0.5, yy - t / 2, R - L - t, t, t / 2); ctx.fill(); };
  const vb = (xx, y1, y2) => { rr(xx - t / 2, y1 + t * 0.55, t, y2 - y1 - t * 1.1, t / 2); ctx.fill(); };
  if (s.includes('a')) hb(T + t / 2); if (s.includes('g')) hb(M); if (s.includes('d')) hb(B - t / 2);
  if (s.includes('f')) vb(L + t / 2, T, M); if (s.includes('b')) vb(R - t / 2, T, M);
  if (s.includes('e')) vb(L + t / 2, M, B); if (s.includes('c')) vb(R - t / 2, M, B);
}
function seg7(a) {
  const c = col(a[2]), x = +a[3], y = +a[4], h = +a[5], ws = a[6].split(',').filter(Boolean).map(Number), t = a.slice(7).join(' ');
  let cx = x;
  for (let i = 0; i < t.length; i++) { const w = ws[i] || h * 0.6; seg(t[i], cx, y, w, h, c); cx += w; }
}
function dial(hd, md, sd, showSec) {
  const C = 86, P = pal;
  const pt = (r, deg) => { const a = deg * Math.PI / 180; return [C + r * Math.sin(a), C - r * Math.cos(a)]; };
  ctx.save(); ctx.translate(8, 49);
  ctx.fillStyle = P.bg; ctx.fillRect(0, 0, 172, 172);
  circ(C + .5, C + .5, 85.5, P.accdim); circ(C + .5, C + .5, 83.5, P.card);
  for (let i = 0; i < 60; i++) {
    const maj = i % 5 === 0, p1 = pt(maj ? 68 : 74, i * 6), p2 = pt(79, i * 6), w = maj ? 1.8 : 0.7;
    wedge(p1[0], p1[1], p2[0], p2[1], w, w, maj ? P.acc : P.muted);
  }
  ctx.font = 'bold 19px Arial, Helvetica, sans-serif'; ctx.fillStyle = P.text; ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
  for (let n = 1; n <= 12; n++) { const p = pt(54, n * 30); ctx.fillText(String(n), p[0], p[1]); }
  for (let pass = 0; pass < 2; pass++) {
    const o = pass === 0 ? 2 : 0, ch = pass === 0 ? P.shadow : P.text, cs = pass === 0 ? P.shadow : P.acc;
    const hand = (deg, r1, r2, w1, w2, c) => {
      const a = (deg * Math.PI) / 180, s = Math.sin(a), k = -Math.cos(a);
      wedge(C + o + s * r1, C + o + k * r1, C + o + s * r2, C + o + k * r2, w1, w2, c);
    };
    hand(hd, -8, 38, 3.4, 2.0, ch); hand(md, -10, 58, 2.8, 1.4, ch);
    if (showSec) hand(sd, -16, 70, 1.4, 0.8, cs);
  }
  circ(C + .5, C + .5, 5.5, P.acc); circ(C + .5, C + .5, 2.5, P.card);
  ctx.restore();
}
function apply(line) {
  const a = line.split(' ');
  switch (a[0]) {
    case 'P': pal = {bg:col(a[1]),card:col(a[2]),card2:col(a[3]),ghost:col(a[4]),track:col(a[5]),text:col(a[6]),muted:col(a[7]),ok:col(a[8]),bad:col(a[9]),shadow:col(a[10]),acc:col(a[11]),accdim:col(a[12])}; break;
    case 'C': ctx.fillStyle = col(a[1]); ctx.fillRect(0, 0, 320, 240); break;
    case 'R': ctx.fillStyle = col(a[5]); ctx.fillRect(+a[1], +a[2], +a[3], +a[4]); break;
    case 'Q': ctx.fillStyle = col(a[6]); rr(+a[1], +a[2], +a[3], +a[4], +a[5]); ctx.fill(); break;
    case 'O': ctx.strokeStyle = col(a[6]); ctx.lineWidth = 1; rr(+a[1] + .5, +a[2] + .5, +a[3] - 1, +a[4] - 1, +a[5]); ctx.stroke(); break;
    case 'E': circ(+a[1] + .5, +a[2] + .5, +a[3] + .5, col(a[4])); break;
    case 'K': ctx.strokeStyle = col(a[4]); ctx.lineWidth = 1; ctx.beginPath(); ctx.arc(+a[1] + .5, +a[2] + .5, +a[3], 0, 7); ctx.stroke(); break;
    case 'T': ctx.fillStyle = col(a[7]); ctx.beginPath(); ctx.moveTo(+a[1], +a[2]); ctx.lineTo(+a[3], +a[4]); ctx.lineTo(+a[5], +a[6]); ctx.closePath(); ctx.fill(); break;
    case 'H': ctx.fillStyle = col(a[4]); ctx.fillRect(+a[1], +a[2], +a[3], 1); break;
    case 'V': ctx.fillStyle = col(a[4]); ctx.fillRect(+a[1], +a[2], 1, +a[3]); break;
    case 'W': wedge(+a[1] + .5, +a[2] + .5, +a[3] + .5, +a[4] + .5, +a[5], +a[6], col(a[7])); break;
    case 'S': text(a); break;
    case '7': seg7(a); break;
    case 'D': dial(+a[1], +a[2], +a[3], +a[4] === 1); break;
  }
}

/* ---------- live link ---------- */
let off = 0, errs = 0, busy = false, fr = 0, frT = Date.now(), fps = 0, linked = false;
function setLive(on) {
  linked = on;
  $('#dot').classList.toggle('on', on);
  $('#live').textContent = on ? 'live · ' + fps + ' updates/s' : 'reconnecting…';
}
async function sync() {
  const j = await (await fetch('/sync', {cache: 'no-store'})).json();
  off = j.o; ctx.fillStyle = '#000'; ctx.fillRect(0, 0, 320, 240);
}
async function poll() {
  let got = false;
  try {
    const t = await (await fetch('/ops?o=' + off, {cache: 'no-store'})).text();
    if (t === 'X') await sync();
    else if (t[0] === '#') {
      const nl = t.indexOf('\n'); off = +t.slice(1, nl);
      const body = t.slice(nl + 1);
      if (body) { got = true; fr++; for (const l of body.split('\n')) if (l) apply(l); }
    } else throw new Error('bad');
    errs = 0;
    if (!linked) setLive(true);
  } catch (e) {
    if (++errs > 2 && linked) setLive(false);
    if (errs > 2) { try { await sync(); } catch (_) {} }
  }
  const now = Date.now();
  if (now - frT > 1500) { fps = Math.round(fr * 1000 / (now - frT)); fr = 0; frT = now; if (linked) $('#live').textContent = 'live · ' + fps + ' updates/s'; }
  setTimeout(poll, got ? 60 : 180);
}
sync().then(poll).catch(() => setTimeout(() => sync().then(poll).catch(() => 0), 1500));

/* ---------- touch ---------- */
let down = false, tx = 0, ty = 0, sending = false;
function pt(e) { const r = cv.getBoundingClientRect(); return [Math.max(0, Math.min(319, Math.round((e.clientX - r.left) * 320 / r.width))), Math.max(0, Math.min(239, Math.round((e.clientY - r.top) * 240 / r.height)))]; }
async function sendT(s) { if (sending && s) return; sending = true; try { await fetch('/t?x=' + tx + '&y=' + ty + '&s=' + s, {cache: 'no-store'}); } catch (e) {} sending = false; }
function keep() { if (down) { sendT(1); setTimeout(keep, 160); } }
cv.addEventListener('pointerdown', e => { e.preventDefault(); cv.setPointerCapture(e.pointerId); down = true; [tx, ty] = pt(e); sendT(1); setTimeout(keep, 160); });
cv.addEventListener('pointermove', e => { if (down) { [tx, ty] = pt(e); sendT(1); } });
['pointerup', 'pointercancel'].forEach(n => cv.addEventListener(n, e => { if (!down) return; down = false; [tx, ty] = pt(e); sending = false; sendT(0); }));

$('#bSync').onclick = () => sync();
$('#bShot').onclick = () => cv.toBlob(b => { const a = document.createElement('a'); a.href = URL.createObjectURL(b); a.download = 'cyd-screen.png'; a.click(); });
$('#bFull').onclick = () => { const d = document.querySelector('.dev'); (d.requestFullscreen || d.webkitRequestFullscreen).call(d); };

/* ---------- Wi-Fi + device ---------- */
const bars = r => { const n = r > -55 ? 4 : r > -65 ? 3 : r > -75 ? 2 : 1; let h = ''; for (let i = 0; i < 4; i++) h += '<i class="' + (i < n ? 'on' : '') + '" style="height:' + (4 + i * 3) + 'px"></i>'; return '<span class="bars">' + h + '</span>'; };
const esc = s => s.replace(/[&<>"]/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
let wBusy = false;
function wmsg(t, k) { const m = $('#wMsg'); m.textContent = t; m.className = 'msg ' + (k || ''); }
async function status() {
  try {
    const j = await (await fetch('/status', {cache: 'no-store'})).json();
    $('#stState').textContent = j.st === 1 ? 'Connecting…' : j.sta ? 'Connected' : 'Not connected';
    $('#stSsid').textContent = j.sta ? j.ssid : '—';
    $('#stIp').textContent = j.sta ? j.ip : '—';
    $('#apName').textContent = j.ap ? j.apSsid : 'off';
    $('#apPass').textContent = j.apPass || (j.ap ? '(shown only on the hotspot)' : '—');
    $('#apIp').textContent = j.ap ? j.apIp : '—';
    $('#dRssi').textContent = j.sta ? j.rssi + ' dBm' : '—';
    $('#dHeap').textContent = Math.round(j.heap / 1024) + ' KB';
    const u = j.up, h = Math.floor(u / 3600), m = Math.floor(u % 3600 / 60);
    $('#dUp').textContent = h + 'h ' + m + 'm';
    $('#apBanner').classList.toggle('show', !j.sta);
    if (wBusy) {
      if (j.st === 2) { wBusy = false; wmsg('Connected to ' + j.ssid + '. CYD address: ' + j.ip + (j.via ? ' — reconnect your computer to your normal Wi-Fi and open http://' + j.ip : ''), 'ok'); $('#bConn').disabled = false; }
      else if (j.st === 3) { wBusy = false; wmsg('Could not connect. Check the password and try again.', 'bad'); $('#bConn').disabled = false; }
    }
  } catch (e) {}
}
setInterval(status, 2000); status();
async function scan() {
  $('#bScan').disabled = true; $('#nets').innerHTML = '<div class="msg">Scanning…</div>';
  for (let i = 0; i < 20; i++) {
    try {
      const j = await (await fetch('/scan', {cache: 'no-store'})).json();
      if (!j.s) {
        $('#nets').innerHTML = j.n.length ? '' : '<div class="msg">No networks found.</div>';
        for (const n of j.n) {
          const d = document.createElement('div'); d.className = 'net';
          d.innerHTML = '<b>' + esc(n.n) + '</b>' + (n.e ? '<span class="lock">🔒</span>' : '') + bars(n.r);
          d.onclick = () => { $('#fSsid').value = n.n; $('#fPass').focus(); document.querySelectorAll('.net').forEach(x => x.classList.remove('sel')); d.classList.add('sel'); };
          $('#nets').appendChild(d);
        }
        break;
      }
    } catch (e) {}
    await new Promise(r => setTimeout(r, 900));
  }
  $('#bScan').disabled = false;
}
$('#bScan').onclick = scan;
$('#bEye').onclick = () => { const p = $('#fPass'); p.type = p.type === 'password' ? 'text' : 'password'; $('#bEye').textContent = p.type === 'password' ? 'Show' : 'Hide'; };
$('#bConn').onclick = async () => {
  const s = $('#fSsid').value.trim(); if (!s) { wmsg('Enter or pick a network first.', 'bad'); return; }
  wBusy = true; $('#bConn').disabled = true; wmsg('Connecting to ' + s + '…');
  try { await fetch('/connect?ssid=' + encodeURIComponent(s) + '&pass=' + encodeURIComponent($('#fPass').value), {cache: 'no-store'}); }
  catch (e) { wmsg('Lost the link while connecting. If the CYD joined the network it now has a new address — check its screen.', ''); }
};
$('#bAp').onclick = async () => {
  const p = $('#fAp').value; const m = $('#aMsg');
  if (p.length < 8 || p.length > 63) { m.textContent = 'Use 8 to 63 characters.'; m.className = 'msg bad'; return; }
  try { await fetch('/appass?p=' + encodeURIComponent(p), {cache: 'no-store'}); m.textContent = 'Saved. If you are on the hotspot, reconnect with the new password.'; m.className = 'msg ok'; $('#fAp').value = ''; }
  catch (e) { m.textContent = 'Could not save.'; m.className = 'msg bad'; }
};
</script>
</body>
</html>
)rawliteral";