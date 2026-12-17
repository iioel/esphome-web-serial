# esphome-web-serial

Custom ESPHome components for exposing a UART serial port over WebSocket and interacting with it via an offline `xterm.js` web terminal.

## Components

- **`serial_ws`**: Bridges an ESPHome `uart` bus to an `AsyncWebSocket` endpoint, with optional LittleFS history persistence, live UART parameter reconfiguration (`/serial/config`), and optional WireGuard interface locking.
- **`web_terminal`**: Serves an offline (gzipped `PROGMEM`) `xterm.js` terminal page with a UART configuration toolbar and a collapsible `web_server` v3-styled side panel (Sensors & Controls, Diagnostic, and colored Debug Log via `/events`).

## Configuration

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/iioel/esphome-web-serial
      ref: main
    components: [serial_ws, web_terminal]

serial_ws:
  uart_id: opi_uart
  ws_path: /serial           # Optional, default: /serial
  history_persist: false     # Optional, default: false (stores last bytes in LittleFS)
  history_size: 2048         # Optional, default: 2048 bytes
  wireguard_ip: 10.8.0.15    # Optional, lock endpoint to WireGuard interface IP

web_terminal:
  ws_path: /serial           # Optional, default: /serial
  web_path: /terminal        # Optional, default: /terminal
  wireguard_ip: 10.8.0.15    # Optional, lock UI & assets to WireGuard interface IP
```

Then open `http://<device-ip>/terminal` in your browser.
