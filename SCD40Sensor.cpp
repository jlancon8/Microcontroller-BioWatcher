#include "SCD40Sensor.h"
#include <Wire.h>

bool SCD40Sensor::begin() {
  sensor.begin(Wire, 0x62);
  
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

  if (!dataReady) {
    return false;
  }

  error = sensor.readMeasurement(co2ppm, temperatureC, humidityPercent);
  if (error) {
    Serial.print("scd40 read failed: ");
    Serial.println(error);
    return false;
  }

  if (co2ppm == 0) {
    return false;
  }

  return true;
}
