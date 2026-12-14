#pragma once

#include <Arduino.h>

static const char kProvisionPage[] PROGMEM = R"HTML(<!doctype html>
<html lang="zh-CN">

<head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
    <meta name="theme-color" content="#1c1b1f">
    <meta name="color-scheme" content="dark">
    <title>设备配网</title>
    <style>
        :root {
            color-scheme: dark;
            --bg: #1c1b1f;
            --surface: #211f26;
            --field: #2b2930;
            --text: #e6e1e5;
            --muted: #cac4d0;
            --primary: #a8c7fa;
            --on-primary: #00315a;
            --wait-bg: #004a77;
            --ok-bg: #0f5223;
            --ok: #6dd58c;
            --err-bg: #8c1d18;
            --err: #f2b8b5;
        }

        * {
            box-sizing: border-box;
        }

        body {
            margin: 0;
            min-height: 100dvh;
            display: grid;
            place-items: center;
            padding: 24px 16px;
            background: var(--bg);
            color: var(--text);
            font: 14px/1.5 Roboto, system-ui, -apple-system, sans-serif;
        }

        .card {
            width: min(100%, 420px);
            padding: 24px;
            background: var(--surface);
            border-radius: 28px;
            overflow-wrap: anywhere;
        }

        h1 {
            margin: 0 0 8px;
            font-size: 24px;
            font-weight: 400;
            line-height: 1.3;
        }

        .sub {
            margin: 0 0 24px;
            color: var(--muted);
            font-size: 13px;
        }

        .field {
            margin-bottom: 16px;
        }

        .field label,
        .head label {
            display: block;
            margin-bottom: 6px;
            color: var(--muted);
            font-size: 12px;
        }

        .head {
            display: flex;
            align-items: center;
            justify-content: space-between;
            gap: 8px;
            margin-bottom: 6px;
        }

        .head label {
            margin: 0;
        }

        .link {
            flex: none;
            padding: 0;
            border: 0;
            background: none;
            color: var(--primary);
            font: inherit;
            font-size: 13px;
            text-decoration: none;
            cursor: pointer;
        }

        .link:hover {
            text-decoration: underline;
        }

        .link[aria-disabled="true"] {
            opacity: .6;
            pointer-events: none;
        }

        input,
        select {
            width: 100%;
            min-width: 0;
            height: 48px;
            padding: 0 12px;
            border: 1px solid transparent;
            border-radius: 12px;
            background: var(--field);
            color: var(--text);
            font: inherit;
            outline: none;
            transition: border-color .15s, box-shadow .15s;
        }

        select {
            appearance: none;
            padding-right: 36px;
            text-overflow: ellipsis;
            white-space: nowrap;
            overflow: hidden;
            background-image: url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='16' height='16'%3E%3Cpath d='M4 6l4 4 4-4' fill='none' stroke='%23cac4d0' stroke-width='1.5' stroke-linecap='round' stroke-linejoin='round'/%3E%3C/svg%3E");
            background-repeat: no-repeat;
            background-position: right 12px center;
        }

        input:focus,
        select:focus {
            border-color: var(--primary);
            box-shadow: 0 0 0 1px var(--primary);
        }

        .pass {
            position: relative;
        }

        .pass input {
            padding-right: 64px;
        }

        .eye {
            position: absolute;
            top: 50%;
            right: 4px;
            height: 36px;
            padding: 0 10px;
            transform: translateY(-50%);
            border: 0;
            border-radius: 18px;
            background: transparent;
            color: var(--primary);
            font: 500 13px/1 inherit;
            cursor: pointer;
        }

        .eye:hover {
            background: rgba(168, 199, 250, .12);
        }

        .primary {
            width: 100%;
            height: 48px;
            margin-top: 8px;
            border: 0;
            border-radius: 100px;
            background: var(--primary);
            color: var(--on-primary);
            font: 500 15px/1 inherit;
            cursor: pointer;
        }

        .primary:hover {
            filter: brightness(1.05);
        }

        .primary:disabled {
            opacity: .6;
            cursor: default;
        }

        .msg {
            display: none;
            margin-top: 16px;
            padding: 12px 14px;
            border-radius: 12px;
            font-size: 13px;
            line-height: 1.5;
        }

        .msg.wait {
            display: block;
            background: var(--wait-bg);
            color: var(--primary);
        }

        .msg.ok {
            display: block;
            background: var(--ok-bg);
            color: var(--ok);
        }

        .msg.err {
            display: block;
            background: var(--err-bg);
            color: var(--err);
        }

        .hint {
            margin: 16px 0 0;
            color: var(--muted);
            font-size: 12px;
            line-height: 1.6;
        }

        :focus-visible {
            outline: 2px solid var(--primary);
            outline-offset: 2px;
        }

        input:focus-visible,
        select:focus-visible {
            outline: none;
        }

        @media (max-width: 420px) {
            .card {
                padding: 20px;
                border-radius: 20px;
            }
        }

        @media (prefers-reduced-motion: reduce) {
            * {
                transition: none !important;
            }
        }
    </style>
