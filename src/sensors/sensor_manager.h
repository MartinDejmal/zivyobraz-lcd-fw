#pragma once

#include <Arduino.h>

namespace zivyobraz::sensors {

// I2C environment sensors as in zivyobraz-fw 3.2: SHT40/41/45, BME280, SCD40/41, STCC4.
// The first one found is used. Enabled on boards whose header defines ZO_I2C_SDA/ZO_I2C_SCL.
//
// Difference to the e-ink firmware: the LCD firmware never sleeps, so CO2 sensors
// run in continuous mode and poll() only picks up the latest value - nothing blocks
// (the e-ink firmware waits up to 35 s for a single-shot CO2 reading).
class SensorManager {
 public:
  void begin();
  void poll();  // call from loop(); rate-limited internally

  bool hasData() const { return valid_; }
  const char* typeName() const;
  // JSON array for the request body, e.g. [{"type":"SHT4X","temp":21.53,"hum":41}],
  // or an empty string when there is no valid reading.
  String jsonArray() const;

 private:
  enum class Type : uint8_t { None, Sht4x, Bme280, Scd4x, Stcc4 };

  Type detect();
  bool read();

  Type type_{Type::None};
  uint8_t sht4xAddress_{0};
  bool valid_{false};
  float temperature_{0.0f};
  int humidity_{0};
  int third_{0};  // pressure (hPa) for BME280, CO2 (ppm) for SCD4x/STCC4
  uint32_t lastPollMs_{0};
};

SensorManager& sensorManager();

}  // namespace zivyobraz::sensors
