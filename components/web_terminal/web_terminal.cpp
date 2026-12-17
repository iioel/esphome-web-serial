#include "web_terminal.h"

#include "esphome/core/log.h"
#include "index_html.h"
#include "xterm_assets.h"

namespace esphome {
namespace web_terminal {

static const char *const TAG = "web_terminal";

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
    return url == this->web_path_.c_str() || url == "/terminal-cfg.js" ||
           url == "/xterm.min.css" || url == "/xterm.min.js" ||
           url == "/xterm-addon-fit.min.js";
  }

  void handleRequest(AsyncWebServerRequest *request) override {
    const String &url = request->url();
    if (url == "/terminal-cfg.js") {
      std::string cfg = "window.WS_PATH=\"" + this->ws_path_ + "\";";
      request->send(200, "application/javascript", cfg.c_str());
      return;
    }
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
    auto *res = request->beginResponse_P(200, "text/html", INDEX_HTML_GZ, INDEX_HTML_GZ_len);
    res->addHeader("Content-Encoding", "gzip");
    request->send(res);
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
