#include "serial_ws.h"

#include "esphome/core/log.h"

namespace esphome {
namespace serial_ws {

static const char *const TAG = "serial_ws";

void SerialWSComponent::setup() {
  if (web_server_base::global_web_server_base == nullptr) {
    ESP_LOGE(TAG, "web_server_base is not initialized");
    this->mark_failed();
    return;
  }

  this->ws_ = new AsyncWebSocket(this->ws_path_.c_str());
  this->ws_->onEvent([this](AsyncWebSocket *server, AsyncWebSocketClient *client,
                            AwsEventType type, void *arg, uint8_t *data, size_t len) {
    this->on_ws_event_(server, client, type, arg, data, len);
  });

  web_server_base::global_web_server_base->add_handler(this->ws_);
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

  if (count > 0 && this->ws_->count() > 0) {
    this->ws_->textAll(reinterpret_cast<const char *>(buf), count);
  }
}

void SerialWSComponent::on_ws_event_(AsyncWebSocket *server, AsyncWebSocketClient *client,
                                     AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    ESP_LOGD(TAG, "WebSocket client #%u connected", client->id());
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
}

}  // namespace serial_ws
}  // namespace esphome
