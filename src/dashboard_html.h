#ifndef DASHBOARD_HTML_H
#define DASHBOARD_HTML_H

const char* DASHBOARD_HTML = R"RAW(
<!doctype html>
<html lang="fa" dir="rtl">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>داشبورد مهندسی | LDC1614</title>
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
<header class="site"><div class="top"><bdi class="brand">LDC1614</bdi><nav class="nav" aria-label="منوی داشبورد"><a href="/dev" aria-current="page">مهندسی</a><a href="/tech">فنی</a><a href="/setup">تنظیمات</a><a href="/mqtt">پایش پیام‌ها</a></nav></div></header>
<main class="dashboard">
<section class="hero"><div><h1>داشبورد مهندسی</h1><p>دادهٔ زندهٔ حسگرها، کالیبراسیون و تشخیص عبور خودرو</p></div><div class="conn" role="status">ارتباط <strong id="connStatus" class="status-disconnected">در انتظار اتصال</strong></div></section>
<div class="system-status" aria-label="وضعیت اتصال دستگاه"><span class="item">وای‌فای <b id="status_wifi">—</b></span><span class="item">مودم <b id="status_modem">—</b></span><span class="item">شبکه <b id="status_network">—</b></span><span class="item">اینترنت <b id="status_data">—</b></span><span class="item">MQTT <b id="status_mqtt">—</b></span></div>
<nav class="quick-nav" aria-label="بخش‌های صفحه"><a href="#stream">دادهٔ زنده</a><a href="#detector">تشخیص</a><a href="#traffic">ترافیک</a><a href="#power">باتری</a><a href="#activity">رخدادها</a></nav>
<div class="card" id="stream">
  <h2>دادهٔ زندهٔ حسگر</h2>
  <div class="row">
    <label for="wsDataStreamToggle">جریان دادهٔ حسگر</label>
    <input type="checkbox" id="wsDataStreamToggle" onchange="setWsDataStream(this.checked)">
    <span id="wsDataStreamStatus" class="status-disconnected">در حال دریافت…</span>
  </div>
</div>

<div class="card">
  <h2>فرمان‌های دستگاه</h2>
  <button onclick="sendCmd('CALIBRATE')">کالیبره کن</button>
  <button onclick="sendCmd('GET_CONFIG')">خواندن پیکربندی</button>
  <button onclick="sendCmd('GET_SPEED_CONFIG')">تنظیمات سرعت</button>
  <button onclick="sendCmd('GET_SPEED_STATE')">وضعیت سرعت</button>
  <button onclick="sendCmd('GET_STATUS')">خواندن وضعیت</button>
  <button onclick="sendCmd('GET_NOISE')">اندازه‌گیری نویز</button>
  <button onclick="sendCmd('GET_CALIB_STATUS')">وضعیت کالیبراسیون</button>
  <button onclick="sendCmd('GET_CPU')">بار پردازنده</button>
  <button onclick="refreshAllData()">به‌روزرسانی همه</button>
  <button class="danger" onclick="if(confirm('دستگاه دوباره راه‌اندازی شود؟')) sendCmd('RESET')">راه‌اندازی دوباره</button>
</div>

<div class="card">
  <h2>کالیبراسیون تطبیقی</h2>
  <div class="row">
    <label>همهٔ کانال‌ها</label>
    <button onclick="sendAutoCalib(true, false)">فعال‌سازی خودکار</button>
    <button class="danger" onclick="sendAutoCalib(false, false)">توقف خودکار</button>
    <span>Last command: <b id="autoCalibState">نامشخص</b></span>
  </div>
  <div class="row">
    <label for="calib_status_sensor">حسگر</label>
    <select id="calib_status_sensor"><option value="0">1</option><option value="1">2</option></select>
    <label for="calib_status_channel">کانال</label>
    <select id="calib_status_channel"><option>0</option><option>1</option><option>2</option><option>3</option></select>
    <button onclick="sendAutoCalib(true, true)">فعال‌سازی کانال</button>
    <button class="danger" onclick="sendAutoCalib(false, true)">توقف کانال</button>
    <button onclick="getDetailedCalibStatus()">جزئیات وضعیت</button>
  </div>
  <div class="table-wrap"><table id="calibStatusTable">
    <tr><th>کانال</th><th>سلامت</th><th>حالت</th><th>خط مبنا</th><th>نویز</th><th>رانش</th><th>اطمینان</th><th>مبنای موقت</th><th>آفست</th><th>پایداری</th><th>خودکار</th></tr>
  </table></div>
  <p class="small">کالیبراسیون خودکار پس از ۱۵ ثانیه پایداری سیگنال انجام می‌شود و تشخیص خودرو ادامه دارد.</p>
</div>

<div class="card">
  <h2>مقادیر زندهٔ حسگر</h2>
  <div class="table-wrap"><table id="sensorTable">
    <tr><th>حسگر</th><th>کانال</th><th>خام</th><th>خط مبنا</th><th>انحراف معیار</th><th>RMS</th><th>درصد نویز</th><th>وضعیت</th><th>عملیات</th></tr>
  </table></div>
</div>

<div class="card" id="detector">
  <h2>تنظیمات تشخیص</h2>
  <div class="row">
    <label>روش تشخیص ورود</label><select id="entry_mode"><option value="baseline">آستانهٔ خط مبنا</option><option value="derivative">مشتق سیگنال</option></select>
    <button onclick="sendEntryMode()">اعمال روش ورود</button>
    <label>نمونه‌های تأیید</label><input type="number" id="det_confirm" value="3" step="1">
    <label>حداقل نمونه</label><input type="number" id="det_min_samples" value="6" step="1">
    <label>نسبت قله</label><input type="number" id="det_peak_ratio" value="1.8" step="0.1">
    <label>هیسترزیس ورود</label><input type="number" id="det_enter_hyst" value="0.70" step="0.01">
    <label>هیسترزیس خروج</label><input type="number" id="det_exit_hyst" value="0.55" step="0.01">
    <button onclick="sendDetectorConfig()">اعمال تنظیمات تشخیص</button>
  </div>
