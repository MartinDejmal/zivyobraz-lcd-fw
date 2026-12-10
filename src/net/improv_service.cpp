#include "improv_service.h"

#include <ImprovWiFiLibrary.h>

#include "board.h"
#include "diagnostics/log.h"

namespace zivyobraz::net {

namespace {

ImprovWiFi gImprov(&Serial);
config::ConfigManager* gConfig = nullptr;
bool gInitialized = false;

constexpr ImprovTypes::ChipFamily chipFamily() {
#if CONFIG_IDF_TARGET_ESP32S3
  return ImprovTypes::ChipFamily::CF_ESP32_S3;
#elif CONFIG_IDF_TARGET_ESP32S2
  return ImprovTypes::ChipFamily::CF_ESP32_S2;
#elif CONFIG_IDF_TARGET_ESP32C3
  return ImprovTypes::ChipFamily::CF_ESP32_C3;
#else
  return ImprovTypes::ChipFamily::CF_ESP32;
#endif
}

// Called by the library after it connected with the received credentials
// (it has already answered the flasher by then).
void onImprovConnected(const char* ssid, const char* password) {
  ZO_LOGI("Improv: connected to '%s', saving and restarting", ssid);
  if (gConfig != nullptr) {
    gConfig->setWifi(String(ssid), String(password));
  }
  delay(500);
  ESP.restart();
}

void onImprovError(ImprovTypes::Error err) {
  ZO_LOGW("Improv error %d", static_cast<int>(err));
}

}  // namespace

void ImprovService::begin(config::ConfigManager* config, WifiManager* wifi) {
  wifi_ = wifi;
  gConfig = config;
  if (gInitialized) {
    return;
  }
  gImprov.setDeviceInfo(chipFamily(), "ZivyObraz-LCD", ZO_FW_VERSION, ZO_BOARD_NAME,
                        "http://{LOCAL_IPV4}/");
  gImprov.onImprovConnected(onImprovConnected);
  gImprov.onImprovError(onImprovError);
  gInitialized = true;
}

void ImprovService::tick() {
  // Only while the device waits for configuration, like zivyobraz-fw. In normal
  // operation the serial port is left to the log.
  if (gInitialized && wifi_ != nullptr && wifi_->isPortalActive()) {
    gImprov.handleSerial();
  }
}

}  // namespace zivyobraz::net
