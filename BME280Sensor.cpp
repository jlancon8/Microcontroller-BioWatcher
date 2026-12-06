/*
 * BME280Sensor.cpp
 *
 * initialises the bme280 and returns validated readings (pressure converted from pa to hpa).
 * a reading containing nan is rejected so it is never sent to the server.
 */
#include "BME280Sensor.h"
#include "AppConfig.h"
#include <Wire.h>

bool BME280Sensor::begin() {
  ready = sensor.begin(BME280_I2C_ADDRESS, &Wire);

  if (!ready) {
    Serial.print("could not find bme280 at address 0x");
    Serial.println(BME280_I2C_ADDRESS, HEX);
  } else {
    Serial.println("bme280 ready");
  }

  return ready;
}

bool BME280Sensor::read(float &temperatureC, float &humidityPercent, float &pressureHpa) {
  if (!ready) {
    return false;
  }

  temperatureC = sensor.readTemperature();
  humidityPercent = sensor.readHumidity();
  pressureHpa = sensor.readPressure() / 100.0f; // the library returns pa, the server expects hpa

  if (isnan(temperatureC) || isnan(humidityPercent) || isnan(pressureHpa)) {
    Serial.println("invalid bme280 reading");
    return false;
  }

  return true;
}