</div>

<div class="card">
  <h2>تنظیم حسگرهای LC</h2>
  <div class="row">
    <label>حسگر</label><select id="lc_s"><option value="0">0</option><option value="1">1</option></select>
    <label>کانال</label><select id="lc_ch"><option>0</option><option>1</option><option>2</option><option>3</option></select>
    <label>L:</label><input type="number" id="lc_l" value="13" step="0.1">
    <label>C:</label><input type="number" id="lc_c" value="100" step="1">
    <button onclick="sendLC()">اعمال LC</button>
  </div>
</div>

<div class="card">
  <h2>آستانه‌ها</h2>
  <div class="row">
    <label>پارامتر</label><select id="th_param"><option value="enter">ورود</option><option value="exit_ratio">نسبت خروج</option><option value="hysteresis">هیسترزیس</option></select>
    <label>مقدار</label><input type="number" id="th_val" value="0.0008" step="0.0001">
    <button onclick="sendThreshold()">اعمال آستانه</button>
  </div>
</div>

<div class="card">
  <h2>تنظیم زوج‌های سرعت</h2>
  <div class="table-wrap"><table>
    <tr><th>زوج</th><th>فعال</th><th>فاصله</th><th>حسگر اول</th><th>کانال اول</th><th>حسگر دوم</th><th>کانال دوم</th><th>آخرین سرعت</th><th>عملیات</th></tr>
    <tr>
      <td>0</td><td><select id="sp0_en"><option value="1">روشن</option><option value="0">خاموش</option></select></td>
      <td><input type="number" id="sp0_dist" value="0.4" step="0.1"></td>
      <td><select id="sp0_s1"><option value="0">S1</option><option value="1">S2</option></select></td>
      <td><select id="sp0_c1"><option>0</option><option>1</option><option>2</option><option>3</option></select></td>
      <td><select id="sp0_s2"><option value="0">S1</option><option value="1" selected>S2</option></select></td>
      <td><select id="sp0_c2"><option>0</option><option>1</option><option>2</option><option>3</option></select></td>
      <td id="sp0_speed">-</td><td><button onclick="sendSpeedPair(0)">اعمال</button></td>
    </tr>
    <tr>
      <td>1</td><td><select id="sp1_en"><option value="1">روشن</option><option value="0">خاموش</option></select></td>
      <td><input type="number" id="sp1_dist" value="0.4" step="0.1"></td>
      <td><select id="sp1_s1"><option value="0">S1</option><option value="1">S2</option></select></td>
      <td><select id="sp1_c1"><option>0</option><option selected>1</option><option>2</option><option>3</option></select></td>
      <td><select id="sp1_s2"><option value="0">S1</option><option value="1" selected>S2</option></select></td>
      <td><select id="sp1_c2"><option>0</option><option selected>1</option><option>2</option><option>3</option></select></td>
      <td id="sp1_speed">-</td><td><button onclick="sendSpeedPair(1)">اعمال</button></td>
    </tr>
    <tr>
      <td>2</td><td><select id="sp2_en"><option value="1">روشن</option><option value="0">خاموش</option></select></td>
      <td><input type="number" id="sp2_dist" value="0.4" step="0.1"></td>
      <td><select id="sp2_s1"><option value="0">S1</option><option value="1">S2</option></select></td>
      <td><select id="sp2_c1"><option>0</option><option>1</option><option selected>2</option><option>3</option></select></td>
      <td><select id="sp2_s2"><option value="0">S1</option><option value="1" selected>S2</option></select></td>
      <td><select id="sp2_c2"><option>0</option><option>1</option><option selected>2</option><option>3</option></select></td>
      <td id="sp2_speed">-</td><td><button onclick="sendSpeedPair(2)">اعمال</button></td>
    </tr>
    <tr>
      <td>3</td><td><select id="sp3_en"><option value="1">روشن</option><option value="0">خاموش</option></select></td>
      <td><input type="number" id="sp3_dist" value="0.4" step="0.1"></td>
      <td><select id="sp3_s1"><option value="0">S1</option><option value="1">S2</option></select></td>
      <td><select id="sp3_c1"><option>0</option><option>1</option><option>2</option><option selected>3</option></select></td>
      <td><select id="sp3_s2"><option value="0">S1</option><option value="1" selected>S2</option></select></td>
      <td><select id="sp3_c2"><option>0</option><option>1</option><option>2</option><option selected>3</option></select></td>
      <td id="sp3_speed">-</td><td><button onclick="sendSpeedPair(3)">اعمال</button></td>
    </tr>
  </table></div>
</div>

<div class="card">
  <h2>آستانهٔ خودکار</h2>
  <div class="row">
    <label>حالت خودکار</label><select id="auto_enable"><option value="1">روشن</option><option value="0">خاموش</option></select>
    <label>سیگمای ورود</label><input type="number" id="auto_enter_sigma" value="6.0" step="0.1">
    <label>سیگمای مطلق</label><input type="number" id="auto_abs_sigma" value="3.0" step="0.1">
    <button onclick="sendAutoThreshold()">اعمال آستانهٔ خودکار</button>
  </div>
</div>

<div class="card">
  <h2>سرعت پیش‌فرض</h2>
  <div class="row">
    <label>سرعت پیش‌فرض</label><input type="number" id="default_kmh" value="90.0" step="0.1">
    <button onclick="sendSpeedKMH()">اعمال سرعت پیش‌فرض</button>
  </div>
</div>

<div class="card">
  <h2>بازهٔ رخداد</h2>
  <div class="row">
    <label>حداقل (میلی‌ثانیه)</label><input type="number" id="er_min" value="20">
    <label>حداکثر (میلی‌ثانیه)</label><input type="number" id="er_max" value="5000">
    <button onclick="sendEventRange()">اعمال بازه</button>
  </div>
</div>

