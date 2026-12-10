#include "scheduler.h"

#include <esp_heap_caps.h>
#include <new>

#include "diagnostics/log.h"

namespace zivyobraz::runtime {

namespace {
constexpr uint32_t kDefaultTickIntervalMs = 90000;
// PreciseSleep from the server sets the polling period (seconds). Clamp it so a
// bad value can neither hammer the server nor stall the device for days.
constexpr uint32_t kMinTickIntervalSec = 15;
constexpr uint32_t kNetRetryMs = 30000;  // retry after a network failure
constexpr uint32_t kMaxTickIntervalSec = 24UL * 3600UL;
constexpr size_t kProbeLimit = 4096;
}

void Scheduler::begin(config::ConfigManager* config, net::WifiManager* wifi,
                      protocol::ProtocolCompatService* protocol, display::IDisplay* display) {
  config_ = config;
  wifi_ = wifi;
  protocol_ = protocol;
  display_ = display;
  state_ = SchedulerState::Idle;

  if (wifi_ != nullptr) {
    wifi_->connect(12000);
  }

  // Set lastTickMs_ so that the first tick() fires immediately, without
  // waiting for the full kTickIntervalMs after startup.
  tickIntervalMs_ = kDefaultTickIntervalMs;
  lastTickMs_ = millis() - tickIntervalMs_;
}

void Scheduler::tick() {
  if (wifi_ == nullptr || protocol_ == nullptr || config_ == nullptr) {
    return;
  }

  const uint32_t now = millis();
  if (now - lastTickMs_ < tickIntervalMs_) {
    wifi_->tick();
    return;
  }
  lastTickMs_ = now;

  state_ = SchedulerState::Tick;
  wifi_->tick();
  ZO_LOGI("Scheduler tick, wifi=%s ip=%s rssi=%ld retries=%lu", wifi_->statusText().c_str(),
          wifi_->ip().c_str(), static_cast<long>(wifi_->rssi()),
          static_cast<unsigned long>(wifi_->apRetries()));

  if (!wifi_->isConnected()) {
    ZO_LOGW("Scheduler: skipping protocol sync, Wi-Fi not connected");
    state_ = SchedulerState::Idle;
    return;
  }

  state_ = SchedulerState::Sync;
  bool timestampCheck = true;
  try {
    image::ImageDecoderFacade decoder;
    const uint16_t targetWidth = config_->get().display.width;
    const uint16_t targetHeight = config_->get().display.height;
    ZO_LOGI("Scheduler framebuffer request %ux%u, heap free=%u min=%u largest=%u",
            static_cast<unsigned int>(targetWidth), static_cast<unsigned int>(targetHeight),
            static_cast<unsigned int>(ESP.getFreeHeap()),
            static_cast<unsigned int>(ESP.getMinFreeHeap()),
            static_cast<unsigned int>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));

    if (framebuffer_.width() != targetWidth || framebuffer_.height() != targetHeight) {
      framebufferReuseLogged_ = false;
      if (!framebuffer_.resize(targetWidth, targetHeight)) {
        ZO_LOGE("Scheduler: framebuffer resize failed, skipping tick to keep firmware alive");
        lastRenderResult_ = "Framebuffer alloc failed";
        state_ = SchedulerState::Idle;
        return;
      }
    } else if (!framebufferReuseLogged_) {
      ZO_LOGI("Scheduler: framebuffer resize skipped, reusing existing %ux%u buffer",
              static_cast<unsigned int>(targetWidth), static_cast<unsigned int>(targetHeight));
      framebufferReuseLogged_ = true;
    }

    if (pendingDiagnosticImageFetch_ &&
        config_->get().protocolDebug.forceTimestampCheckZeroOnMissingTimestamp) {
      timestampCheck = false;
      pendingDiagnosticImageFetch_ = false;
      ZO_LOGW("Protocol diagnostic fallback: forcing one cycle timestampCheck=0");
    }

    wifi_->ensureFallbackDns();
    const uint32_t syncStartMs = millis();
    uint32_t renderMs = 0;
    lastProtocolResponse_ = protocol_->performSync(
        timestampCheck, config_->apiKey(), config_->lastTimestamp(), wifi_->apRetries(),
        [&](image::IByteStream& stream, protocol::ProtocolResponse& rsp) {
          rsp.decode = decoder.decode(stream, framebuffer_, kProbeLimit);
          ZO_LOGI("Decode selected format=%d result=%d pixels=%u", static_cast<int>(rsp.decode.format),
                  static_cast<int>(rsp.decode.status), static_cast<unsigned int>(rsp.decode.pixelsDecoded));

          if (!rsp.decode.success) {
            return false;
          }

          if (display_ == nullptr) {
            rsp.renderMessage = "Display unavailable";
            return false;
          }

          const uint32_t renderStartMs = millis();
          const bool renderOk =
              display_->renderIndexed(framebuffer_, rsp.headers.rotate, rsp.headers.partialRefresh);
          renderMs = millis() - renderStartMs;
          rsp.renderSuccess = renderOk;
          rsp.renderMessage = renderOk ? "Render OK" : "Render failed";

          if (renderOk && webUI_ != nullptr) {
            webUI_->updatePreview(framebuffer_);
          }

          return renderOk;
        });

    // Reported in the next request (network.lastDownloadDuration,
    // display.lastRefreshDuration), as zivyobraz-fw 3.2 does.
    const uint32_t syncMs = millis() - syncStartMs;
    protocol_->setLastDurations(syncMs > renderMs ? syncMs - renderMs : 0, renderMs);

    // Network failure (DNS / TCP connect): log the network state, retry in 30 s
    // instead of a whole interval, and after the second failure in a row
    // reconnect Wi-Fi so DHCP hands out fresh gateway and DNS.
    if (lastProtocolResponse_.resultClass == protocol::ProtocolResultClass::NetworkFailure) {
      ++netFailStreak_;
      wifi_->logNetworkInfo();
      if (netFailStreak_ >= 2) {
        ZO_LOGW("Scheduler: %u network failures in a row, reconnecting Wi-Fi",
                static_cast<unsigned int>(netFailStreak_));
        wifi_->reconnect(15000);
      }
      if (tickIntervalMs_ > kNetRetryMs) {
        lastTickMs_ = millis() - (tickIntervalMs_ - kNetRetryMs);
        ZO_LOGI("Scheduler: next attempt in %lu s", static_cast<unsigned long>(kNetRetryMs / 1000));
      }
    } else {
      netFailStreak_ = 0;
    }

    const uint32_t sleepSec = lastProtocolResponse_.headers.preciseSleepSec;
    if (sleepSec > 0) {
      const uint32_t clamped =
          sleepSec < kMinTickIntervalSec ? kMinTickIntervalSec
                                         : (sleepSec > kMaxTickIntervalSec ? kMaxTickIntervalSec : sleepSec);
      if (clamped * 1000UL != tickIntervalMs_) {
        ZO_LOGI("Sync interval from PreciseSleep: %lu s", static_cast<unsigned long>(clamped));
      }
      tickIntervalMs_ = clamped * 1000UL;
    }
  } catch (const std::bad_alloc&) {
    ZO_LOGE("Scheduler: caught std::bad_alloc in sync path, heap free=%u min=%u largest=%u",
            static_cast<unsigned int>(ESP.getFreeHeap()),
            static_cast<unsigned int>(ESP.getMinFreeHeap()),
            static_cast<unsigned int>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));
    lastRenderResult_ = "OOM (caught)";
    state_ = SchedulerState::Idle;
    return;
  } catch (...) {
    ZO_LOGE("Scheduler: caught unknown C++ exception in sync path");
    lastRenderResult_ = "Exception (caught)";
    state_ = SchedulerState::Idle;
    return;
  }

  try {
    if (config_->get().protocolDebug.forceTimestampCheckZeroOnMissingTimestamp &&
        lastProtocolResponse_.missingRequiredTimestamp && timestampCheck) {
      pendingDiagnosticImageFetch_ = true;
    }

    if (lastProtocolResponse_.resultClass == protocol::ProtocolResultClass::SuccessChanged) {
      if (!lastProtocolResponse_.bodyPresent) {
        ZO_LOGW("Timestamp not committed: body missing");
        lastRenderResult_ = "No body";
        lastProtocolResponse_.resultClass = protocol::ProtocolResultClass::ProtocolBodyMissing;
      } else if (!lastProtocolResponse_.decode.success || !lastProtocolResponse_.renderSuccess) {
        ZO_LOGW("Timestamp not committed: decode/render failed");
        lastRenderResult_ = lastProtocolResponse_.renderMessage;
        if (lastRenderResult_.isEmpty()) {
          lastRenderResult_ = lastProtocolResponse_.decode.errorMessage;
        }
        lastProtocolResponse_.resultClass = protocol::ProtocolResultClass::ProtocolDecodeRenderFailure;
      } else {
        config_->setLastTimestamp(lastProtocolResponse_.candidateTimestamp);
        // Do not persist timestamp to NVS on every update. Runtime boot flow
        // intentionally starts with a fresh fetch, and avoiding NVS writes keeps
        // post-render path lightweight and less allocation-prone.
        ZO_LOGI("Timestamp committed (RAM): %s", lastProtocolResponse_.candidateTimestamp.c_str());
        lastRenderResult_ = "Render OK + TS commit";
      }
    } else if (lastProtocolResponse_.resultClass == protocol::ProtocolResultClass::SuccessUnchanged) {
      if (lastProtocolResponse_.bodyPresent) {
        if (!lastProtocolResponse_.decode.success || !lastProtocolResponse_.renderSuccess) {
          ZO_LOGW("Unchanged response body decode/render failed");
          lastRenderResult_ = lastProtocolResponse_.renderMessage;
          if (lastRenderResult_.isEmpty()) {
            lastRenderResult_ = lastProtocolResponse_.decode.errorMessage;
          }
          lastProtocolResponse_.resultClass =
              protocol::ProtocolResultClass::ProtocolDecodeRenderFailure;
        } else {
          ZO_LOGI("Timestamp unchanged, body rendered: %s",
                  lastProtocolResponse_.candidateTimestamp.c_str());
          lastRenderResult_ = "Render OK (unchanged)";
        }
      } else {
        ZO_LOGI("Timestamp unchanged: %s", lastProtocolResponse_.candidateTimestamp.c_str());
        lastRenderResult_ = "Skipped (unchanged)";
      }
    } else if (lastProtocolResponse_.missingRequiredTimestamp) {
      lastRenderResult_ = "Missing Timestamp";
    }

    // Server asks for a firmware update (X-OTA-Update). Done after the image so the
    // display keeps showing content; on success the device reboots.
    if (lastProtocolResponse_.hasOtaUpdate) {
      String otaStatus;
      if (display_ != nullptr && !hasValidImage()) {
        display_->drawStatusScreen(statusSnapshot());
      }
      ota_.update(lastProtocolResponse_.headers.otaUpdateUrl, otaStatus);
      lastRenderResult_ = otaStatus;
    }
  } catch (const std::bad_alloc&) {
    ZO_LOGE("Scheduler: caught std::bad_alloc in post-sync path, heap free=%u min=%u largest=%u",
            static_cast<unsigned int>(ESP.getFreeHeap()),
            static_cast<unsigned int>(ESP.getMinFreeHeap()),
            static_cast<unsigned int>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));
    lastRenderResult_ = "OOM post-sync";
    state_ = SchedulerState::Idle;
    return;
  } catch (...) {
    ZO_LOGE("Scheduler: caught unknown C++ exception in post-sync path");
    lastRenderResult_ = "Exception post-sync";
    state_ = SchedulerState::Idle;
    return;
  }

  state_ = SchedulerState::Idle;
}

