#include "ota_updater.h"

#include <HTTPUpdate.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>

#include "board.h"
#include "diagnostics/log.h"

#ifndef ZO_FEATURE_OTA
#define ZO_FEATURE_OTA 0
#endif

namespace zivyobraz::net {

namespace {
constexpr uint32_t kRetryBackoffMs = 60UL * 60UL * 1000UL;  // 1 hour
}

bool OtaUpdater::update(const String& url, String& status) {
#if !ZO_FEATURE_OTA
  (void)url;
  status = "OTA disabled";
  ZO_LOGW("OTA requested but ZO_FEATURE_OTA=0, ignoring");
  return false;
#else
  if (url.isEmpty()) {
    status = "OTA: empty URL";
    return false;
  }
  if (url == lastFailedUrl_ && millis() - lastFailedMs_ < kRetryBackoffMs) {
    status = "OTA: retry later";
    ZO_LOGW("OTA: %s failed recently, next attempt in %lu min", url.c_str(),
            static_cast<unsigned long>((kRetryBackoffMs - (millis() - lastFailedMs_)) / 60000UL));
    return false;
  }

  const String currentVersion = String(ZO_BOARD_NAME) + "/" + ZO_FW_VERSION;
  ZO_LOGI("OTA: starting update from %s (current %s)", url.c_str(), currentVersion.c_str());

  httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  httpUpdate.rebootOnUpdate(true);

  t_httpUpdate_return result;
  if (url.startsWith("https://")) {
    WiFiClientSecure client;
    client.setInsecure();  // same as the protocol connection and zivyobraz-fw
    client.setTimeout(15);
    result = httpUpdate.update(client, url, currentVersion);
  } else {
    WiFiClient client;
    result = httpUpdate.update(client, url, currentVersion);
  }

  switch (result) {
    case HTTP_UPDATE_OK:
      status = "OTA OK, rebooting";  // normally not reached, rebootOnUpdate
      return true;
    case HTTP_UPDATE_NO_UPDATES:
      status = "OTA: no update";
      ZO_LOGI("OTA: server reports no update");
      break;
    case HTTP_UPDATE_FAILED:
    default:
      status = String("OTA failed: ") + httpUpdate.getLastErrorString();
      ZO_LOGE("OTA failed: %s (%d)", httpUpdate.getLastErrorString().c_str(),
              httpUpdate.getLastError());
      break;
  }
  lastFailedUrl_ = url;
  lastFailedMs_ = millis();
  return false;
#endif
}

}  // namespace zivyobraz::net
