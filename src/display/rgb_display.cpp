#include "board.h"

#if ZO_BACKEND_IS_RGB(ZO_DISPLAY_BACKEND)

#include "rgb_display.h"

#include <math.h>

#include <vector>

#include "diagnostics/log.h"

namespace zivyobraz::display {

namespace {
// RGB565, same palette as the TFT_eSPI backend.
constexpr uint16_t kWhite = 0xFFFF;
constexpr uint16_t kBlack = 0x0000;
constexpr uint16_t kRed = 0xF800;
constexpr uint16_t kYellow = 0xFFE0;
constexpr uint16_t kGreen = 0x07E0;
constexpr uint16_t kBlue = 0x001F;
constexpr uint16_t kOrange = 0xFD20;   // color565(255, 165, 0)
constexpr uint16_t kAmber = 0xFDA7;    // color565(255, 180, 60)
constexpr uint16_t kCyan = 0x07FF;
constexpr uint16_t kMagenta = 0xF81F;

// 12x16 px text on the 480 px panels, 18x24 px on the 800 px ones.
constexpr uint8_t kTextSize = (ZO_DISPLAY_WIDTH >= 700) ? 3 : 2;
constexpr int16_t kCharW = 6 * kTextSize;
constexpr int16_t kCharH = 8 * kTextSize;
constexpr int16_t kLineH = kCharH + 8;
constexpr int16_t kMargin = 4 * kTextSize;

struct Line {
  uint16_t color;
  String text;
};
}  // namespace

// --- FramebufferGfx ----------------------------------------------------------

void FramebufferGfx::drawPixel(int16_t x, int16_t y, uint16_t color) {
  if (fb_ == nullptr || x < 0 || y < 0 || x >= WIDTH || y >= HEIGHT) {
    return;
  }
  fb_[static_cast<size_t>(y) * WIDTH + x] = color;
}

void FramebufferGfx::fillScreen(uint16_t color) {
  if (fb_ == nullptr) {
    return;
  }
  const size_t n = static_cast<size_t>(WIDTH) * HEIGHT;
  for (size_t i = 0; i < n; ++i) {
    fb_[i] = color;
  }
}

void FramebufferGfx::writeFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) {
  if (fb_ == nullptr || y < 0 || y >= HEIGHT) {
    return;
  }
  if (x < 0) {
    w += x;
    x = 0;
  }
  if (x + w > WIDTH) {
    w = WIDTH - x;
  }
  uint16_t* p = fb_ + static_cast<size_t>(y) * WIDTH + x;
  for (int16_t i = 0; i < w; ++i) {
    p[i] = color;
  }
}

// --- RgbDisplay --------------------------------------------------------------

RgbDisplay::RgbDisplay() : gfx_(ZO_DISPLAY_WIDTH, ZO_DISPLAY_HEIGHT) {}

bool RgbDisplay::begin(const DisplayConfig& cfg) {
  cfg_ = cfg;
  if (cfg_.width != ZO_DISPLAY_WIDTH || cfg_.height != ZO_DISPLAY_HEIGHT) {
    ZO_LOGE("ST7701: config %ux%u does not match panel %ux%u", cfg_.width, cfg_.height,
            ZO_DISPLAY_WIDTH, ZO_DISPLAY_HEIGHT);
    return false;
  }
  if (!panel_.begin(cfg_.width, cfg_.height, cfg_.pins.bl)) {
    ZO_LOGE("RGB panel init failed");
    return false;
  }
  gfx_.attach(panel_.framebuffer());
  gfx_.setTextWrap(false);
  gfx_.setTextSize(kTextSize);
  gfx_.fillScreen(kBlack);
  // Backlight only now: until the clear above the framebuffer held random PSRAM content.
  panel_.setBacklight(100);
  initialized_ = true;
  ZO_LOGI("RGB display (%s) initialized %ux%u round=%d", cfg_.typeName, cfg_.width, cfg_.height,
          cfg_.round ? 1 : 0);
  return true;
}

void RgbDisplay::clear(uint16_t color565) {
  if (!initialized_) {
    return;
  }
  gfx_.fillScreen(color565);
  lastStatus_ = "";
}

void RgbDisplay::drawTestPattern() {
  if (!initialized_) {
    return;
  }
  lastStatus_ = "";
  const int16_t w = cfg_.width / 2;
  const int16_t h = cfg_.height / 2;
  gfx_.fillRect(0, 0, w, h, kRed);
  gfx_.fillRect(w, 0, w, h, kGreen);
  gfx_.fillRect(0, h, w, h, kBlue);
  gfx_.fillRect(w, h, w, h, kYellow);
}

void RgbDisplay::printLine(int16_t y, uint16_t color, const String& text) {
  int16_t available = cfg_.width - 2 * kMargin;
  if (cfg_.round) {
    // Width of the circle at the vertical middle of this text line.
    const float r = cfg_.width / 2.0f;
    const float dy = (y + kCharH / 2.0f) - cfg_.height / 2.0f;
    const float half = (r * r > dy * dy) ? sqrtf(r * r - dy * dy) : 0.0f;
    available = static_cast<int16_t>(2.0f * half) - 2 * kCharW;  // keep off the bezel
  }
  if (available < kCharW) {
    return;
  }
  const size_t maxChars = static_cast<size_t>(available / kCharW);
  String shown = text;
  if (shown.length() > maxChars) {
    shown = shown.substring(0, maxChars - 1) + "~";
  }
  const int16_t textW = static_cast<int16_t>(shown.length()) * kCharW;
  const int16_t x = cfg_.round ? static_cast<int16_t>((cfg_.width - textW) / 2) : kMargin;
  gfx_.setTextColor(color);
  gfx_.setCursor(x, y);
  gfx_.print(shown);
}

