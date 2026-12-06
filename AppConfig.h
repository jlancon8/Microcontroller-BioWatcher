/*
 * AppConfig.h
 *
 * central configuration of the firmware: server, wiring, location,
 * device information and every timing used by the other files.
 * nothing is hardcoded elsewhere, change values here only.
 * wifi credentials live in secrets.h (not committed to git).
 */
#pragma once

#include "secrets.h"

// tcp server (default values, the machine running the central server)
#define SERVER_IP "10.188.119.251"
#define SERVER_PORT 5000

// serial monitor
#define SERIAL_BAUD_RATE 115200

// i2c wiring
#define I2C_SDA_PIN 22
#define I2C_SCL_PIN 19
#define BME280_I2C_ADDRESS 0x76
#define SCD40_I2C_ADDRESS 0x62

// location used during the first registration
#define DEVICE_LATITUDE 47.64
#define DEVICE_LONGITUDE 6.86

// default measurement interval in milliseconds (overridden by the server config)
#define MEASURE_INTERVAL_MS 60000

// bounds accepted for the send interval received from the server (seconds)
#define MAX_SEND_INTERVAL_SECONDS 86400

// device information sent to the server
#define DEVICE_TYPE "esp32"
#define SENSOR_LIST "bme280 scd40"

// network timings (milliseconds)
#define WIFI_CONNECT_TIMEOUT_MS 15000
#define WIFI_RETRY_INTERVAL_MS 10000
#define SERVER_RETRY_INTERVAL_MS 5000
#define CONFIG_REFRESH_INTERVAL_MS 60000
#define SERVER_RESPONSE_TIMEOUT_MS 10000

// sensor timings (milliseconds)
#define SENSOR_RETRY_INTERVAL_MS 30000
#define CO2_RETRY_INTERVAL_MS 1000