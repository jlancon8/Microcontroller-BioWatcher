/*
 * BME280Sensor.h
 *
 * small wrapper around the adafruit bme280 library.
 * reads temperature (°C), humidity (%) and pressure (hPa) on the i2c bus.
 */
#pragma once

#include <Arduino.h>
#include <Adafruit_BME280.h>

class BME280Sensor {
public:
  bool begin();
  bool read(float &temperatureC, float &humidityPercent, float &pressureHpa);
  bool isReady() const { return ready; }

private:
  Adafruit_BME280 sensor;
  bool ready = false;
};