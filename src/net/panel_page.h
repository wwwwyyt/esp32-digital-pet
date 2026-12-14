#pragma once

#include <Arduino.h>

static const char kPanelPage[] PROGMEM = R"HTML(<!doctype html>
<html lang="zh-CN">

<head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
    <meta name="theme-color" content="#1c1b1f">
    <meta name="color-scheme" content="dark">
    <title>操纵面板</title>
    <style>
        :root {
            color-scheme: dark;
            --bg: #1c1b1f;
            --surface: #211f26;
            --field: #2b2930;
            --screen: #0b0f14;
            --text: #e6e1e5;
            --muted: #cac4d0;
            --primary: #a8c7fa;
            --on-primary: #00315a;
            --ok-bg: #0f5223;
            --ok: #6dd58c;
            --err-bg: #8c1d18;
            --err: #f2b8b5;
            --wait-bg: #004a77;
        }

        * {
            box-sizing: border-box;
        }

        [hidden] {
            display: none !important;
        }

        body {
            margin: 0;
            min-height: 100dvh;
            display: flex;
            align-items: flex-start;
            justify-content: center;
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

        .head {
            display: flex;
            align-items: center;
            justify-content: space-between;
            gap: 12px;
            margin-bottom: 4px;
        }

        h1 {
            margin: 0;
            font-size: 24px;
            font-weight: 400;
            line-height: 1.3;
        }

        .sub {
            margin: 0 0 18px;
            color: var(--muted);
            font-size: 13px;
        }

        .chip {
            flex: none;
            padding: 6px 12px;
            border-radius: 100px;
            background: var(--field);
            color: var(--muted);
            font-size: 12px;
        }

        .chip.online {
            background: var(--ok-bg);
            color: var(--ok);
        }

        .chip.ap {
            background: var(--wait-bg);
            color: var(--primary);
        }

        .chip.offline {
            background: var(--err-bg);
            color: var(--err);
        }

        .screen {
            padding: 10px;
            border: 1px solid #2b2930;
            border-radius: 16px;
            background: var(--screen);
        }

        .screen-nav {
            display: flex;
            align-items: center;
            justify-content: space-between;
            gap: 8px;
            padding: 8px 10px;
            border-radius: 8px;
            background: #2b2930;
            color: var(--text);
            font-size: 13px;
        }

        .screen-nav .status {
            color: var(--muted);
            font-size: 11px;
        }

        .screen-list {
            margin-top: 8px;
        }

        .row {
            display: flex;
            align-items: center;
            justify-content: space-between;
            gap: 8px;
            min-height: 34px;
            padding: 6px 10px;
            border-radius: 8px;
            color: var(--text);
            font-size: 13px;
        }

        .row.sel {
            background: var(--primary);
            color: var(--on-primary);
        }

        .row .lock {
            flex: none;
            opacity: .7;
        }

        .empty {
            padding: 10px;
            color: var(--muted);
            font-size: 13px;
        }

        .pet {
            padding: 28px 10px 22px;
            color: var(--muted);
            font-size: 13px;
            text-align: center;
        }

        .notice {
            margin-top: 8px;
            padding: 8px 10px;
            border-radius: 8px;
            background: var(--wait-bg);
            color: var(--primary);
            font-size: 12px;
        }

        .address {
            display: flex;
            align-items: center;
            justify-content: space-between;
            gap: 8px;
            margin-top: 12px;
            color: var(--muted);
            font-size: 12px;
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

        .pad {
            display: grid;
            grid-template-columns: repeat(3, 1fr);
            gap: 8px;
            margin-top: 18px;
        }

        .key {
            height: 58px;
            border: 0;
            border-radius: 16px;
            background: var(--field);
            color: var(--text);
            font: 500 20px/1 Roboto, system-ui, -apple-system, sans-serif;
            cursor: pointer;
            user-select: none;
            touch-action: manipulation;
        }

        .key:hover {
            filter: brightness(1.12);
        }

        .key:active {
            filter: brightness(1.25);
        }

        .key:disabled {
            opacity: .55;
        }

        .key.up {
            grid-area: 1 / 2;
        }

        .key.left {
            grid-area: 2 / 1;
        }

        .key.ok {
            grid-area: 2 / 2;
            background: var(--primary);
            color: var(--on-primary);
            font-size: 15px;
        }

        .key.right {
            grid-area: 2 / 3;
        }

        .key.down {
            grid-area: 3 / 2;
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

        @media (max-width: 420px) {
            .card {
                padding: 20px;
                border-radius: 20px;
            }

            .key {
                height: 54px;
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
        <div class="head">
            <h1>操纵面板</h1>
            <span class="chip" id="chip">连接中</span>
        </div>
        <p class="sub">远程发送五向按键，界面状态由设备实时返回。</p>

        <div class="screen">
            <div class="screen-nav">
                <span id="nav-title">菜单</span>
                <span class="status" id="nav-status"></span>
            </div>
            <div class="screen-list" id="list"></div>
            <div class="pet" id="pet" hidden>设备正在显示宠物画面</div>
            <div class="notice" id="notice" hidden></div>
        </div>

        <div class="address">
            <span id="address">地址获取中</span>
            <a class="link" href="/">配网</a>
        </div>

        <div class="pad">
            <button class="key up" type="button" data-key="up" aria-label="上">▲</button>
            <button class="key left" type="button" data-key="left" aria-label="左">◀</button>
            <button class="key ok" type="button" data-key="ok" aria-label="确认">OK</button>
            <button class="key right" type="button" data-key="right" aria-label="右">▶</button>
            <button class="key down" type="button" data-key="down" aria-label="下">▼</button>
        </div>

        <p class="hint">配网热点下访问 192.168.4.1/panel；联网后访问 pet.local/panel。</p>
    </main>

    <script>
        (() => {
            const $ = id => document.getElementById(id);
            const list = $('list'), pet = $('pet'), navTitle = $('nav-title');
            const navStatus = $('nav-status'), notice = $('notice'), chip = $('chip');
            const address = $('address');
            const keys = [...document.querySelectorAll('[data-key]')];
            let refreshing = false;

            const show = state => {
                navTitle.textContent = state.title || '';
                navStatus.textContent = state.status || '';

                const isPet = state.screen === 'pet';
                pet.hidden = !isPet;
                list.hidden = isPet;
                list.textContent = '';

                if (isPet) {
                    notice.hidden = true;
                } else {
                    const items = state.items || [];
                    if (items.length === 0) {
                        const empty = document.createElement('div');
                        empty.className = 'empty';
                        empty.textContent = '当前界面：' + (state.title || '');
                        list.append(empty);
                    }
                    items.forEach((text, index) => {
                        const row = document.createElement('div');
                        row.className = 'row' + (index === state.selected ? ' sel' : '');
                        const label = document.createElement('span');
                        label.textContent = text;
                        row.append(label);
                        if (state.secured && state.secured[index]) {
                            const lock = document.createElement('span');
                            lock.className = 'lock';
                            lock.textContent = '*';
                            row.append(lock);
                        }
                        list.append(row);
                    });

                    notice.hidden = !state.notice;
                    notice.textContent = state.notice || '';
                }

                chip.className = 'chip ' + (state.provisioning ? 'ap' : (state.online ? 'online' : 'offline'));
                chip.textContent = state.provisioning ? '配网热点' : (state.online ? '在线' : '离线');
                address.textContent = location.host;
            };

            const fail = () => {
                chip.className = 'chip offline';
                chip.textContent = '连接中断';
            };

            const refresh = async () => {
                if (refreshing) return;
                refreshing = true;
                try {
                    const response = await fetch('/api/state', { cache: 'no-store' });
                    show(await response.json());
                } catch {
                    fail();
                } finally {
                    refreshing = false;
                }
            };

            const press = async key => {
                try {
                    await fetch('/api/key', {
                        method: 'POST',
                        headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
                        body: new URLSearchParams({ k: key })
                    });
                } catch {
                    fail();
                    return;
                }
                setTimeout(refresh, 60);
            };

            keys.forEach(button => {
                button.addEventListener('click', () => press(button.dataset.key));
            });

            window.addEventListener('keydown', event => {
                const map = {
                    ArrowUp: 'up',
                    ArrowDown: 'down',
                    ArrowLeft: 'left',
                    ArrowRight: 'right',
                    Enter: 'ok',
                    ' ': 'ok'
                };
                if (map[event.key]) {
                    event.preventDefault();
                    press(map[event.key]);
                }
            });

            refresh();
            setInterval(refresh, 300);
        })();
    </script>
</body>

</html>
)HTML";
