#pragma once

// Waveshare ESP32-S3-Touch-LCD-2.1 and ESP32-S3-Touch-LCD-2.8C are pin-for-pin
// identical (RGB bus, SPI init pair, backlight, I2C, TCA9554 expander). They
// differ only in the ST7701 register init sequence and the vertical timing,
// selected by ZO_ST7701_PANEL in the board header.
//
// Taken from MeteoPlaneRadar (github.com/petus/MeteoPlaneRadar, MIT), where the
// driver runs on both boards.

namespace zivyobraz::display::st7701 {

// SPI pair for the ST7701 command interface (init sequence only).
constexpr int kPinSpiClk = 2;
constexpr int kPinSpiMosi = 1;

// I2C bus with the TCA9554 expander (LCD reset / CS / power) and the touch controller.
constexpr int kPinI2cSda = 15;
constexpr int kPinI2cScl = 7;

// RGB bus.
constexpr int kPinHsync = 38;
constexpr int kPinVsync = 39;
constexpr int kPinDe = 40;
constexpr int kPinPclk = 41;
// B0..B4, G0..G5, R0..R4
constexpr int kPinData[16] = {5, 45, 48, 47, 21, 14, 13, 12, 11, 10, 9, 46, 3, 8, 18, 17};

// TCA9554 expander (I2C 0x20), Waveshare EXIO numbering 1..8.
constexpr uint8_t kTcaAddress = 0x20;
constexpr uint8_t kExioLcdRst = 1;
constexpr uint8_t kExioTouchRst = 2;
constexpr uint8_t kExioLcdCs = 3;
constexpr uint8_t kExioBuzzer = 8;  // on-board buzzer, active high - must be held low

}  // namespace zivyobraz::display::st7701
