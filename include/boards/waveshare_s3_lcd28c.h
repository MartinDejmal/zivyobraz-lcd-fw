#pragma once
// Waveshare ESP32-S3-Touch-LCD-2.8C (round 480x480 IPS, ST7701 RGB, GT911 touch).
// ESP32-S3R8: 16 MB flash, 8 MB OPI PSRAM (required - the framebuffer lives there).
// PlatformIO env: Waveshare-ESP32-S3-Touch-LCD-2_8C

#define ZO_BOARD_NAME "Waveshare-ESP32-S3-Touch-LCD-2.8C"
#define ZO_DISPLAY_BACKEND ZO_BACKEND_ST7701_RGB
#define ZO_DISPLAY_TYPE "st7701"
#define ZO_DISPLAY_WIDTH 480
#define ZO_DISPLAY_HEIGHT 480
#define ZO_DISPLAY_ROTATION 0
#define ZO_DISPLAY_ROUND 1

#define ZO_ST7701_PANEL ZO_ST7701_PANEL_WAVESHARE_28C
#define ZO_PIN_BL 6
// Pins are shared with the 2.1" board, see src/display/st7701/st7701_pins.h.
// Only the panel init sequence and the vertical timing differ.

// --- Sensors (zivyobraz-fw 3.2 features) ---
// Shared I2C bus with the TCA9554 expander and touch (SHT4x, BME280, SCD4x, STCC4).
#define ZO_I2C_SDA 15
#define ZO_I2C_SCL 7

// Serial log: native USB (USB CDC) and mirrored to UART0 (GPIO43/44).
#define ZO_LOG_MIRROR_UART0 1
