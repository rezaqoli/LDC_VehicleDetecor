#ifndef DASHBOARD_MQTT_H
#define DASHBOARD_MQTT_H

const char* DASHBOARD_MQTT_HTML = R"RAW(
<!doctype html>
<html lang="fa" dir="rtl">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>مانیتور MQTT | LDC1614</title>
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
<header class="site"><div class="top"><bdi class="brand">LDC1614</bdi><nav class="nav" aria-label="منوی داشبورد"><a href="/dev">مهندسی</a><a href="/tech">فنی</a><a href="/setup">تنظیمات</a><a href="/mqtt" aria-current="page">پایش پیام‌ها</a></nav></div></header>
<main class="dashboard">
<section class="hero"><div><h1>مانیتور MQTT</h1><p>آمار ارسال و پیام‌های دریافتی دستگاه</p></div><div class="conn" role="status">ارتباط <strong id="connStatus" class="status-disconnected">در انتظار اتصال</strong></div></section>
<div class="system-status" aria-label="وضعیت اتصال دستگاه"><span class="item">وای‌فای <b id="status_wifi">—</b></span><span class="item">مودم <b id="status_modem">—</b></span><span class="item">شبکه <b id="status_network">—</b></span><span class="item">اینترنت <b id="status_data">—</b></span><span class="item">MQTT <b id="status_mqtt">—</b></span></div>
<section class="card">
  <h2>وضعیت ارسال به کارگزار</h2>
  <div class="metrics">
    <div><span>ارسال موفق</span><strong id="published">—</strong></div>
    <div><span>پیام کنارگذاشته‌شده</span><strong id="dropped">—</strong></div>
    <div><span>برقراری اتصال</span><strong id="reconnect">—</strong></div>
    <div><span>آخرین خطای ارسال</span><strong id="lastErr" dir="auto">—</strong></div>
  </div>
  <div class="row">
    <span class="kv">کارگزار <bdi id="broker" class="mono">—</bdi></span>
    <span class="kv">شناسهٔ دستگاه <bdi id="client" class="mono">—</bdi></span>
    <span class="kv">موضوع رویداد <bdi id="eventTopic" class="mono">—</bdi></span>
    <button type="button" class="secondary" onclick="refresh()">به‌روزرسانی وضعیت</button>
  </div>
</section>
<section class="card">
  <h2>گزارش ترافیک</h2>
  <p class="small">در زمان قطعی، گزارش‌های دوره‌ای روی فلش ذخیره و پس از اتصال MQTT به ترتیب ارسال می‌شوند. شمارندهٔ بالا مجموع ارسال‌های دستگاه است.</p>
  <div class="actions">
    <button type="button" onclick="sendCmd('GET_REPORT')">خواندن گزارش فعلی</button>
    <button type="button" class="secondary" onclick="if(confirm('پس از خواندن گزارش، شمارنده‌ها صفر شوند؟')) sendCmd('GET_REPORT|1')">خواندن و صفر کردن</button>
    <button type="button" class="danger" onclick="if(confirm('شمارنده‌های فعلی صفر شوند؟')) sendCmd('RESET_STATS')">صفر کردن شمارنده‌ها</button>
  </div>
  <div id="trafficReport" hidden></div>
</section>
<section class="card">
  <h2>پیام‌های دریافتی دستگاه</h2>
  <p class="small">این صفحه پیام‌های WebSocket دستگاه و آمار ارسال MQTT را نشان می‌دهد.</p>
  <div class="actions">
    <label for="filter">نوع پیام</label><select id="filter"><option value="all">همه</option></select>
    <label for="search">جست‌وجو</label><input type="search" id="search" placeholder="متن پیام">
    <label><input id="showRaw" type="checkbox"> متن خام</label>
    <button type="button" class="secondary" id="clearLog">پاک کردن فهرست</button>
  </div>
  <div class="event-log" id="log" aria-label="فهرست پیام‌ها"></div>
</section>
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
const protocolLabels = {
  report:'گزارش ترافیک', traffic:'عبور و سرعت', power:'برق و باتری', network:'شبکه',
  ack:'پاسخ دستگاه', err:'خطا', sys:'سامانه', raw:'سایر', sent:'دستور ارسالی'
};
const vehicleLabels = {Unknown:'نامشخص', Motor:'موتورسیکلت', Car:'سواری', Pickup:'وانت',
  Van:'ون', Bus:'اتوبوس', TruckS:'کامیون سبک', Truck2:'کامیون دو محور',
  Truck3:'کامیون سه محور', 'Truck4+':'کامیون چهار محور و بیشتر'};
