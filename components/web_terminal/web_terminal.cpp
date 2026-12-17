#include "web_terminal.h"

#include "esphome/core/log.h"
#include "xterm_assets.h"

namespace esphome {
namespace web_terminal {

static const char *const TAG = "web_terminal";

static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>ESPHome Serial Console</title>
  <link rel="stylesheet" href="/xterm.min.css" />
  <style>
    html, body {
      margin: 0;
      padding: 0;
      width: 100%;
      height: 100%;
      background: #1e1e1e;
      overflow: hidden;
      font-family: sans-serif;
    }
    #topbar {
      display: flex;
      align-items: center;
      gap: 10px;
      height: 34px;
      padding: 0 12px;
      font-size: 13px;
      color: #ccc;
      background: #252526;
      border-bottom: 1px solid #333;
      box-sizing: border-box;
    }
    #topbar select, #topbar button {
      background: #3c3c3c;
      color: #eee;
      border: 1px solid #555;
      border-radius: 3px;
      padding: 2px 6px;
      font-size: 12px;
    }
    #topbar button {
      cursor: pointer;
    }
    #topbar button:hover {
      background: #4c4c4c;
    }
    #status {
      margin-right: auto;
    }
    #terminal {
      width: 100%;
      height: calc(100% - 34px);
    }
  </style>
</head>
<body>
  <div id="topbar">
    <span id="status">Connecting...</span>
    <label>Baud:
      <select id="baud">
        <option value="9600">9600</option>
        <option value="19200">19200</option>
        <option value="38400">38400</option>
        <option value="57600">57600</option>
        <option value="115200" selected>115200</option>
        <option value="230400">230400</option>
        <option value="460800">460800</option>
        <option value="921600">921600</option>
        <option value="1500000">1500000</option>
      </select>
    </label>
    <label>Data:
      <select id="databits">
        <option value="5">5</option>
        <option value="6">6</option>
        <option value="7">7</option>
        <option value="8" selected>8</option>
      </select>
    </label>
    <label>Parity:
      <select id="parity">
        <option value="NONE" selected>NONE</option>
        <option value="EVEN">EVEN</option>
        <option value="ODD">ODD</option>
      </select>
    </label>
    <label>Stop:
      <select id="stopbits">
        <option value="1" selected>1</option>
        <option value="2">2</option>
      </select>
    </label>
    <button id="apply">Apply</button>
  </div>
  <div id="terminal"></div>
  <script src="/xterm.min.js"></script>
  <script src="/xterm-addon-fit.min.js"></script>
  <script>
    const statusEl = document.getElementById('status');
    const term = new Terminal({ cursorBlink: true, convertEol: true });
    const fitAddon = new FitAddon.FitAddon();
    term.loadAddon(fitAddon);
    term.open(document.getElementById('terminal'));
    fitAddon.fit();
    window.addEventListener('resize', () => fitAddon.fit());

    const proto = location.protocol === 'https:' ? 'wss:' : 'ws:';
    const ws = new WebSocket(`${proto}//${location.host}__WS_PATH__`);
    ws.binaryType = 'arraybuffer';

    ws.onopen = () => {
      statusEl.textContent = 'Connected';
      statusEl.style.color = '#6a9955';
    };
    ws.onclose = () => {
      statusEl.textContent = 'Disconnected';
      statusEl.style.color = '#f44747';
    };
    ws.onerror = () => {
      statusEl.textContent = 'WebSocket Error';
      statusEl.style.color = '#f44747';
    };
    ws.onmessage = (event) => {
      if (event.data instanceof ArrayBuffer) {
        term.write(new Uint8Array(event.data));
      } else {
        term.write(event.data);
      }
    };

    term.onData((data) => {
      if (ws.readyState === WebSocket.OPEN) {
        ws.send(data);
      }
    });

    const configUrl = '__WS_PATH__/config';
    fetch(configUrl).then(r => r.json()).then(cfg => {
      if (cfg.baud_rate) document.getElementById('baud').value = cfg.baud_rate;
      if (cfg.data_bits) document.getElementById('databits').value = cfg.data_bits;
      if (cfg.parity) document.getElementById('parity').value = cfg.parity;
      if (cfg.stop_bits) document.getElementById('stopbits').value = cfg.stop_bits;
    }).catch(() => {});

    document.getElementById('apply').addEventListener('click', () => {
      const params = new URLSearchParams({
        baud_rate: document.getElementById('baud').value,
        data_bits: document.getElementById('databits').value,
        parity: document.getElementById('parity').value,
        stop_bits: document.getElementById('stopbits').value,
      });
      fetch(`${configUrl}?${params.toString()}`, { method: 'POST' })
        .then(r => r.json())
        .then(() => term.focus())
        .catch(() => {});
    });
  </script>
</body>
</html>
)rawliteral";

class TerminalWebHandler : public AsyncWebHandler {
 public:
  TerminalWebHandler(const std::string &web_path, const std::string &ws_path)
      : web_path_(web_path), ws_path_(ws_path) {}

  bool canHandle(AsyncWebServerRequest *request) const override {
    if (request->method() != HTTP_GET) {
      return false;
    }
    const String &url = request->url();
    return url == this->web_path_.c_str() || url == "/xterm.min.css" ||
           url == "/xterm.min.js" || url == "/xterm-addon-fit.min.js";
  }

  void handleRequest(AsyncWebServerRequest *request) override {
    const String &url = request->url();
    if (url == "/xterm.min.css") {
      auto *res = request->beginResponse_P(200, "text/css", XTERM_CSS_GZ, XTERM_CSS_GZ_len);
      res->addHeader("Content-Encoding", "gzip");
      res->addHeader("Cache-Control", "max-age=86400");
      request->send(res);
      return;
    }
    if (url == "/xterm.min.js") {
      auto *res = request->beginResponse_P(200, "application/javascript", XTERM_JS_GZ, XTERM_JS_GZ_len);
      res->addHeader("Content-Encoding", "gzip");
      res->addHeader("Cache-Control", "max-age=86400");
      request->send(res);
      return;
    }
    if (url == "/xterm-addon-fit.min.js") {
      auto *res = request->beginResponse_P(200, "application/javascript", XTERM_FIT_JS_GZ, XTERM_FIT_JS_GZ_len);
      res->addHeader("Content-Encoding", "gzip");
      res->addHeader("Cache-Control", "max-age=86400");
      request->send(res);
      return;
    }
    String html(FPSTR(INDEX_HTML));
    html.replace("__WS_PATH__", this->ws_path_.c_str());
    request->send(200, "text/html", html);
  }

 protected:
  std::string web_path_;
  std::string ws_path_;
};

void WebTerminalComponent::setup() {
  if (web_server_base::global_web_server_base == nullptr) {
    ESP_LOGE(TAG, "web_server_base is not initialized");
    this->mark_failed();
    return;
  }

  web_server_base::global_web_server_base->add_handler(
      new TerminalWebHandler(this->web_path_, this->ws_path_));
}

void WebTerminalComponent::dump_config() {
  ESP_LOGCONFIG(TAG, "Web Terminal:");
  ESP_LOGCONFIG(TAG, "  Terminal web path: %s", this->web_path_.c_str());
  ESP_LOGCONFIG(TAG, "  WebSocket path: %s", this->ws_path_.c_str());
}

}  // namespace web_terminal
}  // namespace esphome