bool Scheduler::hasValidImage() const {
  if (lastProtocolResponse_.resultClass == protocol::ProtocolResultClass::SuccessChanged) {
    return lastProtocolResponse_.renderSuccess;
  }

  if (lastProtocolResponse_.resultClass == protocol::ProtocolResultClass::SuccessUnchanged) {
    return !lastProtocolResponse_.bodyPresent ||
           (lastProtocolResponse_.decode.success && lastProtocolResponse_.renderSuccess);
  }

  return false;
}

String Scheduler::wifiDiagnostics() const {
  if (wifi_ == nullptr) {
    return "n/a";
  }
  String s;
  s.reserve(64);
  s += wifi_->statusText();
  s += " ";
  s += wifi_->ip();
  return s;
}

String Scheduler::protocolDiagnostics() const {
  if (config_ == nullptr) {
    return "n/a";
  }

  if (lastProtocolResponse_.status == protocol::TransportStatus::NotAttempted) {
    return "not attempted";
  }

  String s = String(lastProtocolResponse_.httpStatusCode) + " " + resultClassName(lastProtocolResponse_.resultClass);
  if (!lastProtocolResponse_.errorMessage.isEmpty()) {
    s += " (" + lastProtocolResponse_.errorMessage + ")";
  }
  return s;
}

