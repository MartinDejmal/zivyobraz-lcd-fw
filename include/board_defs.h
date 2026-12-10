#pragma once

// Display backends. Each board header picks exactly one via ZO_DISPLAY_BACKEND.
// Only the selected backend is compiled (see src/display/*.cpp guards), so an
// env only needs the libraries of its own backend in lib_deps.
#define ZO_BACKEND_TFT_ESPI 1     // SPI TFT via bodmer/TFT_eSPI (ST7789, ILI9488, ...)
#define ZO_BACKEND_SHARP_MIP 2    // Sharp Memory-in-Pixel via U8g2
#define ZO_BACKEND_ST7701_RGB 3   // ST7701 RGB panel via esp_lcd (Waveshare round 480x480)
#define ZO_BACKEND_RGB_CH422G 4   // plain RGB panel + CH422G expander via esp_lcd (Waveshare 4.3/5/7")

// Both RGB backends share the framebuffer display (src/display/rgb_display.*).
#define ZO_BACKEND_IS_RGB(b) ((b) == ZO_BACKEND_ST7701_RGB || (b) == ZO_BACKEND_RGB_CH422G)

// ST7701 panel variants (init sequence + vertical timing differ, pins do not).
#define ZO_ST7701_PANEL_WAVESHARE_21 1   // ESP32-S3-Touch-LCD-2.1
#define ZO_ST7701_PANEL_WAVESHARE_28C 2  // ESP32-S3-Touch-LCD-2.8C