<div class="card">
  <h2>رده‌بندی خودرو بر اساس طول (متر)</h2>
  <div class="grid-9">
    <div><label class="small">موتورسیکلت &lt;</label><input type="number" id="cl_motor" value="2.4" step="0.1"></div>
    <div><label class="small">سواری &lt;</label><input type="number" id="cl_car" value="4.0" step="0.1"></div>
    <div><label class="small">وانت &lt;</label><input type="number" id="cl_pickup" value="5.0" step="0.1"></div>
    <div><label class="small">ون &lt;</label><input type="number" id="cl_van" value="6.5" step="0.1"></div>
    <div><label class="small">اتوبوس &lt;</label><input type="number" id="cl_bus" value="14.0" step="0.1"></div>
    <div><label class="small">کامیون سبک &lt;</label><input type="number" id="cl_truckS" value="8.0" step="0.1"></div>
    <div><label class="small">کامیون دو محور &lt;</label><input type="number" id="cl_truck2" value="10.5" step="0.1"></div>
    <div><label class="small">کامیون سه محور &lt;</label><input type="number" id="cl_truck3" value="14.0" step="0.1"></div>
    <div><label class="small">کامیون چهار محور و بیشتر ≥</label><input type="number" id="cl_truck4" value="14.0" step="0.1"></div>
  </div>

  <h2 style="margin-top:14px; font-size:15px;">تشخیص محور</h2>
  <div class="row">
    <label>برجستگی قله (۰ تا ۱)</label><input type="number" id="cl_prom" value="0.35" step="0.05">
    <label>حداقل فاصلهٔ محورها (میلی‌ثانیه)</label><input type="number" id="cl_axle_ms" value="80" step="10">
  </div>

  <h2 style="margin-top:14px; font-size:15px;">زمان‌بندی شکل سیگنال (میلی‌ثانیه)</h2>
  <div class="row">
    <label>خیز کوتاه</label><input type="number" id="cl_rise_short" value="45" step="1">
    <label>خیز متوسط</label><input type="number" id="cl_rise_mid" value="160" step="1">
    <label>خیز بلند</label><input type="number" id="cl_rise_long" value="300" step="1">
  </div>

  <h2 style="margin-top:14px; font-size:15px;">انرژی و ضریب قله</h2>
  <div class="grid-5">
    <div><label class="small">انرژی کم</label><input type="number" id="cl_energy_low" value="0.00001" step="0.00001"></div>
    <div><label class="small">انرژی متوسط</label><input type="number" id="cl_energy_mid" value="0.00008" step="0.00001"></div>
    <div><label class="small">انرژی زیاد</label><input type="number" id="cl_energy_high" value="0.00020" step="0.00001"></div>
    <div><label class="small">قلهٔ تیز</label><input type="number" id="cl_crest_spiky" value="1.6" step="0.1"></div>
    <div><label class="small">قلهٔ پهن</label><input type="number" id="cl_crest_broad" value="1.2" step="0.1"></div>
  </div>

  <h2 style="margin-top:14px; font-size:15px;">تقارن و پهنا</h2>
  <div class="grid-4">
    <div><label class="small">تلرانس چولگی</label><input type="number" id="cl_skew_tol" value="0.35" step="0.01"></div>
    <div><label class="small">چولگی زیاد</label><input type="number" id="cl_skew_high" value="0.75" step="0.01"></div>
    <div><label class="small">حداقل مرکز جرم</label><input type="number" id="cl_com_min" value="0.33" step="0.01"></div>
    <div><label class="small">حداکثر مرکز جرم</label><input type="number" id="cl_com_max" value="0.50" step="0.01"></div>
  </div>
  <div class="grid-4" style="margin-top:6px;">
    <div><label class="small">پهنای متوسط</label><input type="number" id="cl_width_mid" value="0.20" step="0.01"></div>
    <div><label class="small">پهنای زیاد</label><input type="number" id="cl_width_wide" value="0.40" step="0.01"></div>
    <div><label class="small">انحراف معیار زیاد</label><input type="number" id="cl_std_high" value="0.35" step="0.01"></div>
    <div><label class="small">انحراف معیار کم</label><input type="number" id="cl_std_low" value="0.18" step="0.01"></div>
  </div>

  <div class="row" style="margin-top:12px;">
    <button onclick="sendClassify()">اعمال رده‌بندی</button>
  </div>
</div>

<div class="card" style="border-left: 4px solid #28a745;">
  <h2>حلقهٔ دوگانه و تطبیق سرعت</h2>
  <div id="dualStatus" style="padding:8px; margin-bottom:10px; border-radius:6px; background:#fff3cd; border:1px solid #ffc107;">
    ⚪ Status unknown — request config first.
  </div>
  <div class="row">
    <label>حلقهٔ دوگانه</label><select id="cfg_dual"><option value="0">خاموش</option><option value="1">روشن</option></select>
    <label>فاصله (متر)</label><input type="number" id="cfg_dist" value="0.4" step="0.1">
    <label>حسگر حلقهٔ اول</label><select id="cfg_s1"><option value="0">حسگر ۱</option><option value="1">حسگر ۲</option></select>
    <label>کانال حلقهٔ اول</label><select id="cfg_ch1"><option>0</option><option>1</option><option>2</option><option>3</option></select>
    <label>حسگر حلقهٔ دوم</label><select id="cfg_s2"><option value="0">حسگر ۱</option><option value="1">حسگر ۲</option></select>
    <label>کانال حلقهٔ دوم</label><select id="cfg_ch2"><option>0</option><option>1</option><option>2</option><option>3</option></select>
    <button onclick="sendCFG()">اعمال زوج حلقه</button>
  </div>
</div>

<div class="card">
  <h2>بار پردازنده</h2>
  <div class="small">هستهٔ ۰ <span id="cpu0">0</span>٪ · هستهٔ ۱ <span id="cpu1">0</span>٪</div>
</div>

