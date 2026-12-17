# esphome-web-serial

Custom ESPHome external components to bridge a UART serial port over WebSocket and interact with it through a fully offline, mobile-friendly `xterm.js` web terminal.

## Features

- **100% Offline UI:** `xterm.js` (`5.3.0`), `xterm-addon-fit` (`0.8.0`), CSS, and the terminal page are gzip-compressed and embedded in `PROGMEM`—no internet or CDN access required.
- **Binary WebSocket Bridge:** Streams raw serial bytes using binary WebSocket frames (`arraybuffer`), avoiding UTF-8 `1007` disconnects on arbitrary or non-UTF-8 serial output.
- **Live UART Reconfiguration:** Change baud rate (`9600`–`1500000`), data bits (`5`–`8`), parity (`NONE`/`EVEN`/`ODD`), and stop bits (`1`–`2`) from the browser toolbar or HTTP API, persisted to LittleFS (`/uart_cfg.txt`) across reboots.
- **History Buffer & Optional Flash Persistence:** Keeps an in-memory ring buffer (default `2048` bytes) replayed on WebSocket connect, with optional periodic persistence to `/serial.log` on LittleFS (`history_persist: true`).
- **ESPHome `web_server` v3 Side Panel:** Optional collapsible right/bottom panel streaming live **Sensors & Controls** (interactive `text`, `button`, `switch`, `number`), **Diagnostic** sensors, and **ANSI-colored Debug Logs** via `/events`.
- **Mobile-Friendly:** Compact scrollable topbar, responsive vertical stacking, automatic virtual-keyboard resizing (`visualViewport`), and a touch quick-keys bar (`Esc`, `Tab`, `Ctrl+C`, `Ctrl+D`, arrow keys).
- **Optional WireGuard Interface Lock:** Restrict HTTP and WebSocket access to a specific local interface IP (`wireguard_ip`).

---

## Components

### `serial_ws`

Exposes an ESPHome `uart` bus as an `AsyncWebSocket` endpoint and provides `GET`/`POST <ws_path>/config`.

| Option | Required | Default | Description |
| --- | --- | --- | --- |
| `uart_id` | Yes | — | ID of the ESPHome `uart` component to bridge. |
| `ws_path` | No | `"/serial"` | WebSocket endpoint path (also mounts `<ws_path>/config`). |
| `history_persist` | No | `false` | Persist the serial ring buffer to `/serial.log` on LittleFS every 30s. |
| `history_size` | No | `2048` | Ring buffer size in bytes replayed when a client connects. |
| `wireguard_ip` | No | `""` | If set, reject HTTP/WebSocket connections whose `localIP()` does not match. |

### `web_terminal`

Serves the offline `xterm.js` web interface and static assets on `web_server_base`.

| Option | Required | Default | Description |
| --- | --- | --- | --- |
| `ws_path` | No | `"/serial"` | WebSocket path to connect to (must match `serial_ws.ws_path`). |
| `web_path` | No | `"/terminal"` | HTTP path serving the terminal page. |
| `wireguard_ip` | No | `""` | If set, reject requests whose `localIP()` does not match. |

---

## Examples

### 1. Minimal Setup (Terminal Only, Lowest RAM)

`serial_ws` and `web_terminal` only depend on `web_server_base`, so you do not need `web_server:` enabled if you only want `/terminal` and `/serial` (note that without `web_server:`, the `/events` side panel will remain empty).

```yaml
esphome:
  name: serial-bridge

esp8266:
  board: esp01
  # For 4MB ESP-01 modules:
  # platformio_options:
  #   board_upload.flash_size: 4MB
  #   board_upload.maximum_size: 4194304
  #   board_build.ldscript: eagle.flash.4m2m.ld

external_components:
  - source:
      type: git
      url: https://github.com/iioel/esphome-web-serial
      ref: main
    refresh: 0s
    components: [serial_ws, web_terminal]

# Disable serial logging if using UART0 (GPIO1/GPIO3)
logger:
  baud_rate: 0

uart:
  id: target_uart
  tx_pin: GPIO1
  rx_pin: GPIO3
  baud_rate: 115200

serial_ws:
  uart_id: target_uart
  ws_path: /serial

web_terminal:
  ws_path: /serial
  web_path: /terminal

wifi:
  ssid: !secret wifi_ssid
  password: !secret wifi_password
```

