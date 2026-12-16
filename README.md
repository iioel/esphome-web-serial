# esphome-web-serial

Custom ESPHome components for exposing a UART serial port over WebSocket and interacting with it via an `xterm.js` web terminal.

## Components

- **`serial_ws`**: Bridges an ESPHome `uart` bus to an `AsyncWebSocket` endpoint.
- **`web_terminal`**: Serves an `xterm.js` terminal page on the ESPHome web server that connects to the WebSocket endpoint.

## Usage

Add the repository as an external component in your ESPHome YAML:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/iioel/esphome-web-serial
      ref: main
    components: [serial_ws, web_terminal]

serial_ws:
  uart_id: opi_uart
  ws_path: /serial

web_terminal:
  ws_path: /serial
  web_path: /terminal
```

Then open `http://<device-ip>/terminal` in your browser.
