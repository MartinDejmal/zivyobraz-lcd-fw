#pragma once
// LaskaKit ESPD-3.5 (ESP32-S3, ILI9488 480x320 SPI TFT, 65K colors), hardware v3.
// PlatformIO env: LaskaKit-ESPD-35

#define ZO_BOARD_NAME "LaskaKit-ESPD-35"
#define ZO_DISPLAY_BACKEND ZO_BACKEND_TFT_ESPI
#define ZO_DISPLAY_TYPE "ili9488"
#define ZO_DISPLAY_WIDTH 480
#define ZO_DISPLAY_HEIGHT 320
#define ZO_DISPLAY_ROTATION 1
#define ZO_DISPLAY_ROUND 0

#define ZO_PIN_MOSI 11
#define ZO_PIN_SCLK 12
#define ZO_PIN_CS 48
#define ZO_PIN_DC 47
#define ZO_PIN_RST -1  // RST tied to EN
#define ZO_PIN_BL 45

// --- TFT_eSPI setup (read by TFT_eSPI through include/tft_setup.h) ---
#define USER_SETUP_LOADED 1
#define ILI9488_DRIVER 1
// Native (portrait) panel size - TFT_eSPI's ILI9488 driver forces 320x480 anyway;
// landscape 480x320 comes from ZO_DISPLAY_ROTATION = 1.
#define TFT_WIDTH 320
#define TFT_HEIGHT 480
#define TFT_MOSI ZO_PIN_MOSI
#define TFT_MISO 13
#define TFT_SCLK ZO_PIN_SCLK
#define TFT_CS ZO_PIN_CS
#define TFT_DC ZO_PIN_DC
#define TFT_RST ZO_PIN_RST
#define TFT_BL ZO_PIN_BL
#define TFT_BACKLIGHT_ON HIGH
#define SPI_FREQUENCY 75000000
