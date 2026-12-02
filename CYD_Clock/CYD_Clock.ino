/*
  CYD Clock  -  ESP32-2432S028 (Cheap Yellow Display), landscape 320x240
  ---------------------------------------------------------------------
  * Wi-Fi + NTP clock (scan, on-screen keyboard, auto reconnect)
  * Two clock faces: Digital (7-segment) and Analog (smooth sweeping hand)
  * Touch Settings: Wi-Fi, time zone, 12/24h, seconds, face, language (EN/VI),
    brightness, accent color, DARK/LIGHT THEME, INVERT COLORS, flip screen,
    touch calibration, weather units/city, auto switch
  * Weather (Open-Meteo, no API key): current + 3-day forecast, city by IP or by name
  * Pages slide automatically (fade) every N seconds, or swipe left/right
  * REMOTE DESKTOP: open http://<CYD address>/ (or http://cyd-clock.local) in a browser to see the
    CYD screen live and control it with the mouse / touch
  * No Wi-Fi? The CYD hosts its own hotspot (name + password shown on its screen). Join it from
    your computer, open http://192.168.4.1 and pick your Wi-Fi - or use Settings > Wi-Fi on the CYD
  NOTE: Tools > Partition Scheme > "Huge APP (3MB No OTA)" if the sketch is too big for the default
  * Everything is saved in flash (Preferences)

  Libraries : LovyanGFX (by lovyan03)  -> Library Manager
  Board     : "ESP32 Dev Module" (arduino-esp32 core 2.x or 3.x)
  No User_Setup.h editing needed - all pins are configured below.

  Pins (from the CYD pinout)
    TFT  : SCK14  MOSI13  MISO12  CS15  DC2  BL21  (RST not connected)
    Touch: XPT2046  CLK25  MOSI32  MISO39  CS33  IRQ36   (own SPI bus)

  Wrong colours?  1) Settings > page 2 > "Invert colors"
                  2) Settings > page 3 > "Display driver" (ST7789 / ILI9341, restarts)
                  3) Red/Blue swapped:    set PANEL_RGB_ORDER to 1 below
*/

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <WiFi.h>
#include <Preferences.h>
#include <time.h>
#include <sys/time.h>
#include <math.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <ESPmDNS.h>
// ---- Remote web page (embedded) ----
const char PAGE_HTML[] PROGMEM =
  "<!doctype html>\n"
  "<html lang=\"en\">\n"
  "<head>\n"
  "<meta charset=\"utf-8\">\n"
  "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">\n"
  "<title>CYD Clock Remote</title>\n"
  "<style>\n"
  ":root{--bg:#0a0e1a;--card:#131a2b;--card2:#1c2640;--line:#26324d;--txt:#f1f5f9;--mut:#8493ad;--acc:#22d3ee;--ok:#4ade80;--bad:#f87171}\n"
  "@media(prefers-color-scheme:light){:root{--bg:#e9eef6;--card:#fff;--card2:#eef2f8;--line:#d3dbe8;--txt:#0f172a;--mut:#64748b;--acc:#0891b2;--ok:#16a34a;--bad:#dc2626}}\n"
  "*{box-sizing:border-box}\n"
  "html,body{margin:0;background:var(--bg);color:var(--txt);font:15px/1.45 system-ui,-apple-system,\"Segoe UI\",Roboto,sans-serif}\n"
  ".top{display:flex;align-items:center;gap:12px;padding:18px 20px;max-width:1120px;margin:0 auto}\n"
  ".logo{width:36px;height:36px;border-radius:11px;background:linear-gradient(135deg,var(--acc),#8b5cf6);display:grid;place-items:center;font-weight:800;color:#06121a;font-size:15px}\n"
  "h1{font-size:18px;margin:0;font-weight:700;letter-spacing:-.01em}\n"
  ".sub{color:var(--mut);font-size:13px}\n"
  ".pill{margin-left:auto;display:flex;align-items:center;gap:8px;background:var(--card);border:1px solid var(--line);padding:6px 13px;border-radius:99px;font-size:13px;color:var(--mut)}\n"
  ".dot{width:9px;height:9px;border-radius:50%;background:var(--bad)}\n"
  ".dot.on{background:var(--ok);box-shadow:0 0 0 4px rgba(74,222,128,.22)}\n"
  ".wrap{max-width:1120px;margin:0 auto;padding:0 20px 44px;display:grid;grid-template-columns:minmax(0,1fr) 360px;gap:20px;align-items:start}\n"
  "@media(max-width:900px){.wrap{grid-template-columns:1fr}}\n"
  ".card{background:var(--card);border:1px solid var(--line);border-radius:18px;padding:16px;margin-bottom:16px}\n"
  ".card:last-child{margin-bottom:0}\n"
  ".card h2{font-size:12px;letter-spacing:.08em;text-transform:uppercase;color:var(--mut);margin:0 0 12px;font-weight:600}\n"
  ".dev{padding:22px;background:linear-gradient(160deg,#222c4a,#0f1528);border-radius:28px;border:1px solid #2c3759;box-shadow:0 24px 60px rgba(0,0,0,.35)}\n"
  "canvas{display:block;width:100%;aspect-ratio:4/3;background:#000;border-radius:10px;touch-action:none;cursor:pointer;box-shadow:0 0 0 3px #05070d}\n"
  ".bar{display:flex;gap:8px;flex-wrap:wrap;margin-top:16px;align-items:center}\n"
  ".hint{color:#8d99b5;font-size:12.5px;margin-left:auto}\n"
  "button{font:inherit;font-size:14px;color:var(--txt);background:var(--card2);border:1px solid var(--line);padding:8px 14px;border-radius:10px;cursor:pointer;transition:border-color .15s,transform .05s}\n"
  "button:hover{border-color:var(--acc)}\n"
  "button:active{transform:translateY(1px)}\n"
  "button.pri{background:var(--acc);color:#04141a;border-color:transparent;font-weight:600}\n"
  "button:disabled{opacity:.5;cursor:default}\n"
  ".dev button{color:#e6ecf8;background:#1a2340;border-color:#2c3759}\n"
  "input{font:inherit;width:100%;color:var(--txt);background:var(--card2);border:1px solid var(--line);padding:10px 12px;border-radius:10px;outline:none}\n"
  "input:focus{border-color:var(--acc)}\n"
  ".row{display:flex;gap:8px;margin-top:10px}\n"
  ".row>*{flex:1}\n"
  ".row>button{flex:0 0 auto}\n"
  ".kv{display:grid;grid-template-columns:auto 1fr;gap:6px 14px;font-size:14px}\n"
  ".kv span:nth-child(odd){color:var(--mut)}\n"
  ".kv span:nth-child(even){text-align:right;word-break:break-all}\n"
  ".nets{max-height:236px;overflow:auto;margin:10px -6px 0}\n"
  ".net{display:flex;align-items:center;gap:10px;padding:9px 10px;border-radius:10px;cursor:pointer}\n"
  ".net:hover,.net.sel{background:var(--card2)}\n"
  ".net b{font-weight:600;flex:1;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}\n"
  ".bars{display:flex;gap:2px;align-items:flex-end;height:14px}\n"
  ".bars i{width:3px;background:var(--line);border-radius:1px}\n"
  ".bars i.on{background:var(--acc)}\n"
  ".msg{margin-top:10px;font-size:13.5px;min-height:20px;color:var(--mut)}\n"
  ".msg.ok{color:var(--ok)} .msg.bad{color:var(--bad)}\n"
  ".banner{display:none;background:rgba(251,146,60,.12);border:1px solid rgba(251,146,60,.4);color:#fdba74;border-radius:12px;padding:10px 12px;font-size:13.5px;margin-bottom:16px}\n"
  ".banner.show{display:block}\n"
  ".lock{font-size:12px;color:var(--mut)}\n"
  "</style>\n"
  "</head>\n"
  "<body>\n"
  "<div class=\"top\">\n"
  "  <div class=\"logo\">CY</div>\n"
  "  <div><h1>CYD Clock</h1><div class=\"sub\">Remote screen &amp; Wi-Fi setup</div></div>\n"
  "  <div class=\"pill\"><span class=\"dot\" id=\"dot\"></span><span id=\"live\">connecting…</span></div>\n"
  "</div>\n"
  "\n"
  "<div class=\"wrap\">\n"
  "  <div>\n"
  "    <div class=\"dev\">\n"
  "      <canvas id=\"scr\"></canvas>\n"
  "      <div class=\"bar\">\n"
  "        <button id=\"bSync\">Refresh view</button>\n"
  "        <button id=\"bShot\">Screenshot</button>\n"
  "        <button id=\"bFull\">Fullscreen</button>\n"
  "        <span class=\"hint\">Click / drag = touch on the CYD</span>\n"
  "      </div>\n"
  "    </div>\n"
  "  </div>\n"
  "\n"
  "  <div>\n"
  "    <div class=\"banner\" id=\"apBanner\">The CYD is not connected to Wi-Fi. Pick a network below, or use the keys on the CYD (Settings &rarr; Wi-Fi).</div>\n"
  "\n"
  "    <div class=\"card\">\n"
  "      <h2>Wi-Fi</h2>\n"
  "      <div class=\"kv\">\n"
  "        <span>Status</span><span id=\"stState\">…</span>\n"
  "        <span>Network</span><span id=\"stSsid\">—</span>\n"
  "        <span>Address</span><span id=\"stIp\">—</span>\n"
  "      </div>\n"
  "      <div class=\"row\"><button id=\"bScan\" class=\"pri\">Scan networks</button></div>\n"
  "      <div class=\"nets\" id=\"nets\"></div>\n"
  "      <div class=\"row\"><input id=\"fSsid\" placeholder=\"Network name (SSID)\" autocomplete=\"off\" autocapitalize=\"off\" spellcheck=\"false\"></div>\n"
  "      <div class=\"row\"><input id=\"fPass\" type=\"password\" placeholder=\"Password\" autocomplete=\"off\"><button id=\"bEye\">Show</button></div>\n"
  "      <div class=\"row\"><button id=\"bConn\" class=\"pri\" style=\"width:100%\">Connect</button></div>\n"
  "      <div class=\"msg\" id=\"wMsg\"></div>\n"
  "    </div>\n"
  "\n"
  "    <div class=\"card\">\n"
  "      <h2>Hotspot</h2>\n"
  "      <div class=\"kv\">\n"
  "        <span>Name</span><span id=\"apName\">—</span>\n"
  "        <span>Password</span><span id=\"apPass\">—</span>\n"
  "        <span>Address</span><span id=\"apIp\">—</span>\n"
  "      </div>\n"
  "      <div class=\"row\"><input id=\"fAp\" placeholder=\"New hotspot password (8+ characters)\" autocomplete=\"off\"><button id=\"bAp\">Save</button></div>\n"
  "      <div class=\"msg\" id=\"aMsg\"></div>\n"
  "    </div>\n"
  "\n"
  "    <div class=\"card\">\n"
  "      <h2>Device</h2>\n"
  "      <div class=\"kv\">\n"
  "        <span>Signal</span><span id=\"dRssi\">—</span>\n"
  "        <span>Free memory</span><span id=\"dHeap\">—</span>\n"
  "        <span>Uptime</span><span id=\"dUp\">—</span>\n"
  "      </div>\n"
  "    </div>\n"
  "  </div>\n"
  "</div>\n"
  "\n"
  "<script>\n"
  "const $ = s => document.querySelector(s);\n"
  "const cv = $('#scr'), ctx = cv.getContext('2d');\n"
  "const SC = 2;\n"
  "cv.width = 320 * SC; cv.height = 240 * SC;\n"
  "ctx.scale(SC, SC);\n"
  "let pal = {bg:'#0a0e1a',card:'#131a2b',card2:'#1c2640',ghost:'#1a2338',track:'#26324d',text:'#f1f5f9',muted:'#7c8aa5',ok:'#4ade80',bad:'#f87171',shadow:'#080b14',acc:'#22d3ee',accdim:'#22d3ee'};\n"
  "\n"
  "/* ---------- replay of the CYD drawing commands ---------- */\n"
  "const col = v => { v = parseInt(v, 16) || 0; const r = (v >> 11) & 31, g = (v >> 5) & 63, b = v & 31; return 'rgb(' + ((r * 255 / 31) | 0) + ',' + ((g * 255 / 63) | 0) + ',' + ((b * 255 / 31) | 0) + ')'; };\n"
  "function rr(x, y, w, h, r) { r = Math.max(0, Math.min(r, w / 2, h / 2)); ctx.beginPath(); ctx.moveTo(x + r, y); ctx.arcTo(x + w, y, x + w, y + h, r); ctx.arcTo(x + w, y + h, x, y + h, r); ctx.arcTo(x, y + h, x, y, r); ctx.arcTo(x, y, x + w, y, r); ctx.closePath(); }\n"
  "function circ(x, y, r, c) { ctx.fillStyle = c; ctx.beginPath(); ctx.arc(x, y, r, 0, 7); ctx.fill(); }\n"
  "function wedge(x0, y0, x1, y1, r0, r1, c) {\n"
  "  const dx = x1 - x0, dy = y1 - y0, L = Math.hypot(dx, dy) || 1, nx = -dy / L, ny = dx / L;\n"
  "  ctx.fillStyle = c; ctx.beginPath();\n"
  "  ctx.moveTo(x0 + nx * r0, y0 + ny * r0); ctx.lineTo(x1 + nx * r1, y1 + ny * r1);\n"
  "  ctx.lineTo(x1 - nx * r1, y1 - ny * r1); ctx.lineTo(x0 - nx * r0, y0 - ny * r0); ctx.closePath(); ctx.fill();\n"
  "  circ(x0, y0, r0, c); circ(x1, y1, r1, c);\n"
  "}\n"
  "const FONTS = {1: [19, ''], 2: [19, 'bold '], 3: [25, 'bold '], 4: [36, 'bold '], 5: [48, 'bold ']};\n"
  "function text(a) {\n"
  "  const f = +a[1], sz = +a[2], d = +a[3], c = col(a[4]), x = +a[5], y = +a[6], t = a.slice(7).join(' ');\n"
  "  const fo = FONTS[f] || FONTS[1];\n"
  "  ctx.font = fo[1] + (fo[0] * sz).toFixed(1) + 'px Arial, Helvetica, sans-serif';\n"
  "  ctx.fillStyle = c;\n"
  "  const h = d & 3, v = d >> 2;\n"
  "  ctx.textAlign = h === 0 ? 'left' : h === 1 ? 'center' : 'right';\n"
  "  ctx.textBaseline = v === 0 ? 'top' : v === 1 ? 'middle' : v === 2 ? 'bottom' : 'alphabetic';\n"
  "  ctx.fillText(t, x, y);\n"
  "}\n"
  "const SEG = {'0':'abcdef','1':'bc','2':'abdeg','3':'abcdg','4':'bcfg','5':'acdfg','6':'acdefg','7':'abc','8':'abcdefg','9':'abcdfg','-':'g'};\n"
  "function seg(ch, x, y, w, h, c) {\n"
  "  ctx.fillStyle = c;\n"
  "  if (ch === ':') { for (const yy of [0.33, 0.67]) circ(x + w / 2, y + h * yy, Math.max(2, h * 0.07), c); return; }\n"
  "  if (ch === '.') { circ(x + w / 2, y + h * 0.92, Math.max(2, h * 0.06), c); return; }\n"
  "  const s = SEG[ch]; if (!s) return;\n"
  "  const m = w * 0.12, t = Math.max(2, h * 0.1), L = x + m, R = x + w - m, T = y + h * 0.03, B = y + h * 0.97, M = (T + B) / 2;\n"
  "  const hb = yy => { rr(L + t * 0.5, yy - t / 2, R - L - t, t, t / 2); ctx.fill(); };\n"
  "  const vb = (xx, y1, y2) => { rr(xx - t / 2, y1 + t * 0.55, t, y2 - y1 - t * 1.1, t / 2); ctx.fill(); };\n"
  "  if (s.includes('a')) hb(T + t / 2); if (s.includes('g')) hb(M); if (s.includes('d')) hb(B - t / 2);\n"
  "  if (s.includes('f')) vb(L + t / 2, T, M); if (s.includes('b')) vb(R - t / 2, T, M);\n"
  "  if (s.includes('e')) vb(L + t / 2, M, B); if (s.includes('c')) vb(R - t / 2, M, B);\n"
  "}\n"
  "function seg7(a) {\n"
  "  const c = col(a[2]), x = +a[3], y = +a[4], h = +a[5], ws = a[6].split(',').filter(Boolean).map(Number), t = a.slice(7).join(' ');\n"
  "  let cx = x;\n"
  "  for (let i = 0; i < t.length; i++) { const w = ws[i] || h * 0.6; seg(t[i], cx, y, w, h, c); cx += w; }\n"
  "}\n"
  "function dial(hd, md, sd, showSec) {\n"
  "  const C = 86, P = pal;\n"
  "  const pt = (r, deg) => { const a = deg * Math.PI / 180; return [C + r * Math.sin(a), C - r * Math.cos(a)]; };\n"
  "  ctx.save(); ctx.translate(8, 49);\n"
  "  ctx.fillStyle = P.bg; ctx.fillRect(0, 0, 172, 172);\n"
  "  circ(C + .5, C + .5, 85.5, P.accdim); circ(C + .5, C + .5, 83.5, P.card);\n"
  "  for (let i = 0; i < 60; i++) {\n"
  "    const maj = i % 5 === 0, p1 = pt(maj ? 68 : 74, i * 6), p2 = pt(79, i * 6), w = maj ? 1.8 : 0.7;\n"
  "    wedge(p1[0], p1[1], p2[0], p2[1], w, w, maj ? P.acc : P.muted);\n"
  "  }\n"
  "  ctx.font = 'bold 19px Arial, Helvetica, sans-serif'; ctx.fillStyle = P.text; ctx.textAlign = 'center'; ctx.textBaseline = 'middle';\n"
  "  for (let n = 1; n <= 12; n++) { const p = pt(54, n * 30); ctx.fillText(String(n), p[0], p[1]); }\n"
  "  for (let pass = 0; pass < 2; pass++) {\n"
  "    const o = pass === 0 ? 2 : 0, ch = pass === 0 ? P.shadow : P.text, cs = pass === 0 ? P.shadow : P.acc;\n"
  "    const hand = (deg, r1, r2, w1, w2, c) => {\n"
  "      const a = (deg * Math.PI) / 180, s = Math.sin(a), k = -Math.cos(a);\n"
  "      wedge(C + o + s * r1, C + o + k * r1, C + o + s * r2, C + o + k * r2, w1, w2, c);\n"
  "    };\n"
  "    hand(hd, -8, 38, 3.4, 2.0, ch); hand(md, -10, 58, 2.8, 1.4, ch);\n"
  "    if (showSec) hand(sd, -16, 70, 1.4, 0.8, cs);\n"
  "  }\n"
  "  circ(C + .5, C + .5, 5.5, P.acc); circ(C + .5, C + .5, 2.5, P.card);\n"
  "  ctx.restore();\n"
  "}\n"
  "function apply(line) {\n"
  "  const a = line.split(' ');\n"
  "  switch (a[0]) {\n"
  "    case 'P': pal = {bg:col(a[1]),card:col(a[2]),card2:col(a[3]),ghost:col(a[4]),track:col(a[5]),text:col(a[6]),muted:col(a[7]),ok:col(a[8]),bad:col(a[9]),shadow:col(a[10]),acc:col(a[11]),accdim:col(a[12])}; break;\n"
  "    case 'C': ctx.fillStyle = col(a[1]); ctx.fillRect(0, 0, 320, 240); break;\n"
  "    case 'R': ctx.fillStyle = col(a[5]); ctx.fillRect(+a[1], +a[2], +a[3], +a[4]); break;\n"
  "    case 'Q': ctx.fillStyle = col(a[6]); rr(+a[1], +a[2], +a[3], +a[4], +a[5]); ctx.fill(); break;\n"
  "    case 'O': ctx.strokeStyle = col(a[6]); ctx.lineWidth = 1; rr(+a[1] + .5, +a[2] + .5, +a[3] - 1, +a[4] - 1, +a[5]); ctx.stroke(); break;\n"
  "    case 'E': circ(+a[1] + .5, +a[2] + .5, +a[3] + .5, col(a[4])); break;\n"
  "    case 'K': ctx.strokeStyle = col(a[4]); ctx.lineWidth = 1; ctx.beginPath(); ctx.arc(+a[1] + .5, +a[2] + .5, +a[3], 0, 7); ctx.stroke(); break;\n"
  "    case 'T': ctx.fillStyle = col(a[7]); ctx.beginPath(); ctx.moveTo(+a[1], +a[2]); ctx.lineTo(+a[3], +a[4]); ctx.lineTo(+a[5], +a[6]); ctx.closePath(); ctx.fill(); break;\n"
  "    case 'H': ctx.fillStyle = col(a[4]); ctx.fillRect(+a[1], +a[2], +a[3], 1); break;\n"
  "    case 'V': ctx.fillStyle = col(a[4]); ctx.fillRect(+a[1], +a[2], 1, +a[3]); break;\n"
  "    case 'W': wedge(+a[1] + .5, +a[2] + .5, +a[3] + .5, +a[4] + .5, +a[5], +a[6], col(a[7])); break;\n"
  "    case 'S': text(a); break;\n"
  "    case '7': seg7(a); break;\n"
  "    case 'D': dial(+a[1], +a[2], +a[3], +a[4] === 1); break;\n"
  "  }\n"
  "}\n"
  "\n"
  "/* ---------- live link ---------- */\n"
  "let off = 0, errs = 0, busy = false, fr = 0, frT = Date.now(), fps = 0, linked = false;\n"
  "function setLive(on) {\n"
  "  linked = on;\n"
  "  $('#dot').classList.toggle('on', on);\n"
  "  $('#live').textContent = on ? 'live · ' + fps + ' updates/s' : 'reconnecting…';\n"
  "}\n"
  "async function sync() {\n"
  "  const j = await (await fetch('/sync', {cache: 'no-store'})).json();\n"
  "  off = j.o; ctx.fillStyle = '#000'; ctx.fillRect(0, 0, 320, 240);\n"
  "}\n"
  "async function poll() {\n"
  "  let got = false;\n"
  "  try {\n"
  "    const t = await (await fetch('/ops?o=' + off, {cache: 'no-store'})).text();\n"
  "    if (t === 'X') await sync();\n"
  "    else if (t[0] === '#') {\n"
  "      const nl = t.indexOf('\\n'); off = +t.slice(1, nl);\n"
  "      const body = t.slice(nl + 1);\n"
  "      if (body) { got = true; fr++; for (const l of body.split('\\n')) if (l) apply(l); }\n"
  "    } else throw new Error('bad');\n"
  "    errs = 0;\n"
  "    if (!linked) setLive(true);\n"
  "  } catch (e) {\n"
  "    if (++errs > 2 && linked) setLive(false);\n"
  "    if (errs > 2) { try { await sync(); } catch (_) {} }\n"
  "  }\n"
  "  const now = Date.now();\n"
  "  if (now - frT > 1500) { fps = Math.round(fr * 1000 / (now - frT)); fr = 0; frT = now; if (linked) $('#live').textContent = 'live · ' + fps + ' updates/s'; }\n"
  "  setTimeout(poll, got ? 60 : 180);\n"
  "}\n"
  "sync().then(poll).catch(() => setTimeout(() => sync().then(poll).catch(() => 0), 1500));\n"
  "\n"
  "/* ---------- touch ---------- */\n"
  "let down = false, tx = 0, ty = 0, sending = false;\n"
  "function pt(e) { const r = cv.getBoundingClientRect(); return [Math.max(0, Math.min(319, Math.round((e.clientX - r.left) * 320 / r.width))), Math.max(0, Math.min(239, Math.round((e.clientY - r.top) * 240 / r.height)))]; }\n"
  "async function sendT(s) { if (sending && s) return; sending = true; try { await fetch('/t?x=' + tx + '&y=' + ty + '&s=' + s, {cache: 'no-store'}); } catch (e) {} sending = false; }\n"
  "function keep() { if (down) { sendT(1); setTimeout(keep, 160); } }\n"
  "cv.addEventListener('pointerdown', e => { e.preventDefault(); cv.setPointerCapture(e.pointerId); down = true; [tx, ty] = pt(e); sendT(1); setTimeout(keep, 160); });\n"
  "cv.addEventListener('pointermove', e => { if (down) { [tx, ty] = pt(e); sendT(1); } });\n"
  "['pointerup', 'pointercancel'].forEach(n => cv.addEventListener(n, e => { if (!down) return; down = false; [tx, ty] = pt(e); sending = false; sendT(0); }));\n"
  "\n"
  "$('#bSync').onclick = () => sync();\n"
  "$('#bShot').onclick = () => cv.toBlob(b => { const a = document.createElement('a'); a.href = URL.createObjectURL(b); a.download = 'cyd-screen.png'; a.click(); });\n"
  "$('#bFull').onclick = () => { const d = document.querySelector('.dev'); (d.requestFullscreen || d.webkitRequestFullscreen).call(d); };\n"
  "\n"
  "/* ---------- Wi-Fi + device ---------- */\n"
  "const bars = r => { const n = r > -55 ? 4 : r > -65 ? 3 : r > -75 ? 2 : 1; let h = ''; for (let i = 0; i < 4; i++) h += '<i class=\"' + (i < n ? 'on' : '') + '\" style=\"height:' + (4 + i * 3) + 'px\"></i>'; return '<span class=\"bars\">' + h + '</span>'; };\n"
  "const esc = s => s.replace(/[&<>\"]/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','\"':'&quot;'}[c]));\n"
  "let wBusy = false;\n"
  "function wmsg(t, k) { const m = $('#wMsg'); m.textContent = t; m.className = 'msg ' + (k || ''); }\n"
  "async function status() {\n"
  "  try {\n"
  "    const j = await (await fetch('/status', {cache: 'no-store'})).json();\n"
  "    $('#stState').textContent = j.st === 1 ? 'Connecting…' : j.sta ? 'Connected' : 'Not connected';\n"
  "    $('#stSsid').textContent = j.sta ? j.ssid : '—';\n"
  "    $('#stIp').textContent = j.sta ? j.ip : '—';\n"
  "    $('#apName').textContent = j.ap ? j.apSsid : 'off';\n"
  "    $('#apPass').textContent = j.apPass || (j.ap ? '(shown only on the hotspot)' : '—');\n"
  "    $('#apIp').textContent = j.ap ? j.apIp : '—';\n"
  "    $('#dRssi').textContent = j.sta ? j.rssi + ' dBm' : '—';\n"
  "    $('#dHeap').textContent = Math.round(j.heap / 1024) + ' KB';\n"
  "    const u = j.up, h = Math.floor(u / 3600), m = Math.floor(u % 3600 / 60);\n"
  "    $('#dUp').textContent = h + 'h ' + m + 'm';\n"
  "    $('#apBanner').classList.toggle('show', !j.sta);\n"
  "    if (wBusy) {\n"
  "      if (j.st === 2) { wBusy = false; wmsg('Connected to ' + j.ssid + '. CYD address: ' + j.ip + (j.via ? ' — reconnect your computer to your normal Wi-Fi and open http://' + j.ip : ''), 'ok'); $('#bConn').disabled = false; }\n"
  "      else if (j.st === 3) { wBusy = false; wmsg('Could not connect. Check the password and try again.', 'bad'); $('#bConn').disabled = false; }\n"
  "    }\n"
  "  } catch (e) {}\n"
  "}\n"
  "setInterval(status, 2000); status();\n"
  "async function scan() {\n"
  "  $('#bScan').disabled = true; $('#nets').innerHTML = '<div class=\"msg\">Scanning…</div>';\n"
  "  for (let i = 0; i < 20; i++) {\n"
  "    try {\n"
  "      const j = await (await fetch('/scan', {cache: 'no-store'})).json();\n"
  "      if (!j.s) {\n"
  "        $('#nets').innerHTML = j.n.length ? '' : '<div class=\"msg\">No networks found.</div>';\n"
  "        for (const n of j.n) {\n"
  "          const d = document.createElement('div'); d.className = 'net';\n"
  "          d.innerHTML = '<b>' + esc(n.n) + '</b>' + (n.e ? '<span class=\"lock\">🔒</span>' : '') + bars(n.r);\n"
  "          d.onclick = () => { $('#fSsid').value = n.n; $('#fPass').focus(); document.querySelectorAll('.net').forEach(x => x.classList.remove('sel')); d.classList.add('sel'); };\n"
  "          $('#nets').appendChild(d);\n"
  "        }\n"
  "        break;\n"
  "      }\n"
  "    } catch (e) {}\n"
  "    await new Promise(r => setTimeout(r, 900));\n"
  "  }\n"
  "  $('#bScan').disabled = false;\n"
  "}\n"
  "$('#bScan').onclick = scan;\n"
  "$('#bEye').onclick = () => { const p = $('#fPass'); p.type = p.type === 'password' ? 'text' : 'password'; $('#bEye').textContent = p.type === 'password' ? 'Show' : 'Hide'; };\n"
  "$('#bConn').onclick = async () => {\n"
  "  const s = $('#fSsid').value.trim(); if (!s) { wmsg('Enter or pick a network first.', 'bad'); return; }\n"
  "  wBusy = true; $('#bConn').disabled = true; wmsg('Connecting to ' + s + '…');\n"
  "  try { await fetch('/connect?ssid=' + encodeURIComponent(s) + '&pass=' + encodeURIComponent($('#fPass').value), {cache: 'no-store'}); }\n"
  "  catch (e) { wmsg('Lost the link while connecting. If the CYD joined the network it now has a new address — check its screen.', ''); }\n"
  "};\n"
  "$('#bAp').onclick = async () => {\n"
  "  const p = $('#fAp').value; const m = $('#aMsg');\n"
  "  if (p.length < 8 || p.length > 63) { m.textContent = 'Use 8 to 63 characters.'; m.className = 'msg bad'; return; }\n"
  "  try { await fetch('/appass?p=' + encodeURIComponent(p), {cache: 'no-store'}); m.textContent = 'Saved. If you are on the hotspot, reconnect with the new password.'; m.className = 'msg ok'; $('#fAp').value = ''; }\n"
  "  catch (e) { m.textContent = 'Could not save.'; m.className = 'msg bad'; }\n"
  "};\n"
  "</script>\n"
  "</body>\n"
  "</html>\n"
  ""
