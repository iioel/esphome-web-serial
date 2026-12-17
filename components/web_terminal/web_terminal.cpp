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
  <meta name="viewport" content="width=device-width, initial-scale=1.0, interactive-widget=resizes-content" />
  <title>ESPHome Serial Console</title>
  <link rel="stylesheet" href="/xterm.min.css" />
  <style>
    :root {
      --bg: #111113;
      --card: #1c1c1f;
      --border: #3a344c;
      --accent: #7c6af2;
      --text: #e4e4e7;
      --muted: #9ca3af;
    }
    * { box-sizing: border-box; }
    html, body {
      margin: 0;
      padding: 0;
      width: 100%;
      height: 100%;
      height: 100dvh;
      background: var(--bg);
      color: var(--text);
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
      overflow: hidden;
    }
    body {
      display: flex;
      flex-direction: column;
    }
    #topbar {
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      gap: 6px 8px;
      min-height: 40px;
      padding: 6px 12px;
      font-size: 13px;
      background: var(--card);
      border-bottom: 1px solid var(--border);
      flex: 0 0 auto;
    }
    #topbar label {
      display: flex;
      align-items: center;
      gap: 4px;
      color: var(--muted);
    }
    #topbar select, #topbar button {
      background: #27272a;
      color: var(--text);
      border: 1px solid var(--border);
      border-radius: 6px;
      padding: 3px 8px;
      font-size: 12px;
      touch-action: manipulation;
    }
    #topbar button {
      cursor: pointer;
    }
    #topbar button:hover {
      border-color: var(--accent);
    }
    #status {
      margin-right: auto;
      font-weight: 500;
      white-space: nowrap;
    }
    #uart-controls {
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      gap: 6px 8px;
    }
    #mobile-keys {
      display: none;
      flex-wrap: nowrap;
      overflow-x: auto;
      gap: 6px;
      padding: 6px 8px;
      background: var(--card);
      border-top: 1px solid var(--border);
      flex: 0 0 auto;
      -webkit-overflow-scrolling: touch;
    }
    #mobile-keys button {
      background: #27272a;
      color: var(--text);
      border: 1px solid var(--border);
      border-radius: 6px;
      padding: 6px 10px;
      font-size: 12px;
      font-family: ui-monospace, SFMono-Regular, Menlo, monospace;
      white-space: nowrap;
      flex: 0 0 auto;
      touch-action: manipulation;
    }
    #mobile-keys button:active {
      border-color: var(--accent);
      background: #333338;
    }
    #main {
      display: flex;
      flex: 1 1 auto;
      min-height: 0;
      width: 100%;
    }
    #terminal-col {
      display: flex;
      flex-direction: column;
      flex: 1 1 auto;
      min-width: 0;
      min-height: 0;
      height: 100%;
    }
    #terminal-wrap {
      flex: 1 1 auto;
      min-width: 0;
      min-height: 0;
      padding: 6px;
      background: #000;
    }
    #terminal {
      width: 100%;
      height: 100%;
    }
    #side {
      width: 36%;
      min-width: 280px;
      max-width: 520px;
      height: 100%;
      display: flex;
      flex-direction: column;
      gap: 10px;
      padding: 10px;
      background: var(--bg);
      border-left: 1px solid var(--border);
      overflow: hidden;
    }
    #side.hidden {
      display: none;
    }
    .card {
      display: flex;
      flex-direction: column;
      background: var(--card);
      border: 1px solid var(--border);
      border-radius: 10px;
      overflow: hidden;
    }
    .card-header {
      padding: 7px 12px;
      font-size: 12px;
      font-weight: 600;
      color: var(--text);
      background: rgba(124, 106, 242, 0.12);
      border-bottom: 1px solid var(--border);
    }
    #sensors-card, #diag-card {
      flex: 0 0 auto;
      max-height: 28%;
    }
    #sensors, #diag {
      overflow-y: auto;
      padding: 4px 12px;
      font-size: 12px;
    }
    .sensor-row {
      display: flex;
      flex-wrap: wrap;
      justify-content: space-between;
      align-items: center;
      gap: 6px 8px;
      padding: 5px 0;
      border-bottom: 1px solid rgba(255, 255, 255, 0.05);
    }
    .sensor-row:last-child { border-bottom: none; }
    .sensor-name { color: var(--muted); }
    .sensor-val { font-weight: 600; color: var(--text); }
    .ctrl-wrap { display: flex; align-items: center; gap: 4px; max-width: 100%; }
    .ctrl-wrap input[type="text"], .ctrl-wrap input[type="number"] {
      background: #27272a;
      color: var(--text);
      border: 1px solid var(--border);
      border-radius: 4px;
      padding: 2px 6px;
      font-size: 12px;
      width: 120px;
      min-width: 0;
    }
    .ctrl-wrap button {
      background: #27272a;
      color: var(--text);
      border: 1px solid var(--border);
      border-radius: 4px;
      padding: 2px 8px;
      font-size: 11px;
      cursor: pointer;
      touch-action: manipulation;
    }
    .ctrl-wrap button:hover { border-color: var(--accent); }
    #logs-card {
      flex: 1 1 auto;
      min-height: 0;
    }
    #logs {
      flex: 1 1 auto;
      overflow-y: auto;
      padding: 8px 10px;
      margin: 0;
      font-family: ui-monospace, SFMono-Regular, Menlo, monospace;
      font-size: 11px;
      line-height: 1.4;
      color: #cbd5e1;
      white-space: pre-wrap;
      word-break: break-word;
    }
    @media (pointer: coarse), (max-width: 768px) {
      #mobile-keys {
        display: flex;
      }
    }
    @media (max-width: 768px) {
      #topbar {
        padding: 6px 8px;
        gap: 6px;
      }
      #topbar select, #topbar button,
      .ctrl-wrap input[type="text"], .ctrl-wrap input[type="number"], .ctrl-wrap button {
        font-size: 16px;
        min-height: 32px;
      }
      #uart-controls {
        width: 100%;
        order: 3;
      }
      #uart-controls label {
        font-size: 12px;
      }
      #main {
        flex-direction: column;
      }
      #terminal-col {
        flex: 1 1 55%;
        height: auto;
      }
      #side {
        width: 100%;
        min-width: 0;
        max-width: none;
        height: 45%;
        border-left: none;
        border-top: 1px solid var(--border);
        overflow-y: auto;
        padding: 8px;
        gap: 8px;
      }
      #sensors-card, #diag-card {
        max-height: none;
      }
      #logs-card {
        flex: 1 0 150px;
        min-height: 150px;
      }
      @media (max-height: 500px) {
        #side {
          display: none;
        }
      }
      .ctrl-wrap {
        flex: 1 1 auto;
        justify-content: flex-end;
      }
      .ctrl-wrap input[type="text"], .ctrl-wrap input[type="number"] {
        flex: 1 1 110px;
        width: auto;
      }
    }
  </style>
