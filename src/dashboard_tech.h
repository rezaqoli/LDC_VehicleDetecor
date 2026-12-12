#ifndef DASHBOARD_TECH_H
#define DASHBOARD_TECH_H

const char* DASHBOARD_TECH_HTML = R"RAW(
<!doctype html>
<html lang="fa" dir="rtl">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>داشبورد فنی | LDC1614</title>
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
<header class="site"><div class="top"><bdi class="brand">LDC1614</bdi><nav class="nav" aria-label="منوی داشبورد"><a href="/dev">مهندسی</a><a href="/tech" aria-current="page">فنی</a><a href="/setup">تنظیمات</a><a href="/mqtt">پایش پیام‌ها</a></nav></div></header>
<main class="dashboard">
<section class="hero"><div><h1>داشبورد فنی</h1><p>شبکه، حسگرها و عیب‌یابی دستگاه</p></div><div class="conn" role="status">ارتباط <strong id="connStatus" class="status-disconnected">در انتظار اتصال</strong></div></section>
<div class="system-status" aria-label="وضعیت اتصال دستگاه"><span class="item">وای‌فای <b id="status_wifi">—</b></span><span class="item">مودم <b id="status_modem">—</b></span><span class="item">شبکه <b id="status_network">—</b></span><span class="item">اینترنت <b id="status_data">—</b></span><span class="item">MQTT <b id="status_mqtt">—</b></span></div>
<nav class="quick-nav" aria-label="بخش‌های صفحه"><a href="#network">شبکه</a><a href="#sensors">حسگرها</a><a href="#traffic">گزارش ترافیک</a><a href="#power">باتری</a><a href="#activity">فعالیت</a></nav>
<div class="card">
  <h2>دستگاه</h2>
  <div class="row">
    <button onclick="sendCmd('GET_MQTT_CFG')">تنظیمات MQTT</button>
    <button onclick="sendCmd('GET_WIFI')">وضعیت وای‌فای</button>
    <button onclick="sendCmd('GET_SENSOR_LC')">تنظیمات حسگر</button>
    <button onclick="sendCmd('GET_LOOP_CFG')">تنظیمات حلقه</button>
    <button onclick="sendCmd('GET_TRAFFIC_RULES')">خواندن قوانین</button>
    <button onclick="sendCmd('GET_REPORT_CFG')">تنظیمات گزارش</button>
    <button onclick="sendCmd('GET_DEFAULT_KMH')">سرعت پیش‌فرض</button>
    <button onclick="sendCmd('GET_CPU')">بار پردازنده</button>
    <button onclick="refreshAll()">به‌روزرسانی همه</button>
    <button class="ok" onclick="sendCmd('SAVE_ALL')">ذخیرهٔ همهٔ تنظیمات</button>
    <button class="danger" onclick="if(confirm('دستگاه دوباره راه‌اندازی شود؟')) sendCmd('RESET')">راه‌اندازی دوباره</button>
  </div>
</div>

<div class="card">
  <h2>اطلاعات وای‌فای</h2>
  <div class="row">
    <label>نام شبکه</label><input type="text" id="wf_ssid" value="-" style="min-width:160px" readonly>
    <label>نشانی IP</label><input type="text" id="wf_ip" value="-" style="min-width:120px" readonly>
    <label>قدرت سیگنال</label><input type="text" id="wf_rssi" value="-" style="min-width:60px" readonly>
  </div>
</div>

<div class="card" id="network">
  <h2>تنظیم کارگزار MQTT</h2>
  <div class="row">
    <label>شناسهٔ دستگاه</label><input type="text" id="mq_id" value="ESP32_Vehicle_Detector" style="min-width:200px">
    <label>نام میزبان</label><input type="text" id="mq_server" value="iot.iolink.ir" style="min-width:160px">
    <label>درگاه</label><input type="number" id="mq_port" value="1883" step="1">
    <label>نشانی IP (اختیاری)</label><input type="text" id="mq_ip" value="0.0.0.0" style="min-width:120px">
  </div>
  <div class="row" style="margin-top:6px;">
    <label>نام کاربری</label><input type="text" id="mq_user" value="" style="min-width:120px">
    <label>گذرواژه</label><input type="password" id="mq_pass" value="" style="min-width:120px">
    <label>نام نقطهٔ دسترسی LTE</label><input type="text" id="mq_apn" value="shatelmobile" style="min-width:140px">
  </div>
  <div class="row" style="margin-top:6px;">
    <label>موضوع رویدادها</label><input type="text" id="mq_topic_events" value="vehicles/events" style="min-width:180px">
    <label>موضوع فرمان‌ها</label><input type="text" id="mq_topic_commands" value="vehicles/commands" style="min-width:180px">
    <label>موضوع پاسخ‌ها</label><input type="text" id="mq_topic_responses" value="vehicles/command_responses" style="min-width:200px">
  </div>
  <div class="row" style="margin-top:8px;">
    <button class="ok" onclick="sendMqttCfg()">ذخیرهٔ MQTT (نیازمند راه‌اندازی دوباره)</button>
  </div>
  <p class="small">تغییر تنظیمات کارگزار پس از راه‌اندازی دوباره اعمال می‌شود.</p>
