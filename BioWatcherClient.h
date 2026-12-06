/*
 * BioWatcherClient.h
 *
 * wifi + tcp client of the biowatcher central server.
 * - connects to the access point and to the server (with automatic retries)
 * - registers the device (AUTOREGISTER) and keeps its key in flash
 * - fetches the send interval from the server (GETCONFIG) and keeps it in flash
 * - sends measurements (STOREMEASURE)
 * call begin() once in setup() and loop() as often as possible.
 */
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

    // flash storage (preferences)
    void loadSettings();
    bool saveDeviceKey(const String &key);
    bool clearDeviceKey();
    void saveSendInterval(uint32_t seconds);

    // connections
    bool connectWiFi();
    bool connectServer();

    // registration
    bool registerDevice();
    String buildRegisterCommand();
    bool extractDeviceKey(const String &response, String &key);

    // configuration
    bool refreshConfig();
    bool requestConfig(String &response);
    bool recoverFromInvalidKey(String &response);
    bool applyConfigResponse(const String &response);
    bool parseInterval(const String &response, uint32_t &seconds);

    // low level protocol
    bool sendCommand(const String &command, String &response);
    bool readLine(String &response, uint32_t timeoutMs);
};