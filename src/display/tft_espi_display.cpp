#include "board.h"

#if ZO_DISPLAY_BACKEND == ZO_BACKEND_TFT_ESPI

#include "tft_espi_display.h"

#include <memory>
#include <vector>

#include "diagnostics/log.h"

namespace zivyobraz::display {

bool TftEspiDisplay::begin(const DisplayConfig& cfg) {
  cfg_ = cfg;
  // TFT_eSPI uses compile-time pin configuration (TFT_MOSI, TFT_SCLK, TFT_CS,
  // TFT_DC, TFT_RST) from the board header (include/boards/<board>.h).
  // The SPI bus and display reset are handled internally by TFT_eSPI::init().
  // Only cfg_.pins.bl (backlight) and cfg_.rotation remain runtime-configurable.
  tft_ = std::make_unique<TFT_eSPI>();
  tft_->init();
  tft_->setRotation(cfg_.rotation);

  if (cfg_.pins.bl >= 0) {
    pinMode(cfg_.pins.bl, OUTPUT);
    digitalWrite(cfg_.pins.bl, HIGH);
  }

  initialized_ = true;
  ZO_LOGI("TFT_eSPI %s initialized %ux%u (pins: mosi=%d sclk=%d cs=%d dc=%d rst=%d bl=%d)",
          cfg_.typeName, cfg_.width, cfg_.height, cfg_.pins.mosi, cfg_.pins.sclk, cfg_.pins.cs, cfg_.pins.dc,
          cfg_.pins.rst, cfg_.pins.bl);
  return true;
}

void TftEspiDisplay::clear(uint16_t color565) {
  if (!initialized_) {
    return;
  }
  tft_->fillScreen(color565);
  lastStatus_ = "";
}

void TftEspiDisplay::drawTestPattern() {
  if (!initialized_) {
    return;
  }

  lastStatus_ = "";
  tft_->fillScreen(TFT_BLACK);
  tft_->fillRect(0, 0, cfg_.width / 2, cfg_.height / 2, TFT_RED);
  tft_->fillRect(cfg_.width / 2, 0, cfg_.width / 2, cfg_.height / 2, TFT_GREEN);
  tft_->fillRect(0, cfg_.height / 2, cfg_.width / 2, cfg_.height / 2, TFT_BLUE);
  tft_->fillRect(cfg_.width / 2, cfg_.height / 2, cfg_.width / 2, cfg_.height / 2, TFT_YELLOW);
}

void TftEspiDisplay::drawStatusScreen(const StatusSnapshot& status) {
  if (!initialized_) {
    return;
  }

  struct Line {
    uint16_t color;
    String text;
  };
  const uint16_t kAmber = tft_->color565(255, 180, 60);
  const uint16_t kOrange = tft_->color565(255, 165, 0);

  std::vector<Line> lines;
  lines.push_back({TFT_CYAN, "FW:" + status.fwVersion});
  lines.push_back({TFT_GREEN, "WiFi:" + status.wifiStatus});
  if (!status.wifiApSsid.isEmpty()) {
    lines.push_back({TFT_YELLOW, "CONFIG REZIM"});
    lines.push_back({TFT_YELLOW, "AP:" + status.wifiApSsid});
    lines.push_back({TFT_YELLOW, "PASS:" + status.wifiApPassword});
    lines.push_back({TFT_YELLOW, "IP:" + status.wifiPortalIp});
    lines.push_back({TFT_YELLOW, "1) Pripojit WiFi"});
    lines.push_back({TFT_YELLOW, "2) Otevrit portal"});
    lines.push_back({TFT_YELLOW, "3) Nastavit domaci"});
  } else {
    lines.push_back({TFT_WHITE, "API:" + status.apiKey});
    lines.push_back({TFT_WHITE, "Host:" + status.serverHost});
    lines.push_back({TFT_YELLOW, "Proto:" + status.protocolStatus});
    lines.push_back({TFT_YELLOW, "Dbg:" + status.protocolDebug + " missTS:" + status.timestampMissing});
    lines.push_back({TFT_MAGENTA, "Fmt:" + status.detectedFormat + " off:" + status.signatureOffset});
    lines.push_back({TFT_MAGENTA, "Probe:" + status.bodyProbe + " off:" + status.bodyProbeOffset});
    lines.push_back({kAmber, "Decode:" + status.decodeResult});
    lines.push_back({kAmber, "Pixels:" + status.pixelsDecoded});
    lines.push_back({TFT_CYAN, "StoredTS:" + status.storedTimestamp});
    lines.push_back({TFT_CYAN, "CandTS:" + status.candidateTimestamp});
    lines.push_back({kOrange, "Render:" + status.renderResult});
  }

  // Redraw only when something changed - a full-screen fill every 3 s blinks.
  String signature;
  for (const auto& line : lines) {
    signature += line.text;
    signature += '\n';
  }
  if (signature == lastStatus_) {
    return;
  }
  lastStatus_ = signature;

  // Larger panels get 2x text (12x16 px), small ones keep the 6x8 px font.
  const uint8_t size = (cfg_.width >= 320 && cfg_.height >= 240) ? 2 : 1;
  const int16_t lineH = 8 * size + 4 * size;

  tft_->fillScreen(TFT_BLACK);
  tft_->setTextFont(1);
  tft_->setTextSize(size);
  tft_->setTextWrap(false);
  int16_t y = 2 * size;
  for (const auto& line : lines) {
    tft_->setTextColor(line.color, TFT_BLACK);
    tft_->setCursor(2 * size, y);
    tft_->print(line.text);
    y += lineH;
  }
}

bool TftEspiDisplay::renderIndexed(const image::IndexedFramebuffer& framebuffer, int8_t rotate,
                                   bool partialRefresh) {
  if (!initialized_) {
    return false;
  }

  (void)partialRefresh;  // TODO: use for backend-specific update optimization.
  ZO_LOGI("Render begin: rotate=%d partialHint=%d", rotate, partialRefresh ? 1 : 0);
  lastStatus_ = "";
  tft_->startWrite();

  for (uint16_t y = 0; y < framebuffer.height(); ++y) {
    for (uint16_t x = 0; x < framebuffer.width(); ++x) {
      uint8_t index = 0;
      if (!framebuffer.getPixel(x, y, index)) {
        tft_->endWrite();
        ZO_LOGE("Render failed: framebuffer read error");
        return false;
      }
      uint16_t dstX = 0;
      uint16_t dstY = 0;
      if (!mapCoordinates(x, y, rotate, dstX, dstY)) {
        tft_->endWrite();
        ZO_LOGE("Render failed: invalid rotate=%d", rotate);
        return false;
      }
      tft_->drawPixel(dstX, dstY, mapColorIndex(index));
    }
  }

  tft_->endWrite();
  ZO_LOGI("Render end: ok");
  return true;
}

void TftEspiDisplay::setBacklight(bool on) {
  if (cfg_.pins.bl < 0) {
    return;
  }
  digitalWrite(cfg_.pins.bl, on ? HIGH : LOW);
}

uint16_t TftEspiDisplay::mapColorIndex(uint8_t colorIndex) const {
  switch (colorIndex) {
    case 0:
      return TFT_WHITE;
    case 1:
      return TFT_BLACK;
    case 2:
      return TFT_RED;
    case 3:
      return TFT_YELLOW;
    case 4:
      return TFT_GREEN;
    case 5:
      return TFT_BLUE;
    case 6:
      return tft_->color565(255, 165, 0);
    default:
      return TFT_BLACK;
  }
}

bool TftEspiDisplay::mapCoordinates(uint16_t srcX, uint16_t srcY, int8_t rotate, uint16_t& outX,
                                    uint16_t& outY) const {
  if (srcX >= cfg_.width || srcY >= cfg_.height) {
    return false;
  }

  switch (rotate) {
    case 1:
      outX = static_cast<uint16_t>(cfg_.width - 1 - srcY);
      outY = srcX;
      return true;
    case 2:
      outX = static_cast<uint16_t>(cfg_.width - 1 - srcX);
      outY = static_cast<uint16_t>(cfg_.height - 1 - srcY);
      return true;
    case 3:
      outX = srcY;
      outY = static_cast<uint16_t>(cfg_.height - 1 - srcX);
      return true;
    case -1:
    case 0:
      outX = srcX;
      outY = srcY;
      return true;
    default:
      outX = srcX;
      outY = srcY;
      return false;
  }
}

}  // namespace zivyobraz::display

#endif  // ZO_DISPLAY_BACKEND == ZO_BACKEND_TFT_ESPI
