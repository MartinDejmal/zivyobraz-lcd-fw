#include "board.h"

#if ZO_DISPLAY_BACKEND == ZO_BACKEND_RGB_CH422G

#include "ch422g.h"

#include <Wire.h>

#include "diagnostics/log.h"

namespace zivyobraz::display::rgb_ch422g {

namespace {
constexpr uint8_t kCmdSet = 0x24;   // system parameter: bit0 IO_OE (IO = outputs)
constexpr uint8_t kCmdIoWr = 0x38;  // write IO0..IO7
constexpr uint8_t kCmdIoRd = 0x26;  // read IO0..IO7
}  // namespace

bool Ch422g::command(uint8_t cmd, uint8_t value) {
  Wire.beginTransmission(cmd);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool Ch422g::writeOutputs() {
  if (command(kCmdIoWr, out_)) {
    return true;
  }
  delay(2);  // one retry - these lines carry the panel reset and backlight
  return command(kCmdIoWr, out_);
}

bool Ch422g::begin(uint8_t initialLevels) {
  out_ = initialLevels;
  bool ok = command(kCmdSet, 0x01);
  ok = writeOutputs() && ok;
  if (!ok) {
    ZO_LOGE("CH422G: expander does not answer");
  }
  return ok;
}

bool Ch422g::setPin(uint8_t pin, bool high) {
  if (pin > 7) {
    return false;
  }
  out_ = high ? static_cast<uint8_t>(out_ | (1u << pin)) : static_cast<uint8_t>(out_ & ~(1u << pin));
  if (writeOutputs()) {
    return true;
  }
  ZO_LOGE("CH422G: write failed (EXIO%u)", static_cast<unsigned>(pin));
  return false;
}

bool Ch422g::verify() {
  uint8_t got = 0xFF;
  const bool ok = Wire.requestFrom(static_cast<int>(kCmdIoRd), 1) == 1 && Wire.available();
  if (ok) {
    got = static_cast<uint8_t>(Wire.read());
  }
  if (ok && got == out_) {
    return true;
  }
  if (!ok) {
    ZO_LOGW("CH422G: read back failed, rewriting outputs");
  } else {
    ZO_LOGW("CH422G: outputs drifted (read 0x%02X, expected 0x%02X), rewriting", got, out_);
  }
  command(kCmdSet, 0x01);
  writeOutputs();
  return false;
}

}  // namespace zivyobraz::display::rgb_ch422g

#endif  // ZO_DISPLAY_BACKEND == ZO_BACKEND_RGB_CH422G
