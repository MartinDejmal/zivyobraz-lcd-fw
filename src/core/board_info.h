#pragma once

#include <Arduino.h>

namespace zivyobraz::core {

// Internal chip temperature in degrees C.
float cpuTemperature();

// Battery / supply voltage in volts, or a negative value when the board has no
// voltage divider (ZO_BAT_ADC_PIN not defined in the board header).
float batteryVoltage();

// Reset reason as the original zivyobraz-fw reports it ("poweron", "software", ...).
const char* resetReasonString();

}  // namespace zivyobraz::core
