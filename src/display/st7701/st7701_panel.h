#pragma once

#include <Arduino.h>

namespace zivyobraz::display::st7701 {

// ST7701 RGB panel (Waveshare round 480x480 boards): I2C expander, SPI init
// sequence and the esp_lcd RGB peripheral. One framebuffer in PSRAM that the
// caller draws into directly; bounce buffers in internal SRAM feed the DMA so
// the picture stays stable while Wi-Fi/HTTP load the PSRAM bus.
class St7701Panel {
 public:
  bool begin(uint16_t width, uint16_t height, int backlightPin);

  // RGB565 framebuffer, width*height pixels, row-major. nullptr before begin().
  uint16_t* framebuffer() const { return fb_; }

  void setBacklight(uint8_t percent);
  void maintain() {}  // nothing to re-check on these boards

 private:
  bool initExpander();
  bool initCommandSpi();
  void sendInitSequence();
  bool initRgbPanel();

  uint16_t width_{0};
  uint16_t height_{0};
  int backlightPin_{-1};
  uint16_t* fb_{nullptr};
};

}  // namespace zivyobraz::display::st7701