display::StatusSnapshot Scheduler::statusSnapshot() const {
  display::StatusSnapshot s;
  if (config_ == nullptr) {
    return s;
  }

  s.fwVersion = config_->get().versions.fwVersion;
  s.wifiStatus = wifiDiagnostics();
  if (wifi_ != nullptr && wifi_->isPortalActive()) {
    s.wifiApSsid = wifi_->apSsid();
    s.wifiPortalIp = wifi_->portalIp();
    s.wifiApPassword = wifi_->apPassword();
  }
  s.apiKey = config_->apiKey();
  s.serverHost = config_->get().server.host;
  s.protocolStatus = protocolDiagnostics();
  s.protocolDebug = config_->get().protocolDebug.wireDebug ? "on" : "off";
  s.timestampMissing = lastProtocolResponse_.missingRequiredTimestamp ? "yes" : "no";
  s.detectedFormat = formatName(lastProtocolResponse_.decode.format);
  s.signatureOffset = String(lastProtocolResponse_.decode.signatureOffset);
  s.decodeResult = lastProtocolResponse_.decode.success ? "OK" : lastProtocolResponse_.decode.errorMessage;
  s.pixelsDecoded = String(lastProtocolResponse_.decode.pixelsDecoded);
  s.storedTimestamp = config_->lastTimestamp();
  s.candidateTimestamp = lastProtocolResponse_.candidateTimestamp;
  s.renderResult = lastRenderResult_;
  s.bodyProbe = bodyProbeName(lastProtocolResponse_.bodyProbeKind);
  s.bodyProbeOffset = String(lastProtocolResponse_.bodyProbeOffset);
  return s;
}

