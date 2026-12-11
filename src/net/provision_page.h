#pragma once

#include <Arduino.h>

static const char kProvisionPage[] PROGMEM = R"HTML(<!doctype html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="theme-color" content="#0b0f14">
<meta name="color-scheme" content="dark">
<title>设备配网</title>
<style>
:root{color-scheme:dark;--bg:#0b0f14;--card:#141a22;--line:#26303b;--text:#e6edf3;--muted:#8b949e;--accent:#4cc2ff}
*{box-sizing:border-box}
html,body{height:100%}
body{margin:0;min-height:100vh;min-height:100dvh;background:radial-gradient(circle at 20% 0%,#12202e 0%,var(--bg) 55%);color:var(--text);font-family:system-ui,-apple-system,"Segoe UI",Roboto,"Helvetica Neue",Arial,sans-serif;display:flex;align-items:flex-start;justify-content:center;padding:24px}
.card{margin-top:6vh;width:100%;max-width:420px;background:rgba(20,26,34,.96);border:1px solid var(--line);border-radius:20px;padding:24px;box-shadow:0 24px 60px rgba(0,0,0,.5)}
h1{font-size:22px;line-height:1.25;margin:0 0 8px}
.sub{color:var(--muted);font-size:14px;line-height:1.5;margin:0 0 20px}
label{display:block;font-size:13px;color:var(--muted);margin:16px 0 6px}
select,input{width:100%;padding:12px 14px;border-radius:12px;border:1px solid var(--line);background:#0b0f14;color:var(--text);font-size:16px;outline:none;transition:border-color .15s,box-shadow .15s}
select:focus,input:focus{border-color:var(--accent);box-shadow:0 0 0 3px rgba(76,194,255,.16)}
input::placeholder{color:#586069}
.actions{margin-top:10px}
.ghost{display:inline-block;padding:10px 14px;border:1px solid var(--line);border-radius:12px;background:#1b2430;color:var(--text);font-size:14px;text-decoration:none}
.ghost:active{background:#222d3a}
.row{display:flex;gap:8px}
.row input{flex:1;min-width:0}
.eye{flex:none;padding:0 14px;border-radius:12px;border:1px solid var(--line);background:#1b2430;color:var(--text);font-size:14px;cursor:pointer}
.eye:active{background:#222d3a}
.primary{width:100%;margin-top:22px;padding:14px;border:0;border-radius:12px;background:linear-gradient(180deg,#63ccff,#3ab6f5);color:#001018;font-size:16px;font-weight:700;cursor:pointer}
.primary:active{transform:translateY(1px)}
.msg{display:none;margin-top:16px;padding:12px 14px;border-radius:12px;font-size:14px;line-height:1.5}
.msg.wait{display:block;background:#12222e;color:#7dd3fc}
.msg.ok{display:block;background:#10231a;color:#3fb950}
.msg.err{display:block;background:#2a1215;color:#ff7b72}
.hint{margin:18px 0 0;font-size:12px;line-height:1.6;color:#6e7681}
@media (max-width:360px){body{padding:12px}.card{padding:18px;border-radius:16px}}@media (max-height:700px){.card{margin-top:0}}
</style>
</head>
<body>
<main class="card">
<h1>设备配网</h1>
<p class="sub">选择要连接的 Wi-Fi 并输入密码，设备会自动保存并连接。</p>
<form id="form" action="/save" method="post">
<label for="ssid">Wi-Fi 网络</label>
<select id="ssid" name="ssid">%OPTIONS%</select>
<div class="actions"><a class="ghost" href="/scan">扫描附近网络</a></div>
<input id="manual" name="manual" type="text" placeholder="或手动输入 Wi-Fi 名称" autocomplete="off" autocapitalize="off" spellcheck="false">
<label for="pass">密码</label>
<div class="row">
<input id="pass" name="pass" type="password" placeholder="Wi-Fi 密码" autocomplete="current-password">
<button class="eye" type="button" id="eye">显示</button>
</div>
<button class="primary" type="submit">连接</button>
</form>
<div id="msg" class="msg"></div>
<p class="hint">凭据保存到设备后，下次上电会自动连接。配网热点会在成功后自动关闭。</p>
<noscript><p class="msg err">请启用 JavaScript 以使用配网页面。</p></noscript>
</main>
<script>
(function () {
  var form = document.getElementById('form');
  var select = document.getElementById('ssid');
  var manual = document.getElementById('manual');
  var pass = document.getElementById('pass');
  var eye = document.getElementById('eye');
  var msg = document.getElementById('msg');

  function show(text, kind) {
    msg.textContent = text;
    msg.className = 'msg ' + kind;
  }

  eye.addEventListener('click', function () {
    var hidden = pass.type === 'password';
    pass.type = hidden ? 'text' : 'password';
    eye.textContent = hidden ? '隐藏' : '显示';
  });

  form.addEventListener('submit', function (event) {
    event.preventDefault();
    var name = manual.value.trim() || select.value;
    if (!name) {
      show('请选择或输入 Wi-Fi 名称', 'err');
      return;
    }
    show('正在提交…', 'wait');
    fetch('/save', {
      method: 'POST',
      headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
      body: new URLSearchParams({ ssid: name, pass: pass.value })
    }).then(function (response) {
      return response.json();
    }).then(function (result) {
      if (!result.ok) {
        show(result.message || '提交失败', 'err');
        return;
      }
      poll();
    }).catch(function () {
      show('请求失败，请重试', 'err');
    });
  });

  function poll() {
    fetch('/status', { cache: 'no-store' }).then(function (response) {
      return response.json();
    }).then(function (result) {
      if (result.state === 'connected') {
        show('已连接，IP ' + result.ip, 'ok');
        return;
      }
      if (result.state === 'failed') {
        show('连接失败，请检查密码后重试', 'err');
        return;
      }
      if (result.state === 'timeout') {
        show('配网超时，请重新进入配网', 'err');
        return;
      }
      show('正在连接…', 'wait');
      setTimeout(poll, 800);
    }).catch(function () {
      setTimeout(poll, 1500);
    });
  }
})();
</script>
</body>
</html>)HTML";
