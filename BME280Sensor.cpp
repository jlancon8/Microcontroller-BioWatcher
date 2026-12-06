#include "BME280Sensor.h"
#include "AppConfig.h"

bool BME280Sensor::begin() {
  ready = sensor.begin(BME280_I2C_ADDRESS, &Wire);
  if (!ready) {
    Serial.println("could not find bme280 at address 0x76");
  } else {
    Serial.println("bme280 ready");
  }
  return ready;
}

bool BME280Sensor::read(float &temperatureC, float &humidityPercent, float &pressurePa) {
  if (!ready) {
    return false;
  }

  temperatureC = sensor.readTemperature();
  humidityPercent = sensor.readHumidity();
  pressurePa = sensor.readPressure();

  if (isnan(temperatureC) || isnan(humidityPercent) || isnan(pressurePa)) {
    Serial.println("invalid bme280 reading");
    return false;
  }

  return true;
}