const faNumber = new Intl.NumberFormat('fa-IR', {maximumFractionDigits:2});
function localNumber(value) {
  return value == null || value === '' || !Number.isFinite(Number(value)) ? '—' : faNumber.format(Number(value));
}
function statusLabel(v) { return ({UP:'متصل', DOWN:'قطع', UNKNOWN:'نامشخص', on:'روشن', off:'خاموش'})[v] || v; }
function messageKind(m) {
  const t = m.type;
  if (/(?:^|_)(?:ERROR|FAILED|REJECTED)(?:_|$)/.test(t) || /\[(?:ERR|ERROR)\]/i.test(t)
      || m.kv.err || m.parts.includes('partial_failure')) return 'err';
  if (t === 'TRAFFIC_REPORT') return 'report';
  if (/^(EVENT|SPEED|SPEED_STATE|.*VIOLATION)$/.test(t)) return 'traffic';
  if (t === 'POWER' || t.startsWith('BATTERY_')) return 'power';
  if (m.envelope === 'RSP' || /(?:^|_)ACK(?:_|$)/.test(t)) return 'ack';
  if (/^(MQTT_|WIFI|SYSTEM_STATUS|OTA_|GNSS|TIME|SMS|\[LTE\])/.test(t)) return 'network';
  return 'raw';
}
function displayMessage(m) {
  const v = m.kv, p = m.parts;
  const details = [m.topic, m.id].filter(Boolean).join(' · ');
  const suffix = details ? ' [' + details + ']' : '';
  if (/^SET_MQTT_(?:CFG|CONFIG|FULL)/.test(m.type) || m.type === 'MQTT_CFG')
    return m.type + ' · تنظیمات اتصال MQTT' + suffix;
  if (m.type === 'TRAFFIC_REPORT')
    return 'تعداد عبور: ' + localNumber(v.total) + ' · میانگین سرعت: ' + localNumber(v.avg_speed) + ' کیلومتر بر ساعت' + (v.ts ? ' · ' + v.ts : '') + suffix;
  if (m.type === 'POWER') return v.valid === '0' ? 'هنوز نمونه‌ای از ولتاژ ثبت نشده است'
    : 'باتری: ' + localNumber(v.bat) + ' ولت · پنل: ' + localNumber(v.sol) + ' ولت' + suffix;
  if (m.type === 'BATTERY_LOW' || m.type === 'BATTERY_OK')
    return (m.type === 'BATTERY_LOW' ? 'ولتاژ باتری پایین است' : 'ولتاژ باتری بازیابی شد') + ' · ' + localNumber(v.bat) + ' ولت' + suffix;
  if (m.type === 'EVENT') {
    const cls = v.class || v.vehicleClass || v.cls || p[4];
    return 'عبور خودرو · ' + (p[0] || '—') + ' · ' + (vehicleLabels[cls] || cls || 'نامشخص') + suffix;
  }
  if (m.type === 'SPEED' || m.type === 'SPEED_STATE')
    return 'زوج حلقه ' + localNumber(v.idx) + ' · سرعت ' + localNumber(v.speed) + ' کیلومتر بر ساعت' + suffix;
  if (m.type === 'WIFI_AP' && v.idle_minutes !== undefined)
    return 'مهلت بی‌استفاده بودن وای‌فای: ' + (v.idle_minutes === '0' ? 'بدون محدودیت' : localNumber(v.idle_minutes) + ' دقیقه') + suffix;
  return m.text + suffix;
}
function element(tag, text, cls) {
  const node = document.createElement(tag);
  if (text != null) node.textContent = text;
  if (cls) node.className = cls;
  return node;
}
function logEntry(kind, text, date = new Date()) {
  const row = element('div', null, 'entry');
  row.dataset.kind = kind;
  const payload = element('span', text);
  payload.dir = 'auto';
  row.append(element('time', date.toLocaleTimeString('fa-IR')), element('span', protocolLabels[kind] || protocolLabels.raw, 'badge'), payload);
  return row;
}
function formatTrafficReport(container, message) {
  const v = message.kv;
  const metrics = element('div', null, 'metrics');
  const summary = [['total','تعداد عبور',''], ['avg_speed','میانگین سرعت',' کیلومتر بر ساعت'],
    ['dur_s','بازهٔ گزارش',' ثانیه'], ['speed_viol','تخلف سرعت',''],
    ['dist_viol','تخلف فاصله',''], ['lane_viol','تخلف خط','']];
  for (const [key,label,unit] of summary) {
    const block = element('div');
    block.append(element('span', label), element('strong', localNumber(v[key]) + (v[key] == null ? '' : unit)));
    metrics.append(block);
  }
  const header = element('h3', 'گزارش ترافیک');
  if (v.ts) { const ts = element('bdi', v.ts, 'mono'); ts.title = 'زمان ثبت گزارش'; header.append(' · ', ts); }
  const table = element('table'), head = element('thead'), tr = element('tr'), body = element('tbody');
  for (const label of ['ردهٔ خودرو','تعداد','میانگین سرعت (کیلومتر بر ساعت)']) tr.append(element('th',label));
  head.append(tr);
  for (const key of Object.keys(v).filter(k => k.endsWith('_cnt'))) {
    const vehicle = key.slice(0,-4), row = element('tr');
    row.append(element('td', vehicleLabels[vehicle] || vehicle), element('td',localNumber(v[key])), element('td',localNumber(v[vehicle + '_avg'])));
    body.append(row);
  }
  table.append(head,body);
  const wrap = element('div',null,'table-wrap');
  if (body.childElementCount) wrap.append(table);
  container.classList.add('report');
  container.replaceChildren(header, metrics, wrap);
  container.style.display = 'block';
  container.hidden = false;
}

