#pragma once

#include <Arduino.h>
#include <DNSServer.h>

#include <vector>

#include "project_config.h"

namespace zivyobraz::net {

enum class WifiState : uint8_t {
  Unconfigured,
  Connecting,
  Connected,
  ApMode,
  PortalActive,
  ConnectFailed,
};

struct ScanEntry {
  String ssid;
  int32_t rssi;
  bool secure;
};

class WifiManager {
 public:
  void begin(const WifiConfig& cfg, const String& deviceName);
  void tick();
  bool connect(uint32_t timeoutMs = 15000);
  bool reconnect(uint32_t timeoutMs = 8000);
  void disconnect();
  bool applyConfigAndConnect(const WifiConfig& cfg, uint32_t timeoutMs = 15000);

  // DNS robustness for always-on boards. The router's DNS sometimes stops
  // answering (lwIP getaddrinfo EAI_FAIL, logged as error -54). A public backup
  // server lets lwIP fall over to it; it is only set when DHCP gave no backup.
  void ensureFallbackDns();
  // Logs gateway and DNS servers - called after a failed request.
  void logNetworkInfo() const;

  WifiState state() const;
  String statusText() const;
  String ssid() const;
  String ip() const;
  String mac() const;
  int32_t rssi() const;
  uint32_t apRetries() const;
  bool isConnected() const;
  bool isPortalActive() const;
  String apSsid() const;
  String apPassword() const;
  String portalIp() const;

  // Networks found right before the config AP was started. Scanning while the
  // AP runs takes the radio off the AP channel and phones drop the connection,
  // so the portal serves this list instead of a live scan.
  const std::vector<ScanEntry>& portalScanResults() const { return portalScan_; }
  uint32_t portalScanAgeMs() const { return millis() - portalScanAtMs_; }

 private:
  bool startApPortal();
  void scanBeforePortal();
  void stopApPortal();
  String buildApSsid() const;

  WifiConfig cfg_{};
  WifiState state_{WifiState::Unconfigured};
  String deviceName_;
  String apSsid_;
  String apPassword_;
  IPAddress apIp_{192, 168, 4, 1};
  IPAddress apGateway_{192, 168, 4, 1};
  IPAddress apSubnet_{255, 255, 255, 0};
  DNSServer dnsServer_;
  bool portalActive_{false};
  uint32_t apRetries_{0};
  uint32_t lastReconnectAttemptMs_{0};
  std::vector<ScanEntry> portalScan_{};
  uint32_t portalScanAtMs_{0};
};

}  // namespace zivyobraz::net
