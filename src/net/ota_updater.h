#pragma once

#include <Arduino.h>

namespace zivyobraz::net {

// Firmware update requested by the server via the X-OTA-Update response header,
// as in zivyobraz-fw 3.2 (HTTPUpdate, reboot on success).
//
// LCD-specific safety:
//  - the request carries x-ESP32-version: "<board>/<fw>" so the server can check
//    that it hands out the BIN of this board (same chip != same board),
//  - a URL that failed is not retried for kRetryBackoffMs, otherwise a broken
//    update would download ~1 MB on every sync (every 1-2 minutes).
class OtaUpdater {
 public:
  // Returns only on failure / skip (success reboots). `status` gets a short text.
  bool update(const String& url, String& status);

 private:
  String lastFailedUrl_;
  uint32_t lastFailedMs_{0};
};

}  // namespace zivyobraz::net
