/*
 * SCD40Sensor.h
 *
 * small wrapper around the sensirion scd4x library.
 * the sensor runs in periodic mode (a new measurement every ~5 s),
 * read() returns false while no new measurement is available.
 */
#pragma once

#include <Arduino.h>
#include <SensirionI2cScd4x.h>

class SCD40Sensor {
public:
  bool begin();
  bool read(uint16_t &co2ppm, float &temperatureC, float &humidityPercent);
  bool isReady() const { return ready; }

private:
  SensirionI2cScd4x sensor;
  bool ready = false;
};