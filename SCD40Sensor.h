#pragma once

#include <Arduino.h>
#include <SensirionI2cScd4x.h>

class SCD40Sensor {
public:
  bool begin();
  bool read(uint16_t &co2ppm, float &temperatureC, float &humidityPercent);

private:
  SensirionI2cScd4x sensor;
  bool ready = false;
};
