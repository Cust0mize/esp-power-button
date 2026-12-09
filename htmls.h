#ifndef WEBPAGE_H
#define WEBPAGE_H

#include <pgmspace.h>

static const char INDEX_HTML[] PROGMEM = R"=====(<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#0f1117">
<title>HomeNAS Power</title>
<link rel="icon" href="data:image/svg+xml,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' stroke='%234ade80' stroke-width='2.2' stroke-linecap='round'><path d='M12 2v10M17.6 5.4a8 8 0 1 1-11.2 0'/></svg>">
<style>
:root{
  --bg:#0f1117;--card:#181c26;--border:#262c3a;--text:#eef2f7;--sub:#94a0b8;
  --ok:#22c55e;--ok-bg:rgba(34,197,94,.14);--bad:#ef4444;--bad-bg:rgba(239,68,68,.14);
  --warn:#f59e0b;--warn-bg:rgba(245,158,11,.14);--acc:#3b82f6;--acc-h:#2563eb;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;padding:0;background:var(--bg);color:var(--text);font:15px/1.45 -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;min-height:100%}
body{display:flex;justify-content:center;padding:16px 14px 28px}
.wrap{width:100%;max-width:420px;display:flex;flex-direction:column;gap:14px}
header{display:flex;align-items:center;justify-content:space-between;padding:2px 2px 0}
h1{margin:0;font-size:20px;font-weight:700;letter-spacing:-.01em}
.sub{color:var(--sub);font-size:13px}
.card{background:var(--card);border:1px solid var(--border);border-radius:16px;padding:16px}
.row{display:flex;align-items:center;justify-content:space-between;gap:10px}
.badge{display:inline-flex;align-items:center;gap:7px;padding:5px 11px;border-radius:999px;font-size:13px;font-weight:600;white-space:nowrap}
.badge i{width:8px;height:8px;border-radius:50%;background:currentColor;display:inline-block}
.ok{color:var(--ok);background:var(--ok-bg)}
.bad{color:var(--bad);background:var(--bad-bg)}
.warn{color:var(--warn);background:var(--warn-bg)}
.btn{width:100%;border:0;border-radius:14px;padding:15px 16px;font:600 15px/1.2 inherit;color:#fff;cursor:pointer;display:flex;align-items:center;justify-content:center;gap:10px;touch-action:manipulation;transition:opacity .15s,transform .08s}
.btn:active:not(:disabled){transform:scale(.985)}
.btn:disabled{opacity:.45;cursor:not-allowed}
.btn-primary{background:var(--acc)}
.btn-primary:hover:not(:disabled){background:var(--acc-h)}
.btn-danger{background:transparent;color:#fca5a5;border:1px solid rgba(239,68,68,.42);padding:12px 16px;font-size:14px}
.btn-danger:hover:not(:disabled){background:var(--bad-bg)}
.btn-ghost{background:#232938;color:var(--text);padding:11px 14px;font-size:14px}
.btn-sm{width:auto;padding:7px 11px;border-radius:10px;font-size:13px}
.actions{display:flex;flex-direction:column;gap:10px;margin-top:14px}
.toast{display:none;padding:11px 13px;border-radius:12px;font-size:13.5px;font-weight:500}
.toast.show{display:block}
.kv{display:grid;grid-template-columns:1fr auto;gap:8px 12px;font-size:13.5px;margin-top:12px}
.kv span:nth-child(odd){color:var(--sub)}
.kv span:nth-child(even){font-family:ui-monospace,SFMono-Regular,Consolas,monospace;text-align:right}
details summary{cursor:pointer;list-style:none;display:flex;align-items:center;justify-content:space-between;font-weight:600;font-size:14px;color:var(--sub)}
details summary::-webkit-details-marker{display:none}
details[open] summary{color:var(--text)}
.ota-link{display:inline-flex;align-items:center;gap:6px;margin-top:12px;color:#93c5fd;text-decoration:none;font-size:13.5px;font-weight:500}
.modal-bg{position:fixed;inset:0;background:rgba(0,0,0,.68);display:none;align-items:center;justify-content:center;padding:18px;z-index:20}
.modal-bg.open{display:flex}
.modal{width:100%;max-width:360px;background:var(--card);border:1px solid var(--border);border-radius:18px;padding:18px}
.modal h2{margin:0 0 8px;font-size:17px}
.modal p{margin:0 0 16px;color:var(--sub);font-size:14px}
.modal-btns{display:flex;gap:10px}
.modal-btns .btn{flex:1}
.btn-red{background:var(--bad)}
.ab-banner{display:none;background:var(--warn-bg);border:1px solid rgba(245,158,11,.35);border-radius:14px;padding:12px 14px;align-items:center;justify-content:space-between;gap:10px}
.ab-banner.show{display:flex}
.toggle-row{display:flex;align-items:center;justify-content:space-between;gap:12px;margin-top:14px;padding-top:12px;border-top:1px solid var(--border)}
.sw{position:relative;width:44px;height:25px;flex-shrink:0}
.sw input{opacity:0;width:0;height:0}
.sw span{position:absolute;inset:0;background:#31394d;border-radius:999px;cursor:pointer;transition:.18s}
.sw span:before{content:"";position:absolute;left:3px;top:3px;width:19px;height:19px;border-radius:50%;background:#fff;transition:.18s}
.sw input:checked+span{background:var(--ok)}
.sw input:checked+span:before{transform:translateX(19px)}
svg{width:18px;height:18px;flex-shrink:0}
</style>
</head>
<body>
<div class="wrap">
  <header>
    <div>
      <h1>HomeNAS Power</h1>
      <div class="sub" id="esp-sub">ESP8266 · подключение…</div>
    </div>
    <button class="btn btn-ghost btn-sm" id="btn-refresh" type="button" onclick="refresh(true)">Обновить</button>
  </header>

  <section class="card">
    <div class="row">
      <div>
        <div style="font-weight:600;font-size:15px">Сервер NAS</div>
        <div class="sub" id="nas-detail">Проверка доступности…</div>
      </div>
      <span class="badge warn" id="nas-badge"><i></i><span>Проверка</span></span>
    </div>

    <div class="actions">
      <button class="btn btn-primary" id="btn-short" type="button" onclick="askPush('short')">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round"><path d="M12 2v10M17.6 5.4a8 8 0 1 1-11.2 0"/></svg>
        <span id="short-label">Питание (300 мс)</span>
      </button>
      <button class="btn btn-danger" id="btn-long" type="button" onclick="askPush('long')">
        Жёсткое выключение (6 сек)
      </button>
    </div>
  </section>

  <div class="ab-banner" id="ab-banner">
    <div>
      <div style="font-weight:600;color:var(--warn);font-size:14px" id="ab-text">Авто-включение…</div>
      <div class="sub">После подачи питания (если NAS офлайн)</div>
    </div>
    <button class="btn btn-ghost btn-sm" type="button" onclick="cancelAutoBoot()">Отменить</button>
  </div>

  <div class="toast" id="toast"></div>

  <section class="card">
    <details id="diag">
      <summary><span>Диагностика ESP и настройки</span><span>▾</span></summary>
      <div class="toggle-row">
        <div>
          <div style="font-size:14px;font-weight:500">Авто-включение после сбоя света</div>
          <div class="sub" id="ab-sub">Через 3 мин, если NAS офлайн</div>
        </div>
        <label class="sw"><input type="checkbox" id="ab-toggle" onchange="toggleAutoBoot(this.checked)"><span></span></label>
      </div>
      <div class="kv">
        <span>Uptime ESP</span><span id="d-up">—</span>
        <span>Wi-Fi сигнал</span><span id="d-rssi">—</span>
        <span>IP-адрес</span><span id="d-ip">—</span>
        <span>Свободно RAM</span><span id="d-heap">—</span>
        <span>Причина рестарта</span><span id="d-rst">—</span>
        <span>Нажатий за сессию</span><span id="d-cnt">—</span>
      </div>
      <a class="ota-link" href="/update">Обновление прошивки (Wi-Fi OTA) →</a>
    </details>
  </section>
</div>

<div class="modal-bg" id="modal" role="dialog" aria-modal="true">
  <div class="modal">
    <h2 id="m-title">Подтверждение</h2>
    <p id="m-text"></p>
    <div class="modal-btns">
      <button class="btn btn-ghost" type="button" onclick="closeModal()">Отмена</button>
      <button class="btn btn-primary" id="m-ok" type="button" onclick="confirmPush()">Нажать</button>
    </div>
  </div>
</div>

<script>
let st = null;
let pendingMode = null;
let fastUntil = 0;
let timer = null;

const $ = id => document.getElementById(id);

function showToast(text, cls) {
  const el = $('toast');
  el.textContent = text;
  el.className = 'toast show ' + cls;
}

function rssiQuality(rssi) {
  if (rssi >= -60) return 'отличный';
  if (rssi >= -72) return 'хороший';
  if (rssi >= -82) return 'средний';
  return 'слабый';
}

function render() {
  if (!st) return;
  $('esp-sub').textContent = 'ESP8266 · ' + st.ip + ' · ' + st.uptime;
  $('d-up').textContent = st.uptime;
  $('d-rssi').textContent = st.rssi + ' dBm (' + rssiQuality(st.rssi) + ')';
  $('d-ip').textContent = st.ip;
  $('d-heap').textContent = Math.round(st.freeHeap / 1024) + ' КБ (' + st.heapFrag + '% фрагм.)';
  $('d-rst').textContent = st.resetReason;
  $('d-cnt').textContent = st.pushCount + (st.lastPush !== 'none' ? ' (' + st.lastPush + ')' : '');

  const badge = $('nas-badge');
  const detail = $('nas-detail');
  if (!st.nasConfigured) {
    badge.className = 'badge warn';
    badge.innerHTML = '<i></i><span>Не настроен</span>';
    detail.textContent = 'Задай NAS_HOST в secrets.h';
  } else if (!st.nasChecked) {
    badge.className = 'badge warn';
    badge.innerHTML = '<i></i><span>Проверка</span>';
    detail.textContent = st.nasHost + ':' + st.nasPort;
  } else if (st.nasOnline) {
    badge.className = 'badge ok';
    badge.innerHTML = '<i></i><span>Онлайн</span>';
    detail.textContent = st.nasHost + ' · ' + st.nasLatencyMs + ' мс · ' + st.nasAgeSec + 'с назад';
  } else {
    badge.className = 'badge bad';
    badge.innerHTML = '<i></i><span>Офлайн</span>';
    detail.textContent = st.nasHost + ' не отвечает · ' + st.nasAgeSec + 'с назад';
  }

  const abBanner = $('ab-banner');
  $('ab-toggle').checked = !!st.autoBootEnabled;
  const abLabels = {
    idle: 'Через 3 мин после подачи света',
    armed: 'Запущен обратный отсчёт',
    fired: 'Сработало в этой сессии',
    canceled: 'Отменено вручную',
    online: 'Пропущено (NAS уже был онлайн)'
  };
  $('ab-sub').textContent = abLabels[st.autoBootState] || abLabels.idle;
  if (st.autoBootState === 'armed') {
    const m = Math.floor((st.autoBootRemainingSec || 0) / 60);
    const s = String((st.autoBootRemainingSec || 0) % 60).padStart(2, '0');
    $('ab-text').textContent = 'Авто-включение через ' + m + ':' + s;
    abBanner.classList.add('show');
  } else {
    abBanner.classList.remove('show');
  }

  const busy = !!st.pushActive;
  $('btn-short').disabled = busy;
  $('btn-long').disabled = busy;
  if (busy) {
    $('short-label').textContent = 'Кнопка зажата (' + Math.ceil((st.pushRemainingMs || 0) / 1000) + 'с)…';
  } else if (st.nasConfigured && st.nasChecked) {
    $('short-label').textContent = st.nasOnline ? 'Выключить NAS (300 мс)' : 'Включить NAS (300 мс)';
  } else {
    $('short-label').textContent = 'Питание (300 мс)';
  }
}

async function refresh(manual) {
  try {
    const r = await fetch('/api/status', { cache: 'no-store' });
    if (!r.ok) throw new Error('HTTP ' + r.status);
    st = await r.json();
    render();
    if (manual) showToast('Статус обновлён', 'ok');
  } catch (e) {
    $('esp-sub').textContent = 'Нет связи с ESP';
    if (manual) showToast('Ошибка связи: ' + e.message, 'bad');
  }
  scheduleNext();
}

function scheduleNext() {
  if (timer) clearTimeout(timer);
  const fast = (st && (st.pushActive || st.autoBootState === 'armed')) || Date.now() < fastUntil;
  timer = setTimeout(() => refresh(false), fast ? 2000 : 10000);
}

async function toggleAutoBoot(enabled) {
  try {
    const r = await fetch('/api/autoboot?enabled=' + (enabled ? '1' : '0'), {
      method: 'POST',
      headers: { 'X-Requested-With': 'espkvm' }
    });
    if (!r.ok) throw new Error('HTTP ' + r.status);
    showToast(enabled ? 'Авто-включение включено' : 'Авто-включение отключено', 'ok');
    refresh(false);
  } catch (e) {
    showToast('Ошибка: ' + e.message, 'bad');
    refresh(false);
  }
}

async function cancelAutoBoot() {
  try {
    const r = await fetch('/api/autoboot?cancel=1', {
      method: 'POST',
      headers: { 'X-Requested-With': 'espkvm' }
    });
    if (!r.ok) throw new Error('HTTP ' + r.status);
    showToast('Авто-включение отменено', 'warn');
    refresh(false);
  } catch (e) {
    showToast('Ошибка: ' + e.message, 'bad');
  }
}

function askPush(mode) {
  pendingMode = mode;
  const okBtn = $('m-ok');
  if (mode === 'long') {
    $('m-title').textContent = 'Жёсткое выключение (6 сек)?';
    $('m-text').textContent = 'Принудительно обесточит сервер (hard power off). Используйте только если NAS завис.';
    okBtn.textContent = 'Зажать на 6 сек';
    okBtn.className = 'btn btn-red';
  } else if (st && st.nasConfigured && st.nasChecked && st.nasOnline) {
    $('m-title').textContent = 'NAS сейчас ВКЛЮЧЁН!';
    $('m-text').textContent = 'Сервер отвечает по сети. Короткое нажатие (300 мс) начнёт штатное выключение. Продолжить?';
    okBtn.textContent = 'Да, выключить';
    okBtn.className = 'btn btn-red';
  } else {
    $('m-title').textContent = 'Включить сервер (300 мс)?';
    $('m-text').textContent = 'Отправит короткий импульс на кнопку питания. Статус обновится автоматически после загрузки NAS.';
    okBtn.textContent = 'Включить';
    okBtn.className = 'btn btn-primary';
  }
  $('modal').classList.add('open');
}

function closeModal() {
  pendingMode = null;
  $('modal').classList.remove('open');
}

async function confirmPush() {
  const mode = pendingMode;
  closeModal();
  if (!mode) return;
  showToast(mode === 'long' ? 'Зажимаю кнопку на 6 сек…' : 'Отправляю импульс 300 мс…', 'warn');
  try {
    const r = await fetch('/power?push=' + mode, {
      method: 'POST',
      headers: { 'X-Requested-With': 'espkvm' }
    });
    const txt = await r.text();
    if (!r.ok) throw new Error(txt || ('HTTP ' + r.status));
    fastUntil = Date.now() + 90000;
    showToast(mode === 'long' ? 'Длинное нажатие запущено (6 сек)' : 'Импульс отправлен — отслеживаю статус NAS…', 'ok');
    refresh(false);
  } catch (e) {
    showToast('Ошибка: ' + e.message, 'bad');
  }
}

$('modal').addEventListener('click', e => { if (e.target === $('modal')) closeModal(); });
refresh(false);
</script>
</body>
</html>
)=====";

#endif
