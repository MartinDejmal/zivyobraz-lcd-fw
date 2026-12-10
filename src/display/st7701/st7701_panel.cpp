#include "board.h"

#if ZO_DISPLAY_BACKEND == ZO_BACKEND_ST7701_RGB

#include "st7701_panel.h"

#include <Wire.h>
#include <driver/spi_master.h>
#include <esp_idf_version.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_rgb.h>

#include "diagnostics/log.h"
#include "st7701_pins.h"
#include "tca9554.h"

#ifndef ZO_ST7701_PANEL
#error "ST7701 board header must define ZO_ST7701_PANEL (see include/board_defs.h)"
#endif

// Driver ported from MeteoPlaneRadar (github.com/petus/MeteoPlaneRadar, MIT),
// where it runs on both the 2.1" and the 2.8C board. Timing notes kept from there.

namespace zivyobraz::display::st7701 {

namespace {

struct InitCommand {
  uint8_t cmd;
  uint8_t len;
  uint8_t data[16];
  uint16_t delayMs;
};

// Register init sequences. The two panels only look alike - do not merge them.
// 2.1": Waveshare ESP32-S3-Touch-LCD-2.1 demo.
// 2.8C: Waveshare board support (esp-arduino-libs/ESP32_Display_Panel).
// 39 commands, from MeteoPlaneRadar ST7701_SendInit_2_1()
constexpr InitCommand kInitWaveshare21[] = {
    {0xFF, 5, {0x77, 0x01, 0x00, 0x00, 0x10}, 0},
    {0xC0, 2, {0x3B, 0x00}, 0},
    {0xC1, 2, {0x0B, 0x02}, 0},
    {0xC2, 2, {0x07, 0x02}, 0},
    {0xCC, 1, {0x10}, 0},
    {0xCD, 1, {0x08}, 0},
    {0xB0, 16, {0x00, 0x11, 0x16, 0x0E, 0x11, 0x06, 0x05, 0x09, 0x08, 0x21, 0x06, 0x13, 0x10, 0x29, 0x31, 0x18}, 0},
    {0xB1, 16, {0x00, 0x11, 0x16, 0x0E, 0x11, 0x07, 0x05, 0x09, 0x09, 0x21, 0x05, 0x13, 0x11, 0x2A, 0x31, 0x18}, 0},
    {0xFF, 5, {0x77, 0x01, 0x00, 0x00, 0x11}, 0},
    {0xB0, 1, {0x6D}, 0},
    {0xB1, 1, {0x37}, 0},
    {0xB2, 1, {0x81}, 0},
    {0xB3, 1, {0x80}, 0},
    {0xB5, 1, {0x43}, 0},
    {0xB7, 1, {0x85}, 0},
    {0xB8, 1, {0x20}, 0},
    {0xC1, 1, {0x78}, 0},
    {0xC2, 1, {0x78}, 0},
    {0xD0, 1, {0x88}, 0},
    {0xE0, 3, {0x00, 0x00, 0x02}, 0},
    {0xE1, 11, {0x03, 0xA0, 0x00, 0x00, 0x04, 0xA0, 0x00, 0x00, 0x00, 0x20, 0x20}, 0},
    {0xE2, 13, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, 0},
    {0xE3, 4, {0x00, 0x00, 0x11, 0x00}, 0},
    {0xE4, 2, {0x22, 0x00}, 0},
    {0xE5, 16, {0x05, 0xEC, 0xA0, 0xA0, 0x07, 0xEE, 0xA0, 0xA0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, 0},
    {0xE6, 4, {0x00, 0x00, 0x11, 0x00}, 0},
    {0xE7, 2, {0x22, 0x00}, 0},
    {0xE8, 16, {0x06, 0xED, 0xA0, 0xA0, 0x08, 0xEF, 0xA0, 0xA0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, 0},
    {0xEB, 7, {0x00, 0x00, 0x40, 0x40, 0x00, 0x00, 0x00}, 0},
    {0xED, 16, {0xFF, 0xFF, 0xFF, 0xBA, 0x0A, 0xBF, 0x45, 0xFF, 0xFF, 0x54, 0xFB, 0xA0, 0xAB, 0xFF, 0xFF, 0xFF}, 0},
    {0xEF, 6, {0x10, 0x0D, 0x04, 0x08, 0x3F, 0x1F}, 0},
    {0xFF, 5, {0x77, 0x01, 0x00, 0x00, 0x13}, 0},
    {0xEF, 1, {0x08}, 0},
    {0xFF, 5, {0x77, 0x01, 0x00, 0x00, 0x00}, 0},
    {0x36, 1, {0x00}, 0},
    {0x3A, 1, {0x66}, 0},
    {0x11, 0, {}, 480},
    {0x20, 0, {}, 120},
    {0x29, 0, {}, 0},
};

// 41 commands, from MeteoPlaneRadar ST7701_SendInit_2_8C()
constexpr InitCommand kInitWaveshare28C[] = {
    {0xFF, 5, {0x77, 0x01, 0x00, 0x00, 0x13}, 0},
    {0xEF, 1, {0x08}, 0},
    {0xFF, 5, {0x77, 0x01, 0x00, 0x00, 0x10}, 0},
    {0xC0, 2, {0x3B, 0x00}, 0},
    {0xC1, 2, {0x10, 0x0C}, 0},
    {0xC2, 2, {0x07, 0x0A}, 0},
    {0xC7, 1, {0x00}, 0},
    {0xCC, 1, {0x10}, 0},
    {0xCD, 1, {0x08}, 0},
    {0xB0, 16, {0x05, 0x12, 0x98, 0x0E, 0x0F, 0x07, 0x07, 0x09, 0x09, 0x23, 0x05, 0x52, 0x0F, 0x67, 0x2C, 0x11}, 0},
    {0xB1, 16, {0x0B, 0x11, 0x97, 0x0C, 0x12, 0x06, 0x06, 0x08, 0x08, 0x22, 0x03, 0x51, 0x11, 0x66, 0x2B, 0x0F}, 0},
    {0xFF, 5, {0x77, 0x01, 0x00, 0x00, 0x11}, 0},
    {0xB0, 1, {0x5D}, 0},
    {0xB1, 1, {0x3E}, 0},
    {0xB2, 1, {0x81}, 0},
    {0xB3, 1, {0x80}, 0},
    {0xB5, 1, {0x4E}, 0},
    {0xB7, 1, {0x85}, 0},
    {0xB8, 1, {0x20}, 0},
    {0xC1, 1, {0x78}, 0},
    {0xC2, 1, {0x78}, 0},
    {0xD0, 1, {0x88}, 0},
    {0xE0, 3, {0x00, 0x00, 0x02}, 0},
    {0xE1, 11, {0x06, 0x30, 0x08, 0x30, 0x05, 0x30, 0x07, 0x30, 0x00, 0x33, 0x33}, 0},
    {0xE2, 12, {0x11, 0x11, 0x33, 0x33, 0xF4, 0x00, 0x00, 0x00, 0xF4, 0x00, 0x00, 0x00}, 0},
    {0xE3, 4, {0x00, 0x00, 0x11, 0x11}, 0},
    {0xE4, 2, {0x44, 0x44}, 0},
    {0xE5, 16, {0x0D, 0xF5, 0x30, 0xF0, 0x0F, 0xF7, 0x30, 0xF0, 0x09, 0xF1, 0x30, 0xF0, 0x0B, 0xF3, 0x30, 0xF0}, 0},
    {0xE6, 4, {0x00, 0x00, 0x11, 0x11}, 0},
    {0xE7, 2, {0x44, 0x44}, 0},
    {0xE8, 16, {0x0C, 0xF4, 0x30, 0xF0, 0x0E, 0xF6, 0x30, 0xF0, 0x08, 0xF0, 0x30, 0xF0, 0x0A, 0xF2, 0x30, 0xF0}, 0},
    {0xE9, 2, {0x36, 0x01}, 0},
    {0xEB, 7, {0x00, 0x01, 0xE4, 0xE4, 0x44, 0x88, 0x40}, 0},
    {0xED, 16, {0xFF, 0x10, 0xAF, 0x76, 0x54, 0x2B, 0xCF, 0xFF, 0xFF, 0xFC, 0xB2, 0x45, 0x67, 0xFA, 0x01, 0xFF}, 0},
    {0xEF, 6, {0x08, 0x08, 0x08, 0x45, 0x3F, 0x54}, 0},
    {0xFF, 5, {0x77, 0x01, 0x00, 0x00, 0x00}, 0},
    {0x11, 0, {}, 120},
    {0x3A, 1, {0x66}, 0},
    {0x36, 1, {0x00}, 0},
    {0x35, 1, {0x00}, 0},
    {0x29, 0, {}, 0},
};


// RGB timing. Pixel clock 8 MHz (not the vendor 16/18 MHz): halves the DMA
// demand on the PSRAM bus so the picture does not flicker or creep under
// Wi-Fi load. Horizontal timing is shared, vertical timing differs per panel.
constexpr uint32_t kPclkHz = 8 * 1000 * 1000;
constexpr uint32_t kHsyncPulse = 8;
constexpr uint32_t kHsyncBack = 10;
constexpr uint32_t kHsyncFront = 50;
constexpr uint32_t kVsyncFront = 8;
#if ZO_ST7701_PANEL == ZO_ST7701_PANEL_WAVESHARE_28C
constexpr uint32_t kVsyncPulse = 2;
constexpr uint32_t kVsyncBack = 18;
constexpr const InitCommand* kInit = kInitWaveshare28C;
constexpr size_t kInitCount = sizeof(kInitWaveshare28C) / sizeof(kInitWaveshare28C[0]);
constexpr const char* kPanelName = "Waveshare 2.8C";
#elif ZO_ST7701_PANEL == ZO_ST7701_PANEL_WAVESHARE_21
constexpr uint32_t kVsyncPulse = 3;
constexpr uint32_t kVsyncBack = 8;
constexpr const InitCommand* kInit = kInitWaveshare21;
constexpr size_t kInitCount = sizeof(kInitWaveshare21) / sizeof(kInitWaveshare21[0]);
constexpr const char* kPanelName = "Waveshare 2.1";
#else
#error "Unknown ZO_ST7701_PANEL"
#endif

constexpr uint32_t kBacklightPwmFreq = 20000;
constexpr uint8_t kBacklightPwmBits = 10;

Tca9554 gExpander;
spi_device_handle_t gSpi = nullptr;
esp_lcd_panel_handle_t gPanel = nullptr;

// 9-bit SPI framing: 1 command bit (0 = command, 1 = data) + 8 "address" bits.
void spiWrite(bool isData, uint8_t value) {
  spi_transaction_t t = {};
  t.cmd = isData ? 1 : 0;
  t.addr = value;
  t.length = 0;
  spi_device_transmit(gSpi, &t);
}

}  // namespace

bool St7701Panel::begin(uint16_t width, uint16_t height, int backlightPin) {
  width_ = width;
  height_ = height;
  backlightPin_ = backlightPin;

  if (!initExpander() || !initCommandSpi()) {
    return false;
  }
  sendInitSequence();
  if (!initRgbPanel()) {
    return false;
  }

  if (backlightPin_ >= 0) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(backlightPin_, kBacklightPwmFreq, kBacklightPwmBits);
#else
    ledcSetup(0, kBacklightPwmFreq, kBacklightPwmBits);
    ledcAttachPin(backlightPin_, 0);
#endif
    setBacklight(100);
  }
  ZO_LOGI("ST7701 (%s) ready %ux%u, fb=%p", kPanelName, width_, height_, fb_);
  return true;
}

void St7701Panel::setBacklight(uint8_t percent) {
  if (backlightPin_ < 0) {
    return;
  }
  if (percent > 100) {
    percent = 100;
  }
  const uint32_t duty = static_cast<uint32_t>(percent) * ((1u << kBacklightPwmBits) - 1) / 100;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(backlightPin_, duty);
#else
  ledcWrite(0, duty);
#endif
}

bool St7701Panel::initExpander() {
  Wire.begin(kPinI2cSda, kPinI2cScl, 400000);
  // Everything high except the buzzer: a high EXIO8 makes the board beep.
  const uint8_t initial = static_cast<uint8_t>(0xFF & ~(1u << (kExioBuzzer - 1)));
  if (!gExpander.begin(kTcaAddress, initial)) {
    return false;
  }
  // Panel hardware reset via EXIO1.
  gExpander.setPin(kExioLcdRst, false);
  delay(10);
  gExpander.setPin(kExioLcdRst, true);
  delay(50);
  return true;
}

bool St7701Panel::initCommandSpi() {
  spi_bus_config_t bus = {};
  bus.mosi_io_num = kPinSpiMosi;
  bus.miso_io_num = -1;
  bus.sclk_io_num = kPinSpiClk;
  bus.quadwp_io_num = -1;
  bus.quadhd_io_num = -1;
  bus.max_transfer_sz = 64;
  esp_err_t err = spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO);
  if (err != ESP_OK) {
    ZO_LOGE("ST7701: spi_bus_initialize failed (0x%x)", err);
    return false;
  }

