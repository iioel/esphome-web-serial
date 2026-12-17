#include "serial_ws.h"

#include <LittleFS.h>
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome {
namespace serial_ws {

static const char *const TAG = "serial_ws";
static const char *const HISTORY_FILE = "/serial.log";
static const uint32_t FLUSH_INTERVAL_MS = 30000;

void SerialWSComponent::setup() {
  if (web_server_base::global_web_server_base == nullptr) {
    ESP_LOGE(TAG, "web_server_base is not initialized");
    this->mark_failed();
    return;
  }

  this->fs_ready_ = LittleFS.begin();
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
      this->ws_->textAll(reinterpret_cast<const char *>(buf), count);
    }
  }

  uint32_t now = millis();
  if (this->dirty_ && (now - this->last_flush_ >= FLUSH_INTERVAL_MS)) {
    this->last_flush_ = now;
    this->flush_history_();
  }
}

void SerialWSComponent::on_ws_event_(AsyncWebSocket *server, AsyncWebSocketClient *client,
                                     AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    ESP_LOGD(TAG, "WebSocket client #%u connected", client->id());
    if (!this->history_.empty()) {
      client->text(this->history_.c_str(), this->history_.size());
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
  ESP_LOGCONFIG(TAG, "  History size: %u bytes", static_cast<unsigned>(this->history_size_));
}

}  // namespace serial_ws
}  // namespace esphome