Open `http://<device-ip>/terminal` in your browser.

---

### 2. Full Setup with `web_server` v3 Side Panel & Flash History

Includes `web_server` v3 (populating **Sensors & Controls**, **Diagnostic**, and **Debug Log** in `/terminal`), LittleFS history persistence, and memory diagnostics.

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/iioel/esphome-web-serial
      ref: main
    refresh: 0s
    components: [serial_ws, web_terminal]

logger:
  baud_rate: 0

debug:
  update_interval: 10s

sensor:
  - platform: debug
    free:
      id: heap_free
      name: "Heap Free"
    block:
      name: "Heap Max Block"
    fragmentation:
      name: "Heap Fragmentation"
  - platform: template
    name: "Heap Usage"
    unit_of_measurement: "%"
    entity_category: diagnostic
    accuracy_decimals: 1
    lambda: |-
      return (81920.0 - id(heap_free).state) / 81920.0 * 100.0;
    update_interval: 10s

text_sensor:
  - platform: debug
    reset_reason:
      name: "Reset Reason"

web_server:
  port: 80
  version: 3
  local: true
  auth:
    username: admin
    password: !secret web_server_password

uart:
  id: opi_uart
  tx_pin: GPIO1
  rx_pin: GPIO3
  baud_rate: 115200
  data_bits: 8
  parity: NONE
  stop_bits: 1

serial_ws:
  uart_id: opi_uart
  ws_path: /serial
  history_persist: true
  history_size: 2048

web_terminal:
  ws_path: /serial
  web_path: /terminal
```

---

### 3. Locked to WireGuard Interface Only

Restrict `/serial`, `/serial/config`, and `/terminal` so they only respond on the WireGuard tunnel IP (`10.8.0.15`) and ignore requests arriving on the Wi-Fi LAN IP:

```yaml
time:
  - platform: sntp
    id: sntp_time

wireguard:
  address: 10.8.0.15
  netmask: 255.255.255.0
  private_key: !secret wireguard_private_key
  peer_endpoint: vpn.example.com
  peer_port: 51820
  peer_public_key: "<peer-public-key>"
  peer_preshared_key: !secret wireguard_preshared_key
  peer_allowed_ips:
    - 10.8.0.0/24

serial_ws:
  uart_id: opi_uart
  ws_path: /serial
  wireguard_ip: 10.8.0.15

web_terminal:
  ws_path: /serial
  web_path: /terminal
  wireguard_ip: 10.8.0.15
```

---

### 4. Headless WebSocket Bridge Only (CLI / Script Access)

If you only need programmatic or CLI access without the web UI, omit `web_terminal`:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/iioel/esphome-web-serial
      ref: main
    components: [serial_ws]

serial_ws:
  uart_id: opi_uart
  ws_path: /serial
```

Connect from a terminal with `websocat`:

```bash
websocat -b ws://192.168.44.180/serial
```

Query or update UART settings via HTTP:

```bash
# Read current UART configuration
curl http://192.168.44.180/serial/config

# Change baud rate to 9600 (persisted to /uart_cfg.txt on LittleFS)
curl -X POST "http://192.168.44.180/serial/config?baud_rate=9600&data_bits=8&parity=NONE&stop_bits=1"
```

---

## Notes & Troubleshooting

- **Do not enable `uart.debug` with `dummy_receiver: true`:** It consumes RX bytes before `serial_ws` can read them, leaving the terminal blank for incoming serial data.
- **ESP8266 UART0 & Linux targets (e.g. Orange Pi / Raspberry Pi):** Set `logger: baud_rate: 0` so ESPHome log output does not mix with the bridged UART. Adding a 10 kΩ pull-up resistor on `GPIO1` (TX) to `3.3V` and setting `kernel.sysrq = 0` on the target Linux host prevents ESP8266 reboots from triggering a serial `BREAK` / SysRq.
- **Modifying the UI:** Edit `components/web_terminal/index.html` and regenerate the gzipped `PROGMEM` header `components/web_terminal/index_html.h` before committing and pushing to `main`.
