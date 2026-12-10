#pragma once

#include <Arduino.h>

namespace zivyobraz::display::st7701 {

// Minimal TCA9554 I/O expander driver (LCD reset and chip-select live on it).
// Wire must already be started on the board's I2C pins.
class Tca9554 {
 public:
  // All pins outputs, levels from initialOutput (bit n-1 = EXIOn). The output
  // register is written before the pins become outputs, so no line glitches.
  bool begin(uint8_t address, uint8_t initialOutput = 0xFF);
  bool setPin(uint8_t exioPin, bool high);  // exioPin 1..8 (Waveshare numbering)

 private:
  bool writeReg(uint8_t reg, uint8_t value);

  uint8_t address_{0x20};
  uint8_t output_{0xFF};
};

}  // namespace zivyobraz::display::st7701