;

#include <stdarg.h>

// ============================ USER OPTIONS ============================
#define DEFAULT_ST7789   1   // first-boot driver: 1 = ST7789, 0 = ILI9341 (changeable in Settings)
#define DEFAULT_INVERT   1   // first-boot default, can be changed in Settings
#define PANEL_RGB_ORDER  0   // set 1 if red and blue are swapped
// =====================================================================

// ------------------------------ Types (kept at top: Arduino auto-prototypes) ------------------------------
enum Screen { SCR_HOME, SCR_SETTINGS, SCR_WIFI, SCR_KB, SCR_TZ };
enum Align { AL_L, AL_C, AL_R };
struct TimeMetrics { int x0, wHH, wC, y; };
struct TzPreset { const char* name; int min; };
struct Net { String ssid; int rssi; bool sec; };
enum Item { IT_WIFI, IT_TZ, IT_TIMEFMT, IT_SECS, IT_FACE, IT_LANG, IT_BRIGHT, IT_ACCENT, IT_THEME, IT_LED, IT_LEDLVL,
            IT_INVERT, IT_FLIP, IT_CALIB, IT_UNITS, IT_CITY, IT_AUTO, IT_WEB, IT_AP, IT_APPASS,
            IT_RESTART, IT_DRIVER, IT_COUNT };
enum WxKind { WK_SUN, WK_MOON, WK_PCLOUD, WK_PMOON, WK_CLOUD, WK_FOG, WK_RAIN, WK_SNOW, WK_STORM };
struct Weather {
  bool valid = false;
  bool isDay = true;
  int code = 0, hum = 0;
  float temp = 0, feels = 0, wind = 0, hi = 0, lo = 0;
  int dCode[3] = {0, 0, 0};
  float dHi[3] = {0, 0, 0};
  float dLo[3] = {0, 0, 0};
};
struct Loc { float lat; float lon; char name[40]; bool autoLoc; };

// ------------------------------ Display ------------------------------
class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9341 _pil;
  lgfx::Panel_ST7789 _pst;
  lgfx::Bus_SPI _bus;
  lgfx::Light_PWM _light;
  lgfx::Touch_XPT2046 _touch;

  template <class P> void setupPanel(P& p) {
    auto c = p.config();
    c.pin_cs = 15;
    c.pin_rst = -1;
    c.pin_busy = -1;
    c.panel_width = 240;
    c.panel_height = 320;
    c.offset_x = 0;
    c.offset_y = 0;
    c.offset_rotation = 0;
    c.readable = false;
    c.invert = false;
    c.rgb_order = PANEL_RGB_ORDER ? true : false;
    c.dlen_16bit = false;
    c.bus_shared = false;
    p.config(c);
    p.setBus(&_bus);
    p.setLight(&_light);
    p.setTouch(&_touch);
  }

public:
  LGFX() {
    {
      auto c = _bus.config();
      c.spi_host = SPI2_HOST;
      c.spi_mode = 0;
      c.freq_write = 40000000;
      c.freq_read = 16000000;
      c.spi_3wire = false;
      c.use_lock = true;
      c.dma_channel = SPI_DMA_CH_AUTO;
      c.pin_sclk = 14;
      c.pin_mosi = 13;
      c.pin_miso = 12;
      c.pin_dc = 2;
      _bus.config(c);
    }
    {
      auto c = _light.config();
      c.pin_bl = 21;
      c.invert = false;
      c.freq = 44100;
      c.pwm_channel = 7;
      _light.config(c);
    }
    {
      auto c = _touch.config();
      c.x_min = 300;
      c.x_max = 3900;
      c.y_min = 200;
      c.y_max = 3700;
      c.pin_int = 36;
      c.bus_shared = false;
      c.offset_rotation = 0;
      c.spi_host = SPI3_HOST;
      c.freq = 1000000;
      c.pin_sclk = 25;
      c.pin_mosi = 32;
      c.pin_miso = 39;
      c.pin_cs = 33;
      _touch.config(c);
    }
    setupPanel(_pil);
    setupPanel(_pst);
    setPanel(&_pil);
  }

  // choose the controller BEFORE init()
  void usePanel(bool st7789) {
    if (st7789) setPanel(&_pst);
    else setPanel(&_pil);
  }
};

LGFX lcd;                         // the real display
lgfx::LGFX_Sprite dial(&lcd);     // analog dial buffer (172x172)
Preferences prefs;

// ------------------------------ Remote screen (web page) ------------------------------
// Every drawing call also goes into a small ring buffer of text lines ("ops"). The web page replays
// them on a canvas = a live copy of the screen. Logging is only on while a browser is watching.
#define RM_SIZE 12288
char rmBuf[RM_SIZE];
uint32_t rmHead = 0;               // total bytes ever written
bool rmOn = false;                 // somebody is watching
uint32_t rmLastPoll = 0;
volatile bool rmSyncReq = false;
volatile bool rmTouch = false;     // touch injected from the web page
volatile int rmTx = 0, rmTy = 0;
volatile uint32_t rmTouchMs = 0;

struct RmLog {
  void put(const char* s, int n) {
    for (int i = 0; i < n; i++) rmBuf[(rmHead + i) % RM_SIZE] = s[i];
    rmHead += n;
  }
  void op(const char* fmt, ...) {
    if (!rmOn) return;
    char b[200];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(b, sizeof(b) - 1, fmt, ap);
    va_end(ap);
    if (n <= 0) return;
    if (n > (int)sizeof(b) - 2) n = sizeof(b) - 2;
    b[n++] = '\n';
    put(b, n);
  }
  void text(int font, float size, int datum, uint16_t col, int x, int y, const char* s) {
    if (!rmOn) return;
    char t[100];
    int j = 0;
    for (int i = 0; s[i] && j < 96; i++) {
      unsigned char c = (unsigned char)s[i];
      t[j++] = (c < 32 || c == 127) ? '?' : (char)c;
    }
    t[j] = 0;
    op("S %d %.2f %d %04x %d %d %s", font, size, datum, col, x, y, t);
  }
  void seg7(float size, uint16_t col, int x, int y, const char* s) {
    if (!rmOn) return;
    char w[64];
    int k = 0;
    char one[2] = {0, 0};
    for (int i = 0; s[i] && k < 50; i++) {
      one[0] = s[i];
      k += snprintf(w + k, sizeof(w) - k, "%d,", (int)lcd.textWidth(one));
    }
    op("7 %.2f %04x %d %d %d %s %s", size, col, x, y, (int)lcd.fontHeight(), k ? w : "0,", s);
  }
};
RmLog rm;