</div>

<div class="card" id="sensors">
  <h2>اندوکتانس و ظرفیت کانال‌ها</h2>
  <div class="table-wrap"><table>
    <tr><th>حسگر</th><th>کانال</th><th>L (µH)</th><th>C (pF)</th><th>زمان تبدیل</th><th>درایور</th><th>اعمال</th></tr>
    <tbody id="lcTbl"></tbody>
  </table></div>
  <p class="small">تغییر هر کانال همان لحظه اعمال و در دستگاه ذخیره می‌شود.</p>
</div>

<div class="card">
  <h2>تنظیم چهار زوج حلقه</h2>
  <div class="table-wrap"><table>
    <tr><th>زوج</th><th>فعال</th><th>فاصله (متر)</th><th>حسگر اول</th><th>کانال اول</th><th>حسگر دوم</th><th>کانال دوم</th><th>آخرین سرعت</th><th>اعمال</th></tr>
    <tbody id="lpTbl"></tbody>
  </table></div>
</div>

<div class="card" style="border-left: 4px solid #dc3545;">
  <h2>قوانین ترافیک</h2>
  <div class="row">
    <label>حد سرعت</label><input type="number" id="rule_speed" value="100" step="1">
    <label>تلرانس</label><input type="number" id="rule_tol" value="5" step="1">
    <label>حداقل فاصله (متر)</label><input type="number" id="rule_dist" value="30" step="1">
    <label>حداقل فاصلهٔ زمانی (ثانیه)</label><input type="number" id="rule_headway" value="1.2" step="0.1">
    <label>حداکثر فاصلهٔ زمانی (میلی‌ثانیه)</label><input type="number" id="rule_maxheadway" value="20000" step="1000">
  </div>
  <div class="row" style="margin-top:6px;">
    <label>مدت عبور از خط</label><input type="number" id="rule_straddle_ms" value="100" step="10">
    <label>نسبت عبور از خط</label><input type="number" id="rule_straddle_ratio" value="0.25" step="0.05">
    <label>سرعت فرضی (کیلومتر بر ساعت)</label><input type="number" id="rule_assume" value="0" step="1">
    <button class="ok" onclick="sendRules()">اعمال قوانین</button>
  </div>
</div>

<div class="card" style="border-left: 4px solid #ffc107;">
  <h2>تنظیم گزارش‌ها</h2>
  <div class="row">
    <label>فاصلهٔ گزارش (دقیقه)</label><input type="number" id="rpt_interval" value="5" step="1" min="0">
    <button onclick="sendCmd('SET_REPORT_INTERVAL|' + el('rpt_interval').value)">اعمال فاصله</button>
    <label>گزارش خودکار</label><select id="rpt_enable"><option value="1">روشن</option><option value="0">خاموش</option></select>
    <button onclick="sendCmd('SET_REPORT_ENABLE|' + el('rpt_enable').value)">اعمال</button>
    <label>شروع شمارش تازه</label><select id="rpt_clear"><option value="0">خیر</option><option value="1">بله</option></select>
    <button onclick="sendCmd('SET_REPORT_CLEAR|' + el('rpt_clear').value)">اعمال</button>
  </div>
</div>

<div class="card" style="border-left: 4px solid #17a2b8;">
  <h2>چیدمان حلقه‌ها</h2>
  <div class="row">
    <label>شناسهٔ محل</label><input type="text" id="geo_site" value="SITE-01" style="min-width:80px">
    <label>تعداد خطوط</label><input type="number" id="geo_lanes" value="4" min="1" max="8">
    <label>عرض خط (متر)</label><input type="number" id="geo_lane_w" value="3.5" step="0.1">
    <label>حد سرعت</label><input type="number" id="geo_speed" value="100" step="1">
    <label>جهت (درجه)</label><input type="number" id="geo_dir" value="0" step="1">
    <button class="ok" onclick="sendCmd('SET_LOOP_GEOMETRY|' + el('geo_site').value + '|' + el('geo_lanes').value + '|' + el('geo_lane_w').value + '|' + el('geo_speed').value + '|' + el('geo_dir').value)">اعمال چیدمان محل</button>
    <button onclick="sendCmd('GET_LOOP_GEOMETRY')">به‌روزرسانی</button>
  </div>
</div>

<div class="card">
  <h2>پردازنده</h2>
  <div class="small">هستهٔ ۰ <span id="cpu0">0</span>٪ · هستهٔ ۱ <span id="cpu1">0</span>٪</div>
