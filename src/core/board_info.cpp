#include "board_info.h"

#include <esp_system.h>

#include "board.h"

namespace zivyobraz::core {

float cpuTemperature() {
  return temperatureRead();
}

float batteryVoltage() {
#if defined(ZO_BAT_ADC_PIN) && defined(ZO_BAT_DIVIDER)
  uint32_t sumMv = 0;
  constexpr int kSamples = 8;
  for (int i = 0; i < kSamples; ++i) {
    sumMv += analogReadMilliVolts(ZO_BAT_ADC_PIN);
  }
  return (static_cast<float>(sumMv) / kSamples) * static_cast<float>(ZO_BAT_DIVIDER) / 1000.0f;
#else
  return -1.0f;
#endif
}

const char* resetReasonString() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:
      return "poweron";
    case ESP_RST_EXT:
      return "external";
    case ESP_RST_SW:
      return "software";
    case ESP_RST_PANIC:
      return "panic";
    case ESP_RST_INT_WDT:
      return "int_watchdog";
    case ESP_RST_TASK_WDT:
      return "task_watchdog";
    case ESP_RST_WDT:
      return "watchdog";
    case ESP_RST_DEEPSLEEP:
      return "deepsleep";
    case ESP_RST_BROWNOUT:
      return "brownout";
    case ESP_RST_SDIO:
      return "sdio";
    default:
      return "unknown";
  }
}

}  // namespace zivyobraz::core
