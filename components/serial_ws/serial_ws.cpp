#include "serial_ws.h"

#include <LittleFS.h>
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome {
namespace serial_ws {

static const char *const TAG = "serial_ws";
static const char *const HISTORY_FILE = "/serial.log";
static const char *const CONFIG_FILE = "/uart_cfg.txt";
static const uint32_t FLUSH_INTERVAL_MS = 30000;

static const char *parity_str(uart::UARTParityOptions p) {
  switch (p) {
    case uart::UART_CONFIG_PARITY_EVEN:
      return "EVEN";
    case uart::UART_CONFIG_PARITY_ODD:
      return "ODD";
    default:
      return "NONE";
  }
}

class SerialConfigHandler : public AsyncWebHandler {
 public:
  SerialConfigHandler(uart::UARTComponent *uart, const std::string &path,
                      const std::string &wireguard_ip)
      : uart_(uart), path_(path), wireguard_ip_(wireguard_ip) {}

  bool canHandle(AsyncWebServerRequest *request) const override {
    if (!this->wireguard_ip_.empty() &&
        request->client()->localIP().toString() != this->wireguard_ip_.c_str()) {
      return false;
    }
    return (request->method() == HTTP_GET || request->method() == HTTP_POST) &&
           request->url() == this->path_.c_str();
  }

  void handleRequest(AsyncWebServerRequest *request) override {
    if (this->uart_ == nullptr) {
      request->send(500, "application/json", "{\"error\":\"uart not ready\"}");
      return;
    }
    if (request->method() == HTTP_POST) {
      if (request->hasParam("baud_rate")) {
        this->uart_->set_baud_rate(request->getParam("baud_rate")->value().toInt());
      }
      if (request->hasParam("data_bits")) {
        this->uart_->set_data_bits(request->getParam("data_bits")->value().toInt());
      }
      if (request->hasParam("parity")) {
        String p = request->getParam("parity")->value();
        if (p == "EVEN") {
          this->uart_->set_parity(uart::UART_CONFIG_PARITY_EVEN);
        } else if (p == "ODD") {
          this->uart_->set_parity(uart::UART_CONFIG_PARITY_ODD);
        } else {
          this->uart_->set_parity(uart::UART_CONFIG_PARITY_NONE);
        }
      }
      if (request->hasParam("stop_bits")) {
        this->uart_->set_stop_bits(request->getParam("stop_bits")->value().toInt());
      }
      this->uart_->load_settings();
      if (LittleFS.begin()) {
        File f = LittleFS.open(CONFIG_FILE, "w");
        if (f) {
          f.printf("%u,%u,%s,%u\n", this->uart_->get_baud_rate(),
                   this->uart_->get_data_bits(),
                   parity_str(this->uart_->get_parity()),
                   this->uart_->get_stop_bits());
          f.close();
        }
      }
    }
    char buf[128];
    snprintf(buf, sizeof(buf),
             "{\"baud_rate\":%u,\"data_bits\":%u,\"parity\":\"%s\",\"stop_bits\":%u}",
             this->uart_->get_baud_rate(), this->uart_->get_data_bits(),
             parity_str(this->uart_->get_parity()), this->uart_->get_stop_bits());
    request->send(200, "application/json", buf);
  }

 protected:
  uart::UARTComponent *uart_;
  std::string path_;
  std::string wireguard_ip_;
};

void SerialWSComponent::setup() {
  if (web_server_base::global_web_server_base == nullptr) {
    ESP_LOGE(TAG, "web_server_base is not initialized");
    this->mark_failed();
    return;
  }

  if (this->history_persist_) {
    this->fs_ready_ = LittleFS.begin();
  }
  if (this->fs_ready_ && LittleFS.exists(CONFIG_FILE) && this->parent_ != nullptr) {
    File f = LittleFS.open(CONFIG_FILE, "r");
    if (f) {
      String line = f.readStringUntil('\n');
      f.close();
      unsigned int baud = 0, dbits = 0, sbits = 0;
      char par[8] = {0};
      if (sscanf(line.c_str(), "%u,%u,%7[^,],%u", &baud, &dbits, par, &sbits) == 4 && baud > 0) {
        this->parent_->set_baud_rate(baud);
        this->parent_->set_data_bits(dbits);
        if (strcmp(par, "EVEN") == 0) {
          this->parent_->set_parity(uart::UART_CONFIG_PARITY_EVEN);
        } else if (strcmp(par, "ODD") == 0) {
          this->parent_->set_parity(uart::UART_CONFIG_PARITY_ODD);
        } else {
          this->parent_->set_parity(uart::UART_CONFIG_PARITY_NONE);
        }
        this->parent_->set_stop_bits(sbits);
        this->parent_->load_settings();
      }
    }
  }
  if (this->fs_ready_ && LittleFS.exists(HISTORY_FILE)) {
    File f = LittleFS.open(HISTORY_FILE, "r");
    if (f) {
      size_t sz = f.size();
      if (sz > this->history_size_) {
        f.seek(sz - this->history_size_);
        sz = this->history_size_;
      }
      this->history_.resize(sz);
      size_t read_len = f.readBytes(&this->history_[0], sz);
      this->history_.resize(read_len);
      f.close();
    }
  }

  this->ws_ = new AsyncWebSocket(this->ws_path_.c_str());
  this->ws_->onEvent([this](AsyncWebSocket *server, AsyncWebSocketClient *client,
                            AwsEventType type, void *arg, uint8_t *data, size_t len) {
    this->on_ws_event_(server, client, type, arg, data, len);
  });

  web_server_base::global_web_server_base->add_handler(this->ws_);
  web_server_base::global_web_server_base->add_handler(
      new SerialConfigHandler(this->parent_, this->ws_path_ + "/config", this->wireguard_ip_));
}

void SerialWSComponent::append_history_(const char *data, size_t len) {
  if (this->history_size_ == 0 || len == 0) {
    return;
  }
  this->history_.append(data, len);
  if (this->history_.size() > this->history_size_) {
    this->history_.erase(0, this->history_.size() - this->history_size_);
  }
  this->dirty_ = true;
}

void SerialWSComponent::flush_history_() {
  if (!this->fs_ready_ || !this->dirty_) {
    return;
  }
  File f = LittleFS.open(HISTORY_FILE, "w");
  if (f) {
    f.write(reinterpret_cast<const uint8_t *>(this->history_.data()), this->history_.size());
    f.close();
    this->dirty_ = false;
  }
}

void SerialWSComponent::loop() {
  if (this->ws_ == nullptr) {
    return;
  }

  this->ws_->cleanupClients();

  uint8_t buf[256];
  size_t count = 0;
  while (this->available() && count < sizeof(buf)) {
    uint8_t c;
    if (this->read_byte(&c)) {
      buf[count++] = c;
    } else {
      break;
    }
  }

  if (count > 0) {
    this->append_history_(reinterpret_cast<const char *>(buf), count);
    if (this->ws_->count() > 0) {
      this->ws_->binaryAll(reinterpret_cast<const char *>(buf), count);
    }
  }

  if (this->replay_client_id_ != 0 && (int32_t) (millis() - this->replay_at_) >= 0) {
    AsyncWebSocketClient *c = this->ws_->client(this->replay_client_id_);
    this->replay_client_id_ = 0;
    if (c != nullptr && c->canSend() && !this->history_.empty()) {
      const size_t max_chunk = 512;
      for (size_t off = 0; off < this->history_.size() && c->canSend(); off += max_chunk) {
        size_t n = std::min(max_chunk, this->history_.size() - off);
        c->binary(this->history_.c_str() + off, n);
      }
    }
  }

  uint32_t now = millis();
  if (this->history_persist_ && this->dirty_ && (now - this->last_flush_ >= FLUSH_INTERVAL_MS)) {
    this->last_flush_ = now;
    this->flush_history_();
  }
}

void SerialWSComponent::on_ws_event_(AsyncWebSocket *server, AsyncWebSocketClient *client,
                                     AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    if (!this->wireguard_ip_.empty() &&
        client->client()->localIP().toString() != this->wireguard_ip_.c_str()) {
      ESP_LOGW(TAG, "Rejected non-WireGuard WebSocket client #%u", client->id());
      client->close(4003, "WireGuard only");
      return;
    }
    ESP_LOGD(TAG, "WebSocket client #%u connected", client->id());
    if (!this->history_.empty()) {
      this->replay_client_id_ = client->id();
      this->replay_at_ = millis() + 150;
    }
  } else if (type == WS_EVT_DISCONNECT) {
    ESP_LOGD(TAG, "WebSocket client #%u disconnected", client->id());
  } else if (type == WS_EVT_DATA) {
    AwsFrameInfo *info = reinterpret_cast<AwsFrameInfo *>(arg);
    if (info->final && info->index == 0 && info->len == len && len > 0) {
      this->write_array(data, len);
    }
  }
}

void SerialWSComponent::dump_config() {
  ESP_LOGCONFIG(TAG, "Serial WebSocket:");
  ESP_LOGCONFIG(TAG, "  WebSocket path: %s", this->ws_path_.c_str());
  ESP_LOGCONFIG(TAG, "  History persist: %s", YESNO(this->history_persist_));
  ESP_LOGCONFIG(TAG, "  History size: %u bytes", static_cast<unsigned>(this->history_size_));
}

}  // namespace serial_ws
}  // namespace esphome
