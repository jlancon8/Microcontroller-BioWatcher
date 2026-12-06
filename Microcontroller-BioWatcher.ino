
#include <Arduino.h>
#include "AppConfig.h"
#include "BME280Sensor.h"
#include "SCD40Sensor.h"
#include "BioWatcherClient.h"

BME280Sensor bmeSensor;
SCD40Sensor scd40Sensor;
BioWatcherClient bioWatcher;

unsigned long lastMeasureAt = 0;

void setup() {
    Serial.begin(115200);
    delay(500);

    Serial.println();
    Serial.println("biowatcher starting");

    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

    if (!bmeSensor.begin()) {
        Serial.println("bme280 initialization failed");
    }

    if (!scd40Sensor.begin()) {
        Serial.println("scd40 initialization failed");
    }

    bioWatcher.begin();
}

void loop() {
    bioWatcher.loop();

    if (!bioWatcher.isConnected()) {
        delay(50);
        return;
    }

    const unsigned long now = millis();

    if (now - lastMeasureAt >= bioWatcher.getSendIntervalMs()) {
        lastMeasureAt = now;

        float temperature = 0.0f;
        float humidity = 0.0f;
        float pressure = 0.0f;

        if (bmeSensor.read(temperature, humidity, pressure)) {
            bioWatcher.sendMeasurement("temperature", temperature);
            bioWatcher.sendMeasurement("humidity", humidity);
            bioWatcher.sendMeasurement("pressure", pressure);
        }

        uint16_t co2 = 0;
        float scdTemperature = 0.0f;
        float scdHumidity = 0.0f;

        if (scd40Sensor.read(co2, scdTemperature, scdHumidity)) {
            bioWatcher.sendMeasurement(
                "co2",
                static_cast<float>(co2)
            );
        }
    }

    delay(10);
}