</head>
<body>
  <div id="topbar">
    <span id="status">Connecting...</span>
    <div id="uart-controls">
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
    <button id="toggle-side">Panel</button>
  </div>
  <div id="main">
    <div id="terminal-col">
      <div id="terminal-wrap"><div id="terminal"></div></div>
      <div id="mobile-keys">
        <button data-seq="\x1b">Esc</button>
        <button data-seq="\t">Tab</button>
        <button data-seq="\x03">Ctrl+C</button>
        <button data-seq="\x04">Ctrl+D</button>
        <button data-seq="\x1b[A">&#8593;</button>
        <button data-seq="\x1b[B">&#8595;</button>
        <button data-seq="\x1b[D">&#8592;</button>
        <button data-seq="\x1b[C">&#8594;</button>
      </div>
    </div>
    <div id="side">
      <div id="sensors-card" class="card">
        <div class="card-header">Sensors &amp; Controls</div>
        <div id="sensors"></div>
      </div>
      <div id="diag-card" class="card">
        <div class="card-header">Diagnostic</div>
        <div id="diag"></div>
      </div>
      <div id="logs-card" class="card">
        <div class="card-header">Debug Log</div>
        <pre id="logs"></pre>
      </div>
    </div>
  </div>
  <script src="/xterm.min.js"></script>
  <script src="/xterm-addon-fit.min.js"></script>
  <script>
    const statusEl = document.getElementById('status');
    const isSmallScreen = () => window.innerWidth <= 768;
    const term = new Terminal({
      cursorBlink: true,
      convertEol: true,
      fontSize: isSmallScreen() ? 12 : 14,
      scrollback: 1000
    });
    const fitAddon = new FitAddon.FitAddon();
    term.loadAddon(fitAddon);
    term.open(document.getElementById('terminal'));

    const refit = () => {
      const targetSize = isSmallScreen() ? 12 : 14;
      if (term.options.fontSize !== targetSize) {
        term.options.fontSize = targetSize;
      }
      fitAddon.fit();
    };
    refit();
    window.addEventListener('resize', refit);
    if (window.ResizeObserver) {
      new ResizeObserver(refit).observe(document.getElementById('terminal-wrap'));
    }
    if (window.visualViewport) {
      window.visualViewport.addEventListener('resize', () => {
        document.body.style.height = window.visualViewport.height + 'px';
        setTimeout(refit, 50);
      });
    }

    document.getElementById('toggle-side').addEventListener('click', () => {
      document.getElementById('side').classList.toggle('hidden');
      setTimeout(refit, 50);
    });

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

    const sendRaw = (data) => {
      if (ws.readyState === WebSocket.OPEN) {
        ws.send(data);
      }
    };
    term.onData(sendRaw);

    const keyMap = {
      '\\x1b': '\x1b',
      '\\t': '\t',
      '\\x03': '\x03',
      '\\x04': '\x04',
      '\\x1b[A': '\x1b[A',
      '\\x1b[B': '\x1b[B',
      '\\x1b[D': '\x1b[D',
      '\\x1b[C': '\x1b[C'
    };
    document.querySelectorAll('#mobile-keys button').forEach((btn) => {
      const handler = (ev) => {
        ev.preventDefault();
        const seq = keyMap[btn.dataset.seq] || btn.dataset.seq;
        sendRaw(seq);
        term.focus();
      };
      btn.addEventListener('pointerdown', handler);
    });

    const configUrl = '__WS_PATH__/config';
    fetch(configUrl, { credentials: 'include' }).then(r => r.json()).then(cfg => {
      if (cfg.baud_rate) document.getElementById('baud').value = cfg.baud_rate;
      if (cfg.data_bits) document.getElementById('databits').value = cfg.data_bits;
      if (cfg.parity) document.getElementById('parity').value = cfg.parity;
      if (cfg.stop_bits) document.getElementById('stopbits').value = cfg.stop_bits;
    }).catch(() => {});

    const applyBtn = document.getElementById('apply');
    applyBtn.addEventListener('click', () => {
      const params = new URLSearchParams({
        baud_rate: document.getElementById('baud').value,
        data_bits: document.getElementById('databits').value,
        parity: document.getElementById('parity').value,
        stop_bits: document.getElementById('stopbits').value,
      });
      fetch(`${configUrl}?${params.toString()}`, { method: 'POST', credentials: 'include' })
        .then(r => r.json())
        .then(() => {
          applyBtn.textContent = 'Saved';
          setTimeout(() => { applyBtn.textContent = 'Apply'; }, 1200);
          term.focus();
        })
        .catch(() => {});
    });

    const sensorsEl = document.getElementById('sensors');
    const diagEl = document.getElementById('diag');
    const logsEl = document.getElementById('logs');
    const sensorRows = new Map();
    const ansiColors = {
      '30': '#6b7280', '31': '#ef4444', '32': '#22c55e', '33': '#eab308',
      '34': '#3b82f6', '35': '#c084fc', '36': '#06b6d4', '37': '#e4e4e7',
      '90': '#71717a', '91': '#f87171', '92': '#4ade80', '93': '#facc15',
      '94': '#60a5fa', '95': '#d8b4fe', '96': '#22d3ee', '97': '#ffffff'
    };
    const escHtml = (s) => s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
    const ansiToHtml = (s) => {
      let out = '', open = false;
      const parts = s.split(/(\x1b\[[0-9;]*m)/g);
      for (const p of parts) {
        const m = /^\x1b\[([0-9;]*)m$/.exec(p);
        if (m) {
          if (open) { out += '</span>'; open = false; }
          const codes = m[1].split(';');
          const c = codes.find(x => ansiColors[x]);
          if (c) { out += `<span style="color:${ansiColors[c]}">`; open = true; }
        } else {
          out += escHtml(p);
        }
      }
      if (open) out += '</span>';
      return out;
    };
    const es = new EventSource('/events', { withCredentials: true });
    es.addEventListener('state', (e) => {
      try {
        const d = JSON.parse(e.data);
        if (!d.id) return;
        const m = /^([a-z_]+)[-\/](.+)$/.exec(d.id);
        const domain = m ? m[1] : '';
        const objId = m ? m[2] : d.id;
        let row = sensorRows.get(d.id);
        if (!row) {
          row = document.createElement('div');
          row.className = 'sensor-row';
          const nameSpan = document.createElement('span');
          nameSpan.className = 'sensor-name';
          row.appendChild(nameSpan);
          if (domain === 'text') {
            const wrap = document.createElement('span');
            wrap.className = 'ctrl-wrap';
            const inp = document.createElement('input');
            inp.type = 'text';
            const btn = document.createElement('button');
            btn.textContent = 'Send';
            const send = () => fetch(`/text/${objId}/set?value=${encodeURIComponent(inp.value)}`, { method: 'POST', credentials: 'include' });
            btn.onclick = send;
            inp.onkeydown = (ev) => { if (ev.key === 'Enter') send(); };
            wrap.append(inp, btn);
            row.appendChild(wrap);
          } else if (domain === 'button') {
            const wrap = document.createElement('span');
            wrap.className = 'ctrl-wrap';
            const btn = document.createElement('button');
            btn.textContent = 'Press';
            btn.onclick = () => fetch(`/button/${objId}/press`, { method: 'POST', credentials: 'include' });
            wrap.appendChild(btn);
            row.appendChild(wrap);
          } else if (domain === 'switch') {
            const wrap = document.createElement('span');
            wrap.className = 'ctrl-wrap';
            const cb = document.createElement('input');
            cb.type = 'checkbox';
            cb.onchange = () => fetch(`/switch/${objId}/${cb.checked ? 'turn_on' : 'turn_off'}`, { method: 'POST', credentials: 'include' });
            wrap.appendChild(cb);
            row.appendChild(wrap);
          } else if (domain === 'number') {
            const wrap = document.createElement('span');
            wrap.className = 'ctrl-wrap';
            const inp = document.createElement('input');
            inp.type = 'number';
            const btn = document.createElement('button');
            btn.textContent = 'Set';
            btn.onclick = () => fetch(`/number/${objId}/set?value=${encodeURIComponent(inp.value)}`, { method: 'POST', credentials: 'include' });
            wrap.append(inp, btn);
            row.appendChild(wrap);
          } else {
            const valSpan = document.createElement('span');
            valSpan.className = 'sensor-val';
            row.appendChild(valSpan);
          }
          const isDiag = d.entity_category === 2 || /heap/i.test(d.name || d.id);
          (isDiag ? diagEl : sensorsEl).appendChild(row);
          sensorRows.set(d.id, row);
        }
        row.querySelector('.sensor-name').textContent = d.name || d.id;
        const valEl = row.querySelector('.sensor-val');
        if (valEl) valEl.textContent = d.state ?? d.value ?? '';
        const inpEl = row.querySelector('input[type="text"], input[type="number"]');
        if (inpEl && document.activeElement !== inpEl && d.value !== undefined) inpEl.value = d.value;
        const cbEl = row.querySelector('input[type="checkbox"]');
        if (cbEl) cbEl.checked = !!d.value;
      } catch (_) {}
    });
    es.addEventListener('log', (e) => {
      const div = document.createElement('div');
      div.innerHTML = ansiToHtml(e.data);
      logsEl.appendChild(div);
      while (logsEl.childElementCount > 200) {
        logsEl.removeChild(logsEl.firstChild);
      }
      logsEl.scrollTop = logsEl.scrollHeight;
    });
  </script>
</body>
</html>
)rawliteral";

class TerminalWebHandler : public AsyncWebHandler {
 public:
  TerminalWebHandler(const std::string &web_path, const std::string &ws_path,
                     const std::string &wireguard_ip)
      : web_path_(web_path), ws_path_(ws_path), wireguard_ip_(wireguard_ip) {}

  bool canHandle(AsyncWebServerRequest *request) const override {
    if (request->method() != HTTP_GET) {
      return false;
    }
    if (!this->wireguard_ip_.empty() &&
        request->client()->localIP().toString() != this->wireguard_ip_.c_str()) {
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
  std::string wireguard_ip_;
};

void WebTerminalComponent::setup() {
  if (web_server_base::global_web_server_base == nullptr) {
    ESP_LOGE(TAG, "web_server_base is not initialized");
    this->mark_failed();
    return;
  }

  web_server_base::global_web_server_base->add_handler(
      new TerminalWebHandler(this->web_path_, this->ws_path_, this->wireguard_ip_));
}

void WebTerminalComponent::dump_config() {
  ESP_LOGCONFIG(TAG, "Web Terminal:");
  ESP_LOGCONFIG(TAG, "  Terminal web path: %s", this->web_path_.c_str());
  ESP_LOGCONFIG(TAG, "  WebSocket path: %s", this->ws_path_.c_str());
}

}  // namespace web_terminal
}  // namespace esphome