void RgbDisplay::drawStatusScreen(const StatusSnapshot& status) {
  if (!initialized_) {
    return;
  }

  std::vector<Line> lines;
  lines.push_back({kCyan, "FW:" + status.fwVersion});
  lines.push_back({kGreen, "WiFi:" + status.wifiStatus});

  if (!status.wifiApSsid.isEmpty()) {
    lines.push_back({kYellow, "CONFIG REZIM"});
    lines.push_back({kYellow, "AP:" + status.wifiApSsid});
    lines.push_back({kYellow, "PASS:" + status.wifiApPassword});
    lines.push_back({kYellow, "IP:" + status.wifiPortalIp});
    lines.push_back({kYellow, "1) Pripojit WiFi"});
    lines.push_back({kYellow, "2) Otevrit portal"});
    lines.push_back({kYellow, "3) Nastavit domaci"});
  } else {
    lines.push_back({kWhite, "API:" + status.apiKey});
    lines.push_back({kWhite, "Host:" + status.serverHost});
    lines.push_back({kYellow, "Proto:" + status.protocolStatus});
    lines.push_back({kYellow, "Dbg:" + status.protocolDebug + " missTS:" + status.timestampMissing});
    lines.push_back({kMagenta, "Fmt:" + status.detectedFormat + " off:" + status.signatureOffset});
    lines.push_back({kMagenta, "Probe:" + status.bodyProbe + " off:" + status.bodyProbeOffset});
    lines.push_back({kAmber, "Decode:" + status.decodeResult});
    lines.push_back({kAmber, "Pixels:" + status.pixelsDecoded});
    lines.push_back({kCyan, "StoredTS:" + status.storedTimestamp});
    lines.push_back({kCyan, "CandTS:" + status.candidateTimestamp});
    lines.push_back({kOrange, "Render:" + status.renderResult});
  }

  // Redraw only when something changed - the panel shows the framebuffer live,
  // a full clear every 3 s would blink.
  String signature;
  for (const auto& line : lines) {
    signature += line.text;
    signature += '\n';
  }
  if (signature == lastStatus_) {
    return;
  }
  lastStatus_ = signature;

  gfx_.fillScreen(kBlack);
  const int16_t blockH = static_cast<int16_t>(lines.size()) * kLineH;
  int16_t y = cfg_.round ? static_cast<int16_t>((cfg_.height - blockH) / 2) : kMargin;
  for (const auto& line : lines) {
    printLine(y, line.color, line.text);
    y += kLineH;
  }
}

bool RgbDisplay::renderIndexed(const image::IndexedFramebuffer& framebuffer, int8_t rotate,
                                  bool partialRefresh) {
  if (!initialized_) {
    return false;
  }
  (void)partialRefresh;  // whole framebuffer is rewritten; the panel refreshes continuously
  ZO_LOGI("Render begin: rotate=%d partialHint=%d", rotate, partialRefresh ? 1 : 0);
  lastStatus_ = "";

  for (uint16_t y = 0; y < framebuffer.height(); ++y) {
    for (uint16_t x = 0; x < framebuffer.width(); ++x) {
      uint8_t index = 0;
      if (!framebuffer.getPixel(x, y, index)) {
        ZO_LOGE("Render failed: framebuffer read error");
        return false;
      }
      uint16_t dstX = 0;
      uint16_t dstY = 0;
      if (!mapCoordinates(x, y, rotate, dstX, dstY)) {
        ZO_LOGE("Render failed: invalid rotate=%d", rotate);
        return false;
      }
      gfx_.setPixelUnchecked(dstX, dstY, mapColorIndex(index));
    }
  }

  ZO_LOGI("Render end: ok");
  return true;
}

void RgbDisplay::setBacklight(bool on) {
  panel_.setBacklight(on ? 100 : 0);
}

void RgbDisplay::tick() {
  // Panels with an I/O expander re-check its outputs (reset / backlight lines)
  // every 30 s - a brown-out or ESD hit can flip them.
  if (!initialized_ || millis() - lastMaintainMs_ < 30000) {
    return;
  }
  lastMaintainMs_ = millis();
  panel_.maintain();
}

uint16_t RgbDisplay::mapColorIndex(uint8_t colorIndex) const {
  switch (colorIndex) {
    case 0:
      return kWhite;
    case 1:
      return kBlack;
    case 2:
      return kRed;
    case 3:
      return kYellow;
    case 4:
      return kGreen;
    case 5:
      return kBlue;
    case 6:
      return kOrange;
    default:
      return kBlack;
  }
}

bool RgbDisplay::mapCoordinates(uint16_t srcX, uint16_t srcY, int8_t rotate, uint16_t& outX,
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

#endif  // ZO_BACKEND_IS_RGB(ZO_DISPLAY_BACKEND)