// Same drawing methods as the panel, but every call is also logged for the web page.
class Gfx {
 public:
  int fid = 1;
  float size = 1.0f;
  int datum = 0;
  uint16_t fg = 0xFFFF;
  void fillScreen(uint16_t c) { lcd.fillScreen(c); rm.op("C %04x", c); }
  void fillRect(int x, int y, int w, int h, uint16_t c) { lcd.fillRect(x, y, w, h, c); rm.op("R %d %d %d %d %04x", x, y, w, h, c); }
  void fillRoundRect(int x, int y, int w, int h, int r, uint16_t c) { lcd.fillRoundRect(x, y, w, h, r, c); rm.op("Q %d %d %d %d %d %04x", x, y, w, h, r, c); }
  void drawRoundRect(int x, int y, int w, int h, int r, uint16_t c) { lcd.drawRoundRect(x, y, w, h, r, c); rm.op("O %d %d %d %d %d %04x", x, y, w, h, r, c); }
  void fillSmoothCircle(int x, int y, int r, uint16_t c) { lcd.fillSmoothCircle(x, y, r, c); rm.op("E %d %d %d %04x", x, y, r, c); }
  void drawCircle(int x, int y, int r, uint16_t c) { lcd.drawCircle(x, y, r, c); rm.op("K %d %d %d %04x", x, y, r, c); }
  void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c) {
    lcd.fillTriangle(x0, y0, x1, y1, x2, y2, c);
    rm.op("T %d %d %d %d %d %d %04x", x0, y0, x1, y1, x2, y2, c);
  }
  void drawFastHLine(int x, int y, int w, uint16_t c) { lcd.drawFastHLine(x, y, w, c); rm.op("H %d %d %d %04x", x, y, w, c); }
  void drawFastVLine(int x, int y, int h, uint16_t c) { lcd.drawFastVLine(x, y, h, c); rm.op("V %d %d %d %04x", x, y, h, c); }
  void drawWedgeLine(int x0, int y0, int x1, int y1, float r0, float r1, uint16_t c) {
    lcd.drawWedgeLine(x0, y0, x1, y1, r0, r1, c);
    rm.op("W %d %d %d %d %.1f %.1f %04x", x0, y0, x1, y1, r0, r1, c);
  }
  void setFont(const lgfx::IFont* f) {
    lcd.setFont(f);
    if (f == &lgfx::fonts::Font7) fid = 7;
    else if (f == &lgfx::fonts::FreeSansBold9pt7b) fid = 2;
    else if (f == &lgfx::fonts::FreeSansBold12pt7b) fid = 3;
    else if (f == &lgfx::fonts::FreeSansBold18pt7b) fid = 4;
    else if (f == &lgfx::fonts::FreeSansBold24pt7b) fid = 5;
    else fid = 1;
  }
  void setTextSize(float sz) { lcd.setTextSize(sz); size = sz; }
  void setTextColor(uint16_t c) { lcd.setTextColor(c); fg = c; }
  void setTextColor(uint16_t c, uint16_t bg) { lcd.setTextColor(c, bg); fg = c; }
  void setTextDatum(lgfx::textdatum_t d) { lcd.setTextDatum(d); datum = (int)d; }
  void drawString(const char* s, int x, int y) {
    lcd.drawString(s, x, y);
    if (!rmOn) return;
    if (fid == 7) rm.seg7(size, fg, x, y, s);
    else rm.text(fid, size, datum, fg, x, y, s);
  }
  int textWidth(const char* s) { return (int)lcd.textWidth(s); }
  int fontHeight() { return (int)lcd.fontHeight(); }
};
Gfx tft;

// ------------------------------ Colors ------------------------------
constexpr uint16_t C565(uint32_t h) {
  return (uint16_t)(((h >> 8) & 0xF800) | ((h >> 5) & 0x07E0) | ((h >> 3) & 0x001F));
}
// palette: filled in by applyTheme() (dark / light)
uint16_t COL_BG, COL_CARD, COL_CARD2, COL_GHOST, COL_TRACK, COL_TEXT, COL_MUTED, COL_OK, COL_BAD, COL_SHADOW;
// weather icon colors
uint16_t IC_SUN, IC_MOON, IC_CLOUD, IC_CLOUD2, IC_RAIN, IC_SNOW, IC_BOLT;

const uint16_t ACCENTS_D[8] = {
  C565(0x22D3EE), C565(0xA78BFA), C565(0xF472B6), C565(0xFB923C),
  C565(0x4ADE80), C565(0x60A5FA), C565(0xF87171), C565(0xFACC15)
};
const uint16_t ACCENTS_L[8] = {
  C565(0x0891B2), C565(0x7C3AED), C565(0xDB2777), C565(0xEA580C),
  C565(0x16A34A), C565(0x2563EB), C565(0xDC2626), C565(0xCA8A04)
};
uint16_t ACCENTS[8];
uint16_t ACC = 0;
uint16_t ACC_DIM = 0;

uint16_t mix565(uint16_t a, uint16_t b, uint8_t t) {
  int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
  int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  int r = ar + ((br - ar) * t) / 255;
  int g = ag + ((bg - ag) * t) / 255;
  int bl = ab + ((bb - ab) * t) / 255;
  return (uint16_t)((r << 11) | (g << 5) | bl);
}

// ------------------------------ Fonts ------------------------------
#define F_7SEG (&lgfx::fonts::Font7)
#define F_R9   (&lgfx::fonts::FreeSans9pt7b)
#define F_B9   (&lgfx::fonts::FreeSansBold9pt7b)
#define F_B12  (&lgfx::fonts::FreeSansBold12pt7b)
#define F_B18  (&lgfx::fonts::FreeSansBold18pt7b)
#define F_B24  (&lgfx::fonts::FreeSansBold24pt7b)

// ------------------------------ Settings ------------------------------
struct Conf {
  String ssid = "";
  String pass = "";
  int tzMin = 420;          // Vietnam UTC+7
  bool h24 = true;
  bool showSec = true;
  uint8_t face = 0;         // 0 digital, 1 analog
  uint8_t lang = 0;         // 0 EN, 1 VI (no diacritics)
  uint8_t bright = 200;
  uint8_t accent = 0;
  bool invert = DEFAULT_INVERT;
  bool flip = false;
  bool st7789 = DEFAULT_ST7789;
  uint8_t theme = 0;        // 0 dark, 1 light
  bool useF = false;        // temperature unit: false = Celsius
  uint8_t autoSw = 15;      // auto page switch in seconds (0 = off)
  bool webOn = true;        // remote web page enabled
  uint8_t apMode = 0;       // hotspot: 0 auto (when offline), 1 always on, 2 off
  String apPass = "cydclock";   // hotspot password (8+ characters)
  uint8_t ledMode = 0;      // back RGB LED: 0 off, 1 white, 2 R, 3 G, 4 B, 5 yellow, 6 cyan, 7 magenta, 8 rainbow
  uint8_t ledLvl = 100;     // LED brightness in percent
} conf;

// ------------------------------ Weather shared state (the task is further below) ------------------------------
SemaphoreHandle_t wxLock = nullptr;
Weather wx;                                          // guarded by wxLock
Loc loc = {21.0285f, 105.8542f, "Hanoi", true};      // guarded by wxLock
char wxQuery[40] = "";                               // guarded by wxLock
volatile uint32_t wxVersion = 0;   // bumped whenever the weather page must be redrawn
volatile int wxState = 0;          // 0 offline, 1 loading, 2 ok, 3 error
volatile int wxErr = 0;            // 1 = city not found, 2 = network
volatile bool wxReq = true, geoReq = false, wxResolve = true, locDirty = false, wxValid = false;
inline void wxBump() { wxVersion = wxVersion + 1; }

// ------------------------------ Hotspot + web server state ------------------------------
WebServer web(80);
String apSsid = "CYD-Clock";
bool apActive = false;
bool apJustStarted = false;
uint32_t staLostMs = 0, staOkSince = 0;
int wcState = 0;                 // web Wi-Fi connect: 0 idle, 1 connecting, 2 connected, 3 failed
String wcSsid, wcPass;
uint32_t wcStart = 0;
bool wcReq = false;
int webScan = 0;                 // 0 idle, 1 scanning (for the web page)
String apNewPass;
bool apPassReq = false;
uint32_t apPassAt = 0;

void saveSettings() {
  prefs.begin("cydclock", false);
  prefs.putString("ssid", conf.ssid);
  prefs.putString("pass", conf.pass);
  prefs.putInt("tz", conf.tzMin);
  prefs.putBool("h24", conf.h24);
  prefs.putBool("secs", conf.showSec);
  prefs.putUChar("face", conf.face);
  prefs.putUChar("lang", conf.lang);
  prefs.putUChar("bright", conf.bright);
  prefs.putUChar("accent", conf.accent);
  prefs.putBool("inv", conf.invert);
  prefs.putBool("flip", conf.flip);
  prefs.putBool("st", conf.st7789);
  prefs.putUChar("theme", conf.theme);
  prefs.putBool("useF", conf.useF);
  prefs.putUChar("autoSw", conf.autoSw);
  prefs.putBool("webOn", conf.webOn);
  prefs.putUChar("apMode", conf.apMode);
  prefs.putString("apPass", conf.apPass);
  prefs.putUChar("ledM", conf.ledMode);
  prefs.putUChar("ledL", conf.ledLvl);
  float la, lo;
  bool au;
  char nm[40];
  if (wxLock) xSemaphoreTake(wxLock, portMAX_DELAY);
  la = loc.lat;
  lo = loc.lon;
  au = loc.autoLoc;
  strlcpy(nm, loc.name, sizeof(nm));
  if (wxLock) xSemaphoreGive(wxLock);
  prefs.putFloat("wlat", la);
  prefs.putFloat("wlon", lo);
  prefs.putBool("wauto", au);
  prefs.putString("wname", nm);
  prefs.end();
}

void loadSettings() {
  prefs.begin("cydclock", false);
  conf.ssid = prefs.getString("ssid", "");
  conf.pass = prefs.getString("pass", "");
  conf.tzMin = prefs.getInt("tz", 420);
  conf.h24 = prefs.getBool("h24", true);
  conf.showSec = prefs.getBool("secs", true);
  conf.face = prefs.getUChar("face", 0);
  conf.lang = prefs.getUChar("lang", 0);
  conf.bright = prefs.getUChar("bright", 200);
  conf.accent = prefs.getUChar("accent", 0) % 8;
  conf.flip = prefs.getBool("flip", false);
  if (prefs.isKey("st")) {
    conf.st7789 = prefs.getBool("st", DEFAULT_ST7789);
    conf.invert = prefs.getBool("inv", DEFAULT_INVERT);
  } else {  // first run of this version: use the defaults for driver + invert
    conf.st7789 = DEFAULT_ST7789;
    conf.invert = DEFAULT_INVERT;
  }
  conf.theme = prefs.getUChar("theme", 0) ? 1 : 0;
  conf.useF = prefs.getBool("useF", false);
  conf.autoSw = prefs.getUChar("autoSw", 15);
  conf.webOn = prefs.getBool("webOn", true);
  conf.apMode = prefs.getUChar("apMode", 0) % 3;
  conf.apPass = prefs.getString("apPass", "cydclock");
  if (conf.apPass.length() < 8) conf.apPass = "cydclock";
  conf.ledMode = prefs.getUChar("ledM", 0) % 9;
  conf.ledLvl = prefs.getUChar("ledL", 100);
  if (conf.ledLvl < 10 || conf.ledLvl > 100) conf.ledLvl = 100;
  loc.lat = prefs.getFloat("wlat", 21.0285f);
  loc.lon = prefs.getFloat("wlon", 105.8542f);
  loc.autoLoc = prefs.getBool("wauto", true);
  String wn = prefs.getString("wname", "Hanoi");
  strlcpy(loc.name, wn.c_str(), sizeof(loc.name));
  prefs.end();
}

void applyTheme() {
  if (conf.theme == 0) {
    COL_BG = C565(0x0A0E1A);  COL_CARD = C565(0x131A2B);  COL_CARD2 = C565(0x1C2640);
    COL_GHOST = C565(0x1A2338);  COL_TRACK = C565(0x26324D);  COL_TEXT = C565(0xF1F5F9);
    COL_MUTED = C565(0x7C8AA5);  COL_OK = C565(0x4ADE80);  COL_BAD = C565(0xF87171);
    COL_SHADOW = C565(0x080B14);
    IC_SUN = C565(0xFACC15);  IC_MOON = C565(0xFDE68A);  IC_CLOUD = C565(0xDCE4F0);
    IC_CLOUD2 = C565(0x5B6B8A);  IC_RAIN = C565(0x38BDF8);  IC_SNOW = C565(0xE0F2FE);
    IC_BOLT = C565(0xFACC15);
    memcpy(ACCENTS, ACCENTS_D, sizeof(ACCENTS));
  } else {
    COL_BG = C565(0xE9EEF6);  COL_CARD = C565(0xFFFFFF);  COL_CARD2 = C565(0xDCE3EF);
    COL_GHOST = C565(0xEDF1F7);  COL_TRACK = C565(0xD3DBE8);  COL_TEXT = C565(0x0F172A);
    COL_MUTED = C565(0x64748B);  COL_OK = C565(0x16A34A);  COL_BAD = C565(0xDC2626);
    COL_SHADOW = C565(0xBAC4D6);
    IC_SUN = C565(0xF59E0B);  IC_MOON = C565(0xF59E0B);  IC_CLOUD = C565(0xA9B6CB);
    IC_CLOUD2 = C565(0xCDD6E4);  IC_RAIN = C565(0x0EA5E9);  IC_SNOW = C565(0x7DD3FC);
    IC_BOLT = C565(0xF59E0B);
    memcpy(ACCENTS, ACCENTS_L, sizeof(ACCENTS));
  }
  ACC = ACCENTS[conf.accent % 8];
  ACC_DIM = mix565(ACC, COL_BG, 150);
  lcd.setBaseColor(COL_BG);   // background used for anti-aliased edges (panel is not readable)
  rmPalette();
}

void setAccent(uint8_t i) {
  conf.accent = i % 8;
  ACC = ACCENTS[conf.accent];
  ACC_DIM = mix565(ACC, COL_BG, 150);
  rmPalette();
}

// ------------------------------ Strings (EN / VI no diacritics) ------------------------------
enum StrId {
  S_SETTINGS, S_WIFI, S_TZ, S_TIMEFMT, S_SECONDS, S_FACE, S_LANG, S_BRIGHT, S_ACCENT,
  S_INVERT, S_FLIP, S_CALIB, S_RESTART, S_NOTCONN, S_DIGITAL, S_ANALOG, S_RESCAN,
  S_SCANNING, S_NONET, S_PASSFOR, S_CANCEL, S_CONNECT, S_CONNECTING, S_FAILED,
  S_CONNECTED, S_NOSYNC, S_SYNCED, S_YES, S_NO, S_FORGET, S_RESTARTQ, S_NOTIME,
  S_CONNWIFI, S_UTCOFFSET, S_TAPCORNERS, S_RUN, S_DRIVER,
  S_THEME, S_DARK, S_LIGHT, S_UNITS, S_CELSIUS, S_FAHR, S_CITY, S_AUTOSW, S_OFF,
  S_FEELS, S_HUMID, S_WIND, S_LOADINGW, S_NOWX, S_CITYNF, S_CITYHINT, S_SEARCH, S_AUTOLOC,
  S_NEEDWIFI, S_HI, S_LO,
  C_CLEAR, C_MCLEAR, C_PCLOUD, C_OVER, C_FOG, C_DRIZZLE, C_RAIN, C_HRAIN, C_SNOW, C_SHOWER, C_STORM,
  S_WEB, S_HOTSPOT, S_APPASS, S_ON, S_ALWAYS, S_SAVE, S_NEWAPPASS,
  S_SU_TITLE, S_SU_JOIN, S_SU_PASS, S_SU_OPEN, S_SU_HINT,
  S_LED, S_LEDLVL,
  S_COUNT
};

const char* const STR[S_COUNT][2] = {
  {"Settings", "Cai dat"},
  {"Wi-Fi", "Wi-Fi"},
  {"Time zone", "Mui gio"},
  {"Time format", "Dinh dang gio"},
  {"Show seconds", "Hien thi giay"},
  {"Clock face", "Mat dong ho"},
  {"Language", "Ngon ngu"},
  {"Brightness", "Do sang"},
  {"Accent color", "Mau chu dao"},
  {"Invert colors", "Dao mau"},
  {"Flip screen", "Lat man hinh"},
  {"Calibrate touch", "Chinh cam ung"},
  {"Restart", "Khoi dong lai"},
  {"Not connected", "Chua ket noi"},
  {"Digital", "So"},
  {"Analog", "Kim"},
  {"Rescan", "Quet lai"},
  {"Scanning...", "Dang quet..."},
  {"No networks found", "Khong thay mang"},
  {"Password for", "Mat khau cho"},
  {"Cancel", "Huy"},
  {"Connect", "Ket noi"},
  {"Connecting...", "Dang ket noi..."},
  {"Failed - wrong password?", "That bai - sai mat khau?"},
  {"Connected", "Da ket noi"},
  {"No sync", "Chua sync"},
  {"Synced", "Da sync"},
  {"Yes", "Co"},
  {"No", "Khong"},
  {"Forget this network?", "Quen mang nay?"},
  {"Restart device?", "Khoi dong lai?"},
  {"No time", "Chua co gio"},
  {"Connect Wi-Fi", "Hay ket noi Wi-Fi"},
  {"UTC offset", "Lech gio UTC"},
  {"Touch the corners", "Cham vao cac goc"},
  {"Run", "Chay"},
  {"Display driver", "Driver man hinh"},
  {"Theme", "Giao dien"},
  {"Dark", "Toi"},
  {"Light", "Sang"},
  {"Temperature", "Nhiet do"},
  {"Celsius", "Do C"},
  {"Fahrenheit", "Do F"},
  {"Weather city", "TP thoi tiet"},
  {"Auto switch", "Tu dong chuyen"},
  {"Off", "Tat"},
  {"Feels like", "Cam giac"},
  {"Humidity", "Do am"},
  {"Wind", "Gio"},
  {"Loading weather...", "Dang tai thoi tiet..."},
  {"No weather data", "Chua co du lieu"},
  {"City not found", "Khong thay thanh pho"},
  {"City (empty = auto)", "Ten TP (trong = tu dong)"},
  {"Search", "Tim"},
  {"Auto", "Tu dong"},
  {"Connect Wi-Fi for weather", "Ket noi Wi-Fi de xem"},
  {"H", "C"},
  {"L", "T"},
  {"Clear", "Troi quang"},
  {"Mostly clear", "It may"},
  {"Partly cloudy", "Co may"},
  {"Overcast", "Nhieu may"},
  {"Fog", "Suong mu"},
  {"Drizzle", "Mua phun"},
  {"Rain", "Mua"},
  {"Heavy rain", "Mua to"},
  {"Snow", "Tuyet"},
  {"Showers", "Mua rao"},
  {"Storm", "Giong bao"},
  {"Remote web", "Web dieu khien"},
  {"Hotspot", "Phat Wi-Fi"},
  {"Hotspot password", "Mat khau hotspot"},
  {"On", "Bat"},
  {"Always on", "Luon bat"},
  {"Save", "Luu"},
  {"New password (8+)", "Mat khau moi (8+)"},
  {"Setup mode", "Che do cai dat"},
  {"Join this Wi-Fi", "Ket noi vao Wi-Fi nay"},
  {"Password", "Mat khau"},
  {"Then open in a browser", "Roi mo tren trinh duyet"},
  {"or use Settings > Wi-Fi", "hoac Cai dat > Wi-Fi"},
  {"RGB light", "Den RGB"},
  {"Light level", "Do sang den"}
};
inline const char* tr(int id) { return STR[id][conf.lang ? 1 : 0]; }

