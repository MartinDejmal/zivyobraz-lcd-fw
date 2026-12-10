#pragma once
// Generic ESP32 DevKit + ST7789 240x240 SPI TFT.
// PlatformIO env: esp32dev

#define ZO_BOARD_NAME "esp32dev"
#define ZO_DISPLAY_BACKEND ZO_BACKEND_TFT_ESPI
#define ZO_DISPLAY_TYPE "st7789"
#define ZO_DISPLAY_WIDTH 240
#define ZO_DISPLAY_HEIGHT 240
#define ZO_DISPLAY_ROTATION 0
#define ZO_DISPLAY_ROUND 0

#define ZO_PIN_MOSI 23
#define ZO_PIN_SCLK 18
#define ZO_PIN_CS -1
#define ZO_PIN_DC 16
#define ZO_PIN_RST 17
#define ZO_PIN_BL 4

// --- TFT_eSPI setup (read by TFT_eSPI through include/tft_setup.h) ---
#define USER_SETUP_LOADED 1
#define ST7789_DRIVER 1
#define TFT_WIDTH 240
#define TFT_HEIGHT 240
#define TFT_MOSI ZO_PIN_MOSI
#define TFT_SCLK ZO_PIN_SCLK
#define TFT_CS ZO_PIN_CS
#define TFT_DC ZO_PIN_DC
#define TFT_RST ZO_PIN_RST
#define TFT_BL ZO_PIN_BL
#define TFT_BACKLIGHT_ON HIGH
#define SPI_FREQUENCY 40000000
// Fonts: with USER_SETUP_LOADED nothing is loaded by default and text silently
// draws nothing. GLCD = built-in 8 px font used by the status screen.
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4

// --- Sensors (zivyobraz-fw 3.2 features) ---
// Default ESP32 I2C pins (SHT4x, BME280, SCD4x, STCC4). No battery divider.
#define ZO_I2C_SDA 21
#define ZO_I2C_SCL 22