</div>

<section class="card"><h2>عیب‌یابی مودم و تشخیص</h2>
  <div class="row"><span class="kv">تشخیص <b id="dc_state">—</b></span>
  <span class="kv">MQTT ارسال‌شده <b id="mp_published">—</b></span>
  <span class="kv">کنارگذاشته‌شده <b id="mp_dropped">—</b></span>
  <span class="kv">اتصال دوباره <b id="mp_reconnect">—</b></span>
  <span class="kv">خطا <bdi id="mp_err">—</bdi></span></div>
  <div class="row"><span class="kv">پیامک خروجی <b id="sms_sent">—</b></span>
  <span class="kv">ورودی <b id="sms_rcvd">—</b></span>
  <span class="kv">غیرمجاز <b id="sms_unauth">—</b></span>
  <span class="kv">آخرین فرستنده <bdi id="sms_last">—</bdi></span></div>
  <p id="sms_contacts" class="small"></p>
  <button type="button" class="secondary" onclick="['GET_MQTT_PUB_STATS','GET_DETECTION_STATE','GET_SMS_STATS'].forEach(sendCmd)">به‌روزرسانی عیب‌یابی</button>
</section>
<section class="card" id="traffic"><h2>گزارش ترافیک</h2>
  <button type="button" class="secondary" onclick="sendCmd('GET_REPORT')">خواندن گزارش فعلی</button>
  <div id="trafficReport" hidden></div></section>
<section class="card" id="power"><h2>برق و باتری</h2>
  <div class="row"><span class="kv">باتری <b id="pm_bat">—</b> ولت</span>
  <span class="kv">پنل <b id="pm_sol">—</b> ولت</span>
  <span class="kv">وضعیت <b id="pm_state">—</b></span>
  <span class="kv">آخرین نمونه <b id="pm_age">—</b> ثانیه پیش</span>
  <button type="button" class="secondary" onclick="sendCmd('GET_POWER')">خواندن ولتاژ</button></div>
  <p id="pm_warn" class="status-warning" hidden>باتری ضعیف است؛ گزارش‌های دوره‌ای در زمان قطعی در صف فلش می‌مانند.</p>
</section>
<div class="card" id="activity">
  <h2>فعالیت دستگاه</h2>
  <div id="eventLog" class="event-log" aria-label="فهرست فعالیت دستگاه"></div>
  <button onclick="el('eventLog').replaceChildren()">پاک کردن</button>
</div>

<div class="card" style="border-left: 4px solid #0d6efd;">
  <h2>همگام‌سازی ساعت</h2>
  <div class="row">
    <span class="kv">همگام‌سازی <b id="tm_synced">no</b></span>
    <span class="kv">زمان <b id="tm_iso">-</b></span>
    <span class="kv">زمان یونیکس <b id="tm_epoch">-</b></span>
    <span class="kv">آخرین همگام‌سازی <b id="tm_last">-</b></span>
  </div>
  <div class="row" style="margin-top:8px;">
    <button onclick="sendCmd('GET_TIME')">به‌روزرسانی</button>
  </div>
</div>

<div class="card" style="border-left: 4px solid #6610f2;">
  <h2>موقعیت ماهواره‌ای</h2>
  <div class="row">
    <span class="kv">State: <b id="gnss_state">خاموش</b></span>
    <span class="kv">عرض جغرافیایی <b id="gnss_lat">-</b></span>
    <span class="kv">طول جغرافیایی <b id="gnss_lon">-</b></span>
    <span class="kv">ارتفاع <b id="gnss_alt">-</b> متر</span>
    <span class="kv">ماهواره‌ها <b id="gnss_sat">-</b></span>
    <span class="kv">دقت <b id="gnss_acc">-</b> متر</span>
    <span class="kv">آخرین موقعیت <b id="gnss_age">-</b> ثانیه</span>
    <span class="kv">سرعت <b id="gnss_spd">-</b> کیلومتر بر ساعت</span>
  </div>
  <div class="row" style="margin-top:8px;">
    <button onclick="sendCmd('GET_GPS')">گرفتن موقعیت (۸ ثانیه)</button>
    <button onclick="sendCmd('GET_GPS_STATUS')">وضعیت</button>
    <button onclick="sendCmd('GET_GPS_LAST')">آخرین موقعیت</button>
    <button onclick="sendCmd('GPS_OFF')">خاموش کردن</button>
  </div>
  <p class="small">برای روشن کردن GNSS، «گرفتن موقعیت» را بزنید. GNSS پس از دو دقیقه بی‌استفاده بودن خاموش می‌شود.</p>
</div>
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

