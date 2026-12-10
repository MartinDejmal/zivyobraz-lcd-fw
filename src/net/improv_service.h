#pragma once

#include "config/config_manager.h"
#include "net/wifi_manager.h"

namespace zivyobraz::net {

// Improv Wi-Fi over the serial port (https://www.improv-wifi.com/), as in
// zivyobraz-fw 3.2: ESP Web Tools and similar flashers can send the Wi-Fi
// credentials right after flashing. Active while the config AP runs.
// On success the credentials are stored and the device restarts.
class ImprovService {
 public:
  void begin(config::ConfigManager* config, WifiManager* wifi);
  void tick();

 private:
  WifiManager* wifi_{nullptr};
};

}  // namespace zivyobraz::net
