#pragma once

#include <Adafruit_GFX.h>

#include "board.h"
#include "display/display_hal.h"

#if ZO_DISPLAY_BACKEND == ZO_BACKEND_ST7701_RGB
#include "st7701/st7701_panel.h"
#elif ZO_DISPLAY_BACKEND == ZO_BACKEND_RGB_CH422G
#include "rgb_ch422g/rgb_ch422g_panel.h"
#endif

namespace zivyobraz::display {

// Adafruit_GFX drawing straight into the panel's RGB565 framebuffer.
class FramebufferGfx final : public Adafruit_GFX {
 public:
  FramebufferGfx(int16_t w, int16_t h) : Adafruit_GFX(w, h) {}
  void attach(uint16_t* fb) { fb_ = fb; }
  void drawPixel(int16_t x, int16_t y, uint16_t color) override;
  void fillScreen(uint16_t color) override;
  void writeFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) override;
  void setPixelUnchecked(uint16_t x, uint16_t y, uint16_t color) {
    fb_[static_cast<size_t>(y) * WIDTH + x] = color;
  }

 private:
  uint16_t* fb_{nullptr};
};

// The panel driver this build uses. Each provides begin(width, height, blPin),
// framebuffer() (RGB565, width*height) and setBacklight(percent).
#if ZO_DISPLAY_BACKEND == ZO_BACKEND_ST7701_RGB
using RgbPanel = st7701::St7701Panel;        // Waveshare round 2.1" / 2.8C
#elif ZO_DISPLAY_BACKEND == ZO_BACKEND_RGB_CH422G
using RgbPanel = rgb_ch422g::RgbCh422gPanel;  // Waveshare 7" (4.3" / 5" family)
#endif

// RGB parallel panels driven by esp_lcd: one RGB565 framebuffer in PSRAM that
// is drawn into directly (Adafruit GFX for text). Round panels keep the status
// screen inside the circle.
class RgbDisplay final : public IDisplay {
 public:
  RgbDisplay();
  bool begin(const DisplayConfig& cfg) override;
  void clear(uint16_t color565) override;
  void drawTestPattern() override;
  void drawStatusScreen(const StatusSnapshot& status) override;
  bool renderIndexed(const image::IndexedFramebuffer& framebuffer, int8_t rotate,
                     bool partialRefresh) override;
  void setBacklight(bool on) override;
  void tick() override;

 private:
  void printLine(int16_t y, uint16_t color, const String& text);
  uint16_t mapColorIndex(uint8_t colorIndex) const;
  bool mapCoordinates(uint16_t srcX, uint16_t srcY, int8_t rotate, uint16_t& outX,
                      uint16_t& outY) const;

  DisplayConfig cfg_{};
  RgbPanel panel_{};
  FramebufferGfx gfx_;
  bool initialized_{false};
  String lastStatus_{};  // last drawn status screen, to skip identical redraws
  uint32_t lastMaintainMs_{0};
};

}  // namespace zivyobraz::display