<div class="card" id="traffic">
  <h2>آمار ترافیک</h2>
  <div class="row">
    <button onclick="sendCmd('GET_REPORT')">خواندن گزارش</button>
    <button onclick="if(confirm('پس از خواندن گزارش، شمارنده‌ها صفر شوند؟')) sendCmd('GET_REPORT|1')">خواندن و صفر کردن</button>
    <button class="danger" onclick="if(confirm('شمارنده‌های فعلی صفر شوند؟')) sendCmd('RESET_STATS')">صفر کردن شمارنده‌ها</button>
  </div>
  <div id="trafficReport" style="margin-top:10px; padding:10px; background:#e8f4f8; border-radius:6px; font-size:13px; display:none;"></div>
</div>

<div class="card" style="border-left: 4px solid #ffc107;">
  <h2>تنظیم گزارش‌ها</h2>
  <div class="row">
    <label>فاصلهٔ گزارش (دقیقه)</label><input type="number" id="rpt_interval" value="5" step="1" min="0">
    <button onclick="sendReportInterval()">اعمال فاصله</button>
    <label>گزارش خودکار</label><select id="rpt_enable"><option value="1">روشن</option><option value="0">خاموش</option></select>
    <button onclick="sendReportEnable()">اعمال</button>
  </div>
  <div class="row" style="margin-top:6px;">
    <label>شروع شمارش تازه</label><select id="rpt_clear"><option value="0">خیر</option><option value="1">بله</option></select>
    <button onclick="sendReportClear()">اعمال</button>
  </div>
</div>

<div class="card" style="border-left: 4px solid #dc3545;">
  <h2>قوانین ترافیک</h2>
  <div class="row">
    <label>حد سرعت</label><input type="number" id="rule_speed" value="100" step="1">
    <label>تلرانس</label><input type="number" id="rule_tol" value="5" step="1">
    <label>حداقل فاصله (متر)</label><input type="number" id="rule_dist" value="30" step="1">
  </div>
  <div class="row" style="margin-top:6px;">
    <label>حداقل فاصلهٔ زمانی (ثانیه)</label><input type="number" id="rule_headway" value="1.2" step="0.1">
    <label>حداکثر فاصلهٔ زمانی (میلی‌ثانیه)</label><input type="number" id="rule_maxheadway" value="20000" step="1000">
  </div>
  <div class="row" style="margin-top:6px;">
    <label>مدت عبور از خط</label><input type="number" id="rule_straddle_ms" value="100" step="10">
    <label>نسبت عبور از خط</label><input type="number" id="rule_straddle_ratio" value="0.25" step="0.05">
    <label>سرعت فرضی (کیلومتر بر ساعت)</label><input type="number" id="rule_assume" value="0" step="1">
    <button onclick="sendRules()">اعمال قوانین</button>
  </div>
</div>

<div class="card" style="border-left: 4px solid #6f42c1;">
  <h2>حلقه‌های مجاور و عبور از خط</h2>
  <div class="row">
    <label>S1:</label><select id="adj_s1"><option value="0">S1</option><option value="1">S2</option></select>
    <label>کانال ۱</label><select id="adj_ch1"><option>0</option><option>1</option><option>2</option><option>3</option></select>
    <label>S2:</label><select id="adj_s2"><option value="0">S1</option><option value="1">S2</option></select>
    <label>کانال ۲</label><select id="adj_ch2"><option>0</option><option selected>1</option><option>2</option><option>3</option></select>
    <label>فعال‌سازی</label><select id="adj_en"><option value="1">روشن</option><option value="0">خاموش</option></select>
    <button onclick="sendAdjacent()">اعمال حلقه‌های مجاور</button>
  </div>
</div>

<div class="card" style="border-left: 4px solid #20c997;">
  <h2>چیدمان حلقه‌ها</h2>
  <div class="row">
    <label>شناسهٔ محل</label><input type="text" id="geo_site" value="SITE-01" style="min-width:80px">
    <label>تعداد خطوط</label><input type="number" id="geo_lanes" value="4" min="1" max="8">
    <label>عرض خط (متر)</label><input type="number" id="geo_lane_w" value="3.5" step="0.1">
    <label>حد سرعت</label><input type="number" id="geo_speed" value="100" step="1">
    <label>جهت (درجه)</label><input type="number" id="geo_dir" value="0" step="1">
    <button onclick="sendLoopGeometry()">اعمال چیدمان محل</button>
  </div>
  <div style="margin-top:8px; font-size:12px; color:#555;">
    <b>نقشهٔ حلقه‌ها</b> S1C0, S1C1, S1C2, S1C3, S2C0, S2C1, S2C2, S2C3
    <button onclick="sendCmd('GET_LOOP_GEOMETRY')" style="margin-left:8px;">به‌روزرسانی</button>
  </div>
  <div id="loopGeoStatus" style="margin-top:6px; padding:6px; background:#f0f0f0; border-radius:4px; font-size:12px; font-family:monospace; display:none;"></div>
</div>

<section class="card" id="power"><h2>برق و باتری</h2>
  <div class="row"><span class="kv">باتری <b id="pm_bat">—</b> ولت</span>
  <span class="kv">پنل <b id="pm_sol">—</b> ولت</span>
  <span class="kv">وضعیت <b id="pm_state">—</b></span>
  <span class="kv">آخرین نمونه <b id="pm_age">—</b> ثانیه پیش</span>
  <button type="button" class="secondary" onclick="sendCmd('GET_POWER')">خواندن ولتاژ</button></div>
  <p id="pm_warn" class="status-warning" hidden>باتری ضعیف است؛ گزارش‌های دوره‌ای در زمان قطعی در صف فلش می‌مانند.</p>
</section>
<div class="card" id="activity">
  <h2>رخدادها و نتایج رده‌بندی</h2>
  <div id="eventLog" class="event-log" aria-label="فهرست فعالیت دستگاه"></div>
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
// ------------------------------------------------------------
//  Dashboard JavaScript – complete implementation
// ------------------------------------------------------------

let ws;
let apState = null;
const IP = window.location.hostname;

