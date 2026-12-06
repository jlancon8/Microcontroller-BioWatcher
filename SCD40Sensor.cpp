/*
 * SCD40Sensor.cpp
 *
 * starts the periodic measurement of the scd40 and reads co2, temperature
 * and humidity once the sensor reports that a measurement is ready.
 */
#include "SCD40Sensor.h"
#include "AppConfig.h"
#include <Wire.h>

bool SCD40Sensor::begin() {
  sensor.begin(Wire, SCD40_I2C_ADDRESS);

  // the sensor may still be measuring after a soft reboot, so stop it first
  uint16_t error = sensor.stopPeriodicMeasurement();
  if (error) {
    Serial.print("scd40 stop command returned: ");
    Serial.println(error);
  }

  delay(500);

  error = sensor.startPeriodicMeasurement();
  if (error) {
    Serial.print("scd40 start command failed: ");
    Serial.println(error);
    ready = false;
    return false;
  }

  ready = true;
  Serial.println("scd40 periodic measurement started");
  return true;
}

bool SCD40Sensor::read(uint16_t &co2ppm, float &temperatureC, float &humidityPercent) {
  if (!ready) {
    return false;
  }

  bool dataReady = false;
  uint16_t error = sensor.getDataReadyStatus(dataReady);
  if (error) {
    Serial.print("scd40 data-ready check failed: ");
    Serial.println(error);
    return false;
  }

  // no new measurement yet, the caller can simply try again later
  if (!dataReady) {
    return false;
  }

  error = sensor.readMeasurement(co2ppm, temperatureC, humidityPercent);
  if (error) {
    Serial.print("scd40 read failed: ");
    Serial.println(error);
    return false;
  }

  // a co2 value of 0 means the measurement is invalid
  if (co2ppm == 0) {
    return false;
  }

  return true;
}