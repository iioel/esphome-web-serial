# AGENTS.md

## Overview

This repository (`esphome-web-serial`) contains custom ESPHome external components for exposing a UART serial port over WebSocket and interacting with it via an offline `xterm.js` web terminal.

## Structure

- `components/serial_ws/` — Bridges an ESPHome `uart` bus to an `AsyncWebSocket` endpoint (`/serial` by default), provides `GET`/`POST /serial/config` for live UART reconfiguration (persisted to `/uart_cfg.txt` on LittleFS), and optionally persists/replays serial history (`/serial.log`).
- `components/web_terminal/` — Serves an offline `xterm.js` terminal page (`/terminal` by default) with gzipped `PROGMEM` assets (`xterm_assets.h`), a UART config toolbar, and a collapsible `web_server` v3-styled side panel (Sensors & Controls, Diagnostic, and colored Debug Log via `/events`).

## Conventions & ESP8266 Notes

- **ESP8266 `PROGMEM`:** Always use `request->beginResponse_P(...)` when serving `PROGMEM` arrays (`xterm_assets.h`) via `ESPAsyncWebServer` on ESP8266.
- **WebSocket frames:** Use binary WebSocket frames (`binary` / `binaryAll` on the ESP, `ws.binaryType = 'arraybuffer'` in the browser) so raw/non-UTF-8 serial bytes do not trigger `1007` disconnects.
- **LittleFS:** `serial_ws/__init__.py` declares `cg.add_library("LittleFS", None)` so `LittleFS.h` resolves on ESP8266.
- **WireGuard locking:** Both components support `wireguard_ip` to restrict HTTP and WebSocket access to the WireGuard interface IP.
- **Commits:** Use [Conventional Commits](https://www.conventionalcommits.org/) (`feat:`, `fix:`, `docs:`, `chore:`).
- **Testing changes:** ESPHome pulls `external_components` from `main`; push changes to `origin main` before running `validate_config` / `compile` / `install`.