const char* const DAYS[2][7] = {
  {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"},
  {"Chu Nhat", "Thu Hai", "Thu Ba", "Thu Tu", "Thu Nam", "Thu Sau", "Thu Bay"}
};
const char* const MONS[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                              "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
const char* const DSHORT[2][7] = {
  {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"},
  {"CN", "T2", "T3", "T4", "T5", "T6", "T7"}
};

// ------------------------------ State ------------------------------
Screen screen = SCR_HOME;
bool needFull = true;
int settingsPage = 0;
bool analogOk = false;
float timeScale = 1.4f;
const int HOME_PAGES = 2;      // 0 = clock, 1 = weather
int homePage = 0;
uint32_t pageSince = 0;        // when the current page was shown / last touched

// ------------------------------ Drawing helpers ------------------------------

void field(Gfx* g, int x, int y, int w, int h, uint16_t bg, const char* s,
           const lgfx::IFont* f, uint16_t fg, Align a = AL_L, float sc = 1.0f) {
  g->fillRect(x, y, w, h, bg);
  g->setFont(f);
  g->setTextSize(sc);
  g->setTextColor(fg);
  g->setTextDatum(a == AL_L ? lgfx::textdatum_t::middle_left
                : a == AL_C ? lgfx::textdatum_t::middle_center
                            : lgfx::textdatum_t::middle_right);
  int tx = (a == AL_L) ? x : (a == AL_C) ? x + w / 2 : x + w;
  g->drawString(s, tx, y + h / 2);
}

String fitText(const String& s, int maxW, const lgfx::IFont* f) {
  tft.setFont(f);
  tft.setTextSize(1.0f);
  if (tft.textWidth(s.c_str()) <= maxW) return s;
  String r = s;
  while (r.length() > 1 && tft.textWidth((r + "...").c_str()) > maxW) r.remove(r.length() - 1);
  return r + "...";
}

void polar(float cx, float cy, float r, float deg, float& x, float& y) {
  float a = deg * 0.0174532925f;
  x = cx + r * sinf(a);
  y = cy - r * cosf(a);
}

// LovyanGFX wedge lines take integer end points: round instead of truncating
inline void wedge(lgfx::LGFXBase* g, float x0, float y0, float x1, float y1, float r0, float r1, uint16_t c) {
  g->drawWedgeLine((int32_t)lroundf(x0), (int32_t)lroundf(y0), (int32_t)lroundf(x1), (int32_t)lroundf(y1), r0, r1, c);
}
inline void wedge(Gfx* g, float x0, float y0, float x1, float y1, float r0, float r1, uint16_t c) {
  g->drawWedgeLine((int)lroundf(x0), (int)lroundf(y0), (int)lroundf(x1), (int)lroundf(y1), r0, r1, c);
}

// anti-aliased shapes blend with this colour: set it to what is behind the shape
inline void setBase(uint16_t c) { lcd.setBaseColor(c); }

void progressBar(int x, int y, int w, int h, int val, int total, uint16_t col, uint16_t track) {
  tft.fillRoundRect(x, y, w, h, h / 2, track);
  int fw = (w * val) / (total ? total : 1);
  if (fw >= h) tft.fillRoundRect(x, y, fw, h, h / 2, col);
  else if (fw > 0) tft.fillRect(x, y, fw, h, col);
}

int rssiLevel(int r) { return r > -55 ? 4 : r > -65 ? 3 : r > -75 ? 2 : 1; }

int wifiLevel() {
  if (WiFi.status() != WL_CONNECTED) return 0;
  return rssiLevel(WiFi.RSSI());
}

void drawBars(int x, int y, int lv) {
  for (int i = 0; i < 4; i++) {
    int h = 4 + i * 3;
    tft.fillRoundRect(x + i * 5, y + 13 - h, 3, h, 1, (lv > i) ? ACC : COL_TRACK);
  }
}

void drawGear(int cx, int cy, uint16_t col, uint16_t bg) {
  setBase(bg);
  for (int i = 0; i < 8; i++) {
    float x1, y1, x2, y2;
    polar(cx, cy, 6, i * 45, x1, y1);
    polar(cx, cy, 10, i * 45, x2, y2);
    wedge(&tft, x1, y1, x2, y2, 2.0f, 2.0f, col);
  }
  tft.fillSmoothCircle(cx, cy, 7, col);
  tft.fillSmoothCircle(cx, cy, 3, bg);
  setBase(COL_BG);
}

String lastHdrSsid = "";
int lastHdrLevel = -1;

String cityName();

bool hdrBad() { return homePage == 1 && wxState == 3 && wxErr == 1; }

String hdrText() {
  if (homePage == 1) {
    if (hdrBad()) return String(tr(S_CITYNF));
    return cityName();
  }
  return wifiLevel() ? WiFi.SSID() : String(tr(S_NOTCONN));
}

const uint8_t LED_RGB[9][3] = {{0, 0, 0}, {255, 255, 255}, {255, 0, 0}, {0, 255, 0}, {0, 0, 255},
                               {255, 170, 0}, {0, 255, 255}, {255, 0, 255}, {0, 0, 0}};
uint8_t ledLast = 1;   // mode the quick button switches back on to

void drawBulb() {   // quick LED button in the header
  const int cx = 224, cy = 17;
  bool on = conf.ledMode != 0;
  uint16_t col = COL_MUTED;
  if (on) {
    const uint8_t* c = LED_RGB[conf.ledMode % 9];
    col = (conf.ledMode == 8) ? ACC : (uint16_t)(((c[0] & 0xF8) << 8) | ((c[1] & 0xFC) << 3) | (c[2] >> 3));
  }
  setBase(COL_BG);
  tft.fillRect(cx - 14, 0, 28, 34, COL_BG);
  if (on) tft.fillSmoothCircle(cx, cy - 2, 10, COL_CARD);
  tft.fillSmoothCircle(cx, cy - 3, 6, col);
  if (!on) tft.fillSmoothCircle(cx, cy - 3, 4, COL_BG);
  tft.fillRoundRect(cx - 3, cy + 3, 6, 3, 1, col);
  tft.fillRoundRect(cx - 2, cy + 7, 4, 2, 1, col);
  setBase(COL_BG);
}

void drawHeader() {
  tft.fillRect(0, 0, 320, 34, COL_BG);
  int lv = wifiLevel();
  drawBars(12, 10, lv);
  if (lv == 0) wedge(&tft, 10, 23, 32, 9, 1.2f, 1.2f, COL_BAD);
  String name = hdrText();
  String t = fitText(name, 150, homePage == 1 ? F_B9 : F_R9);
  if (homePage == 1) field(&tft, 40, 4, 160, 26, COL_BG, t.c_str(), F_B9, hdrBad() ? COL_BAD : COL_TEXT, AL_L);
  else field(&tft, 40, 4, 160, 26, COL_BG, t.c_str(), F_R9, COL_MUTED, AL_L);
  drawBulb();
  // page dots
  int np = pageCount();
  for (int i = 0; i < np; i++)
    tft.fillSmoothCircle(270 - (np - 1 - i) * 12, 17, i == homePage ? 4 : 3, i == homePage ? ACC : COL_TRACK);
  tft.fillSmoothCircle(296, 17, 16, COL_CARD);
  drawGear(296, 17, COL_TEXT, COL_CARD);
  lastHdrSsid = name;
  lastHdrLevel = lv;
}

void topBar(const char* title) {
  tft.fillRect(0, 0, 320, 36, COL_BG);
  wedge(&tft, 24, 10, 15, 18, 1.7f, 1.7f, COL_TEXT);
  wedge(&tft, 15, 18, 24, 26, 1.7f, 1.7f, COL_TEXT);
  field(&tft, 38, 0, 150, 36, COL_BG, title, F_B12, COL_TEXT, AL_L);
}

String tzLabel() {
  int m = conf.tzMin;
  char sign = m < 0 ? '-' : '+';
  int a = abs(m);
  char b[20];
  if (a % 60 == 0) snprintf(b, sizeof(b), "UTC%c%d", sign, a / 60);
  else snprintf(b, sizeof(b), "UTC%c%d:%02d", sign, a / 60, a % 60);
  return String(b);
}

void applyTz() {
  configTime((long)conf.tzMin * 60, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
}

// ------------------------------ Back RGB LED (CYD: R=GPIO4, G=GPIO16, B=GPIO17, active LOW) ------------------------------
const uint8_t LED_PIN[3] = {4, 16, 17};

void ledOut(int r, int g, int b) {
  int v[3] = {r, g, b};
  for (int i = 0; i < 3; i++) {
    int d = v[i] * v[i] / 255;                 // gamma so low levels look smooth
    d = d * conf.ledLvl / 100;
    uint32_t duty = 255 - constrain(d, 0, 255);   // active low
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcWrite(LED_PIN[i], duty);
#else
    ledcWrite(1 + i, duty);
#endif
  }
}

void ledInit() {
  for (int i = 0; i < 3; i++) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(LED_PIN[i], 5000, 8);
#else
    ledcSetup(1 + i, 5000, 8);
    ledcAttachPin(LED_PIN[i], 1 + i);
#endif
  }
  ledOut(0, 0, 0);
}

void ledApply() {
  if (conf.ledMode) ledLast = conf.ledMode;
  const uint8_t* c = LED_RGB[conf.ledMode % 9];
  ledOut(c[0], c[1], c[2]);
}

void ledTick() {   // rainbow animation
  static uint32_t t = 0;
  static float hue = 0;
  if (conf.ledMode != 8 || millis() - t < 30) return;
  t = millis();
  hue += 3;
  if (hue >= 360) hue -= 360;
  float h = hue / 60.0f;
  int i = (int)h;
  float f = h - i;
  int q = (int)(255 * (1 - f)), tt = (int)(255 * f);
  switch (i % 6) {
    case 0: ledOut(255, tt, 0); break;
    case 1: ledOut(q, 255, 0); break;
    case 2: ledOut(0, 255, tt); break;
    case 3: ledOut(0, q, 255); break;
    case 4: ledOut(tt, 0, 255); break;
    default: ledOut(255, 0, q); break;
  }
}

// ------------------------------ Touch ------------------------------
bool readTouch(int& x, int& y) {
  if (rmTouch && millis() - rmTouchMs < 600) {   // pressed on the web page
    x = rmTx;
    y = rmTy;
    return true;
  }
  int32_t tx, ty;
  if (lcd.getTouch(&tx, &ty)) {
    x = tx;
    y = ty;
    return true;
  }
  return false;
}

void waitRelease() {
  uint32_t t = millis();
  int x, y;
  while (millis() - t < 120) {
    if (readTouch(x, y)) t = millis();
    delay(8);
  }
}

// calibration is stored per driver + rotation (a different driver changes the touch mapping)
const char* calKey() {
  // (the "b" keys for the un-flipped rotation replace an old, wrong calibration -> asks once to tap the corners)
  if (conf.st7789) return conf.flip ? "tcs3" : "tcs1b";
  return conf.flip ? "tci3" : "tci1b";
}

void runCalibration() {
  uint16_t p[8];
  tft.fillScreen(COL_BG);
  field(&tft, 0, 90, 320, 30, COL_BG, tr(S_TAPCORNERS), F_B12, COL_TEXT, AL_C);
  delay(1200);
  lcd.calibrateTouch(p, ACC, COL_BG, 20);
  lcd.setTouchCalibrate(p);
  prefs.begin("cydclock", false);
  prefs.putBytes(calKey(), p, sizeof(p));
  prefs.end();
  waitRelease();
}

void applyRotation() {
  lcd.setRotation(conf.flip ? 3 : 1);
  uint16_t p[8];
  prefs.begin("cydclock", true);
  size_t n = prefs.getBytes(calKey(), p, sizeof(p));
  prefs.end();
  if (n == sizeof(p)) lcd.setTouchCalibrate(p);
  else runCalibration();
}

bool confirmDialog(const char* msg) {
  tft.fillRoundRect(30, 60, 260, 120, 16, COL_CARD2);
  tft.drawRoundRect(30, 60, 260, 120, 16, COL_TRACK);
  field(&tft, 40, 72, 240, 44, COL_CARD2, msg, F_B9, COL_TEXT, AL_C);
  tft.fillRoundRect(46, 126, 108, 38, 12, COL_TRACK);
  tft.fillRoundRect(166, 126, 108, 38, 12, ACC);
  tft.setFont(F_B9);
  tft.setTextSize(1.0f);
  tft.setTextDatum(lgfx::textdatum_t::middle_center);
  tft.setTextColor(COL_TEXT);
  tft.drawString(tr(S_NO), 100, 145);
  tft.setTextColor(COL_BG);
  tft.drawString(tr(S_YES), 220, 145);
  waitRelease();
  while (true) {
    int x, y;
    if (readTouch(x, y) && y >= 126 && y <= 164) {
      if (x >= 46 && x <= 154) { waitRelease(); return false; }
      if (x >= 166 && x <= 274) { waitRelease(); return true; }
    }
    web.handleClient();   // keep the remote page alive while a dialog is open
    delay(15);
  }
}

// ------------------------------ Weather: network (runs as a task on core 0) ------------------------------
float jOr(float v) { return isnan(v) ? 0.0f : v; }

// number after  "key":  searching from position `from`
float jNum(const String& s, const char* key, int from) {
  String k = String("\"") + key + "\":";
  int i = s.indexOf(k, from);
  if (i < 0) return NAN;
  return (float)atof(s.c_str() + i + k.length());
}

// n-th number of  "key":[a,b,c]
float jArr(const String& s, const char* key, int from, int n) {
  String k = String("\"") + key + "\":[";
  int i = s.indexOf(k, from);
  if (i < 0) return NAN;
  i += k.length();
  for (int c = 0; c < n; c++) {
    i = s.indexOf(',', i);
    if (i < 0) return NAN;
    i++;
  }
  return (float)atof(s.c_str() + i);
}

String jStr(const String& s, const char* key, int from) {
  String k = String("\"") + key + "\":\"";
  int i = s.indexOf(k, from);
  if (i < 0) return "";
  i += k.length();
  int e = s.indexOf('"', i);
  if (e < 0) return "";
  return s.substring(i, e);
}

// UTF-8 -> plain ASCII (the GFX fonts have no accents): "Ha Noi" -> "Ha Noi", "Hà Nội" -> "Ha Noi"
String asciiFold(const String& in) {
  static const char* L1U = "AAAAAAACEEEEIIIIDNOOOOO*OUUUUYTs";   // U+00C0..U+00DF
  static const char* L1L = "aaaaaaaceeeeiiiidnooooo/ouuuuyty";   // U+00E0..U+00FF
  String out;
  const uint8_t* p = (const uint8_t*)in.c_str();
  while (*p) {
    uint32_t cp = p[0];
    int n = 1;
    if (cp >= 0xF0) { cp &= 0x07; n = 4; }
    else if (cp >= 0xE0) { cp &= 0x0F; n = 3; }
    else if (cp >= 0xC0) { cp &= 0x1F; n = 2; }
    else if (cp >= 0x80) { p++; continue; }
    int used = 1;
    for (; used < n; used++) {
      if ((p[used] & 0xC0) != 0x80) break;
      cp = (cp << 6) | (p[used] & 0x3F);
    }
    p += used;
    if (used < n) continue;
    char c = 0;
    if (cp < 0x80) c = (char)cp;
    else if (cp >= 0xC0 && cp <= 0xDF) c = L1U[cp - 0xC0];
    else if (cp >= 0xE0 && cp <= 0xFF) c = L1L[cp - 0xE0];
    else if (cp == 0x102) c = 'A';
    else if (cp == 0x103) c = 'a';
    else if (cp == 0x110) c = 'D';
    else if (cp == 0x111) c = 'd';
    else if (cp == 0x128) c = 'I';
    else if (cp == 0x129) c = 'i';
    else if (cp == 0x168) c = 'U';
    else if (cp == 0x169) c = 'u';
    else if (cp == 0x1A0 || cp == 0x1A1) c = (cp & 1) ? 'o' : 'O';
    else if (cp == 0x1AF || cp == 0x1B0) c = (cp & 1) ? 'u' : 'U';
    else if (cp >= 0x1EA0 && cp <= 0x1EF9) {
      char b = 'Y';
      if (cp <= 0x1EB7) b = 'A';
      else if (cp <= 0x1EC7) b = 'E';
      else if (cp <= 0x1ECB) b = 'I';
      else if (cp <= 0x1EE3) b = 'O';
      else if (cp <= 0x1EF1) b = 'U';
      c = (cp & 1) ? (char)(b + 32) : b;
    }
    if (c >= 32 && c < 127) out += c;
  }
  return out;
}

bool httpGet(const String& url, String& out) {
  bool https = url.startsWith("https");
  HTTPClient http;
  http.setConnectTimeout(6000);
  http.setTimeout(8000);
  http.useHTTP10(true);
  WiFiClientSecure sec;
  WiFiClient plain;
  bool began;
  if (https) {
    sec.setInsecure();
    began = http.begin(sec, url);
  } else {
    began = http.begin(plain, url);
  }
  if (!began) return false;
  int code = http.GET();
  bool ok = false;
  if (code == 200) {
    out = http.getString();
    ok = out.length() > 0;
  }
  http.end();
  return ok;
}

bool geocode(const char* q) {
  String enc;
  for (const char* p = q; *p; p++) {
    char c = *p;
    if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.') enc += c;
    else if (c == ' ') enc += "%20";
    else {
      char b[4];
      snprintf(b, sizeof(b), "%%%02X", (unsigned char)c);
      enc += b;
    }
  }
  String url = "https://geocoding-api.open-meteo.com/v1/search?count=1&language=en&format=json&name=" + enc;
  String body;
  if (!httpGet(url, body)) { wxErr = 2; return false; }
  int r = body.indexOf("\"results\":[");
  if (r < 0) { wxErr = 1; return false; }
  float lat = jNum(body, "latitude", r), lon = jNum(body, "longitude", r);
  if (isnan(lat) || isnan(lon)) { wxErr = 1; return false; }
  String name = asciiFold(jStr(body, "name", r));
  String cc = jStr(body, "country_code", r);
  if (name.length() == 0) name = q;
  if (cc.length()) name += ", " + cc;
  xSemaphoreTake(wxLock, portMAX_DELAY);
  loc.lat = lat;
  loc.lon = lon;
  loc.autoLoc = false;
  strlcpy(loc.name, name.c_str(), sizeof(loc.name));
  xSemaphoreGive(wxLock);
  locDirty = true;
  return true;
}

bool resolveIp() {
  String body;
  if (!httpGet("http://ip-api.com/json/?fields=status,city,countryCode,lat,lon", body)) return false;
  if (body.indexOf("\"success\"") < 0) return false;
  float lat = jNum(body, "lat", 0), lon = jNum(body, "lon", 0);
  if (isnan(lat) || isnan(lon)) return false;
  String name = asciiFold(jStr(body, "city", 0));
  if (name.length() == 0) name = "Auto";
  xSemaphoreTake(wxLock, portMAX_DELAY);
  loc.lat = lat;
  loc.lon = lon;
  strlcpy(loc.name, name.c_str(), sizeof(loc.name));
  xSemaphoreGive(wxLock);
  locDirty = true;
  return true;
}

bool fetchWeather(float lat, float lon) {
  String url = String("https://api.open-meteo.com/v1/forecast?latitude=") + String(lat, 4) +
               "&longitude=" + String(lon, 4) +
               "&current=temperature_2m,relative_humidity_2m,apparent_temperature,is_day,weather_code,wind_speed_10m"
               "&daily=weather_code,temperature_2m_max,temperature_2m_min&timezone=auto&forecast_days=4";
  String body;
  if (!httpGet(url, body)) return false;
  int c = body.indexOf("\"current\":{");
  int d = body.indexOf("\"daily\":{");
  if (c < 0 || d < 0) return false;
  Weather w;
  float t = jNum(body, "temperature_2m", c);
  if (isnan(t)) return false;
  w.temp = t;
  w.feels = jOr(jNum(body, "apparent_temperature", c));
  w.hum = (int)lroundf(jOr(jNum(body, "relative_humidity_2m", c)));
  w.isDay = jOr(jNum(body, "is_day", c)) > 0.5f;
  w.code = (int)lroundf(jOr(jNum(body, "weather_code", c)));
  w.wind = jOr(jNum(body, "wind_speed_10m", c));
  w.hi = jOr(jArr(body, "temperature_2m_max", d, 0));
  w.lo = jOr(jArr(body, "temperature_2m_min", d, 0));
  for (int k = 0; k < 3; k++) {
    w.dCode[k] = (int)lroundf(jOr(jArr(body, "weather_code", d, k + 1)));
    w.dHi[k] = jOr(jArr(body, "temperature_2m_max", d, k + 1));
    w.dLo[k] = jOr(jArr(body, "temperature_2m_min", d, k + 1));
  }
  w.valid = true;
  xSemaphoreTake(wxLock, portMAX_DELAY);
  wx = w;
  xSemaphoreGive(wxLock);
  wxValid = true;
  return true;
}

void wxTask(void*) {
  uint32_t lastTry = 0, lastOk = 0;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(300));
    if (WiFi.status() != WL_CONNECTED) {
      if (wxState != 0) { wxState = 0; wxBump(); }
      continue;
    }
    uint32_t now = millis();
    bool due = wxReq || geoReq || (now - lastTry > (lastOk ? 20UL * 60UL * 1000UL : 30UL * 1000UL));
    if (!due) continue;
    wxReq = false;
    lastTry = now;
    wxState = 1;
    wxErr = 0;
    if (!wxValid) wxBump();
    if (geoReq) {
      geoReq = false;
      char q[40];
      xSemaphoreTake(wxLock, portMAX_DELAY);
      strlcpy(q, wxQuery, sizeof(q));
      xSemaphoreGive(wxLock);
      if (!geocode(q)) { wxState = 3; wxBump(); continue; }
      wxResolve = false;
    } else if (wxResolve) {
      xSemaphoreTake(wxLock, portMAX_DELAY);
      bool a = loc.autoLoc;
      xSemaphoreGive(wxLock);
      if (!a || resolveIp()) wxResolve = false;
    }
    float lat, lon;
    xSemaphoreTake(wxLock, portMAX_DELAY);
    lat = loc.lat;
    lon = loc.lon;
    xSemaphoreGive(wxLock);
    if (fetchWeather(lat, lon)) {
      wxState = 2;
      lastOk = millis();
    } else {
      wxState = 3;
      if (!wxErr) wxErr = 2;
    }
    wxBump();
  }
}

String cityName() {
  char nm[40];
  xSemaphoreTake(wxLock, portMAX_DELAY);
  strlcpy(nm, loc.name, sizeof(nm));
  xSemaphoreGive(wxLock);
  return String(nm);
}

String cityRowLabel() {
  char nm[40];
  bool au;
  xSemaphoreTake(wxLock, portMAX_DELAY);
  strlcpy(nm, loc.name, sizeof(nm));
  au = loc.autoLoc;
  xSemaphoreGive(wxLock);
  if (au) return String(tr(S_AUTOLOC)) + ": " + nm;
  return String(nm);
}

// called from the keyboard: empty text = automatic location (by IP)
void submitCity(const String& q) {
  String t = q;
  t.trim();
  xSemaphoreTake(wxLock, portMAX_DELAY);
  if (t.length() == 0) {
    loc.autoLoc = true;
    wxResolve = true;
  } else {
    strlcpy(wxQuery, t.c_str(), sizeof(wxQuery));
    geoReq = true;
  }
  xSemaphoreGive(wxLock);
  wxReq = true;
  saveSettings();
}

// ------------------------------ Home: shared ------------------------------
int lH = -1, lM = -1, lS = -1, lD = -1;
bool lSync = false, lColon = false;
uint32_t lHdrMs = 0, lDialMs = 0;

void resetHomeState() {
  lH = lM = lS = lD = -1;
  lSync = false;
  lColon = false;
  lHdrMs = 0;
  lDialMs = 0;
}

void goHome() {
  screen = SCR_HOME;
  needFull = true;
  pageSince = millis();
}

void dayDateStrings(const tm& t, bool synced, String& day, String& date) {
  if (!synced) {
    day = tr(S_NOTIME);
    date = tr(S_CONNWIFI);
    return;
  }
  day = DAYS[conf.lang ? 1 : 0][t.tm_wday];
  char b[28];
  if (conf.lang) snprintf(b, sizeof(b), "%02d/%02d/%04d", t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
  else snprintf(b, sizeof(b), "%02d %s %04d", t.tm_mday, MONS[t.tm_mon], t.tm_year + 1900);
  date = b;
}

// ------------------------------ Home: digital ------------------------------

TimeMetrics timeMetrics() {
  tft.setFont(F_7SEG);
  tft.setTextSize(timeScale);
  TimeMetrics m;
  m.wHH = tft.textWidth("88");
  m.wC = tft.textWidth(":");
  int tot = m.wHH * 2 + m.wC;
  m.x0 = 140 - tot / 2;
  m.y = 96 - tft.fontHeight() / 2;
  return m;
}

void calcTimeScale() {
  tft.setFont(F_7SEG);
  for (float s = 2.2f; s >= 0.8f; s -= 0.1f) {
    tft.setTextSize(s);
    if (tft.textWidth("88:88") <= 226) {
      timeScale = s;
      return;
    }
  }
  timeScale = 0.8f;
}

void drawDigitalFull() {
  tft.fillScreen(COL_BG);
  drawHeader();
  tft.fillRoundRect(10, 38, 300, 140, 18, COL_CARD);
  tft.fillRoundRect(10, 184, 196, 52, 14, COL_CARD);
  tft.fillRoundRect(214, 184, 96, 52, 14, COL_CARD);
}

void drawHHMM(const char* hh, const char* mm) {
  TimeMetrics m = timeMetrics();
  tft.setTextDatum(lgfx::textdatum_t::top_left);
  tft.setTextColor(COL_GHOST, COL_CARD);
  tft.drawString("88", m.x0, m.y);
  tft.drawString("88", m.x0 + m.wHH + m.wC, m.y);
  tft.setTextColor(COL_TEXT);
  tft.drawString(hh, m.x0, m.y);
  tft.drawString(mm, m.x0 + m.wHH + m.wC, m.y);
}

void drawColon(bool on) {
  TimeMetrics m = timeMetrics();
  tft.setTextDatum(lgfx::textdatum_t::top_left);
  tft.setTextColor(COL_GHOST, COL_CARD);
  tft.drawString(":", m.x0 + m.wHH, m.y);
  if (on) {
    tft.setTextColor(ACC);
    tft.drawString(":", m.x0 + m.wHH, m.y);
  }
}

void drawSecsDigital(int sec, bool synced) {
  if (!conf.showSec) {
    tft.fillRect(252, 64, 50, 28, COL_CARD);
    tft.fillRect(18, 142, 284, 16, COL_CARD);
    return;
  }
  char b[4];
  if (synced) snprintf(b, sizeof(b), "%02d", sec);
  else strcpy(b, "--");
  field(&tft, 252, 64, 50, 28, COL_CARD, b, F_B12, ACC, AL_R);
  progressBar(24, 148, 272, 6, synced ? sec + 1 : 0, 60, ACC, COL_TRACK);
}

void drawDigitalInfo(const tm& t, bool synced) {
  String day, date;
  dayDateStrings(t, synced, day, date);
  field(&tft, 24, 189, 176, 24, COL_CARD, day.c_str(), F_B12, COL_TEXT, AL_L);
  field(&tft, 24, 213, 176, 20, COL_CARD, date.c_str(), F_R9, COL_MUTED, AL_L);
  field(&tft, 220, 188, 84, 22, COL_CARD, tzLabel().c_str(), F_B9, COL_TEXT, AL_C);
  setBase(COL_CARD);
  tft.fillSmoothCircle(228, 223, 4, synced ? COL_OK : COL_BAD);
  setBase(COL_BG);
  field(&tft, 238, 213, 68, 20, COL_CARD, synced ? tr(S_SYNCED) : tr(S_NOSYNC), F_R9,
        synced ? COL_OK : COL_BAD, AL_L);
}

void updateDigital(const tm& t, bool synced, long usec) {
  bool minChanged = (t.tm_min != lM) || (t.tm_hour != lH) || (synced != lSync);
  if (minChanged) {
    char hh[4], mm[4];
    if (synced) {
      int hr = t.tm_hour;
      if (!conf.h24) {
        hr %= 12;
        if (hr == 0) hr = 12;
      }
      snprintf(hh, sizeof(hh), "%02d", hr);
      snprintf(mm, sizeof(mm), "%02d", t.tm_min);
    } else {
      strcpy(hh, "--");
      strcpy(mm, "--");
    }
    drawHHMM(hh, mm);
    field(&tft, 252, 94, 50, 22, COL_CARD,
          (synced && !conf.h24) ? (t.tm_hour < 12 ? "AM" : "PM") : "", F_R9, COL_MUTED, AL_R);
    lColon = !lColon;  // force colon redraw below
  }
  if (t.tm_mday != lD || synced != lSync) {
    drawDigitalInfo(t, synced);
    lD = t.tm_mday;
  }
  bool colonOn = !synced || usec < 500000;
  if (colonOn != lColon) {
    drawColon(colonOn);
    lColon = colonOn;
  }
  if (t.tm_sec != lS || synced != lSync) {
    drawSecsDigital(t.tm_sec, synced);
    lS = t.tm_sec;
  }
  lM = t.tm_min;
  lH = t.tm_hour;
  lSync = synced;
}

// ------------------------------ Home: analog ------------------------------
void drawAnalogFull() {
  tft.fillScreen(COL_BG);
  drawHeader();
  tft.fillRoundRect(188, 38, 122, 198, 16, COL_CARD);
  tft.drawFastHLine(200, 136, 98, COL_TRACK);
}

void drawDial(float hDeg, float mDeg, float sDeg) {
  const float C = 86.0f;
  dial.fillScreen(COL_BG);
  dial.fillSmoothCircle(86, 86, 85, ACC_DIM);
  dial.fillSmoothCircle(86, 86, 83, COL_CARD);
  for (int i = 0; i < 60; i++) {
    float x1, y1, x2, y2;
    bool maj = (i % 5 == 0);
    polar(C, C, maj ? 68 : 74, i * 6, x1, y1);
    polar(C, C, 79, i * 6, x2, y2);
    float w = maj ? 1.8f : 0.7f;
    wedge(&dial, x1, y1, x2, y2, w, w, maj ? ACC : COL_MUTED);
  }
  dial.setFont(F_B9);
  dial.setTextSize(1.0f);
  dial.setTextColor(COL_TEXT);
  dial.setTextDatum(lgfx::textdatum_t::middle_center);
  for (int n = 1; n <= 12; n++) {
    float x, y;
    polar(C, C, 54, n * 30, x, y);
    char b[4];
    snprintf(b, sizeof(b), "%d", n);
    dial.drawString(b, (int)(x + 0.5f), (int)(y + 0.5f));
  }
  for (int pass = 0; pass < 2; pass++) {
    float off = pass == 0 ? 2.0f : 0.0f;
    uint16_t cH = pass == 0 ? COL_SHADOW : COL_TEXT;
    uint16_t cM = pass == 0 ? COL_SHADOW : COL_TEXT;
    uint16_t cS = pass == 0 ? COL_SHADOW : ACC;
    float x1, y1, x2, y2;
    polar(C + off, C + off, -8, hDeg, x1, y1);
    polar(C + off, C + off, 38, hDeg, x2, y2);
    wedge(&dial, x1, y1, x2, y2, 3.4f, 2.0f, cH);
    polar(C + off, C + off, -10, mDeg, x1, y1);
    polar(C + off, C + off, 58, mDeg, x2, y2);
    wedge(&dial, x1, y1, x2, y2, 2.8f, 1.4f, cM);
    if (conf.showSec) {
      polar(C + off, C + off, -16, sDeg, x1, y1);
      polar(C + off, C + off, 70, sDeg, x2, y2);
      wedge(&dial, x1, y1, x2, y2, 1.4f, 0.8f, cS);
    }
  }
  dial.fillSmoothCircle(86, 86, 5, ACC);
  dial.fillSmoothCircle(86, 86, 2, COL_CARD);
  dial.pushSprite(8, 49);
  rm.op("D %.1f %.1f %.1f %d", hDeg, mDeg, sDeg, conf.showSec ? 1 : 0);
}

void drawAnalogInfo(const tm& t, bool synced) {
  char hm[8];
  if (synced) {
    int hr = t.tm_hour;
    if (!conf.h24) {
      hr %= 12;
      if (hr == 0) hr = 12;
    }
    snprintf(hm, sizeof(hm), "%02d:%02d", hr, t.tm_min);
  } else {
    strcpy(hm, "--:--");
  }
  field(&tft, 192, 46, 114, 36, COL_CARD, hm, F_B18, COL_TEXT, AL_C);
  field(&tft, 192, 110, 114, 20, COL_CARD,
        (synced && !conf.h24) ? (t.tm_hour < 12 ? "AM" : "PM") : "", F_R9, COL_MUTED, AL_C);
  String day, date;
  dayDateStrings(t, synced, day, date);
  field(&tft, 192, 142, 114, 24, COL_CARD, day.c_str(), F_B9, COL_TEXT, AL_C);
  field(&tft, 192, 166, 114, 20, COL_CARD, date.c_str(), F_R9, COL_MUTED, AL_C);
  field(&tft, 192, 194, 114, 18, COL_CARD, tzLabel().c_str(), F_R9, COL_MUTED, AL_C);
  field(&tft, 192, 212, 114, 20, COL_CARD, synced ? tr(S_SYNCED) : tr(S_NOSYNC), F_R9,
        synced ? COL_OK : COL_BAD, AL_C);
}

void drawSecsAnalog(int sec, bool synced) {
  if (!conf.showSec) {
    tft.fillRect(192, 84, 114, 26, COL_CARD);
    return;
  }
  char b[4];
  if (synced) snprintf(b, sizeof(b), "%02d", sec);
  else strcpy(b, "--");
  field(&tft, 192, 84, 114, 26, COL_CARD, b, F_B12, ACC, AL_C);
}

void updateAnalog(const tm& t, bool synced, long usec) {
  bool minChanged = (t.tm_min != lM) || (t.tm_hour != lH) || (t.tm_mday != lD) || (synced != lSync);
  if (minChanged) {
    drawAnalogInfo(t, synced);
    lD = t.tm_mday;
  }
  if (t.tm_sec != lS || minChanged) {
    drawSecsAnalog(t.tm_sec, synced);
    lS = t.tm_sec;
  }
  uint32_t now = millis();
  if (minChanged || now - lDialMs >= 45) {
    lDialMs = now;
    float frac = usec / 1000000.0f;
    float sFull = t.tm_sec + frac;
    float mFull = t.tm_min + sFull / 60.0f;
    float hFull = (t.tm_hour % 12) + mFull / 60.0f;
    if (!synced) sFull = mFull = hFull = 0;
    drawDial(hFull * 30.0f, mFull * 6.0f, sFull * 6.0f);
  }
  lM = t.tm_min;
  lH = t.tm_hour;
  lSync = synced;
}

// ------------------------------ Weather page ------------------------------
float cvT(float c) { return conf.useF ? c * 1.8f + 32.0f : c; }

String tempStr(float c) {
  char b[10];
  snprintf(b, sizeof(b), "%d", (int)lroundf(cvT(c)));
  return String(b);
}

void drawDeg(int x, int y, int r, uint16_t col) {
  tft.drawCircle(x, y, r, col);
  tft.drawCircle(x, y, r - 1, col);
}

// small bold temperature, left aligned, with degree ring and unit
void drawTempSmall(int x, int cy, float c, uint16_t col) {
  String t = tempStr(c);
  tft.setFont(F_B9);
  tft.setTextSize(1.0f);
  tft.setTextDatum(lgfx::textdatum_t::middle_left);
  tft.setTextColor(col);
  tft.drawString(t.c_str(), x, cy);
  int w = tft.textWidth(t.c_str());
  drawDeg(x + w + 5, cy - 6, 2, col);
  tft.drawString(conf.useF ? "F" : "C", x + w + 10, cy);
}

int wxKind(int code, bool day) {
  if (code == 0 || code == 1) return day ? WK_SUN : WK_MOON;
  if (code == 2) return day ? WK_PCLOUD : WK_PMOON;
  if (code == 3) return WK_CLOUD;
  if (code == 45 || code == 48) return WK_FOG;
  if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) return WK_RAIN;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return WK_SNOW;
  if (code >= 95) return WK_STORM;
  return WK_CLOUD;
}

int wxTextId(int code) {
  if (code == 0) return C_CLEAR;
  if (code == 1) return C_MCLEAR;
  if (code == 2) return C_PCLOUD;
  if (code == 3) return C_OVER;
  if (code == 45 || code == 48) return C_FOG;
  if (code >= 51 && code <= 57) return C_DRIZZLE;
  if (code == 65 || code == 82) return C_HRAIN;
  if (code >= 61 && code <= 67) return C_RAIN;
  if (code == 80 || code == 81) return C_SHOWER;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return C_SNOW;
  if (code >= 95) return C_STORM;
  return C_OVER;
}

// ---- weather icons, drawn from circles / lines so they scale to any size
void wxCloud(float cx, float cy, float u, uint16_t col) {
  int rA = (int)lroundf(9 * u), rB = (int)lroundf(14 * u), rC = (int)lroundf(8 * u);
  int ax = (int)lroundf(cx - 13 * u), ay = (int)lroundf(cy + 3 * u);
  int bx = (int)lroundf(cx + 1 * u), by = (int)lroundf(cy - 5 * u);
  int ex = (int)lroundf(cx + 16 * u), ey = (int)lroundf(cy + 4 * u);
  tft.fillSmoothCircle(ax, ay, rA, col);
  tft.fillSmoothCircle(bx, by, rB, col);
  tft.fillSmoothCircle(ex, ey, rC, col);
  tft.fillRect(ax, ay, ex - ax, rA + 1, col);
}

void wxSun(float cx, float cy, float u, float rr, float r0, float r1, uint16_t col) {
  tft.fillSmoothCircle((int)lroundf(cx), (int)lroundf(cy), (int)lroundf(rr * u), col);
  float w = max(1.0f, 1.7f * u);
  for (int i = 0; i < 8; i++) {
    float x1, y1, x2, y2;
    polar(cx, cy, r0 * u, i * 45, x1, y1);
    polar(cx, cy, r1 * u, i * 45, x2, y2);
    wedge(&tft, x1, y1, x2, y2, w, w, col);
  }
}

void wxMoon(float cx, float cy, float u, float rr, uint16_t col, uint16_t bg) {
  tft.fillSmoothCircle((int)lroundf(cx), (int)lroundf(cy), (int)lroundf(rr * u), col);
  tft.fillSmoothCircle((int)lroundf(cx + rr * 0.55f * u), (int)lroundf(cy - rr * 0.35f * u),
                       (int)lroundf(rr * 0.85f * u), bg);
}

void drawWxIcon(int cx, int cy, int size, int kind, uint16_t bg) {
  float u = size / 64.0f;
  float lw = max(1.0f, 1.8f * u);
  setBase(bg);
  switch (kind) {
    case WK_SUN:
      wxSun(cx, cy, u, 13, 19, 28, IC_SUN);
      break;
    case WK_MOON:
      wxMoon(cx - 2 * u, cy, u, 21, IC_MOON, bg);
      break;
    case WK_PCLOUD:
      wxSun(cx - 10 * u, cy - 9 * u, u, 10, 15, 21, IC_SUN);
      wxCloud(cx + 4 * u, cy + 7 * u, u * 0.95f, IC_CLOUD);
      break;
    case WK_PMOON:
      wxMoon(cx - 8 * u, cy - 9 * u, u, 14, IC_MOON, bg);
      wxCloud(cx + 4 * u, cy + 7 * u, u * 0.95f, IC_CLOUD);
      break;
    case WK_CLOUD:
      wxCloud(cx - 9 * u, cy - 9 * u, u * 0.72f, IC_CLOUD2);
      wxCloud(cx + 3 * u, cy + 3 * u, u, IC_CLOUD);
      break;
    case WK_FOG:
      wxCloud(cx, cy - 9 * u, u, IC_CLOUD);
      for (int i = 0; i < 3; i++) {
        float y = cy + (11 + i * 8) * u;
        float L = (i == 1 ? 16 : 22) * u;
        wedge(&tft, cx - L, y, cx + L, y, lw, lw, IC_CLOUD);
      }
      break;
    case WK_RAIN:
      wxCloud(cx, cy - 9 * u, u, IC_CLOUD);
      for (int i = 0; i < 3; i++) {
        float x = cx + (-13 + i * 13) * u;
        wedge(&tft, x + 2 * u, cy + 10 * u, x - 3 * u, cy + 25 * u, lw, lw, IC_RAIN);
      }
      break;
    case WK_SNOW: {
      wxCloud(cx, cy - 9 * u, u, IC_CLOUD);
      int r = max(1, (int)lroundf(2.6f * u));
      tft.fillSmoothCircle((int)lroundf(cx - 14 * u), (int)lroundf(cy + 14 * u), r, IC_SNOW);
      tft.fillSmoothCircle((int)lroundf(cx), (int)lroundf(cy + 22 * u), r, IC_SNOW);
      tft.fillSmoothCircle((int)lroundf(cx + 14 * u), (int)lroundf(cy + 14 * u), r, IC_SNOW);
      break;
    }
    case WK_STORM:
      wxCloud(cx, cy - 9 * u, u, IC_CLOUD);
      tft.fillTriangle((int)lroundf(cx + 3 * u), (int)lroundf(cy + 4 * u),
                       (int)lroundf(cx - 7 * u), (int)lroundf(cy + 18 * u),
                       (int)lroundf(cx + 3 * u), (int)lroundf(cy + 18 * u), IC_BOLT);
      tft.fillTriangle((int)lroundf(cx - 3 * u), (int)lroundf(cy + 15 * u),
                       (int)lroundf(cx + 8 * u), (int)lroundf(cy + 15 * u),
                       (int)lroundf(cx - 4 * u), (int)lroundf(cy + 31 * u), IC_BOLT);
      break;
  }
  setBase(COL_BG);
}

String dayShort(int k) {
  time_t now = time(nullptr);
  if (now < 1700000000L) {
    char b[8];
    snprintf(b, sizeof(b), "+%d", k);
    return String(b);
  }
  time_t t = now + (time_t)k * 86400;
  struct tm tmv;
  localtime_r(&t, &tmv);
  return String(DSHORT[conf.lang ? 1 : 0][tmv.tm_wday]);
}

void drawWeatherPage() {
  tft.fillScreen(COL_BG);
  drawHeader();
  Weather w;
  xSemaphoreTake(wxLock, portMAX_DELAY);
  w = wx;
  xSemaphoreGive(wxLock);

  if (!w.valid) {
    tft.fillRoundRect(10, 38, 300, 198, 18, COL_CARD);
    drawWxIcon(160, 112, 84, WK_CLOUD, COL_CARD);
    const char* msg = tr(S_LOADINGW);
    if (WiFi.status() != WL_CONNECTED) msg = tr(S_NEEDWIFI);
    else if (wxState == 3) msg = tr(S_NOWX);
    field(&tft, 20, 170, 280, 30, COL_CARD, msg, F_B9, COL_MUTED, AL_C);
    return;
  }

  // current conditions
  tft.fillRoundRect(10, 38, 300, 96, 18, COL_CARD);
  drawWxIcon(62, 86, 76, wxKind(w.code, w.isDay), COL_CARD);
  String ts = tempStr(w.temp);
  tft.setFont(F_7SEG);
  tft.setTextSize(1.1f);
  tft.setTextDatum(lgfx::textdatum_t::top_left);
  tft.setTextColor(COL_TEXT);
  int tw = tft.textWidth(ts.c_str());
  tft.drawString(ts.c_str(), 118, 46);
  tft.setTextSize(1.0f);
  drawDeg(118 + tw + 9, 54, 4, ACC);
  field(&tft, 118 + tw + 18, 46, 30, 32, COL_CARD, conf.useF ? "F" : "C", F_B18, ACC, AL_L);
  String cond = fitText(String(tr(wxTextId(w.code))), 106, F_R9);
  field(&tft, 118, 106, 108, 22, COL_CARD, cond.c_str(), F_R9, COL_TEXT, AL_L);
  String hl = String(tr(S_HI)) + tempStr(w.hi) + "  " + tr(S_LO) + tempStr(w.lo);
  field(&tft, 226, 106, 78, 22, COL_CARD, hl.c_str(), F_R9, COL_MUTED, AL_R);

  // feels like / humidity / wind
  const int cx[3] = {10, 112, 214};
  const char* lab[3] = {tr(S_FEELS), tr(S_HUMID), tr(S_WIND)};
  for (int k = 0; k < 3; k++) {
    tft.fillRoundRect(cx[k], 140, 96, 40, 12, COL_CARD);
    field(&tft, cx[k] + 10, 142, 82, 16, COL_CARD, lab[k], F_R9, COL_MUTED, AL_L);
  }
  drawTempSmall(cx[0] + 10, 168, w.feels, COL_TEXT);
  char b[20];
  snprintf(b, sizeof(b), "%d%%", w.hum);
  field(&tft, cx[1] + 10, 159, 82, 18, COL_CARD, b, F_B9, COL_TEXT, AL_L);
  snprintf(b, sizeof(b), "%d %s", (int)lroundf(conf.useF ? w.wind * 0.621371f : w.wind), conf.useF ? "mph" : "km/h");
  field(&tft, cx[2] + 10, 159, 84, 18, COL_CARD, b, F_B9, COL_TEXT, AL_L);

  // next 3 days
  for (int k = 0; k < 3; k++) {
    int x = cx[k];
    tft.fillRoundRect(x, 186, 96, 50, 14, COL_CARD);
    drawWxIcon(x + 25, 211, 34, wxKind(w.dCode[k], true), COL_CARD);
    String dn = dayShort(k + 1);
    field(&tft, x + 46, 190, 46, 20, COL_CARD, dn.c_str(), F_B9, COL_TEXT, AL_C);
    snprintf(b, sizeof(b), "%d/%d", (int)lroundf(cvT(w.dHi[k])), (int)lroundf(cvT(w.dLo[k])));
    field(&tft, x + 46, 211, 46, 20, COL_CARD, b, F_R9, COL_MUTED, AL_C);
  }
}

// ------------------------------ Home update ------------------------------
uint32_t wxSeen = 0;

void headerTick() {
  if (millis() - lHdrMs > 1500) {
    lHdrMs = millis();
    if (wifiLevel() != lastHdrLevel || hdrText() != lastHdrSsid) drawHeader();
  }
}

void updateHome() {
  if (needFull) {
    if (homePage == 2) {
      drawSetupPage();
    } else if (homePage == 1) {
      wxSeen = wxVersion;
      drawWeatherPage();
    } else if (conf.face == 1 && analogOk) {
      drawAnalogFull();
    } else {
      drawDigitalFull();
    }
    resetHomeState();
    needFull = false;
  }
  if (homePage == 2) {
    headerTick();
    return;
  }
  if (homePage == 1) {
    if (wxSeen != wxVersion) {
      wxSeen = wxVersion;
      drawWeatherPage();
    }
    headerTick();
    return;
  }

  struct timeval tv;
  gettimeofday(&tv, nullptr);
  time_t now = tv.tv_sec;
  struct tm t;
  localtime_r(&now, &t);
  bool synced = now > 1700000000L;

  if (conf.face == 1 && analogOk) updateAnalog(t, synced, tv.tv_usec);
  else updateDigital(t, synced, tv.tv_usec);

  headerTick();
}

// fade the backlight out, draw the new page, fade back in
void fadeTo(int page) {
  int step = max(1, (int)conf.bright / 8);
  for (int b = conf.bright; b > 0; b -= step) {
    lcd.setBrightness(b);
    delay(14);
  }
  lcd.setBrightness(0);
  homePage = page;
  needFull = true;
  pageSince = millis();
  updateHome();
  for (int b = step; b < conf.bright; b += step) {
    lcd.setBrightness(b);
    delay(14);
  }
  lcd.setBrightness(conf.bright);
}

void autoSwitch() {
  if (screen != SCR_HOME || conf.autoSw == 0) return;
  if (millis() - pageSince < (uint32_t)conf.autoSw * 1000UL) return;
  int nx = nextPage(1, false);   // skips pages that have nothing to show (e.g. weather before the first download)
  if (nx == homePage) {
    pageSince = millis();
    return;
  }
  fadeTo(nx);
}

// ------------------------------ Settings (screens) ------------------------------
const int ROW_H = 34, TOP_Y = 36, PER_PAGE = 6, N_ITEMS = IT_COUNT, N_PAGES = 4;
const uint8_t AUTO_OPTS[5] = {0, 8, 15, 30, 60};
bool sliderActive = false;

void drawSwitch(int x, int cy, bool on) {
  tft.fillRoundRect(x, cy - 10, 38, 20, 10, on ? ACC : COL_TRACK);
  setBase(on ? ACC : COL_TRACK);
  tft.fillSmoothCircle(on ? x + 28 : x + 10, cy, 8, COL_TEXT);
  setBase(COL_BG);
}

void drawChevron(int cx, int cy) {
  setBase(COL_CARD);
  wedge(&tft, cx - 3, cy - 6, cx + 3, cy, 1.3f, 1.3f, COL_MUTED);
  wedge(&tft, cx + 3, cy, cx - 3, cy + 6, 1.3f, 1.3f, COL_MUTED);
  setBase(COL_BG);
}

const char* itemLabel(int id) {
  switch (id) {
    case IT_WIFI: return tr(S_WIFI);
    case IT_TZ: return tr(S_TZ);
    case IT_TIMEFMT: return tr(S_TIMEFMT);
    case IT_SECS: return tr(S_SECONDS);
    case IT_FACE: return tr(S_FACE);
    case IT_LANG: return tr(S_LANG);
    case IT_BRIGHT: return tr(S_BRIGHT);
    case IT_ACCENT: return tr(S_ACCENT);
    case IT_THEME: return tr(S_THEME);
    case IT_LED: return tr(S_LED);
    case IT_LEDLVL: return tr(S_LEDLVL);
    case IT_INVERT: return tr(S_INVERT);
    case IT_FLIP: return tr(S_FLIP);
    case IT_CALIB: return tr(S_CALIB);
    case IT_UNITS: return tr(S_UNITS);
    case IT_CITY: return tr(S_CITY);
    case IT_AUTO: return tr(S_AUTOSW);
    case IT_WEB: return tr(S_WEB);
    case IT_AP: return tr(S_HOTSPOT);
    case IT_APPASS: return tr(S_APPASS);
    case IT_RESTART: return tr(S_RESTART);
    case IT_DRIVER: return tr(S_DRIVER);
  }
  return "";
}

void drawRow(int i) {
  if (i >= N_ITEMS) return;
  int pageIdx = i / PER_PAGE;
  if (pageIdx != settingsPage) return;
  int y = TOP_Y + (i % PER_PAGE) * ROW_H;
  int cy = y + ROW_H / 2;
  tft.fillRect(0, y, 320, ROW_H, COL_BG);
  tft.fillRoundRect(8, y + 2, 304, ROW_H - 4, 9, COL_CARD);

  tft.setFont(F_R9);
  tft.setTextSize(1.0f);
  tft.setTextDatum(lgfx::textdatum_t::middle_left);
  tft.setTextColor(COL_TEXT);
  tft.drawString(itemLabel(i), 20, cy);

  auto valueText = [&](const String& v, uint16_t col) {
    String f = fitText(v, 140, F_R9);
    tft.setFont(F_R9);
    tft.setTextSize(1.0f);
    tft.setTextDatum(lgfx::textdatum_t::middle_right);
    tft.setTextColor(col);
    tft.drawString(f.c_str(), 284, cy);
  };

  switch (i) {
    case IT_WIFI: {
      bool c = WiFi.status() == WL_CONNECTED;
      valueText(c ? WiFi.SSID() : String(tr(S_NOTCONN)), c ? ACC : COL_MUTED);
      drawChevron(298, cy);
      break;
    }
    case IT_TZ:
      valueText(tzLabel(), ACC);
      drawChevron(298, cy);
      break;
    case IT_TIMEFMT: valueText(conf.h24 ? "24h" : "12h", ACC); break;
    case IT_SECS: drawSwitch(258, cy, conf.showSec); break;
    case IT_FACE: valueText(conf.face ? tr(S_ANALOG) : tr(S_DIGITAL), ACC); break;
    case IT_LANG: valueText(conf.lang ? "Tieng Viet" : "English", ACC); break;
    case IT_BRIGHT: {
      float pct = (conf.bright - 10) / 245.0f;
      int tx = 150, tw = 138;
      tft.fillRoundRect(tx, cy - 3, tw, 6, 3, COL_TRACK);
      int fw = (int)(tw * pct);
      if (fw >= 6) tft.fillRoundRect(tx, cy - 3, fw, 6, 3, ACC);
      setBase(COL_CARD);
      tft.fillSmoothCircle(tx + fw, cy, 8, COL_TEXT);
      setBase(COL_BG);
      break;
    }
    case IT_ACCENT:
      setBase(COL_CARD);
      for (int k = 0; k < 8; k++) {
        int cx = 128 + k * 22;
        tft.fillSmoothCircle(cx, cy, 8, ACCENTS[k]);
        if (k == conf.accent) tft.drawCircle(cx, cy, 10, COL_TEXT);
      }
      setBase(COL_BG);
      break;
    case IT_THEME: valueText(conf.theme ? tr(S_LIGHT) : tr(S_DARK), ACC); break;
    case IT_LED: {
      setBase(COL_CARD);
      for (int k = 0; k < 9; k++) {
        int cx = 112 + k * 21;
        const uint8_t* c = LED_RGB[k];
        if (k == 0) {
          tft.drawCircle(cx, cy, 6, COL_MUTED);
          wedge(&tft, cx - 4, cy + 4, cx + 4, cy - 4, 1.2f, 1.2f, COL_MUTED);
        } else if (k == 8) {
          tft.fillSmoothCircle(cx - 3, cy + 2, 4, C565(0xFF3B30));
          tft.fillSmoothCircle(cx + 3, cy + 2, 4, C565(0x34C759));
          tft.fillSmoothCircle(cx, cy - 3, 4, C565(0x0A84FF));
        } else {
          tft.fillSmoothCircle(cx, cy, 7, (uint16_t)(((c[0] & 0xF8) << 8) | ((c[1] & 0xFC) << 3) | (c[2] >> 3)));
        }
        if (k == conf.ledMode) tft.drawCircle(cx, cy, 10, COL_TEXT);
      }
      setBase(COL_BG);
      break;
    }
    case IT_LEDLVL: {
      char b[8];
      snprintf(b, sizeof(b), "%d%%", conf.ledLvl);
      valueText(b, conf.ledMode ? ACC : COL_MUTED);
      break;
    }
    case IT_INVERT: drawSwitch(258, cy, conf.invert); break;
    case IT_FLIP: drawSwitch(258, cy, conf.flip); break;
    case IT_CALIB:
      valueText(tr(S_RUN), ACC);
      drawChevron(298, cy);
      break;
    case IT_UNITS: valueText(conf.useF ? tr(S_FAHR) : tr(S_CELSIUS), ACC); break;
    case IT_CITY:
      valueText(cityRowLabel(), ACC);
      drawChevron(298, cy);
      break;
    case IT_AUTO: {
      String v = conf.autoSw == 0 ? String(tr(S_OFF)) : String((int)conf.autoSw) + " s";
      valueText(v, conf.autoSw == 0 ? COL_MUTED : ACC);
      break;
    }
    case IT_WEB: {
      String v;
      if (!conf.webOn) v = tr(S_OFF);
      else if (WiFi.status() == WL_CONNECTED) v = WiFi.localIP().toString();
      else if (apActive) v = WiFi.softAPIP().toString();
      else v = tr(S_ON);
      valueText(v, conf.webOn ? ACC : COL_MUTED);
      break;
    }
    case IT_AP:
      valueText(conf.apMode == 0 ? tr(S_AUTOLOC) : conf.apMode == 1 ? tr(S_ALWAYS) : tr(S_OFF), conf.apMode == 2 ? COL_MUTED : ACC);
      break;
    case IT_APPASS:
      valueText(conf.apPass, ACC);
      drawChevron(298, cy);
      break;
    case IT_RESTART: drawChevron(298, cy); break;
    case IT_DRIVER:
      valueText(conf.st7789 ? "ST7789" : "ILI9341", ACC);
      drawChevron(298, cy);
      break;
  }
}

void drawSettings() {
  tft.fillScreen(COL_BG);
  topBar(tr(S_SETTINGS));
  char pg[8];
  snprintf(pg, sizeof(pg), "%d/%d", settingsPage + 1, N_PAGES);
  tft.fillRoundRect(250, 5, 62, 26, 13, COL_CARD);
  field(&tft, 250, 5, 62, 26, COL_CARD, pg, F_B9, ACC, AL_C);
  for (int i = 0; i < PER_PAGE; i++) drawRow(settingsPage * PER_PAGE + i);
}

void setBrightFromX(int x) {
  float pct = (x - 150) / 138.0f;
  if (pct < 0) pct = 0;
  if (pct > 1) pct = 1;
  conf.bright = 10 + (int)(pct * 245.0f);
  lcd.setBrightness(conf.bright);
  drawRow(IT_BRIGHT);
}

// ------------------------------ Time zone screen ------------------------------
const TzPreset TZP[6] = {
  {"Hanoi +7", 420}, {"UTC +0", 0}, {"Paris +1", 60},
  {"Tokyo +9", 540}, {"NYC -5", -300}, {"LA -8", -480}
};

void drawTz() {
  tft.fillScreen(COL_BG);
  topBar(tr(S_TZ));
  tft.fillRoundRect(86, 50, 148, 100, 18, COL_CARD);
  field(&tft, 90, 56, 140, 22, COL_CARD, tr(S_UTCOFFSET), F_R9, COL_MUTED, AL_C);
  char b[12];
  int a = abs(conf.tzMin);
  snprintf(b, sizeof(b), "%c%02d:%02d", conf.tzMin < 0 ? '-' : '+', a / 60, a % 60);
  field(&tft, 90, 82, 140, 50, COL_CARD, b, F_B18, ACC, AL_C);
  // - / + buttons
  tft.fillSmoothCircle(50, 100, 30, COL_CARD);
  tft.fillSmoothCircle(270, 100, 30, COL_CARD);
  tft.fillRoundRect(38, 97, 24, 6, 3, COL_TEXT);
  tft.fillRoundRect(258, 97, 24, 6, 3, COL_TEXT);
  tft.fillRoundRect(267, 88, 6, 24, 3, COL_TEXT);
  for (int i = 0; i < 6; i++) {
    int x = 10 + (i % 3) * 104;
    int y = 164 + (i / 3) * 38;
    bool sel = TZP[i].min == conf.tzMin;
    tft.fillRoundRect(x, y, 96, 32, 12, sel ? ACC : COL_CARD);
    field(&tft, x + 4, y, 88, 32, sel ? ACC : COL_CARD, TZP[i].name, F_R9, sel ? COL_BG : COL_TEXT, AL_C);
  }
}

void tzTap(int x, int y) {
  if (y < 36 && x < 90) {
    screen = SCR_SETTINGS;
    drawSettings();
    return;
  }
  bool changed = false;
  if (abs(x - 50) <= 36 && abs(y - 100) <= 36) { conf.tzMin = max(-720, conf.tzMin - 30); changed = true; }
  else if (abs(x - 270) <= 36 && abs(y - 100) <= 36) { conf.tzMin = min(840, conf.tzMin + 30); changed = true; }
  else if (y >= 164 && y < 234) {
    int c = x / 104, r = (y - 164) / 38;
    int idx = r * 3 + c;
    if (c < 3 && idx < 6) { conf.tzMin = TZP[idx].min; changed = true; }
  }
  if (changed) {
    saveSettings();
    applyTz();
    drawTz();
  }
}

// ------------------------------ Wi-Fi connect ------------------------------
void spinner(int cx, int cy, int step) {
  for (int i = 0; i < 12; i++) {
    float x, y;
    polar(cx, cy, 24, i * 30, x, y);
    int age = (step - i + 12) % 12;
    uint8_t t = (uint8_t)(age * 21);
    tft.fillSmoothCircle((int)x, (int)y, 4, mix565(ACC, COL_TRACK, t));
  }
}

bool doConnect(const String& ssid, const String& pass) {
  tft.fillScreen(COL_BG);
  field(&tft, 0, 20, 320, 28, COL_BG, tr(S_CONNECTING), F_B12, COL_TEXT, AL_C);
  String nm = fitText(ssid, 290, F_R9);
  field(&tft, 0, 50, 320, 22, COL_BG, nm.c_str(), F_R9, COL_MUTED, AL_C);
  WiFi.disconnect();
  delay(100);
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t t0 = millis();
  int step = 0;
  bool ok = false;
  while (millis() - t0 < 16000) {
    if (WiFi.status() == WL_CONNECTED) { ok = true; break; }
    spinner(160, 140, step++ % 12);
    delay(90);
  }
  tft.fillScreen(COL_BG);
  if (ok) {
    conf.ssid = ssid;
    conf.pass = pass;
    saveSettings();
    applyTz();
    tft.fillSmoothCircle(160, 100, 34, COL_OK);
    setBase(COL_OK);
    wedge(&tft, 144, 100, 156, 113, 3.5f, 3.5f, COL_BG);
    wedge(&tft, 156, 113, 178, 86, 3.5f, 3.5f, COL_BG);
    setBase(COL_BG);
    field(&tft, 0, 150, 320, 28, COL_BG, tr(S_CONNECTED), F_B12, COL_TEXT, AL_C);
    field(&tft, 0, 180, 320, 22, COL_BG, WiFi.localIP().toString().c_str(), F_R9, COL_MUTED, AL_C);
  } else {
    WiFi.disconnect();
    tft.fillSmoothCircle(160, 100, 34, COL_BAD);
    setBase(COL_BAD);
    wedge(&tft, 146, 86, 174, 114, 3.5f, 3.5f, COL_BG);
    wedge(&tft, 174, 86, 146, 114, 3.5f, 3.5f, COL_BG);
    setBase(COL_BG);
    field(&tft, 0, 150, 320, 28, COL_BG, tr(S_FAILED), F_B9, COL_TEXT, AL_C);
  }
  delay(1700);
  return ok;
}

// ------------------------------ Wi-Fi list screen ------------------------------
Net nets[16];
int nNets = 0, wifiPage = 0;
bool scanning = false;
uint32_t scanStart = 0;

void drawLock(int x, int y, uint16_t c) {
  tft.fillRoundRect(x, y + 5, 10, 8, 2, c);
  tft.drawFastVLine(x + 2, y + 1, 4, c);
  tft.drawFastVLine(x + 7, y + 1, 4, c);
  tft.drawFastHLine(x + 2, y, 6, c);
}

void drawWifi() {
  tft.fillScreen(COL_BG);
  topBar(tr(S_WIFI));
  tft.fillRoundRect(232, 5, 80, 26, 13, COL_CARD);
  field(&tft, 232, 5, 80, 26, COL_CARD, tr(S_RESCAN), F_R9, ACC, AL_C);
  int pages = (nNets + PER_PAGE - 1) / PER_PAGE;
  if (pages > 1) {
    char pg[8];
    snprintf(pg, sizeof(pg), "%d/%d", wifiPage + 1, pages);
    tft.fillRoundRect(176, 5, 48, 26, 13, COL_CARD);
    field(&tft, 176, 5, 48, 26, COL_CARD, pg, F_B9, COL_TEXT, AL_C);
  }
  if (nNets == 0) {
    field(&tft, 0, 100, 320, 30, COL_BG, scanning ? tr(S_SCANNING) : tr(S_NONET), F_B9, COL_MUTED, AL_C);
    return;
  }
  bool conn = WiFi.status() == WL_CONNECTED;
  String cur = conn ? WiFi.SSID() : String("");
  for (int r = 0; r < PER_PAGE; r++) {
    int idx = wifiPage * PER_PAGE + r;
    if (idx >= nNets) break;
    int y = TOP_Y + r * ROW_H;
    int cy = y + ROW_H / 2;
    bool isCur = conn && nets[idx].ssid == cur;
    tft.fillRoundRect(8, y + 2, 304, ROW_H - 4, 9, COL_CARD);
    String nm = fitText(nets[idx].ssid, 190, F_R9);
    field(&tft, 20, y + 2, 200, ROW_H - 4, COL_CARD, nm.c_str(), F_R9, isCur ? ACC : COL_TEXT, AL_L);
    if (nets[idx].sec) drawLock(236, cy - 7, COL_MUTED);
    drawBars(268, cy - 7, rssiLevel(nets[idx].rssi));
    if (isCur) tft.fillSmoothCircle(300, cy, 3, COL_OK);
  }
}

void startScan() {
  nNets = 0;
  wifiPage = 0;
  scanning = true;
  scanStart = millis();
  WiFi.scanDelete();
  WiFi.scanNetworks(true, false);
  drawWifi();
}

void pollScan() {
  if (!scanning) return;
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) {
    if (millis() - scanStart > 15000) { scanning = false; drawWifi(); }
    return;
  }
  scanning = false;
  nNets = 0;
  if (n > 0) {
    for (int i = 0; i < n; i++) {
      String s = WiFi.SSID(i);
      if (s.length() == 0) continue;
      int rs = WiFi.RSSI(i);
      bool sec = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
      int found = -1;
      for (int k = 0; k < nNets; k++) if (nets[k].ssid == s) { found = k; break; }
      if (found >= 0) {
        if (rs > nets[found].rssi) nets[found].rssi = rs;
        continue;
      }
      if (nNets < 16) { nets[nNets] = {s, rs, sec}; nNets++; }
    }
    for (int a = 1; a < nNets; a++) {
      Net key = nets[a];
      int b = a - 1;
      while (b >= 0 && nets[b].rssi < key.rssi) { nets[b + 1] = nets[b]; b--; }
      nets[b + 1] = key;
    }
  }
  WiFi.scanDelete();
  drawWifi();
}

