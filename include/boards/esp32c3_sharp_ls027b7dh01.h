#pragma once
// ESP32-C3 + Sharp LS027B7DH01 (400x240 B&W Memory-in-Pixel), driven by U8g2 (SW SPI).
// PlatformIO env: esp32c3-sharp-ls027b7dh01

#define ZO_BOARD_NAME "esp32c3-sharp-ls027b7dh01"
#define ZO_DISPLAY_BACKEND ZO_BACKEND_SHARP_MIP
#define ZO_DISPLAY_TYPE "ls027b7dh01"
#define ZO_DISPLAY_WIDTH 400
#define ZO_DISPLAY_HEIGHT 240
#define ZO_DISPLAY_ROTATION 0
#define ZO_DISPLAY_ROUND 0

#define ZO_PIN_MOSI 7
#define ZO_PIN_SCLK 6
#define ZO_PIN_CS 3
#define ZO_PIN_DC -1   // reused as optional DISP pin: HIGH = display on, -1 = always on
#define ZO_PIN_RST -1
#define ZO_PIN_BL -1   // reflective display, no backlight

// Sensors: no I2C bus defined for this board (add ZO_I2C_SDA / ZO_I2C_SCL to enable).