String Scheduler::formatName(image::ImageFormat fmt) const {
  switch (fmt) {
    case image::ImageFormat::Png:
      return "PNG";
    case image::ImageFormat::Z1:
      return "Z1";
    case image::ImageFormat::Z2:
      return "Z2";
    case image::ImageFormat::Z3:
      return "Z3";
    default:
      return "unknown";
  }
}

String Scheduler::resultClassName(protocol::ProtocolResultClass rc) const {
  switch (rc) {
    case protocol::ProtocolResultClass::SuccessChanged:
      return "changed";
    case protocol::ProtocolResultClass::SuccessUnchanged:
      return "unchanged";
    case protocol::ProtocolResultClass::NetworkFailure:
      return "net_err";
    case protocol::ProtocolResultClass::HttpFailure:
      return "http_err";
    case protocol::ProtocolResultClass::ParseFailure:
      return "parse_err";
    case protocol::ProtocolResultClass::ProtocolMissingTimestamp:
      return "missing_ts";
    case protocol::ProtocolResultClass::ProtocolBodyMissing:
      return "missing_body";
    case protocol::ProtocolResultClass::ProtocolDecodeRenderFailure:
      return "decode_render";
    case protocol::ProtocolResultClass::ProtocolRequestInvalid:
      return "request_invalid";
    default:
      return "unknown";
  }
}

String Scheduler::bodyProbeName(protocol::BodyProbeKind kind) const {
  switch (kind) {
    case protocol::BodyProbeKind::Png:
      return "PNG";
    case protocol::BodyProbeKind::Z1:
      return "Z1";
    case protocol::BodyProbeKind::Z2:
      return "Z2";
    case protocol::BodyProbeKind::Z3:
      return "Z3";
    case protocol::BodyProbeKind::Html:
      return "HTML";
    case protocol::BodyProbeKind::Text:
      return "text";
    case protocol::BodyProbeKind::Unknown:
      return "unknown";
    default:
      return "none";
  }
}

}  // namespace zivyobraz::runtime