// ------------------------------ Hotspot, web server, remote screen ------------------------------
// (page HTML lives in web_page.h)

void rmPalette() {
  rm.op("P %04x %04x %04x %04x %04x %04x %04x %04x %04x %04x %04x %04x", COL_BG, COL_CARD, COL_CARD2, COL_GHOST,
        COL_TRACK, COL_TEXT, COL_MUTED, COL_OK, COL_BAD, COL_SHADOW, ACC, ACC_DIM);
}

// a browser (re)connected: redraw whatever is on screen so the log holds a complete picture
void rmDoSync() {
  rmPalette();
  switch (screen) {
    case SCR_HOME: needFull = true; break;
    case SCR_SETTINGS: drawSettings(); break;
    case SCR_WIFI: drawWifi(); break;
    case SCR_KB: drawKb(); break;
    case SCR_TZ: drawTz(); break;
  }
}

String jsonEsc(const String& s) {
  String o;
  const char* p = s.c_str();
  for (; *p; p++) {
    char c = *p;
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 32) o += ' ';
    else o += c;
  }
  return o;
}

bool webAllowed() {
  if (!conf.webOn) {
    web.send(403, "text/plain", "Remote web is switched off on the CYD (Settings > Remote web)");
    return false;
  }
  return true;
}

void hRoot() {
  if (!webAllowed()) return;
  web.sendHeader("Cache-Control", "no-store");
  web.send_P(200, "text/html", PAGE_HTML);
}

