#pragma once
// Waveshare ESP32-S3-Touch-LCD-7 (7" IPS 800x480, ST7262 RGB, GT911 touch, CH422G expander).
// https://www.waveshare.com/esp32-s3-touch-lcd-7.htm
// ESP32-S3-WROOM-1-N16R8: 16 MB flash, 8 MB OPI PSRAM (required - the framebuffer lives there).
// PlatformIO env: Waveshare-ESP32-S3-Touch-LCD-7
//
// Pins, timing and expander lines taken from MeteoPlaneRadar 7"
// (src/boards/ws_s3_touch_lcd_7.h), where they run on this board.
//
// The backlight is an on/off line on the expander (EXIO2) - it cannot be dimmed.
// GPIO0 (BOOT button) is RGB data line G3 here.

#define ZO_BOARD_NAME "Waveshare-ESP32-S3-Touch-LCD-7"
#define ZO_DISPLAY_BACKEND ZO_BACKEND_RGB_CH422G
#define ZO_DISPLAY_TYPE "st7262"
#define ZO_DISPLAY_WIDTH 800
#define ZO_DISPLAY_HEIGHT 480
#define ZO_DISPLAY_ROTATION 0
#define ZO_DISPLAY_ROUND 0

// --- I2C: CH422G expander, GT911 touch and external sensors share this bus ---
#define ZO_I2C_SDA 8
#define ZO_I2C_SCL 9

// --- CH422G outputs (EXIOn = bit n) ---
#define ZO_EXIO_TP_RST 1   // GT911 reset, active low (touch not used yet - held in reset)
#define ZO_EXIO_BL 2       // backlight enable, active high
#define ZO_EXIO_LCD_RST 3  // panel reset, active low
#define ZO_EXIO_SD_CS 4    // TF card CS, active low (kept high = not selected)
#define ZO_EXIO_USB_SEL 5  // low = native USB on GPIO19/20 (serial log), high = CAN

// --- RGB bus ---
#define ZO_RGB_HSYNC 46
#define ZO_RGB_VSYNC 3
#define ZO_RGB_DE 5
#define ZO_RGB_PCLK 7
// RGB565 LSB first: D0..D4 = B, D5..D10 = G, D11..D15 = R
#define ZO_RGB_DATA {14, 38, 18, 17, 10, 39, 0, 45, 48, 47, 21, 1, 2, 42, 41, 40}

// --- RGB timing ---
// Waveshare's demo runs 16 MHz; 14 MHz (~34 Hz) leaves PSRAM bandwidth for
// downloads and decoding - at 16 MHz rows shifted / flickered in MeteoPlaneRadar.
#define ZO_RGB_PCLK_HZ (14 * 1000 * 1000)
#define ZO_RGB_HSYNC_PULSE 4
#define ZO_RGB_HSYNC_BACK 8
#define ZO_RGB_HSYNC_FRONT 8
#define ZO_RGB_VSYNC_PULSE 4
#define ZO_RGB_VSYNC_BACK 8
#define ZO_RGB_VSYNC_FRONT 8
#define ZO_RGB_PCLK_ACTIVE_NEG 1
// Bounce buffers in internal RAM (2 x 16 kB). 20 lines would eat the 32 kB a TLS handshake needs.
#define ZO_RGB_BOUNCE_LINES 10

// Serial log: native USB (USB CDC) and mirrored to the UART USB-C port (CH343, GPIO43/44).
#define ZO_LOG_MIRROR_UART0 1
