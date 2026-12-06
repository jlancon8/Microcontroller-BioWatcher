/*
 * Microcontroller-BioWatcher.ino
 *
 * main sketch of the biowatcher esp32 firmware.
 * setup(): starts the serial port, the i2c bus, the sensors and the network client.
 * loop(): keeps the network alive, retries failed sensors, and at each send
 * interval reads the sensors and sends the measurements to the server.
 * all settings are in AppConfig.h.
 */
#include <Arduino.h>
#include <Wire.h>
#include "AppConfig.h"
#include "BME280Sensor.h"
#include "SCD40Sensor.h"
#include "BioWatcherClient.h"

BME280Sensor bmeSensor;
SCD40Sensor scd40Sensor;
BioWatcherClient bioWatcher;

unsigned long lastMeasureAt = 0;
unsigned long lastSensorRetryAt = 0;
unsigned long lastCo2AttemptAt = 0;

// true while a co2 measurement still has to be sent for the current interval
bool co2Pending = false;

// start both sensors, a failure is only logged (retried later by retrySensors)
void initSensors() {
    if (!bmeSensor.begin()) {
        Serial.println("bme280 initialization failed");
    }

    if (!scd40Sensor.begin()) {
        Serial.println("scd40 initialization failed");
    }
}

// try again to start the sensors that failed at boot
void retrySensors() {
    if (bmeSensor.isReady() && scd40Sensor.isReady()) {
        return;
    }

    if (millis() - lastSensorRetryAt < SENSOR_RETRY_INTERVAL_MS) {
        return;
    }

    lastSensorRetryAt = millis();

    if (!bmeSensor.isReady()) {
        bmeSensor.begin();
    }

    if (!scd40Sensor.isReady()) {
        scd40Sensor.begin();
    }
}

// read the bme280 and send temperature, humidity and pressure
void sendBmeMeasurements() {
    float temperature = 0.0f;
    float humidity = 0.0f;
    float pressureHpa = 0.0f;

    if (!bmeSensor.read(temperature, humidity, pressureHpa)) {
        return;
    }

    bioWatcher.sendMeasurement("temperature", temperature);
    bioWatcher.sendMeasurement("humidity", humidity);
    bioWatcher.sendMeasurement("pressure", pressureHpa);
}

// read the scd40 and send co2, returns true once the measurement is done
// (false if the sensor had no new data yet, the caller will try again)
bool sendCo2Measurement() {
    uint16_t co2 = 0;
    float scdTemperature = 0.0f;
    float scdHumidity = 0.0f;

    if (!scd40Sensor.read(co2, scdTemperature, scdHumidity)) {
        return false;
    }

    bioWatcher.sendMeasurement("co2", static_cast<float>(co2));
    return true;
}

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);
    delay(500);

    Serial.println();
    Serial.println("biowatcher starting");

    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

    initSensors();

    bioWatcher.begin();
}

void loop() {
    bioWatcher.loop();
    retrySensors();

    if (!bioWatcher.isConnected()) {
        delay(50);
        return;
    }

    const unsigned long now = millis();

    // new send interval reached
    if (now - lastMeasureAt >= bioWatcher.getSendIntervalMs()) {
        lastMeasureAt = now;
        sendBmeMeasurements();
        co2Pending = true;
    }

    // the scd40 only has a new value every ~5 s, so retry until it is ready
    if (co2Pending && now - lastCo2AttemptAt >= CO2_RETRY_INTERVAL_MS) {
        lastCo2AttemptAt = now;

        if (sendCo2Measurement()) {
            co2Pending = false;
        }
    }

    delay(10);
}