function updatePower(v) {
  if (v.valid === '0') {
    for (const id of ['pm_bat','pm_sol','pm_age','pm_state']) el(id).textContent = '—';
    el('pm_warn').hidden = true;
    return;
  }
  for (const [k,id] of [['bat','pm_bat'],['sol','pm_sol'],['age_s','pm_age']]) {
    if (v[k] !== undefined) el(id).textContent = localNumber(v[k]);
  }
  if (v.low !== undefined) {
    el('pm_state').textContent = v.low === '1' ? 'ضعیف' : 'عادی';
    el('pm_warn').hidden = v.low !== '1';
  }
}
let ws;
let apState = null;
const IP = window.location.hostname;
function el(id){ return document.getElementById(id); }

function updateSystemStatus(data) {
  const v = decodeMessage(data).kv;
  for (const key of ['wifi','modem','network','data','mqtt']) {
    const value = key === 'wifi' && apState !== null ? apState : v[key];
    if (value === undefined) continue;
    const node = el('status_' + key);
    node.textContent = statusLabel(value);
    node.className = value === 'UP' || value === 'on' ? 'status-connected'
      : value === 'UNKNOWN' ? '' : 'status-disconnected';
  }
}

function connect(){
  ws = new WebSocket('ws://' + IP + ':81/');
  ws.onopen = () => {
    el('connStatus').innerText = 'متصل';
    el('connStatus').className = 'status-connected';
    log('[System] ارتباط با دستگاه برقرار شد.');
    sendCmd('GET_SYSTEM_STATUS');
    sendCmd('GET_WIFI_AP');
    refreshAll();
    if (window._statusInterval) clearInterval(window._statusInterval);
    //window._statusInterval = setInterval(() => sendCmd('GET_SYSTEM_STATUS'), 5000);
  };
  ws.onclose = () => {
    apState = null;
    if (window._statusInterval) clearInterval(window._statusInterval);
    for (const key of ['wifi','modem','network','data','mqtt']) el('status_' + key).textContent = '—';
    el('connStatus').innerText = 'قطع · تلاش دوباره';
    el('connStatus').className = 'status-disconnected';
    log('[System] ارتباط قطع شد. تلاش برای اتصال دوباره…');
    setTimeout(connect, 3000);
  };
  ws.onerror = () => log('[System] خطای ارتباط');
  ws.onmessage = (e) => handleMessage(e.data);
}

function log(msg) {
  const box = el('eventLog');
  const raw = String(msg);
  if (raw.startsWith('SENSOR_DATA|')) return;
  const sent = raw.startsWith('[Sent] ');
  const system = raw.startsWith('[System] ');
  const m = decodeMessage(raw.replace(/^\[(?:Msg|Ack|Sent|System)\] /, ''));
  const kind = sent ? 'sent' : system ? (/خطا/.test(raw) ? 'err' : 'sys') : messageKind(m);
  box.prepend(logEntry(kind, displayMessage(m)));
  if (box.childElementCount > 200) box.lastElementChild.remove();
}

function sendCmd(c){
  if (ws && ws.readyState === WebSocket.OPEN){
    ws.send(c);
    log('[Sent] ' + c);
  } else { log('[System] ارتباط با دستگاه قطع است.'); }
}

function refreshAll(){
  sendCmd('GET_MQTT_CFG');
  sendCmd('GET_WIFI');
  sendCmd('GET_SENSOR_LC');
  sendCmd('GET_LOOP_CFG');
  sendCmd('GET_TRAFFIC_RULES');
  sendCmd('GET_REPORT_CFG');
  sendCmd('GET_DEFAULT_KMH');
  sendCmd('GET_LOOP_GEOMETRY');
  sendCmd('GET_CPU');
  sendCmd('GET_POWER');
  sendCmd('GET_TIME');
  sendCmd('GET_GPS_STATUS');
  sendCmd('GET_DETECTION_STATE');
  sendCmd('GET_MQTT_PUB_STATS');
  sendCmd('GET_SMS_STATS');
}

function parseKv(payload, sep) { return fields(payload.split(sep)); }

// Build LC table (8 rows: S0C0..S0C3, S1C0..S1C3)
function buildLcTable(){
  const tb = el('lcTbl');
  tb.innerHTML = '';
  for (let s=0; s<2; s++){
    for (let ch=0; ch<4; ch++){
      const row = document.createElement('tr');
      row.innerHTML = `
        <td>S${s+1}</td><td>C${ch}</td>
        <td><input type="number" id="lc_${s}_${ch}_l" value="13" step="0.1"></td>
        <td><input type="number" id="lc_${s}_${ch}_c" value="100" step="1"></td>
        <td><input type="text" id="lc_${s}_${ch}_ct" value="0x9C40" style="min-width:70px"></td>
        <td><input type="text" id="lc_${s}_${ch}_dc" value="0xA000" style="min-width:70px"></td>
        <td><button onclick="sendLC(${s},${ch})">اعمال</button></td>`;
      tb.appendChild(row);
    }
  }
}
function sendLC(s, ch){
  const L = el('lc_' + s + '_' + ch + '_l').value;
  const C = el('lc_' + s + '_' + ch + '_c').value;
  sendCmd('SET_LC|' + s + '|' + ch + '|' + L + '|' + C);
}

