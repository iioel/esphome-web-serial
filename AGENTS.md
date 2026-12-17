# AGENTS.md

## Overview

This repository (`esphome-web-serial`) contains custom ESPHome external components for exposing a UART serial port over WebSocket and interacting with it via an offline, mobile-friendly `xterm.js` web terminal.

## Structure

- `components/serial_ws/`
  - `__init__.py` — Schema (`uart_id`, `ws_path`, `history_persist`, `history_size`, `wireguard_ip`) and `LittleFS` library registration.
  - `serial_ws.h`, `serial_ws.cpp` — Bridges an ESPHome `uart` bus to `AsyncWebSocket` (`/serial` by default), exposes `GET`/`POST <ws_path>/config` for live UART reconfiguration (persisted to `/uart_cfg.txt` on LittleFS), and maintains a ring buffer replayed on connect (optionally persisted to `/serial.log` every 30s when `history_persist: true`).
- `components/web_terminal/`
  - `__init__.py` — Schema (`ws_path`, `web_path`, `wireguard_ip`).
  - `web_terminal.h`, `web_terminal.cpp` — Registers `TerminalWebHandler` on `web_server_base` to serve `/terminal`, `/terminal-cfg.js` (`window.WS_PATH`), and gzipped `PROGMEM` assets (`/xterm.min.css`, `/xterm.min.js`, `/xterm-addon-fit.min.js`).
  - `index.html` — Source HTML/CSS/JS for the terminal UI (responsive mobile layout, quick-keys bar, UART toolbar, and collapsible `web_server` v3-styled side panel consuming `/events`).
  - `index_html.h` — Generated gzipped `PROGMEM` header (`INDEX_HTML_GZ`, `INDEX_HTML_GZ_len`) built from `index.html`.
  - `xterm_assets.h` — Generated gzipped `PROGMEM` header (`XTERM_CSS_GZ`, `XTERM_JS_GZ`, `XTERM_FIT_JS_GZ`) for offline `xterm.js` + `xterm-addon-fit`.

## UI & Asset Workflow

- **Editing the terminal UI:** Edit `components/web_terminal/index.html`, syntax-check the `<script>` block (e.g. with `node --check`), and regenerate `components/web_terminal/index_html.h` (gzip level 9 into `INDEX_HTML_GZ[] PROGMEM`). Keep `index.html` and `index_html.h` in sync.
- **Dynamic `ws_path`:** `index.html` reads `window.WS_PATH` from `/terminal-cfg.js` instead of doing in-memory placeholder replacement in C++.
- **Updating `xterm.js`:** Download CSS/JS for `xterm` and `addon-fit`, gzip level 9, and regenerate `components/web_terminal/xterm_assets.h` (`XTERM_CSS_GZ`, `XTERM_JS_GZ`, `XTERM_FIT_JS_GZ`).

## ESP8266 Constraints & Conventions

- **Zero large heap allocations for HTML/assets:** Never load `index.html` into an Arduino `String` or `std::string` on ESP8266—contiguous heap (`Heap Max Block` ~20 KB with `web_server` v3 + `wireguard`) will OOM and serve an empty response. Always serve gzipped `PROGMEM` arrays via `request->beginResponse_P(...)` with `Content-Encoding: gzip`.
- **WebSocket frames & replay:** Use binary WebSocket frames (`binary` / `binaryAll` on ESP, `ws.binaryType = 'arraybuffer'` in JS) so non-UTF-8 serial bytes do not trigger `1007` disconnects. Defer history replay from `WS_EVT_CONNECT` to `loop()` and send in `<= 512`-byte chunks while `canSend()` is true.
- **LittleFS:** `serial_ws/__init__.py` declares `cg.add_library("LittleFS", None)` so `<LittleFS.h>` resolves on ESP8266.
- **Auth & `/events`:** When `web_server` `auth:` is enabled, `web_server_base` enforces Basic Auth on custom handlers too; keep `credentials: 'include'` on `fetch(...)` and `{ withCredentials: true }` on `EventSource('/events')`. Support both `-` and `/` separators when parsing entity IDs (`/^([a-z_]+)[-\/](.+)$/`).
- **WireGuard locking:** Both components support `wireguard_ip`; when non-empty, reject HTTP and WebSocket connections whose `client()->localIP()` does not match.
- **UART conflict:** Do not enable `uart.debug` with `dummy_receiver: true` alongside `serial_ws`, as it consumes RX bytes before `serial_ws` can read them.

## Git & ESPHome Verification

- **Commits:** Use [Conventional Commits](https://www.conventionalcommits.org/) (`feat:`, `fix:`, `docs:`, `chore:`).
- **Testing changes:** ESPHome pulls `external_components` from `main` (set `refresh: 0s` in device YAML when iterating). Always commit and push changes to `origin develop` before running `validate_config`, `compile`, or `install`.
