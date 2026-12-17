#pragma once

#include <ESPAsyncWebServer.h>
#include <string>

#include "esphome/components/web_server_base/web_server_base.h"
#include "esphome/core/component.h"

namespace esphome {
namespace web_terminal {

class WebTerminalComponent : public Component {
 public:
  void set_ws_path(const std::string &ws_path) { this->ws_path_ = ws_path; }
  void set_web_path(const std::string &web_path) { this->web_path_ = web_path; }
  void set_wireguard_ip(const std::string &wireguard_ip) { this->wireguard_ip_ = wireguard_ip; }

  void setup() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::AFTER_WIFI; }

 protected:
  std::string ws_path_{"/serial"};
  std::string web_path_{"/terminal"};
  std::string wireguard_ip_;
};

}  // namespace web_terminal
}  // namespace esphome
