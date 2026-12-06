#pragma once

#include "secrets.h"

#define SERVER_IP "10.188.119.251"
#define SERVER_PORT 5000

// i2c wiring
#define I2C_SDA_PIN 22
#define I2C_SCL_PIN 19
#define BME280_I2C_ADDRESS 0x76

// location used during the first registration
#define DEVICE_LATITUDE 47.64
#define DEVICE_LONGITUDE 6.86

// measurement interval in milliseconds
#define MEASURE_INTERVAL_MS 60000

// device information sent to the server
#define DEVICE_TYPE "esp32"
#define SENSOR_LIST "bme280 scd40"
