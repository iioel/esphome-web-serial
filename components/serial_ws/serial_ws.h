#pragma once

#include <ESPAsyncWebServer.h>
#include <string>

#include "esphome/components/uart/uart.h"
#include "esphome/components/web_server_base/web_server_base.h"
#include "esphome/core/component.h"

namespace esphome {
namespace serial_ws {

class SerialWSComponent : public Component, public uart::UARTDevice {
 public:
  void set_ws_path(const std::string &ws_path) { this->ws_path_ = ws_path; }
  void set_history_persist(bool history_persist) { this->history_persist_ = history_persist; }
  void set_history_size(size_t history_size) { this->history_size_ = history_size; }
  void set_wireguard_ip(const std::string &wireguard_ip) { this->wireguard_ip_ = wireguard_ip; }

  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::AFTER_WIFI; }

 protected:
  void on_ws_event_(AsyncWebSocket *server, AsyncWebSocketClient *client,
                    AwsEventType type, void *arg, uint8_t *data, size_t len);
  void append_history_(const char *data, size_t len);
  void flush_history_();

  std::string ws_path_{"/serial"};
  std::string wireguard_ip_;
  bool history_persist_{false};
  size_t history_size_{2048};
  std::string history_;
  bool dirty_{false};
  bool fs_ready_{false};
  uint32_t last_flush_{0};
  uint32_t replay_client_id_{0};
  uint32_t replay_at_{0};
  AsyncWebSocket *ws_{nullptr};
};

}  // namespace serial_ws
}  // namespace esphome
