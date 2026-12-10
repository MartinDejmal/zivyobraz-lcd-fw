#include "board.h"

#if ZO_DISPLAY_BACKEND == ZO_BACKEND_ST7701_RGB

#include "tca9554.h"

#include <Wire.h>

#include "diagnostics/log.h"

namespace zivyobraz::display::st7701 {

namespace {
constexpr uint8_t kRegOutput = 0x01;
constexpr uint8_t kRegConfig = 0x03;
}  // namespace

bool Tca9554::begin(uint8_t address, uint8_t initialOutput) {
  address_ = address;
  output_ = initialOutput;
  const bool ok = writeReg(kRegOutput, output_) && writeReg(kRegConfig, 0x00);
  if (!ok) {
    ZO_LOGE("TCA9554 at 0x%02X did not answer", address_);
  }
  return ok;
}

bool Tca9554::setPin(uint8_t exioPin, bool high) {
  if (exioPin < 1 || exioPin > 8) {
    return false;
  }
  const uint8_t bit = static_cast<uint8_t>(1u << (exioPin - 1));
  output_ = high ? static_cast<uint8_t>(output_ | bit) : static_cast<uint8_t>(output_ & ~bit);
  // This register carries the display's reset and chip-select lines; retry once.
  if (writeReg(kRegOutput, output_)) {
    return true;
  }
  delay(2);
  if (writeReg(kRegOutput, output_)) {
    return true;
  }
  ZO_LOGE("TCA9554 write failed (EXIO%u)", static_cast<unsigned>(exioPin));
  return false;
}

bool Tca9554::writeReg(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(address_);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

}  // namespace zivyobraz::display::st7701

#endif  // ZO_DISPLAY_BACKEND == ZO_BACKEND_ST7701_RGB