// Build loop pair table
function buildLpTable(){
  const tb = el('lpTbl');
  tb.innerHTML = '';
  const defaults = [
    [0, 0, 0, 1], [0, 2, 0, 3], [1, 0, 1, 1], [1, 2, 1, 3]
  ];
  for (let i=0; i<4; i++){
    const d = defaults[i];
    const row = document.createElement('tr');
    row.innerHTML = `
      <td>${i}</td>
      <td><select id="lp_${i}_en"><option value="1">روشن</option><option value="0">خاموش</option></select></td>
      <td><input type="number" id="lp_${i}_dist" value="0.4" step="0.1"></td>
      <td><select id="lp_${i}_s1"><option value="0" ${d[0]===0?'selected':''}>S1</option><option value="1" ${d[0]===1?'selected':''}>S2</option></select></td>
      <td><select id="lp_${i}_c1">${[0,1,2,3].map(c=>`<option value="${c}" ${d[1]===c?'selected':''}>${c}</option>`).join('')}</select></td>
      <td><select id="lp_${i}_s2"><option value="0" ${d[2]===0?'selected':''}>S1</option><option value="1" ${d[2]===1?'selected':''}>S2</option></select></td>
      <td><select id="lp_${i}_c2">${[0,1,2,3].map(c=>`<option value="${c}" ${d[3]===c?'selected':''}>${c}</option>`).join('')}</select></td>
      <td id="lp_${i}_speed">-</td>
      <td><button class="ok" onclick="sendLp(${i})">اعمال</button></td>`;
    tb.appendChild(row);
  }
}
function sendLp(i){
  sendCmd('CONFIG_SET|' + i + '|' + el('lp_' + i + '_en').value + '|' + el('lp_' + i + '_dist').value +
    '|' + el('lp_' + i + '_s1').value + '|' + el('lp_' + i + '_c1').value +
    '|' + el('lp_' + i + '_s2').value + '|' + el('lp_' + i + '_c2').value);
}

function sendMqttCfg(){
  sendCmd('SET_MQTT_FULL|' + el('mq_id').value + '|' + el('mq_server').value + '|' +
    el('mq_port').value + '|' + el('mq_ip').value + '|' + el('mq_user').value + '|' +
    el('mq_pass').value + '|' + el('mq_apn').value + '|' + el('mq_topic_events').value + '|' +
    el('mq_topic_commands').value + '|' + el('mq_topic_responses').value);
}

function sendRules(){
  sendCmd('SET_RULES|' + el('rule_speed').value + '|' + el('rule_tol').value + '|' +
    el('rule_dist').value + '|' + el('rule_headway').value + '|' + el('rule_maxheadway').value + '|' +
    el('rule_straddle_ms').value + '|' + el('rule_straddle_ratio').value + '|' + el('rule_assume').value);
}

function parseEvent(data){
  const parts = data.split('|');
  if (parts.length < 2) return;

  const channel = parts[1] || 'unknown';
  const values = {};
  if (parts.length > 2 && parts[2].indexOf(':') > 0) {
    for (let i = 2; i < parts.length; i++) {
      const sep = parts[i].indexOf(':');
      if (sep > 0) values[parts[i].substring(0, sep)] = parts[i].substring(sep + 1);
    }
  } else if (parts.length >= 7) {
    values.start = parts[2];
    values.end = parts[3];
    values.dur = parts[4];
    values.class = parts[5];
    values.len = parts[6];
  } else {
    return;
  }

  const vehicleClass = values.class || values.vehicleClass || values.cls || '--';
  const duration = values.dur || '--';
  const length = values.len || '--';
  log('[Event] ' + channel + ' class=' + vehicleClass + ' dur=' + duration + 'ms len=' + length + 'm');
}

function parseSpeedMessage(data){
  const parts = data.split('|');
  const values = {};
  for (let i = 1; i < parts.length; i++) {
    const sep = parts[i].indexOf(':');
    if (sep > 0) values[parts[i].substring(0, sep)] = parts[i].substring(sep + 1);
  }

  const idx = Number(values.idx);
  if (!Number.isInteger(idx) || idx < 0 || idx > 3) return;

  const speedCell = el('lp_' + idx + '_speed');
  if (speedCell) {
    if (data.startsWith('SPEED_STATE|') && values.valid === '0') {
      speedCell.innerText = '-';
    } else {
      const speed = values.speed || '0';
      speedCell.innerText = data.startsWith('SPEED_STATE|')
        ? speed + ' km/h'
        : speed + ' km/h - ' + (values.len || '0') + 'm';
    }
  }

  if (!data.startsWith('SPEED_STATE|')) {
    log('🏁 SPEED pair ' + idx + ': ' + (values.speed || '0') + ' km/h, ' +
      (values.type || '--') + ', len=' + (values.len || '0') + 'm');
  }
}