void hSync() {
  if (!webAllowed()) return;
  rmOn = true;
  rmLastPoll = millis();
  rmSyncReq = true;
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", String("{\"o\":") + String((unsigned long)rmHead) + ",\"w\":320,\"h\":240}");
}

void hOps() {
  if (!webAllowed()) return;
  web.sendHeader("Cache-Control", "no-store");
  uint32_t o = (uint32_t)strtoul(web.arg("o").c_str(), nullptr, 10);
  uint32_t head = rmHead;
  if (!rmOn || o > head || head - o > RM_SIZE - 256) {   // log was off / overwritten: ask for a fresh sync
    web.send(200, "text/plain", "X");
    return;
  }
  rmLastPoll = millis();
  uint32_t n = head - o;
  String out = String("#") + String((unsigned long)head) + "\n";
  out.reserve(n + 24);
  for (uint32_t i = 0; i < n; i++) out += rmBuf[(o + i) % RM_SIZE];
  web.send(200, "text/plain; charset=utf-8", out);
}

void hTouch() {
  if (!webAllowed()) return;
  int x = constrain(web.arg("x").toInt(), 0, 319);
  int y = constrain(web.arg("y").toInt(), 0, 239);
  rmTx = x;
  rmTy = y;
  rmTouchMs = millis();
  rmTouch = web.arg("s").toInt() != 0;
  rmLastPoll = millis();
  web.send(200, "text/plain", "ok");
}