const el = id => document.getElementById(id);
const history = [];
const MAX_MESSAGES = 300;
let ws;
let statusTimer, apState;
let renderPending = false;
for (const [kind,label] of Object.entries(protocolLabels)) {
  const option = element('option', label);
  option.value = kind;
  el('filter').append(option);
}
function render() {
  const kind = el('filter').value;
  const search = el('search').value.trim().toLowerCase();
  const raw = el('showRaw').checked;
  const fragment = document.createDocumentFragment();
  for (let i = history.length - 1; i >= 0; --i) {
    const row = history[i];
    if (kind !== 'all' && row.kind !== kind) continue;
    if (search && !(row.summary + ' ' + row.raw).toLowerCase().includes(search)) continue;
    fragment.append(logEntry(row.kind, raw ? row.raw : row.summary, row.date));
  }
  if (!fragment.childNodes.length) fragment.append(element('p','پیامی برای نمایش نیست.'));
  el('log').replaceChildren(fragment);
}
function addLog(kind, summary, raw = summary) {
  history.push({kind, summary, raw, date:new Date()});
  if (history.length > MAX_MESSAGES) history.shift();
  if (!renderPending) {
    renderPending = true;
    requestAnimationFrame(() => { renderPending = false; render(); });
  }
}
function sendCmd(cmd, quiet = false) {
  if (ws && ws.readyState === WebSocket.OPEN) {
    ws.send(cmd);
    if (!quiet) addLog('sent',cmd);
  } else if (!quiet) addLog('err','ارتباط با دستگاه قطع است.');
}
function poll() { sendCmd('GET_SYSTEM_STATUS',true); sendCmd('GET_MQTT_PUB_STATS',true); }
function refresh() { poll(); sendCmd('GET_MQTT_CFG',true); sendCmd('GET_POWER',true); sendCmd('GET_WIFI_AP',true); }
function handle(raw) {
  const m = decodeMessage(raw);
  if (!m || m.type === 'SENSOR_DATA' || m.type === 'SPEED_STATE') return;
  if (m.type === 'SYSTEM_STATUS') {
    for (const key of ['wifi','modem','network','data','mqtt']) {
      if (m.kv[key] !== undefined && (key !== 'wifi' || apState == null)) el('status_' + key).textContent = statusLabel(m.kv[key]);
    }
    return;
  }
  if (m.type === 'WIFI_AP' && m.kv.state !== undefined) {
    apState = m.kv.state;
    el('status_wifi').textContent = statusLabel(apState);
  }
  if (m.type === 'MQTT_PUB_STATS') {
    for (const key of ['published','dropped','reconnect']) el(key).textContent = localNumber(m.kv[key]);
    el('lastErr').textContent = m.kv.last_err === 'ok' || m.kv.last_err === 'none' ? '—' : (m.kv.last_err || '—');
    return;
  }
  if (m.type === 'MQTT_CFG') {
    el('broker').textContent = (m.parts[1] || m.parts[3] || '—') + (m.parts[2] ? ':' + m.parts[2] : '');
    el('client').textContent = m.parts[0] || '—';
    el('eventTopic').textContent = m.parts[7] || '—';
    addLog('network','تنظیمات کارگزار دریافت شد.');
    return;
  }
  if (m.type === 'TRAFFIC_REPORT') formatTrafficReport(el('trafficReport'),m);
  const summary = displayMessage(m);
  addLog(messageKind(m), summary, /^SET_MQTT_(?:CFG|CONFIG|FULL)/.test(m.type) ? summary : raw);
}
function connect() {
  ws = new WebSocket('ws://' + location.hostname + ':81/');
  ws.onmessage = event => handle(event.data);
  ws.onopen = () => {
    el('connStatus').textContent = 'متصل';
    el('connStatus').className = 'status-connected';
    addLog('sys','ارتباط با دستگاه برقرار شد.');
    refresh(); sendCmd('GET_REPORT',true);
    statusTimer = setInterval(poll, 12000);
  };
  ws.onclose = () => {
    clearInterval(statusTimer);
    apState = null;
    el('connStatus').textContent = 'قطع · تلاش دوباره';
    el('connStatus').className = 'status-disconnected';
    for (const key of ['wifi','modem','network','data','mqtt']) el('status_' + key).textContent = '—';
    addLog('sys','ارتباط قطع شد. تلاش برای اتصال دوباره…');
    setTimeout(connect,3000);
  };
  ws.onerror = () => addLog('err','خطای ارتباط با دستگاه.');
}
for (const id of ['filter','showRaw','search']) el(id).addEventListener('input',render);
el('clearLog').onclick = () => { history.length = 0; render(); };
render();
connect();
</script>
</body>
</html>
)RAW";

#endif // DASHBOARD_MQTT_H
