#pragma once

#include <Arduino.h>

namespace zivyobraz::display::rgb_ch422g {

// Plain RGB panel (no command init, e.g. ST7262 800x480) with a CH422G expander
// for panel reset, backlight, touch reset, SD CS and the USB/CAN switch.
// Waveshare ESP32-S3-Touch-LCD-7 (and the 4.3" / 5" boards of the same family).
// Pins and timing come from the board header (ZO_RGB_*, ZO_EXIO_*).
//
// One RGB565 framebuffer in PSRAM that the caller draws into directly; bounce
// buffers in internal SRAM feed the DMA (stable picture under Wi-Fi load).
class RgbCh422gPanel {
 public:
  bool begin(uint16_t width, uint16_t height, int backlightPin);
  uint16_t* framebuffer() const { return fb_; }
  // The backlight on these boards is on/off only: any percent > 0 = on.
  void setBacklight(uint8_t percent);
  // Re-checks the expander outputs (panel reset / backlight) - call now and then.
  void maintain();

 private:
  uint16_t width_{0};
  uint16_t height_{0};
  uint16_t* fb_{nullptr};
  bool expanderOk_{false};
};

}  // namespace zivyobraz::display::rgb_ch422g
