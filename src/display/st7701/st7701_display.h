#pragma once

#include <Adafruit_GFX.h>

#include "display/display_hal.h"
#include "st7701_panel.h"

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

// Waveshare ESP32-S3-Touch-LCD-2.1 / 2.8C: round 480x480 ST7701 RGB panel.
class St7701Display final : public IDisplay {
 public:
  St7701Display();
  bool begin(const DisplayConfig& cfg) override;
  void clear(uint16_t color565) override;
  void drawTestPattern() override;
  void drawStatusScreen(const StatusSnapshot& status) override;
  bool renderIndexed(const image::IndexedFramebuffer& framebuffer, int8_t rotate,
                     bool partialRefresh) override;
  void setBacklight(bool on) override;

 private:
  void printLine(int16_t y, uint16_t color, const String& text);
  uint16_t mapColorIndex(uint8_t colorIndex) const;
  bool mapCoordinates(uint16_t srcX, uint16_t srcY, int8_t rotate, uint16_t& outX,
                      uint16_t& outY) const;

  DisplayConfig cfg_{};
  st7701::St7701Panel panel_{};
  FramebufferGfx gfx_;
  bool initialized_{false};
  String lastStatus_{};  // last drawn status screen, to skip identical redraws
};

}  // namespace zivyobraz::display
