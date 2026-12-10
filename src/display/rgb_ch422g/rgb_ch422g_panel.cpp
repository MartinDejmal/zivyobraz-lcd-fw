#include "board.h"

#if ZO_DISPLAY_BACKEND == ZO_BACKEND_RGB_CH422G

#include "rgb_ch422g_panel.h"

#include <Wire.h>
#include <esp_idf_version.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_rgb.h>

#include "ch422g.h"
#include "diagnostics/log.h"

#if !defined(ZO_RGB_HSYNC) || !defined(ZO_RGB_DATA) || !defined(ZO_RGB_PCLK_HZ)
#error "RGB_CH422G board header must define ZO_RGB_* pins and timing"
#endif
#if !defined(ZO_EXIO_BL) || !defined(ZO_EXIO_LCD_RST)
#error "RGB_CH422G board header must define ZO_EXIO_BL and ZO_EXIO_LCD_RST"
#endif
#if !defined(ZO_I2C_SDA) || !defined(ZO_I2C_SCL)
#error "RGB_CH422G board header must define ZO_I2C_SDA / ZO_I2C_SCL (expander bus)"
#endif

namespace zivyobraz::display::rgb_ch422g {

namespace {
Ch422g gExpander;
esp_lcd_panel_handle_t gPanel = nullptr;
constexpr int kData[16] = ZO_RGB_DATA;
}  // namespace

bool RgbCh422gPanel::begin(uint16_t width, uint16_t height, int backlightPin) {
  (void)backlightPin;  // backlight is ZO_EXIO_BL on the expander
  width_ = width;
  height_ = height;

  // Expander first, everything low: panel and touch held in reset, backlight off.
  Wire.begin(ZO_I2C_SDA, ZO_I2C_SCL, 400000);
  delay(50);
  expanderOk_ = gExpander.begin(0x00);
#ifdef ZO_EXIO_SD_CS
  gExpander.setPin(ZO_EXIO_SD_CS, true);  // TF card not selected
#endif
#ifdef ZO_EXIO_USB_SEL
  gExpander.setPin(ZO_EXIO_USB_SEL, false);  // keep GPIO19/20 on native USB
#endif
  // Panel reset pulse (active low).
  gExpander.setPin(ZO_EXIO_LCD_RST, false);
  delay(10);
  gExpander.setPin(ZO_EXIO_LCD_RST, true);
  delay(50);
  if (!expanderOk_) {
    ZO_LOGW("CH422G did not answer - is this the right board? Trying the panel anyway");
  }

  esp_lcd_rgb_panel_config_t rgb = {};
  rgb.clk_src = LCD_CLK_SRC_DEFAULT;
  rgb.timings.pclk_hz = ZO_RGB_PCLK_HZ;
  rgb.timings.h_res = width_;
  rgb.timings.v_res = height_;
  rgb.timings.hsync_pulse_width = ZO_RGB_HSYNC_PULSE;
  rgb.timings.hsync_back_porch = ZO_RGB_HSYNC_BACK;
  rgb.timings.hsync_front_porch = ZO_RGB_HSYNC_FRONT;
  rgb.timings.vsync_pulse_width = ZO_RGB_VSYNC_PULSE;
  rgb.timings.vsync_back_porch = ZO_RGB_VSYNC_BACK;
  rgb.timings.vsync_front_porch = ZO_RGB_VSYNC_FRONT;
  rgb.timings.flags.pclk_active_neg = ZO_RGB_PCLK_ACTIVE_NEG;
  rgb.data_width = 16;
  rgb.bits_per_pixel = 16;
  rgb.num_fbs = 1;
  // fb size must be divisible by 2 * bounce size: 800*480 / (2 * 8000) = 24.
  rgb.bounce_buffer_size_px = static_cast<size_t>(ZO_RGB_BOUNCE_LINES) * width_;
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 3, 0)
  rgb.dma_burst_size = 64;
#else
  rgb.psram_trans_align = 64;
#endif
  rgb.hsync_gpio_num = ZO_RGB_HSYNC;
  rgb.vsync_gpio_num = ZO_RGB_VSYNC;
  rgb.de_gpio_num = ZO_RGB_DE;
  rgb.pclk_gpio_num = ZO_RGB_PCLK;
  rgb.disp_gpio_num = -1;
  for (int i = 0; i < 16; ++i) {
    rgb.data_gpio_nums[i] = kData[i];
  }
  rgb.flags.fb_in_psram = true;

  esp_err_t err = esp_lcd_new_rgb_panel(&rgb, &gPanel);
  if (err != ESP_OK || gPanel == nullptr) {
    gPanel = nullptr;
    ZO_LOGE("RGB panel: esp_lcd_new_rgb_panel failed (0x%x) - is OPI PSRAM enabled?", err);
    return false;
  }
  esp_lcd_panel_reset(gPanel);
  esp_lcd_panel_init(gPanel);

  void* fb = nullptr;
  err = esp_lcd_rgb_panel_get_frame_buffer(gPanel, 1, &fb);
  if (err != ESP_OK || fb == nullptr) {
    ZO_LOGE("RGB panel: no framebuffer (0x%x)", err);
    return false;
  }
  fb_ = static_cast<uint16_t*>(fb);

  // The backlight stays off here: the framebuffer still holds random PSRAM
  // content. The display clears it and then switches the backlight on.
  ZO_LOGI("RGB panel %ux%u ready (CH422G %s), fb=%p", width_, height_,
          expanderOk_ ? "ok" : "missing", fb_);
  return true;
}

void RgbCh422gPanel::setBacklight(uint8_t percent) {
  gExpander.setPin(ZO_EXIO_BL, percent > 0);
}

void RgbCh422gPanel::maintain() {
  if (expanderOk_) {
    gExpander.verify();
  }
}

}  // namespace zivyobraz::display::rgb_ch422g

#endif  // ZO_DISPLAY_BACKEND == ZO_BACKEND_RGB_CH422G
