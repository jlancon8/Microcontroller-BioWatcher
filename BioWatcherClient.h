
#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>

class BioWatcherClient {
public:
    void begin();
    void loop();
    bool isConnected();
    bool sendMeasurement(const char *type, float value);


    uint32_t getSendIntervalMs();

private:
    WiFiClient client;
    String deviceKey;

    uint32_t sendIntervalSeconds = 60;

    unsigned long lastWifiAttempt = 0;
    unsigned long lastServerAttempt = 0;
    unsigned long lastConfigAttempt = 0;

    bool connectWiFi();
    bool connectServer();
    bool registerDevice();
    bool refreshConfig();
    bool clearDeviceKey();

    bool sendCommand(const String &command, String &response);
    bool readLine(String &response, uint32_t timeoutMs);
};