  spi_device_interface_config_t dev = {};
  dev.command_bits = 1;
  dev.address_bits = 8;
  dev.mode = 0;
  dev.clock_speed_hz = 40 * 1000 * 1000;
  dev.spics_io_num = -1;  // CS is EXIO3 on the expander
  dev.queue_size = 1;
  err = spi_bus_add_device(SPI2_HOST, &dev, &gSpi);
  if (err != ESP_OK) {
    ZO_LOGE("ST7701: spi_bus_add_device failed (0x%x)", err);
    return false;
  }
  return true;
}

void St7701Panel::sendInitSequence() {
  gExpander.setPin(kExioLcdCs, false);
  delay(10);
  for (size_t i = 0; i < kInitCount; ++i) {
    const InitCommand& c = kInit[i];
    spiWrite(false, c.cmd);
    for (uint8_t b = 0; b < c.len; ++b) {
      spiWrite(true, c.data[b]);
    }
    if (c.delayMs > 0) {
      delay(c.delayMs);
    }
  }
  gExpander.setPin(kExioLcdCs, true);
  delay(10);

  // The command SPI is only needed for the init sequence; free the bus.
  spi_bus_remove_device(gSpi);
  gSpi = nullptr;
  spi_bus_free(SPI2_HOST);
}

bool St7701Panel::initRgbPanel() {
  esp_lcd_rgb_panel_config_t rgb = {};
  rgb.clk_src = LCD_CLK_SRC_DEFAULT;
  rgb.timings.pclk_hz = kPclkHz;
  rgb.timings.h_res = width_;
  rgb.timings.v_res = height_;
  rgb.timings.hsync_pulse_width = kHsyncPulse;
  rgb.timings.hsync_back_porch = kHsyncBack;
  rgb.timings.hsync_front_porch = kHsyncFront;
  rgb.timings.vsync_pulse_width = kVsyncPulse;
  rgb.timings.vsync_back_porch = kVsyncBack;
  rgb.timings.vsync_front_porch = kVsyncFront;
  rgb.timings.flags.pclk_active_neg = false;
  rgb.data_width = 16;
  rgb.bits_per_pixel = 16;
  rgb.num_fbs = 1;
  // Bounce buffers in internal SRAM: the DMA never reads PSRAM directly, which
  // keeps the picture stable under PSRAM contention. fb size must be divisible
  // by 2 * bounce size: 480*480 / (2 * 4800) = 24.
  rgb.bounce_buffer_size_px = 10 * width_;
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 3, 0)
  rgb.dma_burst_size = 64;
#else
  rgb.psram_trans_align = 64;
#endif
  rgb.hsync_gpio_num = kPinHsync;
  rgb.vsync_gpio_num = kPinVsync;
  rgb.de_gpio_num = kPinDe;
  rgb.pclk_gpio_num = kPinPclk;
  rgb.disp_gpio_num = -1;
  for (int i = 0; i < 16; ++i) {
    rgb.data_gpio_nums[i] = kPinData[i];
  }
  rgb.flags.fb_in_psram = true;

  esp_err_t err = esp_lcd_new_rgb_panel(&rgb, &gPanel);
  if (err != ESP_OK || gPanel == nullptr) {
    gPanel = nullptr;
    ZO_LOGE("ST7701: esp_lcd_new_rgb_panel failed (0x%x) - is OPI PSRAM enabled?", err);
    return false;
  }
  esp_lcd_panel_reset(gPanel);
  esp_lcd_panel_init(gPanel);

  void* fb = nullptr;
  err = esp_lcd_rgb_panel_get_frame_buffer(gPanel, 1, &fb);
  if (err != ESP_OK || fb == nullptr) {
    ZO_LOGE("ST7701: no framebuffer (0x%x)", err);
    return false;
  }
  fb_ = static_cast<uint16_t*>(fb);
  return true;
}

}  // namespace zivyobraz::display::st7701

#endif  // ZO_DISPLAY_BACKEND == ZO_BACKEND_ST7701_RGB