function handleMessage(d){
  const message = decodeMessage(d);
  if (!message) return;
  d = message.text;
  if (message.type === 'WIFI_AP' && message.kv.state !== undefined) {
    apState = message.kv.state;
    el('status_wifi').textContent = statusLabel(apState);
    if (apState === 'on') { el('wf_ssid').value = 'ESP-AP'; el('wf_ip').value = location.hostname; }
    return;
  }
  if (message.type === 'POWER') { updatePower(message.kv); return; }
  if (message.type === 'BATTERY_LOW' || message.type === 'BATTERY_OK') { log(message.text); return; }
  if (d.startsWith('SYSTEM_STATUS|')) {
    updateSystemStatus(d);
  } else if (d.startsWith('SENSOR_DATA|')) {
    // High-rate stream — ignore in log so important messages stay visible.
    return;
  } else if (d.startsWith('MQTT_CFG|')) {
    // MQTT_CFG|id|server|port|ip|user|pass|apn|topic_events|topic_commands|topic_responses
    const p = d.split('|');
    if (p.length >= 11) {
      el('mq_id').value = p[1];
      el('mq_server').value = p[2];
      el('mq_port').value = p[3];
      el('mq_ip').value = p[4];
      el('mq_user').value = p[5];
      el('mq_pass').value = p[6];
      el('mq_apn').value = p[7];
      el('mq_topic_events').value = p[8];
      el('mq_topic_commands').value = p[9];
      el('mq_topic_responses').value = p[10];
    }
  } else if (d.startsWith('WIFI|')) {
    // WIFI|ssid|ip|rssi
    const p = d.split('|');
    if (p.length >= 4 && apState !== 'on') {
      el('wf_ssid').value = p[1];
      el('wf_ip').value = p[2];
      el('wf_rssi').value = p[3];
    }
  } else if (d.startsWith('SENSOR_LC|')) {
    // SENSOR_LC|s0c0:L|C|ct|dc|... per channel
    const p = d.split('|').slice(1);
    p.forEach(tok => {
      const kv = tok.split(':');
      if (kv.length === 5) {
        const id = kv[0]; // e.g. s0c0
        const m = id.match(/^s([01])c([0-3])$/);
        if (m) {
          const s = +m[1], ch = +m[2];
          el('lc_' + s + '_' + ch + '_l').value = kv[1];
          el('lc_' + s + '_' + ch + '_c').value = kv[2];
          el('lc_' + s + '_' + ch + '_ct').value = kv[3];
          el('lc_' + s + '_' + ch + '_dc').value = kv[4];
        }
      }
    });
  } else if (d.startsWith('CONFIG_ACK|')) {
    // CONFIG_ACK|idx:0|dual:1|dist:0.4|s1:0|c1:0|s2:1|c2:0
    const vals = {};
    d.substring(11).split('|').forEach(kv => {
      const x = kv.split(':');
      if (x.length === 2) vals[x[0]] = x[1];
    });
    const idx = (vals.idx !== undefined) ? parseInt(vals.idx) : 0;
    if (idx >= 0 && idx < 4) {
      if (vals.dual !== undefined) el('lp_' + idx + '_en').value = vals.dual;
      if (vals.dist !== undefined) el('lp_' + idx + '_dist').value = vals.dist;
      if (vals.s1 !== undefined) el('lp_' + idx + '_s1').value = vals.s1;
      if (vals.c1 !== undefined) el('lp_' + idx + '_c1').value = vals.c1;
      if (vals.s2 !== undefined) el('lp_' + idx + '_s2').value = vals.s2;
      if (vals.c2 !== undefined) el('lp_' + idx + '_c2').value = vals.c2;
    }
    log('[Ack] پیکربندی حلقه اعمال شد.');
  } else if (d.startsWith('EVENT|')) {
    parseEvent(d);
  } else if (d.startsWith('SPEED_STATE|') || d.startsWith('SPEED|')) {
    parseSpeedMessage(d);
  } else if (d.startsWith('RULES_ACK')) {
    // RULES_ACK|limit:...|tol:...
    const vals = {};
    d.split('|').slice(1).forEach(kv => {
      const x = kv.split(':');
      if (x.length === 2) vals[x[0]] = x[1];
    });
    if (vals.limit !== undefined) el('rule_speed').value = vals.limit;
    if (vals.tol !== undefined) el('rule_tol').value = vals.tol;
    if (vals.min_dist !== undefined) el('rule_dist').value = vals.min_dist;
    if (vals.min_headway !== undefined) el('rule_headway').value = vals.min_headway;
    if (vals.max_headway !== undefined) el('rule_maxheadway').value = vals.max_headway;
    if (vals.straddle_ms !== undefined) el('rule_straddle_ms').value = vals.straddle_ms;
    if (vals.straddle_ratio !== undefined) el('rule_straddle_ratio').value = vals.straddle_ratio;
    if (vals.assume_kmh !== undefined) el('rule_assume').value = vals.assume_kmh;
    log('[Ack] قوانین اعمال شدند.');
  } else if (d.startsWith('REPORT_INTERVAL_ACK|')) {
    log('📝 Report interval updated');
  } else if (d.startsWith('REPORT_ENABLE_ACK') || d.startsWith('REPORT_CLEAR_ACK')) {
    log('📝 Report option updated');
  } else if (d.startsWith('REPORT_CFG|')) {
    // REPORT_CFG|enabled|interval_min|clear
    const p = d.split('|');
    if (p.length >= 4) {
      el('rpt_enable').value = p[1];
      el('rpt_interval').value = (parseInt(p[2]) / 60000) || 0;
      el('rpt_clear').value = p[3];
    }
  } else if (message.type === 'TRAFFIC_REPORT') {
    formatTrafficReport(el('trafficReport'), message);
    log(message.text);
  } else if (d.startsWith('DEFAULT_KMH|')) {
    const p = d.split('|');
    if (p.length >= 2) {
      const v = parseFloat(p[1]);
      if (!isNaN(v)) window._default_kmh = v;
    }
  } else if (d.startsWith('LOOP_GEOMETRY')) {
    log('[Geometry] ' + d.substring(0, 80) + (d.length > 80 ? '...' : ''));
    if (!d.startsWith('LOOP_GEOMETRY_ACK')) {
      const vals = {};
      d.split('|').slice(1).forEach(kv => {
        const x = kv.split(':');
        if (x.length === 2) vals[x[0]] = x[1];
      });
      if (vals.site !== undefined) el('geo_site').value = vals.site;
      if (vals.lanes !== undefined) el('geo_lanes').value = vals.lanes;
      if (vals.lane_w !== undefined) el('geo_lane_w').value = vals.lane_w;
      if (vals.speed_limit !== undefined) el('geo_speed').value = vals.speed_limit;
      if (vals.dir !== undefined) el('geo_dir').value = vals.dir;
    }
  } else if (d.startsWith('CPU_ACK|')) {
    const p = d.split('|');
    el('cpu0').innerText = p[1] || '0';
    el('cpu1').innerText = p[2] || '0';
  } else if (d.startsWith('SAVE_ALL_ACK')) {
    log(d);
  } else if (d.startsWith('MQTT_PUB_STATS|')) {
    const v = parseKv(d.substring('MQTT_PUB_STATS|'.length), '|');
    if (v.published !== undefined) el('mp_published').innerText = v.published;
    if (v.dropped   !== undefined) el('mp_dropped').innerText   = v.dropped;
    if (v.reconnect !== undefined) el('mp_reconnect').innerText = v.reconnect;
    if (v.last_err  !== undefined) el('mp_err').innerText      = v.last_err;
  } else if (d.startsWith('MQTT_PUB_STATS_RESET_ACK')) {
    log('🧮 MQTT pub stats reset');
    el('mp_published').innerText = '0';
    el('mp_dropped').innerText   = '0';
    el('mp_reconnect').innerText = '0';
    el('mp_err').innerText       = 'none';
  } else if (d.startsWith('TIME|')) {
    const v = parseKv(d.substring(5), '|');
    if (v.synced !== undefined) el('tm_synced').innerText = (v.synced === '1') ? 'انجام شده' : 'در انتظار';
    if (v.iso    !== undefined) el('tm_iso').innerText    = v.iso || '-';
    if (v.epoch  !== undefined) el('tm_epoch').innerText  = v.epoch;
    if (v.last_sync !== undefined) el('tm_last').innerText = v.last_sync;
  } else if (d.startsWith('GNSS|')) {
    const v = parseKv(d.substring(5), '|');
    if (v.state !== undefined) el('gnss_state').innerText = v.state;
    if (v.lat   !== undefined) el('gnss_lat').innerText   = v.lat;
    if (v.lon   !== undefined) el('gnss_lon').innerText   = v.lon;
    if (v.alt   !== undefined) el('gnss_alt').innerText   = v.alt;
    if (v.sat   !== undefined) el('gnss_sat').innerText   = v.sat;
    if (v.acc   !== undefined) el('gnss_acc').innerText   = v.acc;
    if (v.spd   !== undefined) el('gnss_spd').innerText   = v.spd;
  } else if (d.startsWith('GNSS_LAST|')) {
    const v = parseKv(d.substring(10), '|');
    if (v.state !== undefined) el('gnss_state').innerText = v.state;
    if (v.lat   !== undefined) el('gnss_lat').innerText   = v.lat;
    if (v.lon   !== undefined) el('gnss_lon').innerText   = v.lon;
    if (v.alt   !== undefined) el('gnss_alt').innerText   = v.alt;
    if (v.sat   !== undefined) el('gnss_sat').innerText   = v.sat;
    if (v.acc   !== undefined) el('gnss_acc').innerText   = v.acc;
    if (v.spd   !== undefined) el('gnss_spd').innerText   = v.spd;
    if (v.age_s !== undefined) el('gnss_age').innerText   = v.age_s;
  } else if (d.startsWith('GNSS_STATUS|')) {
    const v = parseKv(d.substring('GNSS_STATUS|'.length), '|');
    if (v.state   !== undefined) el('gnss_state').innerText = v.state;
    if (v.age_s   !== undefined) el('gnss_age').innerText   = v.age_s;
  } else if (d.startsWith('GNSS_OFF_ACK')) {
    el('gnss_state').innerText = 'OFF';
    log('🛰️ GNSS powered off');
  } else if (d.startsWith('DETECTION_STATE|') || d.startsWith('DETECTION_ACK|')) {
    const v = parseKv(d.substring(d.indexOf('|') + 1), '|');
    if (v.state !== undefined) {
      el('dc_state').innerText = v.state;
      el('dc_state').style.color = (v.state === 'PAUSED') ? '#dc3545' : '#198754';
    }
    if (v.paused !== undefined) {
      el('dc_state').innerText = (v.paused === '1') ? 'PAUSED' : 'RUNNING';
      el('dc_state').style.color = (v.paused === '1') ? '#dc3545' : '#198754';
    }
  } else if (d.startsWith('DETECTION|')) {
    const v = parseKv(d.substring(10), '|');
    if (v.paused !== undefined) {
      el('dc_state').innerText = (v.paused === '1') ? 'PAUSED' : 'RUNNING';
      el('dc_state').style.color = (v.paused === '1') ? '#dc3545' : '#198754';
    }
    log('Detection state changed: ' + d);
  } else if (d.startsWith('SMS_ACK|')) {
    const v = parseKv(d.substring(9), '|');
    log('📱 SMS: ' + (v.ok !== undefined ? 'ok' : (v.err || 'unknown') + (v.sent !== undefined ? ' (sent)' : '')));
  } else if (d.startsWith('SMS_CONTACTS|')) {
    const v = parseKv(d.substring(13), '|');
    if (v.cnt !== undefined) {
      const parts = d.split('|');
      const list = parts.slice(2).filter(x => x && x !== 'err:full' && x !== 'err:not_found' && x !== 'added' && x !== 'removed');
      el('sms_contacts').innerText = list.length
        ? 'Contacts (' + list.length + '): ' + list.join(', ')
        : '(no contacts yet)';
    }
  } else if (d.startsWith('SMS_STATS|')) {
    const v = parseKv(d.substring(10), '|');
    if (v.sent !== undefined) el('sms_sent').innerText = v.sent;
    if (v.received !== undefined) el('sms_rcvd').innerText = v.received;
    if (v.unauthorized !== undefined) el('sms_unauth').innerText = v.unauthorized;
    if (v.last_sender !== undefined) el('sms_last').innerText = v.last_sender;
  } else if (d.startsWith('SMS|from:')) {
    log(d);
  } else {
    log('[Msg] ' + d);
  }
}

// Periodic auto-refresh of power and time
let _powerAutoTimer = null;
function startPowerAuto() {
  if (_powerAutoTimer) return;
  sendCmd('GET_POWER');
  sendCmd('GET_TIME');
  sendCmd('GET_GPS_STATUS');
  sendCmd('GET_DETECTION_STATE');
  sendCmd('GET_SMS_STATS');
  _powerAutoTimer = setInterval(() => {
    sendCmd('GET_POWER');
    sendCmd('GET_TIME');
    sendCmd('GET_GPS_STATUS');
    sendCmd('GET_DETECTION_STATE');
    sendCmd('GET_SMS_STATS');
  }, 2000);
}

function sendSms() {
  const to = el('sms_to').value.trim();
  const body = el('sms_body').value;
  if (!to || !body) { log('[SMS] number and body required'); return; }
  sendCmd('SMS_SEND|' + to + '|' + body);
  el('sms_body').value = '';
}
function stopPowerAuto() {
  if (_powerAutoTimer) { clearInterval(_powerAutoTimer); _powerAutoTimer = null; }
}

buildLcTable();
buildLpTable();
connect();
//startPowerAuto();
</script>
</body>
</html>
)RAW";

#endif // DASHBOARD_TECH_H