void hStatus() {
  if (!webAllowed()) return;
  bool sta = WiFi.status() == WL_CONNECTED;
  bool viaAp = apActive && web.client().localIP() == WiFi.softAPIP();
  String j = "{";
  j += "\"st\":" + String(wcState);
  j += ",\"sta\":" + String(sta ? 1 : 0);
  j += ",\"ssid\":\"" + jsonEsc(sta ? WiFi.SSID() : String("")) + "\"";
  j += ",\"ip\":\"" + (sta ? WiFi.localIP().toString() : String("")) + "\"";
  j += ",\"rssi\":" + String(sta ? WiFi.RSSI() : 0);
  j += ",\"ap\":" + String(apActive ? 1 : 0);
  j += ",\"apSsid\":\"" + jsonEsc(apSsid) + "\"";
  j += ",\"apIp\":\"" + WiFi.softAPIP().toString() + "\"";
  if (viaAp) j += ",\"apPass\":\"" + jsonEsc(conf.apPass) + "\"";   // only shown to someone already on the hotspot
  j += ",\"via\":" + String(viaAp ? 1 : 0);
  j += ",\"heap\":" + String((unsigned long)ESP.getFreeHeap());
  j += ",\"up\":" + String((unsigned long)(millis() / 1000UL));
  j += "}";
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", j);
}

void hScan() {
  if (!webAllowed()) return;
  web.sendHeader("Cache-Control", "no-store");
  if (scanning) {   // the CYD screen is scanning right now
    web.send(200, "application/json", "{\"s\":1}");
    return;
  }
  if (webScan == 0) {
    WiFi.scanDelete();
    WiFi.scanNetworks(true, false);
    webScan = 1;
    web.send(200, "application/json", "{\"s\":1}");
    return;
  }
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) {
    web.send(200, "application/json", "{\"s\":1}");
    return;
  }
  webScan = 0;
  String j = "{\"s\":0,\"n\":[";
  int cnt = 0;
  for (int i = 0; i < n && cnt < 24; i++) {
    String ss = WiFi.SSID(i);
    if (ss.length() == 0) continue;
    bool dup = false;
    for (int k = 0; k < i; k++) if (WiFi.SSID(k) == ss) { dup = true; break; }
    if (dup) continue;
    if (cnt++) j += ',';
    j += "{\"n\":\"" + jsonEsc(ss) + "\",\"r\":" + String(WiFi.RSSI(i)) + ",\"e\":" +
         String(WiFi.encryptionType(i) != WIFI_AUTH_OPEN ? 1 : 0) + "}";
  }
  j += "]}";
  WiFi.scanDelete();
  web.send(200, "application/json", j);
}

void hConnect() {
  if (!webAllowed()) return;
  String ss = web.arg("ssid");
  if (ss.length() == 0 || ss.length() > 32) {
    web.send(400, "application/json", "{\"ok\":0}");
    return;
  }
  wcSsid = ss;
  wcPass = web.arg("pass");
  wcState = 1;
  wcReq = true;   // the main loop does the actual connect (netTick)
  web.send(200, "application/json", "{\"ok\":1}");
}

void hApPass() {
  if (!webAllowed()) return;
  String p = web.arg("p");
  if (p.length() < 8 || p.length() > 63) {
    web.send(400, "application/json", "{\"ok\":0}");
    return;
  }
  web.send(200, "application/json", "{\"ok\":1}");
  apNewPass = p;   // applied a moment later so this answer can still be delivered
  apPassAt = millis() + 600;
  apPassReq = true;
}

void webSetup() {
  web.on("/", hRoot);
  web.on("/sync", hSync);
  web.on("/ops", hOps);
  web.on("/t", hTouch);
  web.on("/status", hStatus);
  web.on("/scan", hScan);
  web.on("/connect", hConnect);
  web.on("/appass", hApPass);
  web.onNotFound([]() { web.send(404, "text/plain", "Not found"); });
  web.begin();
  if (MDNS.begin("cyd-clock")) MDNS.addService("http", "tcp", 80);   // http://cyd-clock.local
}

void webTick() {
  web.handleClient();
  if (rmOn && millis() - rmLastPoll > 6000UL) rmOn = false;   // nobody is watching any more
  if (rmSyncReq) {
    rmSyncReq = false;
    rmDoSync();
  }
}

// ---- hotspot (the CYD's own Wi-Fi) ----
void apStart() {
  if (apActive) return;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apSsid.c_str(), conf.apPass.c_str());
  apActive = true;
  apJustStarted = true;
}

void apStop() {
  if (!apActive) return;
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apActive = false;
  apJustStarted = false;
}

void apSetPass(const String& p) {
  conf.apPass = p;
  saveSettings();
  if (apActive) {   // restart the hotspot with the new password
    apStop();
    apStart();
  }
}

// decides when the hotspot runs and finishes a Wi-Fi connect that was requested from the web page
void netTick() {
  uint32_t now = millis();
  bool sta = WiFi.status() == WL_CONNECTED;
  if (sta) {
    if (!staOkSince) staOkSince = now;
    staLostMs = 0;
  } else {
    staOkSince = 0;
    if (!staLostMs) staLostMs = now;
  }

  if (apPassReq && now > apPassAt) {
    apPassReq = false;
    apSetPass(apNewPass);
  }

  if (wcReq) {
    wcReq = false;
    wcStart = now;
    WiFi.disconnect(false);   // keep the hotspot up
    WiFi.begin(wcSsid.c_str(), wcPass.c_str());
  }
  if (wcState == 1) {
    if (sta && WiFi.SSID() == wcSsid) {
      conf.ssid = wcSsid;
      conf.pass = wcPass;
      saveSettings();
      applyTz();
      wxReq = true;
      wcState = 2;
    } else if (now - wcStart > 20000UL) {
      wcState = 3;
      WiFi.disconnect(false);
    }
  }

  bool want;
  if (conf.apMode == 1) want = true;
  else if (conf.apMode == 2) want = false;
  else if (apActive) want = !(sta && now - staOkSince > 25000UL) || wcState == 1;
  else want = !sta && staLostMs && now - staLostMs > (conf.ssid.length() ? 20000UL : 2500UL);
  if (want && !apActive) apStart();
  else if (!want && apActive) apStop();
}

// ---- home pages: 0 clock, 1 weather, 2 setup card (only while the hotspot is up and there is no Wi-Fi)
bool setupAvail() { return apActive && WiFi.status() != WL_CONNECTED; }
int pageCount() { return setupAvail() ? 3 : 2; }

bool pageAvail(int p, bool manual) {
  if (p == 0) return true;
  if (p == 1) return manual || wxValid;
  if (p == 2) return setupAvail();
  return false;
}

