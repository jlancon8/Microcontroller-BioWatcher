#pragma once

#include <Arduino.h>
#include <Adafruit_BME280.h>

class BME280Sensor {
public:
  bool begin();
  bool read(float &temperatureC, float &humidityPercent, float &pressurePa);

private:
  Adafruit_BME280 sensor;
  bool ready = false;
};
