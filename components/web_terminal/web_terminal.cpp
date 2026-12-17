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
    #status {
      height: 28px;
      line-height: 28px;
      padding: 0 12px;
      font-size: 13px;
      color: #ccc;
      background: #252526;
      border-bottom: 1px solid #333;
    }
    #terminal {
      width: 100%;
      height: calc(100% - 28px);
    }
  </style>
</head>
<body>
  <div id="status">Connecting...</div>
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
      term.write(event.data);
    };

    term.onData((data) => {
      if (ws.readyState === WebSocket.OPEN) {
        ws.send(data);
      }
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
      auto *res = request->beginResponse(200, "text/css", XTERM_CSS_GZ, XTERM_CSS_GZ_len);
      res->addHeader("Content-Encoding", "gzip");
      res->addHeader("Cache-Control", "max-age=86400");
      request->send(res);
      return;
    }
    if (url == "/xterm.min.js") {
      auto *res = request->beginResponse(200, "application/javascript", XTERM_JS_GZ, XTERM_JS_GZ_len);
      res->addHeader("Content-Encoding", "gzip");
      res->addHeader("Cache-Control", "max-age=86400");
      request->send(res);
      return;
    }
    if (url == "/xterm-addon-fit.min.js") {
      auto *res = request->beginResponse(200, "application/javascript", XTERM_FIT_JS_GZ, XTERM_FIT_JS_GZ_len);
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