</head>

<body>
    <main class="card">
        <h1>设备配网</h1>
        <p class="sub">选择 Wi-Fi 并输入密码，设备会自动保存并连接。</p>

        <form id="form" action="/save" method="post">
            <div class="field">
                <div class="head">
                    <label for="ssid">Wi-Fi 网络</label>
                    <a class="link" id="scan" href="/scan">扫描附近网络</a>
                </div>
                <select id="ssid" name="ssid">%OPTIONS%</select>
            </div>

            <div class="field">
                <label for="manual">手动输入 Wi-Fi 名称</label>
                <input id="manual" name="manual" type="text" autocomplete="off" autocapitalize="off" spellcheck="false">
            </div>

            <div class="field">
                <label for="pass">密码</label>
                <div class="pass">
                    <input id="pass" name="pass" type="password" autocomplete="current-password">
                    <button class="eye" type="button" id="eye">显示</button>
                </div>
            </div>

            <button class="primary" type="submit" id="submit">连接</button>
        </form>

        <div id="msg" class="msg"></div>
        <p class="hint">凭据保存后，下次上电自动连接；配网热点成功后自动关闭。<a class="link" href="/panel">打开控制面板</a></p>
        <noscript>
            <p class="msg err">请启用 JavaScript 以使用配网页面。</p>
        </noscript>
    </main>

    <script>
        (() => {
            const $ = id => document.getElementById(id);
            const form = $('form'), msg = $('msg'), pass = $('pass'), eye = $('eye');
            const select = $('ssid'), manual = $('manual'), scan = $('scan');
            const submit = $('submit');

            const show = (text, kind) => {
                msg.textContent = text;
                msg.className = 'msg ' + kind;
            };

            eye.onclick = () => {
                const hidden = pass.type === 'password';
                pass.type = hidden ? 'text' : 'password';
                eye.textContent = hidden ? '隐藏' : '显示';
            };

            scan.addEventListener('click', e => {
                e.preventDefault();
                if (scan.getAttribute('aria-disabled') === 'true') return;
                show('正在扫描附近网络…', 'wait');
                scan.setAttribute('aria-disabled', 'true');
                requestAnimationFrame(() => {
                    location.href = '/scan';
                });
            });

            const poll = async () => {
                try {
                    const r = await (await fetch('/status', { cache: 'no-store' })).json();
                    if (r.state === 'connected') return show('已连接，IP ' + r.ip, 'ok');
                    if (r.state === 'failed') return show('连接失败，请检查密码后重试', 'err');
                    if (r.state === 'timeout') return show('配网超时，请重新进入配网', 'err');
                    show('正在连接…', 'wait');
                    setTimeout(poll, 800);
                } catch {
                    setTimeout(poll, 1500);
                }
            };

            form.onsubmit = async e => {
                e.preventDefault();
                const ssid = manual.value.trim() || select.value;
                if (!ssid) return show('请选择或输入 Wi-Fi 名称', 'err');

                show('正在提交…', 'wait');
                submit.disabled = true;
                try {
                    const res = await fetch('/save', {
                        method: 'POST',
                        headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
                        body: new URLSearchParams({ ssid, pass: pass.value })
                    });
                    const r = await res.json();
                    if (r.ok) {
                        poll();
                    } else {
                        show(r.message || '提交失败', 'err');
                        submit.disabled = false;
                    }
                } catch {
                    show('请求失败，请重试', 'err');
                    submit.disabled = false;
                }
            };
        })();
    </script>
</body>

</html>)HTML";