int nextPage(int dir, bool manual) {
  for (int k = 1; k <= 3; k++) {
    int c = ((homePage + dir * k) % 3 + 3) % 3;
    if (c != homePage && pageAvail(c, manual)) return c;
  }
  return homePage;
}

void drawSetupPage() {
  tft.fillScreen(COL_BG);
  drawHeader();
  tft.fillRoundRect(10, 38, 300, 198, 18, COL_CARD);
  field(&tft, 24, 44, 272, 28, COL_CARD, tr(S_SU_TITLE), F_B12, ACC, AL_L);
  field(&tft, 24, 74, 272, 18, COL_CARD, tr(S_SU_JOIN), F_R9, COL_MUTED, AL_L);
  String a = fitText(apSsid, 270, F_B12);
  field(&tft, 24, 92, 272, 26, COL_CARD, a.c_str(), F_B12, COL_TEXT, AL_L);
  field(&tft, 24, 122, 272, 18, COL_CARD, tr(S_SU_PASS), F_R9, COL_MUTED, AL_L);
  String p = fitText(conf.apPass, 270, F_B12);
  field(&tft, 24, 140, 272, 26, COL_CARD, p.c_str(), F_B12, COL_TEXT, AL_L);
  field(&tft, 24, 170, 272, 18, COL_CARD, tr(S_SU_OPEN), F_R9, COL_MUTED, AL_L);
  String u = String("http://") + WiFi.softAPIP().toString();
  field(&tft, 24, 188, 272, 24, COL_CARD, u.c_str(), F_B9, ACC, AL_L);
  field(&tft, 24, 211, 272, 18, COL_CARD, tr(S_SU_HINT), F_R9, COL_MUTED, AL_L);
}

// ------------------------------ Keyboard ------------------------------
#define K_SHIFT "\x01"
#define K_BKSP  "\x02"
#define K_SYM   "\x03"
const char* const KB_LOW[4] = {"1234567890", "qwertyuiop", "asdfghjkl" K_BKSP, K_SHIFT "zxcvbnm." K_SYM};
const char* const KB_UP[4]  = {"1234567890", "QWERTYUIOP", "ASDFGHJKL" K_BKSP, K_SHIFT "ZXCVBNM." K_SYM};
const char* const KB_SYM[4] = {"!@#$%^&*()", "-_=+[]{}:;", "'\"<>,/?|\\" K_BKSP, K_SYM "~`"};

String kbSsid = "", kbText = "";
bool kbShift = false, kbSymMode = false, kbShow = false;
int kbMode = 0;   // 0 = Wi-Fi password, 1 = weather city

const char* const* kbRows() { return kbSymMode ? KB_SYM : (kbShift ? KB_UP : KB_LOW); }

void drawKeyBox(int x, int y, int w, int h, uint16_t bg) {
  tft.fillRoundRect(x + 2, y + 2, w - 4, h - 4, 7, bg);
}

void drawKbField() {
  tft.fillRoundRect(6, 4, 308, 34, 10, COL_CARD);
  String shown;
  if (kbText.length() == 0) {
    String ph = (kbMode == 1) ? String(tr(S_CITYHINT)) : (kbMode == 2) ? String(tr(S_NEWAPPASS)) : (String(tr(S_PASSFOR)) + " " + kbSsid);
    field(&tft, 16, 6, 250, 30, COL_CARD, fitText(ph, 246, F_R9).c_str(), F_R9, COL_MUTED, AL_L);
  } else {
    if (kbShow || kbMode != 0) shown = kbText;
    else { for (unsigned i = 0; i < kbText.length(); i++) shown += '*'; }
    while (shown.length() > 1 && (tft.setFont(F_R9), tft.setTextSize(1.0f), tft.textWidth(shown.c_str()) > 246))
      shown.remove(0, 1);
    field(&tft, 16, 6, 250, 30, COL_CARD, shown.c_str(), F_R9, COL_TEXT, AL_L);
  }
  // eye toggle (password only)
  if (kbMode == 0) {
    tft.fillRoundRect(274, 8, 34, 26, 8, kbShow ? ACC : COL_CARD2);
    tft.setFont(F_B9);
    tft.setTextSize(1.0f);
    tft.setTextDatum(lgfx::textdatum_t::middle_center);
    tft.setTextColor(kbShow ? COL_BG : COL_TEXT);
    tft.drawString("abc", 291, 21);
  }
}

void drawKb() {
  tft.fillScreen(COL_BG);
  drawKbField();
  const char* const* rows = kbRows();
  for (int r = 0; r < 4; r++) {
    int n = strlen(rows[r]);
    for (int c = 0; c < n; c++) {
      char ch = rows[r][c];
      int x = c * 32, y = 44 + r * 36;
      bool special = (ch == 1 || ch == 2 || ch == 3);
      bool active = (ch == 1 && kbShift) || (ch == 3 && kbSymMode);
      drawKeyBox(x, y, 32, 36, active ? ACC : (special ? COL_CARD2 : COL_CARD));
      char lab[6];
      if (ch == 1) strcpy(lab, "Aa");
      else if (ch == 2) strcpy(lab, "DEL");
      else if (ch == 3) strcpy(lab, kbSymMode ? "abc" : "?12");
      else { lab[0] = ch; lab[1] = 0; }
      tft.setFont(special ? F_R9 : F_B9);
      tft.setTextSize(1.0f);
      tft.setTextDatum(lgfx::textdatum_t::middle_center);
      tft.setTextColor(active ? COL_BG : COL_TEXT);
      tft.drawString(lab, x + 16, y + 18);
    }
  }
  // bottom row
  drawKeyBox(0, 192, 76, 44, COL_CARD2);
  drawKeyBox(76, 192, 162, 44, COL_CARD);
  drawKeyBox(238, 192, 82, 44, ACC);
  tft.setFont(F_R9);
  tft.setTextSize(1.0f);
  tft.setTextDatum(lgfx::textdatum_t::middle_center);
  tft.setTextColor(COL_TEXT);
  tft.drawString(tr(S_CANCEL), 38, 214);
  tft.setTextColor(COL_BG);
  tft.setFont(F_B9);
  tft.drawString(kbMode == 1 ? tr(S_SEARCH) : kbMode == 2 ? tr(S_SAVE) : tr(S_CONNECT), 279, 214);
}

void openKeyboard(const String& ssid, int mode) {
  kbMode = mode;
  kbSsid = ssid;
  kbText = "";
  kbShift = false;
  kbSymMode = false;
  kbShow = false;
  screen = SCR_KB;
  drawKb();
}

void kbTap(int x, int y) {
  if (y < 40) {
    if (x >= 270 && kbMode == 0) { kbShow = !kbShow; drawKbField(); }
    return;
  }
  if (y >= 44 && y < 188) {
    int r = (y - 44) / 36, c = x / 32;
    const char* row = kbRows()[r];
    if (c >= (int)strlen(row)) return;
    char ch = row[c];
    if (ch == 1) { kbShift = !kbShift; drawKb(); }
    else if (ch == 2) { if (kbText.length()) kbText.remove(kbText.length() - 1); drawKbField(); }
    else if (ch == 3) { kbSymMode = !kbSymMode; kbShift = false; drawKb(); }
    else {
      if (kbText.length() < 63) kbText += ch;
      if (kbShift) { kbShift = false; drawKb(); }
      else drawKbField();
    }
    return;
  }
  if (y >= 190) {
    if (x < 76) {
      if (kbMode != 0) { screen = SCR_SETTINGS; drawSettings(); }
      else { screen = SCR_WIFI; drawWifi(); }
    }
    else if (x < 238) { if (kbText.length() < 63) kbText += ' '; drawKbField(); }
    else if (kbMode == 1) {
      submitCity(kbText);
      screen = SCR_SETTINGS;
      settingsPage = 2;
      drawSettings();
    }
    else if (kbMode == 2) {
      if (kbText.length() >= 8) {   // WPA2 needs 8+ characters
        apSetPass(kbText);
        screen = SCR_SETTINGS;
        settingsPage = 2;
        drawSettings();
      }
    }
    else {
      bool ok = doConnect(kbSsid, kbText);
      if (ok) { screen = SCR_SETTINGS; settingsPage = 0; drawSettings(); }
      else drawKb();
    }
  }
}

void wifiTap(int x, int y) {
  if (y < TOP_Y) {
    if (x < 90) { WiFi.scanDelete(); scanning = false; screen = SCR_SETTINGS; drawSettings(); }
    else if (x >= 232) startScan();
    else if (x >= 176 && x < 228) {
      int pages = (nNets + PER_PAGE - 1) / PER_PAGE;
      if (pages > 1) { wifiPage = (wifiPage + 1) % pages; drawWifi(); }
    }
    return;
  }
  int r = (y - TOP_Y) / ROW_H;
  int idx = wifiPage * PER_PAGE + r;
  if (r >= PER_PAGE || idx >= nNets) return;
  bool isCur = (WiFi.status() == WL_CONNECTED) && nets[idx].ssid == WiFi.SSID();
  if (isCur) {
    if (confirmDialog(tr(S_FORGET))) {
      WiFi.disconnect(false);   // keep the hotspot (if any) running
      conf.ssid = "";
      conf.pass = "";
      saveSettings();
    }
    drawWifi();
    return;
  }
  if (!nets[idx].sec) {
    bool ok = doConnect(nets[idx].ssid, "");
    if (ok) { screen = SCR_SETTINGS; settingsPage = 0; drawSettings(); }
    else drawWifi();
  } else {
    openKeyboard(nets[idx].ssid, 0);
  }
}

// ------------------------------ Settings taps ------------------------------
void settingsTap(int x, int y) {
  if (y < TOP_Y) {
    if (x < 90) goHome();
    else if (x >= 244) { settingsPage = (settingsPage + 1) % N_PAGES; drawSettings(); }
    return;
  }
  int r = (y - TOP_Y) / ROW_H;
  if (r >= PER_PAGE) return;
  int i = settingsPage * PER_PAGE + r;
  if (i >= N_ITEMS) return;
  switch (i) {
    case IT_WIFI:
      screen = SCR_WIFI;
      startScan();
      break;
    case IT_TZ:
      screen = SCR_TZ;
      drawTz();
      break;
    case IT_TIMEFMT: conf.h24 = !conf.h24; saveSettings(); drawRow(i); break;
    case IT_SECS: conf.showSec = !conf.showSec; saveSettings(); drawRow(i); break;
    case IT_FACE:
      if (analogOk) { conf.face ^= 1; saveSettings(); drawRow(i); }
      break;
    case IT_LANG: conf.lang ^= 1; saveSettings(); drawSettings(); break;
    case IT_BRIGHT:
      if (x >= 130) { sliderActive = true; setBrightFromX(x); }
      break;
    case IT_ACCENT: {
      int k = (x - 117) / 22;
      if (x >= 117 && k >= 0 && k < 8) {
        setAccent(k);
        saveSettings();
        drawSettings();
      }
      break;
    }
    case IT_THEME:
      conf.theme = conf.theme ? 0 : 1;
      applyTheme();
      saveSettings();
      drawSettings();
      break;
    case IT_LED: {
      int k = (x - 101) / 21;
      if (x >= 101 && k >= 0 && k < 9) {
        conf.ledMode = k;
        ledApply();
        saveSettings();
        drawRow(IT_LED);
      }
      break;
    }
    case IT_LEDLVL:
      conf.ledLvl = conf.ledLvl >= 100 ? 25 : conf.ledLvl + 25;
      ledApply();
      saveSettings();
      drawRow(i);
      break;
    case IT_INVERT:
      conf.invert = !conf.invert;
      lcd.invertDisplay(conf.invert);
      saveSettings();
      drawRow(i);
      break;
    case IT_FLIP:
      conf.flip = !conf.flip;
      saveSettings();
      applyRotation();
      drawSettings();
      break;
    case IT_CALIB:
      runCalibration();
      drawSettings();
      break;
    case IT_UNITS:
      conf.useF = !conf.useF;
      saveSettings();
      drawRow(i);
      break;
    case IT_CITY:
      openKeyboard("", 1);
      break;
    case IT_AUTO: {
      int idx = 0;
      for (int k = 0; k < 5; k++) if (AUTO_OPTS[k] == conf.autoSw) idx = k;
      conf.autoSw = AUTO_OPTS[(idx + 1) % 5];
      saveSettings();
      drawRow(i);
      break;
    }
    case IT_WEB:
      conf.webOn = !conf.webOn;
      saveSettings();
      drawRow(i);
      break;
    case IT_AP:
      conf.apMode = (conf.apMode + 1) % 3;
      saveSettings();
      drawRow(i);
      break;
    case IT_APPASS:
      openKeyboard("", 2);
      break;
    case IT_RESTART:
      if (confirmDialog(tr(S_RESTARTQ))) ESP.restart();
      drawSettings();
      break;
    case IT_DRIVER:
      if (confirmDialog(tr(S_RESTARTQ))) {
        conf.st7789 = !conf.st7789;
        saveSettings();
        ESP.restart();
      }
      drawSettings();
      break;
  }
}

// ------------------------------ Touch dispatch ------------------------------
void onDown(int x, int y) {
  switch (screen) {
    case SCR_HOME: break;   // handled on release (tap or swipe) in handleTouch
    case SCR_SETTINGS: settingsTap(x, y); break;
    case SCR_WIFI: wifiTap(x, y); break;
    case SCR_KB: kbTap(x, y); break;
    case SCR_TZ: tzTap(x, y); break;
  }
}

void homeTap(int x, int y) {
  if (y < 36) {
    if (x >= 206 && x < 240) {   // quick LED button
      conf.ledMode = conf.ledMode ? 0 : ledLast;
      ledApply();
      saveSettings();
      drawBulb();
    } else if (x >= 272) {
      screen = SCR_SETTINGS;
      settingsPage = 0;
      drawSettings();
    } else if (x >= 240) {
      int np = nextPage(1, true);
      if (np != homePage) fadeTo(np);
    }
    return;
  }
  if (homePage == 0) {
    if (analogOk) {
      conf.face ^= 1;
      saveSettings();
      needFull = true;
    }
  } else {
    wxReq = true;   // tap on the weather page = refresh now
  }
}

void handleTouch() {
  static bool was = false;
  static uint32_t lastDown = 0, lastTap = 0;
  static int sx = 0, sy = 0, lx = 0, ly = 0;
  int x = 0, y = 0;
  bool raw = readTouch(x, y);
  uint32_t now = millis();
  if (raw) {
    lastDown = now;
    lx = x;
    ly = y;
    pageSince = now;   // touching resets the auto-switch timer
  }
  bool down = raw || (was && now - lastDown < 70);
  if (raw && !was) {
    sx = x;
    sy = y;
    if (screen != SCR_HOME && now - lastTap > 150) {
      lastTap = now;
      onDown(x, y);
    }
  } else if (raw && was) {
    if (screen == SCR_SETTINGS && sliderActive) setBrightFromX(x);
  }
  if (!down && was) {
    if (sliderActive) {
      sliderActive = false;
      saveSettings();
    }
    if (screen == SCR_HOME) {
      int dx = lx - sx, dy = ly - sy;
      if (abs(dx) > 50 && abs(dy) < 70) {
        int np = nextPage(dx < 0 ? 1 : -1, true);
        if (np != homePage) fadeTo(np);
      } else if (abs(dx) < 25 && abs(dy) < 25 && now - lastTap > 150) {
        lastTap = now;
        homeTap(sx, sy);
      }
    }
  }
  was = down;
}

// ------------------------------ Wi-Fi keep-alive ------------------------------
void keepWifi() {
  static uint32_t lastTry = 0;
  if (conf.ssid.length() == 0 || scanning || screen == SCR_KB || wcState == 1) return;
  if (WiFi.status() != WL_CONNECTED && millis() - lastTry > 30000) {
    lastTry = millis();
    WiFi.begin(conf.ssid.c_str(), conf.pass.c_str());
  }
}

// ------------------------------ Splash ------------------------------
void splash() {
  tft.fillScreen(COL_BG);
  field(&tft, 0, 66, 320, 48, COL_BG, "CYD Clock", F_B24, COL_TEXT, AL_C);
  field(&tft, 0, 116, 320, 22, COL_BG, "ESP32-2432S028", F_R9, COL_MUTED, AL_C);
  // colour test: should look RED / GREEN / BLUE (if not, use Invert colors in Settings)
  tft.fillRoundRect(112, 150, 26, 16, 5, C565(0xFF0000));
  tft.fillRoundRect(147, 150, 26, 16, 5, C565(0x00FF00));
  tft.fillRoundRect(182, 150, 26, 16, 5, C565(0x0000FF));
  for (int i = 0; i <= 40; i++) {
    progressBar(80, 192, 160, 6, i, 40, ACC, COL_TRACK);
    delay(22);
  }
}

// ------------------------------ Arduino ------------------------------
void setup() {
  Serial.begin(115200);
  wxLock = xSemaphoreCreateMutex();
  loadSettings();

  lcd.usePanel(conf.st7789);
  lcd.init();
  lcd.setRotation(conf.flip ? 3 : 1);
  lcd.invertDisplay(conf.invert);
  lcd.setBrightness(conf.bright);
  ledInit();
  ledApply();
  applyTheme();
  tft.fillScreen(COL_BG);

  // reserve the dial buffer before the Wi-Fi stack takes RAM
  dial.setColorDepth(16);
  analogOk = dial.createSprite(172, 172) != nullptr;
  if (!analogOk) conf.face = 0;

  splash();
  applyRotation();  // loads saved touch calibration or runs the calibration wizard
  calcTimeScale();

  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  if (conf.ssid.length()) WiFi.begin(conf.ssid.c_str(), conf.pass.c_str());
  applyTz();

  xTaskCreatePinnedToCore(wxTask, "weather", 12288, nullptr, 1, nullptr, 0);

  {   // hotspot name from the MAC + web server
    uint8_t mac[6];
    WiFi.macAddress(mac);
    char b[28];
    snprintf(b, sizeof(b), "CYD-Clock-%02X%02X", mac[4], mac[5]);
    apSsid = b;
  }
  webSetup();

  needFull = true;
  screen = SCR_HOME;
  pageSince = millis();
}

void loop() {
  handleTouch();
  if (screen == SCR_HOME) updateHome();
  else if (screen == SCR_WIFI) pollScan();
  autoSwitch();
  ledTick();
  netTick();
  webTick();
  if (apJustStarted && screen == SCR_HOME && setupAvail()) {   // show the hotspot details once
    apJustStarted = false;
    if (homePage != 2) fadeTo(2);
  }
  if (screen == SCR_HOME && homePage == 2 && !setupAvail()) {   // got online: back to the clock
    homePage = 0;
    needFull = true;
    pageSince = millis();
  }
  if (locDirty) {   // the weather task found / changed the location
    locDirty = false;
    saveSettings();
    if (screen == SCR_SETTINGS && settingsPage == 2) drawSettings();
  }
  keepWifi();
  delay(4);
}
