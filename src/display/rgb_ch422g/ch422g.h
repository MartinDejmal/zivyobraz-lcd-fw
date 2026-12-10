#pragma once

#include <Arduino.h>

namespace zivyobraz::display::rgb_ch422g {

// CH422G I/O expander (Waveshare ESP32-S3-Touch-LCD-4.3 / 5 / 7).
// It has no device address in the usual sense: each command IS an I2C address.
// 0x24 sets the mode, 0x38 writes the eight IO outputs, 0x26 reads them back.
// EXIO pin n is bit n of the IO byte. Wire must already run on the board's pins.
// Ported from MeteoPlaneRadar 7" (src/drivers/CH422G.*).
class Ch422g {
 public:
  bool begin(uint8_t initialLevels);  // IO0..IO7 as outputs + initial levels
  bool setPin(uint8_t pin, bool high);
  // Reads the outputs back and rewrites them if they drifted (brown-out, ESD).
  bool verify();

 private:
  bool command(uint8_t cmd, uint8_t value);
  bool writeOutputs();

  uint8_t out_{0x00};
};

}  // namespace zivyobraz::display::rgb_ch422g
