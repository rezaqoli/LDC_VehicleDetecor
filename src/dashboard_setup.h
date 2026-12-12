#ifndef DASHBOARD_SETUP_H
#define DASHBOARD_SETUP_H

const char* DASHBOARD_SETUP_HTML = R"RAW(
<!doctype html>
<html lang="fa" dir="rtl">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>تنظیمات دستگاه | LDC1614</title>
<style>
:root{color-scheme:light;--surface:#fff;--bg:#edf3f2;--ink:#152e32;--muted:#526a6d;--line:#d6e4e3;--accent:#0d625c;--soft:#e6f4f0;--danger:#a7323f}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:14px/1.65 Tahoma,Arial,sans-serif}
a{color:var(--accent);text-underline-offset:.2em}h1,h2,p{margin:0}h2{font-size:17px;margin-block-end:12px}p+p{margin-top:8px}
.site{background:#102e32;color:#fff;border-block-end:4px solid #35a48e}.top,.dashboard{width:min(100% - 32px,1240px);margin-inline:auto}
.top{display:flex;justify-content:space-between;align-items:center;gap:12px;padding-block:12px;flex-wrap:wrap}.brand{font-weight:bold;letter-spacing:.08em;color:#ddf4ef}
.nav{display:flex;flex-wrap:wrap;gap:6px}.nav a{text-decoration:none;color:#daf0ec;padding:7px 11px;border-radius:8px}.nav a:hover,.nav a[aria-current=page]{background:#e2f5ee;color:#12383a}
.dashboard{padding-block:20px 46px}.dashboard.narrow{max-width:900px}
.hero{background:#fff;border:1px solid var(--line);border-inline-start:5px solid #138276;border-radius:14px;padding:18px 22px;margin-bottom:12px;display:flex;justify-content:space-between;align-items:center;gap:14px;flex-wrap:wrap}
.hero h1{font-size:clamp(22px,3vw,34px);line-height:1.35}.hero p,.small,.hint{color:var(--muted);font-size:13px}.hero p{margin-block-start:5px}
.conn,.system-status .item,.kv{border:1px solid var(--line);background:#f4faf8;border-radius:9px;padding:6px 10px}.conn{white-space:nowrap}.system-status{display:flex;flex-wrap:wrap;gap:8px;margin-block:12px 18px;font-size:13px}
.status-connected,.up{color:#0a6b55}.status-disconnected,.down{color:var(--danger)}.status-warning{color:#8e5a10}
.card{background:var(--surface);border:1px solid var(--line);border-radius:14px;padding:18px;margin-block-end:14px;box-shadow:0 2px 6px #143c390a;min-width:0}
.row,.actions,.quick-nav{display:flex;flex-wrap:wrap;align-items:center;gap:8px 10px;margin-block:9px}
.quick-nav a{background:#fff;border:1px solid var(--line);border-radius:20px;padding:4px 11px;text-decoration:none}
label{font-weight:bold;font-size:13px}input,select,button{font:inherit;max-width:100%}input:not([type=checkbox]),select{border:1px solid #b9cdca;background:#fbfefd;color:var(--ink);padding:6px 8px;border-radius:7px;min-width:58px}input[type=number]{direction:ltr;width:9ch}
input[type=url],input[type=password],.mono,code{direction:ltr;font-family:Consolas,monospace}input[type=checkbox]{accent-color:var(--accent)}
button{cursor:pointer;background:var(--accent);color:white;border:1px solid transparent;border-radius:8px;padding:7px 12px}button:hover{background:#084c47}button.danger{background:var(--danger)}button.secondary{color:var(--accent);border-color:#b9cdca;background:white}button:disabled{opacity:.55;cursor:default}
:focus-visible{outline:2px solid #b36400;outline-offset:3px}
.table-wrap{overflow:auto}table{width:100%;border-collapse:collapse;font-size:13px}td,th{padding:7px 8px;text-align:center;border-bottom:1px solid var(--line);white-space:nowrap}th{background:#f1f8f6}tbody tr:nth-child(even){background:#f7fbfa}
.grid-9,.grid-5,.grid-4,.grid-2,.metrics{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,145px),1fr));gap:8px}.metrics>div{background:#f1f8f6;border:1px solid var(--line);border-radius:9px;padding:8px 10px}.metrics span{display:block;color:var(--muted);font-size:12px}.metrics strong{font-size:18px}
.class-result,.report{background:#f3faf8;border:1px solid var(--line);padding:12px;border-radius:10px;margin-block-start:10px}
.report-title,.report table{margin-block-start:10px}.report h3{margin:0 0 8px}.report .mono{display:inline-block}
.event-log{height:285px;overflow:auto;background:#122d31;color:#ebf8f6;padding:8px 12px;border-radius:9px;font-size:13px}
.entry{display:grid;grid-template-columns:7ch 7em minmax(0,1fr);gap:8px;padding:6px 0;border-bottom:1px solid #365053;align-items:baseline}.entry time{color:#a7c7c3}.entry span:last-child{overflow-wrap:anywhere;white-space:pre-wrap}.badge{color:#b6e5dc;font-size:12px}.entry[data-kind=err] .badge,.entry[data-kind=err] span:last-child{color:#ffbabe}.entry[data-kind=report] .badge{color:#f9d49a}
details summary{cursor:pointer;font-weight:bold}.field{display:grid;gap:4px}.setup-form{display:grid;gap:12px}.setup-form input[type=url],.setup-form input[type=text]{width:100%}.feedback{min-height:1.6em;color:var(--accent)}.feedback.error{color:var(--danger)}
[hidden]{display:none!important}@media(max-width:600px){.top,.dashboard{width:calc(100% - 20px)}.card,.hero{padding:13px}.nav a{padding:4px 7px}.entry{grid-template-columns:6ch 6em minmax(0,1fr);gap:5px}.row [style*="min-width"]{min-width:0!important}}
</style>
</head>
<body>
<header class="site"><div class="top"><bdi class="brand">LDC1614</bdi><nav class="nav" aria-label="منوی داشبورد"><a href="/dev">مهندسی</a><a href="/tech">فنی</a><a href="/setup" aria-current="page">تنظیمات</a><a href="/mqtt">پایش پیام‌ها</a></nav></div></header>
<main class="dashboard narrow">
<section class="hero"><div><h1>تنظیمات دستگاه</h1><p>وای‌فای، گزارش‌های دوره‌ای و مدیریت دستگاه</p></div><div class="conn" role="status">ارتباط <strong id="connStatus" class="status-disconnected">در انتظار اتصال</strong></div></section>
<div class="system-status" aria-label="وضعیت اتصال دستگاه"><span class="item">وای‌فای <b id="status_wifi">—</b></span><span class="item">مودم <b id="status_modem">—</b></span><span class="item">شبکه <b id="status_network">—</b></span><span class="item">اینترنت <b id="status_data">—</b></span><span class="item">MQTT <b id="status_mqtt">—</b></span></div>
<form id="apForm" class="card setup-form">
  <h2>وای‌فای دستگاه</h2>
  <div class="row"><span class="kv">وضعیت <strong id="apState">—</strong></span><bdi id="apAddress" class="mono"></bdi></div>
  <label class="field" for="idle">خاموش‌شدن پس از آخرین اتصال (دقیقه)
    <input id="idle" type="number" min="0" max="1440" step="1" required disabled>
  </label>
  <p class="hint">مقدار صفر، خاموش‌شدن خودکار را غیرفعال می‌کند. پس از خاموش‌شدن، با فرمان <bdi class="mono">WIFI_AP_ON</bdi> در سریال دوباره آن را روشن کنید.</p>
  <div><button id="apSubmit" disabled>ذخیرهٔ زمان وای‌فای</button></div>
</form>
<form id="reportForm" class="card setup-form">
  <h2>گزارش‌های دوره‌ای ترافیک</h2>
  <label class="field" for="interval">فاصلهٔ گزارش‌ها (دقیقه)
    <input id="interval" type="number" min="0" max="71582" step="1" required disabled>
  </label>
  <p class="hint">مقدار صفر گزارش دوره‌ای را متوقف می‌کند. در زمان قطعی، گزارش‌های دوره‌ای در صف فلش می‌مانند.</p>
  <div class="row">
    <label><input id="enabled" type="checkbox" disabled> گزارش خودکار</label>
    <label><input id="clear" type="checkbox" disabled> شروع شمارش تازه بعد از هر گزارش</label>
  </div>
  <div><button id="reportSubmit" disabled>اعمال تنظیمات گزارش</button></div>
</form>
<section class="card">
  <h2>مدیریت دستگاه</h2>
  <div class="actions">
    <button class="secondary" type="button" onclick="refresh()">خواندن دوباره</button>
    <button type="button" onclick="send('SAVE_ALL')">ذخیرهٔ همهٔ تنظیمات</button>
    <button class="danger" type="button" onclick="if(confirm('دستگاه دوباره راه‌اندازی شود؟')) send('RESET')">راه‌اندازی دوباره</button>
    <a href="/tech">تنظیمات تخصصی حسگر، حلقه و مودم</a>
  </div>
  <p id="feedback" class="feedback" role="status"></p>
</section>
<details class="card"><summary>به‌روزرسانی میان‌افزار از طریق مودم</summary>
  <form id="otaForm" class="setup-form">
    <label class="field" for="otaUrl">نشانی فایل میان‌افزار
      <input id="otaUrl" type="url" required placeholder="http://server/firmware.bin">
    </label>
    <label class="field" for="otaMd5">کد بررسی MD5
      <input id="otaMd5" type="text" required pattern="[A-Fa-f0-9]{32}" dir="ltr">
    </label>
    <div><button>شروع به‌روزرسانی</button></div>
  </form>
</details>
</main>
<script>
// Protocol field values may contain colons (for example ISO timestamps and URLs).
function fields(parts) {
  const values = Object.create(null);
  for (const token of parts) {
    const colon = token.indexOf(':');
    if (colon > 0) values[token.slice(0, colon)] = token.slice(colon + 1);
  }
  return values;
}
function decodeMessage(raw) {
  if (typeof raw !== 'string') return null;
  let text = raw.trim(), topic = '', id = '', envelope = '';
  if (text.startsWith('{')) {
    try {
      const wrapped = JSON.parse(text);
      if (typeof wrapped.payload === 'string') {
        text = wrapped.payload;
        topic = typeof wrapped.topic === 'string' ? wrapped.topic : '';
      }
    } catch (_) { /* Keep unknown text visible. */ }
  }
  const match = /^(RSP|CMD)\|([^|]+)\|([\s\S]*)$/.exec(text);
  if (match) { envelope = match[1]; id = match[2]; text = match[3]; }
  const [type, ...parts] = text.split('|');
  return {text, topic, id, envelope, type, parts, kv: fields(parts)};
}
function statusLabel(v) { return ({UP:'متصل', DOWN:'قطع', UNKNOWN:'نامشخص', on:'روشن', off:'خاموش'})[v] || v; }

const el = id => document.getElementById(id);
let ws;
let apReady = false, reportReady = false;
let reportAcks = null;
const reportInputs = ['interval','enabled','clear','reportSubmit'];
function feedback(text, isError = false) {
  el('feedback').textContent = text;
  el('feedback').classList.toggle('error', isError);
}
function setAvailable() {
  const connected = ws && ws.readyState === WebSocket.OPEN;
  for (const id of ['idle','apSubmit']) el(id).disabled = !connected || !apReady;
  for (const id of reportInputs) el(id).disabled = !connected || !reportReady || !!reportAcks;
}
function send(cmd) {
  if (!ws || ws.readyState !== WebSocket.OPEN) {
    feedback('ارتباط با دستگاه قطع است. اتصال را بررسی کنید.', true);
    return false;
  }
  ws.send(cmd);
  return true;
}
function refresh() { ['GET_SYSTEM_STATUS','GET_WIFI_AP','GET_REPORT_CFG'].forEach(send); }
function fillStatus(v) {
  for (const key of ['wifi','modem','network','data','mqtt']) {
    if (v[key] !== undefined && (key !== 'wifi' || !apReady)) el('status_' + key).textContent = statusLabel(v[key]);
  }
  if (v.wifi_ip && v.wifi_ip !== '0.0.0.0') el('apAddress').textContent = v.wifi_ip;
}
function handle(raw) {
  const m = decodeMessage(raw);
  if (!m) return;
  const {type, parts, kv} = m;
  if (type === 'SYSTEM_STATUS') fillStatus(kv);
  else if (type === 'WIFI_AP') {
    if (kv.state !== undefined) {
      el('apState').textContent = statusLabel(kv.state);
      el('status_wifi').textContent = statusLabel(kv.state);
      const host = location.hostname;
      if (host) el('apAddress').textContent = host;
    }
    if (kv.idle_minutes !== undefined) {
      el('idle').value = kv.idle_minutes;
      apReady = true; setAvailable();
      if (kv.state === undefined) feedback('مهلت وای‌فای در دستگاه ذخیره شد.');
    }
  } else if (type === 'WIFI_AP_ERROR') feedback('ذخیرهٔ مهلت وای‌فای انجام نشد. مقدار باید بین صفر و ۱۴۴۰ باشد.', true);
  else if (type === 'REPORT_CFG' && parts.length >= 3) {
    el('interval').value = Number(parts[1]) / 60000;
    el('enabled').checked = parts[0] === '1';
    el('clear').checked = parts[2] === '1';
    reportReady = true; setAvailable();
  } else if (reportAcks && reportAcks.pending.has(type)) {
    reportAcks.pending.delete(type);
    if (!reportAcks.pending.size) {
      clearTimeout(reportAcks.timer);
      reportAcks = null; setAvailable(); send('GET_REPORT_CFG');
      feedback('تنظیمات گزارش اعمال شد.');
    }
  } else if (type === 'SAVE_ALL_ACK') {
    feedback(parts[0] === 'ok' ? 'تنظیمات در حافظهٔ دستگاه ذخیره شد.' : 'ذخیرهٔ برخی تنظیمات انجام نشد.', parts[0] !== 'ok');
  } else if (type.startsWith('OTA_') && type !== 'OTA_PROGRESS') {
    feedback((type.includes('ERROR') ? 'خطای به‌روزرسانی: ' : 'به‌روزرسانی: ') + m.text, type.includes('ERROR'));
  } else if (type === 'ERROR') feedback('دستگاه خطا گزارش داد: ' + m.text, true);
}
el('apForm').addEventListener('submit', event => {
  event.preventDefault();
  if (send('SET_WIFI_AP_TIMEOUT|' + el('idle').value)) feedback('در حال ذخیرهٔ مهلت وای‌فای…');
});
el('reportForm').addEventListener('submit', event => {
  event.preventDefault();
  const commands = [
    ['SET_REPORT_INTERVAL|' + el('interval').value, 'REPORT_INTERVAL_ACK'],
    ['SET_REPORT_ENABLE|' + Number(el('enabled').checked && Number(el('interval').value) > 0), 'REPORT_ENABLE_ACK'],
    ['SET_REPORT_CLEAR|' + Number(el('clear').checked), 'REPORT_CLEAR_ACK']
  ];
  if (!commands.every(([cmd]) => send(cmd))) return;
  reportAcks = {pending: new Set(commands.map(([,ack]) => ack)), timer:setTimeout(() => {
    reportAcks = null; setAvailable(); send('GET_REPORT_CFG');
    feedback('پاسخ کامل دستگاه دریافت نشد. مقادیر را دوباره بررسی کنید.', true);
  }, 6000)};
  setAvailable();
  feedback('در حال اعمال تنظیمات گزارش…');
});
el('otaForm').addEventListener('submit', event => {
  event.preventDefault();
  const url = el('otaUrl').value.trim(), md5 = el('otaMd5').value.trim();
  if (!/^https?:\/\/[^|]+$/i.test(url) || !/^[a-f0-9]{32}$/i.test(md5)) {
    feedback('نشانی فایل و کد ۳۲ کاراکتری MD5 را بررسی کنید.', true);
    return;
  }
  if (confirm('میان‌افزار از طریق مودم دریافت شود؟')) send('OTA_UPDATE|' + url + '|' + md5);
});
function connect() {
  ws = new WebSocket('ws://' + location.hostname + ':81/');
  ws.onmessage = event => handle(event.data);
  ws.onopen = () => {
    el('connStatus').textContent = 'متصل';
    el('connStatus').className = 'status-connected';
    refresh();
  };
  ws.onclose = () => {
    el('connStatus').textContent = 'قطع · تلاش دوباره';
    el('connStatus').className = 'status-disconnected';
    for (const key of ['wifi','modem','network','data','mqtt']) el('status_' + key).textContent = '—';
    el('apState').textContent = '—';
    apReady = reportReady = false;
    if (reportAcks) { clearTimeout(reportAcks.timer); reportAcks = null; }
    setAvailable();
    setTimeout(connect, 3000);
  };
  ws.onerror = () => feedback('ارتباط با دستگاه برقرار نشد.', true);
}
connect();
</script>
</body>
</html>
)RAW";

#endif // DASHBOARD_SETUP_H
