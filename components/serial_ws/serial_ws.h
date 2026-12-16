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

  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::AFTER_WIFI; }

 protected:
  void on_ws_event_(AsyncWebSocket *server, AsyncWebSocketClient *client,
                    AwsEventType type, void *arg, uint8_t *data, size_t len);

  std::string ws_path_{"/serial"};
  AsyncWebSocket *ws_{nullptr};
};

}  // namespace serial_ws
}  // namespace esphome