// Data storage
let rawData = { 0: [0,0,0,0], 1: [0,0,0,0] };
let baselineData = { 0: [0,0,0,0], 1: [0,0,0,0] };
let noiseData = { 0: {std:[0,0,0,0], rms:[0,0,0,0], pct:[0,0,0,0] }, 1: {std:[0,0,0,0], rms:[0,0,0,0], pct:[0,0,0,0] } };

function el(id) { return document.getElementById(id); }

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

function connect() {
  ws = new WebSocket('ws://' + IP + ':81/');
  ws.onopen = () => {
    el('connStatus').innerText = 'متصل';
    el('connStatus').className = 'status-connected';
    log('[System] ارتباط با دستگاه برقرار شد.');
    sendCmd('GET_SYSTEM_STATUS');
    sendCmd('GET_WIFI_AP');
    sendCmd('GET_POWER');
    refreshAllData();
    if (window._statusInterval) clearInterval(window._statusInterval);
    window._statusInterval = setInterval(() => sendCmd('GET_SYSTEM_STATUS'), 15000);
    // start periodic updates
    // if (window._refreshInterval) clearInterval(window._refreshInterval);
    // window._refreshInterval = setInterval(() => {
    //   sendCmd('GET_STATUS');
    //   sendCmd('GET_NOISE');
    //   sendCmd('GET_SPEED_STATE');
    //   sendCmd('GET_CPU');
    // }, 2000);
  };
  ws.onclose = () => {
    apState = null;
    if (window._statusInterval) clearInterval(window._statusInterval);
    for (const key of ['wifi','modem','network','data','mqtt']) el('status_' + key).textContent = '—';
    el('connStatus').innerText = 'قطع · تلاش دوباره';
    el('connStatus').className = 'status-disconnected';
    log('[System] ارتباط قطع شد. تلاش برای اتصال دوباره…');
    if (window._refreshInterval) clearInterval(window._refreshInterval);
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

function sendCmd(cmd) {
  if (ws && ws.readyState === WebSocket.OPEN) {
    ws.send(cmd);
    log('[Sent] ' + cmd);
  } else { log('[System] ارتباط با دستگاه قطع است.'); }
}

function setWsDataStream(enabled) {
  sendCmd('SET_WS_DATA_STREAM|' + (enabled ? '1' : '0'));
}

function updateWsDataStream(data) {
  const parts = data.split('|');
  const enabled = parts[1] === 'on:1';
  const checkbox = el('wsDataStreamToggle');
  const status = el('wsDataStreamStatus');
  if (checkbox) checkbox.checked = enabled;
  if (!status) return;
  status.innerText = enabled ? 'Enabled' : 'Disabled';
  status.className = enabled ? 'status-connected' : 'status-disconnected';
}

// -------------------- Senders --------------------
function sendLC() {
  sendCmd('SET_LC|' + el('lc_s').value + '|' + el('lc_ch').value + '|' + el('lc_l').value + '|' + el('lc_c').value);
}
function sendChannelCalibration(sensor, ch) {
  sendCmd('CALIBRATE_CHANNEL|' + sensor + '|' + ch);
}
function sendAutoCalib(enabled, channelOnly) {
  let cmd = 'AUTO_CALIB|' + (enabled ? '1' : '0');
  if (channelOnly) {
    cmd += '|' + el('calib_status_sensor').value + '|' + el('calib_status_channel').value;
  }
  sendCmd(cmd);
}
function getDetailedCalibStatus() {
  sendCmd('GET_CALIB_STATUS|' + el('calib_status_sensor').value + '|' + el('calib_status_channel').value);
}
function sendThreshold() {
  sendCmd('SET_THRESHOLD|' + el('th_param').value + '|' + el('th_val').value);
}
function sendAutoThreshold() {
  sendCmd('SET_AUTO_THRESH|' + el('auto_enable').value + '|' + el('auto_enter_sigma').value + '|' + el('auto_abs_sigma').value);
}
function sendEntryMode() {
  sendCmd('SET_ENTRY_MODE|' + el('entry_mode').value);
}
function sendSpeedKMH() {
  sendCmd('SET_DEFAULT_KMH|' + el('default_kmh').value);
}
function sendEventRange() {
  sendCmd('SET_EVENT_RANGE|' + el('er_min').value + '|' + el('er_max').value);
}
function sendClassify() {
  const vals = [
    el('cl_motor').value, el('cl_car').value, el('cl_pickup').value,
    el('cl_van').value, el('cl_bus').value, el('cl_truckS').value,
    el('cl_truck2').value, el('cl_truck3').value, el('cl_truck4').value,
    el('cl_prom').value, el('cl_axle_ms').value,
    el('cl_rise_short').value, el('cl_rise_mid').value, el('cl_rise_long').value,
    el('cl_energy_low').value, el('cl_energy_mid').value, el('cl_energy_high').value,
    el('cl_crest_spiky').value, el('cl_crest_broad').value,
    el('cl_skew_tol').value, el('cl_skew_high').value,
    el('cl_com_min').value, el('cl_com_max').value,
    el('cl_width_mid').value, el('cl_width_wide').value,
    el('cl_std_high').value, el('cl_std_low').value
  ];
  sendCmd('SET_CLASSIFY|' + vals.join('|'));
}
function sendCFG() {
  sendCmd('CONFIG|' + el('cfg_dual').value + '|' + el('cfg_dist').value + '|' + el('cfg_s1').value + '|' + el('cfg_ch1').value + '|' + el('cfg_s2').value + '|' + el('cfg_ch2').value);
}
function sendSpeedPair(idx) {
  sendCmd('CONFIG_SET|' + idx + '|' + el('sp' + idx + '_en').value + '|' + el('sp' + idx + '_dist').value + '|' + el('sp' + idx + '_s1').value + '|' + el('sp' + idx + '_c1').value + '|' + el('sp' + idx + '_s2').value + '|' + el('sp' + idx + '_c2').value);
}
function sendDetectorConfig() {
  sendCmd('SET_DETECTOR|' + el('det_confirm').value + '|' + el('det_min_samples').value + '|' + el('det_peak_ratio').value + '|' + el('det_enter_hyst').value + '|' + el('det_exit_hyst').value);
}
function sendReportInterval() {
  sendCmd('SET_REPORT_INTERVAL|' + el('rpt_interval').value);
}
function sendReportEnable() {
  sendCmd('SET_REPORT_ENABLE|' + el('rpt_enable').value);
}
function sendReportClear() {
  sendCmd('SET_REPORT_CLEAR|' + el('rpt_clear').value);
}
function sendRules() {
  sendCmd('SET_RULES|' + el('rule_speed').value + '|' + el('rule_tol').value + '|' + el('rule_dist').value + '|' + el('rule_headway').value + '|' + el('rule_maxheadway').value + '|' + el('rule_straddle_ms').value + '|' + el('rule_straddle_ratio').value + '|' + el('rule_assume').value);
}
function sendAdjacent() {
  sendCmd('SET_ADJACENT|' + el('adj_s1').value + '|' + el('adj_ch1').value + '|' + el('adj_s2').value + '|' + el('adj_ch2').value + '|' + el('adj_en').value);
}
function sendLoopGeometry() {
  sendCmd('SET_LOOP_GEOMETRY|' + el('geo_site').value + '|' + el('geo_lanes').value + '|' + el('geo_lane_w').value + '|' + el('geo_speed').value + '|' + el('geo_dir').value);
}

function refreshAllData() {
  sendCmd('GET_REPORT_CFG');
  sendCmd('GET_STATUS');
  sendCmd('GET_NOISE');
  sendCmd('GET_SPEED_CONFIG');
  sendCmd('GET_SPEED_STATE');
  sendCmd('GET_CPU');
  sendCmd('GET_CONFIG');
  sendCmd('GET_WS_DATA_STREAM');
  sendCmd('GET_CALIB_STATUS');
}

// -------------------- Message parser --------------------
function handleMessage(data) {
  const message = decodeMessage(data);
  if (!message) return;
  data = message.text;
  if (message.type === 'WIFI_AP' && message.kv.state !== undefined) {
    apState = message.kv.state;
    el('status_wifi').textContent = statusLabel(apState);
    return;
  }
  if (message.type === 'POWER') { updatePower(message.kv); return; }
  if (message.type === 'BATTERY_LOW' || message.type === 'BATTERY_OK') { log(message.text); return; }
  if (data.startsWith('SYSTEM_STATUS|')) {
    updateSystemStatus(data);
  } else if (data.startsWith('SENSOR_DATA|')) {
    parseSensorData(data);
  } else if (data.startsWith('EVENT|')) {
    parseEvent(data);
  } else if (data.startsWith('SPEED|') || data.startsWith('SPEED_STATE|')) {
    parseSpeedMessage(data);
  } else if (data.startsWith('CONFIG|')) {
    parseConfig(data);
  } else if (data.startsWith('STATUS')) {
    parseStatus(data);
  } else if (data.startsWith('WS_DATA_STREAM_ACK|')) {
    updateWsDataStream(data);
    log('[Ack] ' + data);
  } else if (data.startsWith('WS_DATA_STREAM|')) {
    updateWsDataStream(data);
  } else if (data.startsWith('CONFIG_ACK|')) {
    parseConfigAck(data);
  } else if (data.startsWith('CPU_ACK|')) {
    const parts = data.split('|');
    el('cpu0').innerText = parts[1] || '0';
    el('cpu1').innerText = parts[2] || '0';
  } else if (data.startsWith('NOISE')) {
    parseNoise(data);
  } else if (data.startsWith('CALIBRATION_STARTED')) {
    log('[Ack] ' + data);
  } else if (data.startsWith('CALIBRATION_APPLIED') || data.startsWith('CALIBRATION_REJECTED') || data.startsWith('AUTO_RECALIBRATED')) {
    log('[Calib] ' + data);
    sendCmd('GET_CALIB_STATUS');
  } else if (data.startsWith('AUTO_CALIB|')) {
    const enabled = data.endsWith('|ENABLED');
    const state = el('autoCalibState');
    state.innerText = enabled ? 'Enabled' : 'Disabled';
    state.className = enabled ? 'status-connected' : 'status-warning';
    log('[Ack] ' + data);
  } else if (message.type === 'TRAFFIC_REPORT') {
    formatTrafficReport(el('trafficReport'), message);
    log(message.text);
  } else if (message.type === 'REPORT_CFG' && message.parts.length >= 3) {
    el('rpt_enable').value = message.parts[0];
    el('rpt_interval').value = Number(message.parts[1]) / 60000;
    el('rpt_clear').value = message.parts[2];
  } else if (data.startsWith('CALIB_STATUS')) {
    parseCalibStatus(data);
  } else if (data.startsWith('LOOP_GEOMETRY')) {
    parseLoopGeometry(data);
  } else if (data.startsWith('RULES_ACK')) {
    parseRulesAck(data);
    log('[Ack] ' + data);
  } else if (data.includes('_ACK')) {
    log('[Ack] ' + data);
  } else {
    log('[Msg] ' + data);
  }
}

// -------- SENSOR_DATA --------
function parseSensorData(data) {
  // format: SENSOR_DATA|val1,val2,...,val8|
  const parts = data.split('|');
  if (parts.length < 3) return;
  const vals = parts[1].split(',').map(Number);
  if (vals.length !== 8) return;
  for (let s=0; s<2; s++) {
    for (let ch=0; ch<4; ch++) {
      rawData[s][ch] = vals[s*4 + ch];
    }
  }
  updateSensorTable();
}

// -------- STATUS --------
function parseStatus(data) {
  // STATUS|S1C0:1234|S1C1:... etc.
  const parts = data.split('|');
  for (let i=1; i<parts.length; i++) {
    const pair = parts[i].split(':');
    if (pair.length !== 2) continue;
    const id = pair[0]; // e.g. S1C0
    const val = parseFloat(pair[1]);
    const s = id[1] === '1' ? 0 : 1; // 'S1' -> 0, 'S2' -> 1
    const ch = parseInt(id[3]); // C0..C3
    if (!isNaN(val) && s<2 && ch<4) {
      baselineData[s][ch] = val;
    }
  }
  updateSensorTable();
}

// -------- NOISE --------
function parseNoise(data) {
  // NOISE|S1C0:std/rms/pct|...
  const parts = data.split('|');
  for (let i=1; i<parts.length; i++) {
    const pair = parts[i].split(':');
    if (pair.length !== 2) continue;
    const id = pair[0];
    const vals = pair[1].split('/').map(Number);
    if (vals.length !== 3) continue;
    const s = id[1] === '1' ? 0 : 1;
    const ch = parseInt(id[3]);
    if (s<2 && ch<4) {
      noiseData[s].std[ch] = vals[0];
      noiseData[s].rms[ch] = vals[1];
      noiseData[s].pct[ch] = vals[2];
    }
  }
  updateSensorTable();
}

// -------- update sensor table --------
function updateSensorTable() {
  const table = el('sensorTable');
  if (table.rows.length !== 9) {
    while (table.rows.length > 1) table.deleteRow(1);
    for (let s=0; s<2; s++) {
      for (let ch=0; ch<4; ch++) {
        const row = table.insertRow();
        row.innerHTML = `<td>S${s + 1}</td><td>C${ch}</td><td>-</td><td>-</td><td>-</td><td>-</td><td>-</td><td>---</td><td><button type="button" onclick="sendChannelCalibration(${s}, ${ch})">کالیبره کن</button></td>`;
      }
    }
  }

  for (let s=0; s<2; s++) {
    for (let ch=0; ch<4; ch++) {
      const row = table.rows[1 + s * 4 + ch];
      if (!row) continue;
      const raw = rawData[s][ch] || 0;
      const baseline = baselineData[s][ch] || 0;
      const std = noiseData[s].std[ch] || 0;
      const rms = noiseData[s].rms[ch] || 0;
      const pct = noiseData[s].pct[ch] || 0;
      // status: we don't have explicit status; we can show "OK" if raw not zero, else "---"
      const status = (raw !== 0) ? 'OK' : '---';
      row.cells[2].innerText = raw;
      row.cells[3].innerText = baseline.toFixed(1);
      row.cells[4].innerText = std.toFixed(2);
      row.cells[5].innerText = rms.toFixed(2);
      row.cells[6].innerText = pct.toFixed(2) + '%';
      row.cells[7].innerText = status;
    }
  }
}

// -------- EVENT --------
function parseEvent(data) {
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
  const duration = values.dur || values.duration || '--';
  const length = values.len || values.length || '--';
  log('[Event] ' + channel + ' class=' + vehicleClass + ' dur=' + duration + 'ms len=' + length + 'm');
}

// -------- SPEED messages --------
function parseSpeedMessage(data) {
  const parts = data.split('|');
  const values = {};
  for (let i = 1; i < parts.length; i++) {
    const sep = parts[i].indexOf(':');
    if (sep > 0) values[parts[i].substring(0, sep)] = parts[i].substring(sep + 1);
  }

  const idx = Number(values.idx);
  if (!Number.isInteger(idx) || idx < 0 || idx > 3) return;

  const speedCell = el('sp' + idx + '_speed');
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

  if (idx === 0) {
    const statusDiv = el('dualStatus');
    if (statusDiv && values.dual !== undefined) {
      const dualOn = values.dual === '1';
      statusDiv.textContent = '🟢 Pair 0 ' + (dualOn ? 'ON' : 'OFF') +
        ' | Speed: ' + (values.speed || '--') + ' km/h' +
        ' | Type: ' + (values.type || '--') +
        ' | Delay: ' + (values.delay || '--') + ' ms';
    }
  }

  if (!data.startsWith('SPEED_STATE|')) {
    log('🏁 SPEED pair ' + idx + ': ' + (values.speed || '0') + ' km/h, ' +
      (values.type || '--') + ', len=' + (values.len || '0') + 'm');
  }
}

// -------- CONFIG_ACK --------
function parseConfigAck(data) {
  const values = {};
  data.substring(11).split('|').forEach(part => {
    const kv = part.split(':');
    if (kv.length === 2) values[kv[0]] = kv[1];
  });
  const idx = values.idx !== undefined ? parseInt(values.idx) : 0;
  if (!isNaN(idx) && idx >= 0 && idx < 4) {
    // update the corresponding speed pair row
    if (values.dual !== undefined) el('sp' + idx + '_en').value = values.dual;
    if (values.dist !== undefined) el('sp' + idx + '_dist').value = values.dist;
    if (values.s1 !== undefined) el('sp' + idx + '_s1').value = values.s1;
    if (values.c1 !== undefined) el('sp' + idx + '_c1').value = values.c1;
    if (values.s2 !== undefined) el('sp' + idx + '_s2').value = values.s2;
    if (values.c2 !== undefined) el('sp' + idx + '_c2').value = values.c2;
  }
  // if idx not given, assume it's for pair 0 (legacy)
  if (values.idx === undefined || values.idx === '0') {
    if (values.dual !== undefined) el('cfg_dual').value = values.dual;
    if (values.entry_mode !== undefined) el('entry_mode').value = values.entry_mode;
    if (values.dist !== undefined) el('cfg_dist').value = values.dist;
    if (values.s1 !== undefined) el('cfg_s1').value = values.s1;
    if (values.c1 !== undefined) el('cfg_ch1').value = values.c1;
    if (values.s2 !== undefined) el('cfg_s2').value = values.s2;
    if (values.c2 !== undefined) el('cfg_ch2').value = values.c2;
  }
  log('✅ CONFIG applied: ' + data);
}

// -------- CONFIG (full) --------
function parseConfig(data) {
  // This is a long string with many parameters; we could parse and update the UI but that's complex.
  // For simplicity, just log it and optionally update the speed config section.
  const parts = data.split('|');
  if (parts.length > 2) {
    // try to extract dual, dist, etc.
    const values = {};
    for (let i=1; i<parts.length; i++) {
      const kv = parts[i].split(':');
      if (kv.length === 2) values[kv[0]] = kv[1];
    }
    if (values.dual !== undefined) el('cfg_dual').value = values.dual;
    if (values.entry_mode !== undefined) el('entry_mode').value = values.entry_mode;
    if (values.dist !== undefined) el('cfg_dist').value = values.dist;
    if (values.s1 !== undefined) el('cfg_s1').value = values.s1;
    if (values.c1 !== undefined) el('cfg_ch1').value = values.c1;
    if (values.s2 !== undefined) el('cfg_s2').value = values.s2;
    if (values.c2 !== undefined) el('cfg_ch2').value = values.c2;
    // also populate speed pair rows?
    // but we can just log
  }
  log('[Config] Received (see console)');
  console.log(data);
}

// -------- TRAFFIC_REPORT --------


// -------- RULES_ACK --------
function parseRulesAck(data) {
  const parts = data.split('|');
  for (let i = 1; i < parts.length; i++) {
    const kv = parts[i].split(':');
    if (kv.length !== 2) continue;
    const k = kv[0], v = kv[1];
    if (k === 'limit') el('rule_speed').value = v;
    else if (k === 'tol') el('rule_tol').value = v;
    else if (k === 'min_dist') el('rule_dist').value = v;
    else if (k === 'min_headway') el('rule_headway').value = v;
    else if (k === 'max_headway') el('rule_maxheadway').value = v;
    else if (k === 'straddle_ms') el('rule_straddle_ms').value = v;
    else if (k === 'straddle_ratio') el('rule_straddle_ratio').value = v;
    else if (k === 'assume_kmh') el('rule_assume').value = v;
  }
}

// -------- CALIB_STATUS --------
const calibStatusData = {};

function ensureCalibStatusRows() {
  const table = el('calibStatusTable');
  if (table.rows.length === 9) return;
  while (table.rows.length > 1) table.deleteRow(1);
  for (let s = 0; s < 2; s++) {
    for (let ch = 0; ch < 4; ch++) {
      const id = 'S' + (s + 1) + 'C' + ch;
      const row = table.insertRow();
      row.dataset.channel = id;
      row.innerHTML = '<td>' + id + '</td><td>---</td><td>---</td><td>---</td><td>---</td><td>---</td><td>---</td><td>---</td><td>---</td><td>---</td><td>---</td>';
    }
  }
}

function updateCalibStatusRow(channel, values) {
  ensureCalibStatusRows();
  calibStatusData[channel] = Object.assign(calibStatusData[channel] || {}, values);
  const rows = el('calibStatusTable').rows;
  let row = null;
  for (let i = 1; i < rows.length; i++) {
    if (rows[i].dataset.channel === channel) { row = rows[i]; break; }
  }
  if (!row) return;
  const v = calibStatusData[channel];
  const fields = ['health', 'state', 'baseline', 'noise', 'drift', 'conf', 'shadow', 'shadow_offset', 'stable_ms', 'auto'];
  fields.forEach((key, idx) => {
    if (v[key] !== undefined) row.cells[idx + 1].innerText = v[key];
  });
  row.cells[1].className = v.health === 'FAULT' ? 'status-disconnected' :
                           v.health === 'DEGRADED' ? 'status-warning' : 'status-connected';
}

function parseCalibStatus(data) {
  if (data.startsWith('CALIB_STATUS_DETAIL|')) {
    const parts = data.split('|');
    const channel = parts[1];
    const values = {};
    for (let i = 2; i < parts.length; i++) {
      const sep = parts[i].indexOf(':');
      if (sep > 0) values[parts[i].substring(0, sep)] = parts[i].substring(sep + 1);
    }
    updateCalibStatusRow(channel, values);
    if (values.auto !== undefined) {
      const state = el('autoCalibState');
      state.innerText = values.auto === '1' ? 'Enabled' : 'Disabled';
      state.className = values.auto === '1' ? 'status-connected' : 'status-warning';
    }
    log('[Calib detail] ' + channel);
    return;
  }
  const parts = data.split('|');
  for (let i = 1; i < parts.length; i++) {
    const firstColon = parts[i].indexOf(':');
    if (firstColon <= 0) continue;
    const channel = parts[i].substring(0, firstColon);
    const fields = parts[i].substring(firstColon + 1).split(',');
    const values = {};
    fields.forEach(field => {
      const sep = field.indexOf(':');
      if (sep > 0) values[field.substring(0, sep)] = field.substring(sep + 1);
    });
    updateCalibStatusRow(channel, values);
  }
  log('[Calib] ' + data);
}

// -------- LOOP_GEOMETRY --------
function parseLoopGeometry(data) {
  const message = decodeMessage(data);
  if (message.type === 'LOOP_GEOMETRY_ACK') { log(data); return; }
  const v = message.kv;
  for (const [key,id] of [['site','geo_site'],['lanes','geo_lanes'],['lane_w','geo_lane_w'],['speed_limit','geo_speed'],['dir','geo_dir']]) {
    if (v[key] !== undefined) el(id).value = v[key];
  }
  const container = el('loopGeoStatus');
  container.replaceChildren(element('strong', 'چیدمان حلقه‌ها'));
  if (v.site) container.append(element('p', 'شناسهٔ محل: ' + v.site));
  for (const key of Object.keys(v).filter(k => /^S[12]C[0-3]$/.test(k))) {
    const line = element('p', key + ' · ' + v[key]);
    line.dir = 'ltr';
    container.append(line);
  }
  container.style.display = 'block';
}

// initialize connection
connect();
</script>
</body>
</html>
)RAW";

#endif // DASHBOARD_HTML_H
