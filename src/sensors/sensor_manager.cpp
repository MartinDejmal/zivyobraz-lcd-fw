#include "sensor_manager.h"

#include "board.h"
#include "diagnostics/log.h"

#if defined(ZO_I2C_SDA) && defined(ZO_I2C_SCL)
#define ZO_HAS_SENSORS 1
#include <Adafruit_BME280.h>
#include <SensirionI2cSht4x.h>
#include <SensirionI2cStcc4.h>
#include <SparkFun_SCD4x_Arduino_Library.h>
#include <Wire.h>
#else
#define ZO_HAS_SENSORS 0
#endif

namespace zivyobraz::sensors {

namespace {
constexpr uint32_t kPollIntervalMs = 10000;
#if ZO_HAS_SENSORS
SensirionI2cSht4x gSht4;
Adafruit_BME280 gBme;
SCD4x gScd4(SCD4x_SENSOR_SCD41);
SensirionI2cStcc4 gStcc4;
#endif
}  // namespace

SensorManager& sensorManager() {
  static SensorManager instance;
  return instance;
}

void SensorManager::begin() {
#if ZO_HAS_SENSORS
  // Wire may already run on these pins (ST7701 boards share the bus with the
  // display's I/O expander) - begin() is then a no-op, which is what we want.
  Wire.begin(ZO_I2C_SDA, ZO_I2C_SCL);
  type_ = detect();
  if (type_ == Type::None) {
    ZO_LOGI("Sensors: none found on I2C SDA=%d SCL=%d", ZO_I2C_SDA, ZO_I2C_SCL);
    return;
  }
  ZO_LOGI("Sensors: %s found", typeName());
  lastPollMs_ = millis() - kPollIntervalMs;  // first poll() reads right away
#else
  ZO_LOGI("Sensors: board has no I2C sensor bus configured");
#endif
}

void SensorManager::poll() {
#if ZO_HAS_SENSORS
  if (type_ == Type::None) {
    return;
  }
  const uint32_t now = millis();
  if (now - lastPollMs_ < kPollIntervalMs) {
    return;
  }
  lastPollMs_ = now;
  if (read()) {
    valid_ = true;
  }
#endif
}

const char* SensorManager::typeName() const {
  switch (type_) {
    case Type::Sht4x:
      return "SHT4X";
    case Type::Bme280:
      return "BME280";
    case Type::Scd4x:
      return "SCD4X";
    case Type::Stcc4:
      return "STCC4";
    default:
      return "NONE";
  }
}

String SensorManager::jsonArray() const {
  if (!valid_ || type_ == Type::None) {
    return String();
  }
  String json = F("[{\"type\":\"");
  json += typeName();
  json += F("\",\"temp\":");
  json += String(temperature_, 2);
  json += F(",\"hum\":");
  json += humidity_;
  if (type_ == Type::Bme280) {
    json += F(",\"pres\":");
    json += third_;
  } else if (type_ == Type::Scd4x || type_ == Type::Stcc4) {
    json += F(",\"co2\":");
    json += third_;
  }
  json += F("}]");
  return json;
}

SensorManager::Type SensorManager::detect() {
#if ZO_HAS_SENSORS
  // Same order as zivyobraz-fw: SHT4x, BME280, SCD4x, STCC4. A missing device can
  // make one address check slow, so give up on the SHT4x scan after 500 ms.
  const uint32_t start = millis();
  const uint8_t shtAddrs[] = {0x44, 0x45, 0x46};
  for (uint8_t addr : shtAddrs) {
    gSht4.begin(Wire, addr);
    uint32_t serial = 0;
    if (gSht4.serialNumber(serial) == 0) {
      sht4xAddress_ = addr;
      return Type::Sht4x;
    }
    if (millis() - start > 500) {
      ZO_LOGW("Sensors: I2C scan timeout, skipping detection");
      return Type::None;
    }
  }
  if (gBme.begin()) {
    return Type::Bme280;
  }
  // Periodic measurement (new value every 5 s), automatic self-calibration on.
  if (gScd4.begin(true, true, false)) {
    return Type::Scd4x;
  }
  gStcc4.begin(Wire, STCC4_I2C_ADDR_64);
  uint32_t productId = 0;
  uint64_t serial = 0;
  if (gStcc4.getProductId(productId, serial) == 0) {
    gStcc4.exitSleepMode();
    delay(50);
    if (gStcc4.startContinuousMeasurement() == 0) {
      return Type::Stcc4;
    }
    ZO_LOGW("Sensors: STCC4 found but continuous measurement did not start");
  }
#endif
  return Type::None;
}

bool SensorManager::read() {
#if ZO_HAS_SENSORS
  switch (type_) {
    case Type::Sht4x: {
      gSht4.begin(Wire, sht4xAddress_);
      float t = 0.0f;
      float h = 0.0f;
      if (gSht4.measureLowestPrecision(t, h) != 0) {
        ZO_LOGW("Sensors: SHT4x read failed");
        return false;
      }
      temperature_ = t;
      humidity_ = static_cast<int>(h);
      return true;
    }
    case Type::Bme280:
      temperature_ = gBme.readTemperature();
      humidity_ = static_cast<int>(gBme.readHumidity());
      third_ = static_cast<int>(gBme.readPressure() / 100.0f);
      return true;
    case Type::Scd4x:
      if (!gScd4.readMeasurement()) {
        return false;  // no fresh sample yet (every 5 s) - keep the last one
      }
      temperature_ = gScd4.getTemperature();
      humidity_ = static_cast<int>(gScd4.getHumidity());
      third_ = gScd4.getCO2();
      return true;
    case Type::Stcc4: {
      int16_t co2 = 0;
      float t = 0.0f;
      float h = 0.0f;
      uint16_t status = 0;
      if (gStcc4.readMeasurement(co2, t, h, status) != 0) {
        return false;
      }
      temperature_ = t;
      humidity_ = static_cast<int>(h);
      third_ = co2;
      return true;
    }
    default:
      return false;
  }
#else
  return false;
#endif
}

}  // namespace zivyobraz::sensors
