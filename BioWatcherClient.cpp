/*
 * BioWatcherClient.cpp
 *
 * implementation of the wifi/tcp client, see BioWatcherClient.h.
 * protocol: one text command per line, one text response per line.
 *   AUTOREGISTER <type> <sensors> <longitude> <latitude>  ->  OK ...,<key>
 *   GETCONFIG <key>                                       ->  OK interval:<seconds>
 *   STOREMEASURE <type> <value> <key>                     ->  OK
 */
#include "BioWatcherClient.h"
#include "AppConfig.h"
#include <Preferences.h>

static const char *PREFERENCES_NAMESPACE = "biowatcher";
static const char *PREFERENCES_KEY = "device_key";
static const char *PREFERENCES_INTERVAL_KEY = "sendInterval";

static const uint32_t DEFAULT_SEND_INTERVAL_SECONDS = MEASURE_INTERVAL_MS / 1000;

// ---------------------------------------------------------------------------
// public
// ---------------------------------------------------------------------------

void BioWatcherClient::begin() {
    loadSettings();

    connectWiFi();

    if (WiFi.status() == WL_CONNECTED) {
        connectServer();
    }
}

void BioWatcherClient::loop() {
    if (WiFi.status() != WL_CONNECTED) {
        if (millis() - lastWifiAttempt >= WIFI_RETRY_INTERVAL_MS) {
            connectWiFi();
        }
        return;
    }

    if (!client.connected() &&
        millis() - lastServerAttempt >= SERVER_RETRY_INTERVAL_MS) {
        connectServer();
    }

    if (client.connected() &&
        millis() - lastConfigAttempt >= CONFIG_REFRESH_INTERVAL_MS) {
        refreshConfig();
    }
}

bool BioWatcherClient::isConnected() {
    return WiFi.status() == WL_CONNECTED && client.connected();
}

uint32_t BioWatcherClient::getSendIntervalMs() {
    return sendIntervalSeconds * 1000UL;
}

bool BioWatcherClient::sendMeasurement(const char *type, float value) {
    // always check the connection before sending
    if (!isConnected() || deviceKey.length() == 0) {
        return false;
    }

    String command = "STOREMEASURE ";
    command += type;
    command += " ";
    command += String(value, 2);
    command += " ";
    command += deviceKey;

    String response;

    if (!sendCommand(command, response)) {
        Serial.println("measurement upload timed out");
        client.stop();
        return false;
    }

    Serial.print(type);
    Serial.print(" -> ");
    Serial.println(response);

    if (!response.startsWith("OK")) {
        Serial.println("server did not confirm measurement");
        return false;
    }

    return true;
}

// ---------------------------------------------------------------------------
// flash storage
// ---------------------------------------------------------------------------

// load the device key and the send interval saved in flash
void BioWatcherClient::loadSettings() {
    sendIntervalSeconds = DEFAULT_SEND_INTERVAL_SECONDS;

    Preferences preferences;

    // read/write mode so the namespace is created on the very first boot
    if (!preferences.begin(PREFERENCES_NAMESPACE, false)) {
        Serial.println("failed to open preferences, using default settings");
        return;
    }

    deviceKey = preferences.getString(PREFERENCES_KEY, "");
    sendIntervalSeconds = preferences.getUInt(
        PREFERENCES_INTERVAL_KEY,
        DEFAULT_SEND_INTERVAL_SECONDS
    );

    preferences.end();

    if (sendIntervalSeconds == 0) {
        sendIntervalSeconds = DEFAULT_SEND_INTERVAL_SECONDS;
    }

    Serial.print("saved send interval: ");
    Serial.print(sendIntervalSeconds);
    Serial.println(" seconds");
}

// keep the device key in memory and in flash
bool BioWatcherClient::saveDeviceKey(const String &key) {
    deviceKey = key;

    Preferences preferences;

    if (!preferences.begin(PREFERENCES_NAMESPACE, false)) {
        Serial.println("failed to open preferences");
        deviceKey = "";
        return false;
    }

    const size_t savedBytes = preferences.putString(PREFERENCES_KEY, deviceKey);
    preferences.end();

    if (savedBytes == 0) {
        Serial.println("failed to save device key");
        deviceKey = "";
        return false;
    }

    Serial.print("device registered, key saved: ");
    Serial.println(deviceKey);

    return true;
}

// clear the saved device key
bool BioWatcherClient::clearDeviceKey() {
    Preferences preferences;

    if (!preferences.begin(PREFERENCES_NAMESPACE, false)) {
        Serial.println("failed to open preferences to clear device key");
        return false;
    }

    preferences.remove(PREFERENCES_KEY);
    preferences.end();

    deviceKey = "";

    Serial.println("old device key cleared");

    return true;
}

// save the new send interval in flash (the in-memory value is set by the caller)
void BioWatcherClient::saveSendInterval(uint32_t seconds) {
    Preferences preferences;

    if (!preferences.begin(PREFERENCES_NAMESPACE, false)) {
        Serial.println("failed to open preferences to save send interval");
        return;
    }

    preferences.putUInt(PREFERENCES_INTERVAL_KEY, seconds);
    preferences.end();
}

// ---------------------------------------------------------------------------
// connections
// ---------------------------------------------------------------------------

bool BioWatcherClient::connectWiFi() {
    lastWifiAttempt = millis();

    if (WiFi.status() == WL_CONNECTED) {
        return true;
    }

    Serial.print("connecting to wifi");

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    const unsigned long startedAt = millis();

    while (WiFi.status() != WL_CONNECTED &&
           millis() - startedAt < WIFI_CONNECT_TIMEOUT_MS) {
        delay(250);
        Serial.print(".");
    }

    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("wifi connected, ip: ");
        Serial.println(WiFi.localIP());
        return true;
    }

    Serial.println("wifi connection failed");
    return false;
}

bool BioWatcherClient::connectServer() {
    lastServerAttempt = millis();

    if (WiFi.status() != WL_CONNECTED) {
        return false;
    }

    client.stop();

    Serial.print("connecting to server ");
    Serial.print(SERVER_IP);
    Serial.print(":");
    Serial.println(SERVER_PORT);

    if (!client.connect(SERVER_IP, SERVER_PORT)) {
        Serial.println("server connection failed");
        return false;
    }

    Serial.println("server connected");

    if (deviceKey.length() == 0) {
        if (!registerDevice()) {
            return false;
        }
    } else {
        Serial.println("using saved device key");
    }

    refreshConfig();

    return true;
}

// ---------------------------------------------------------------------------
// registration
// ---------------------------------------------------------------------------

// ask the server for a new device key and save it in flash
bool BioWatcherClient::registerDevice() {
    const String command = buildRegisterCommand();
    String response;

    Serial.print("sending registration command: ");
    Serial.println(command);

    if (!sendCommand(command, response)) {
        Serial.println("device registration failed: no response");
        client.stop();
        return false;
    }

    Serial.print("registration response: ");
    Serial.println(response);

    String newDeviceKey;

    if (!extractDeviceKey(response, newDeviceKey) ||
        !saveDeviceKey(newDeviceKey)) {
        client.stop();
        return false;
    }

    return true;
}

String BioWatcherClient::buildRegisterCommand() {
    String command = "AUTOREGISTER ";
    command += DEVICE_TYPE;
    command += " ";
    command += SENSOR_LIST;
    command += " ";
    command += String(DEVICE_LONGITUDE, 6);
    command += " ";
    command += String(DEVICE_LATITUDE, 6);
    return command;
}

// the key is the last comma separated field of "OK ...,<key>"
bool BioWatcherClient::extractDeviceKey(const String &response, String &key) {
    if (!response.startsWith("OK ")) {
        Serial.println("server rejected device registration");
        return false;
    }

    const int lastComma = response.lastIndexOf(',');

    if (lastComma < 0) {
        Serial.println("registration response does not contain a device key");
        return false;
    }

    key = response.substring(lastComma + 1);
    key.trim();

    if (key.length() == 0) {
        Serial.println("received device key is empty");
        return false;
    }

    return true;
}

// ---------------------------------------------------------------------------
// configuration
// ---------------------------------------------------------------------------

// fetch the configuration and apply it, re-registering if the key is invalid
bool BioWatcherClient::refreshConfig() {
    if (!isConnected()) {
        return false;
    }

    lastConfigAttempt = millis();

    String response;

    if (!requestConfig(response)) {
        client.stop();
        return false;
    }

    // check whether the saved device key is still valid
    if (response.startsWith("ERR invalid module key")) {
        if (!recoverFromInvalidKey(response)) {
            return false;
        }
    }

    return applyConfigResponse(response);
}

// send GETCONFIG with the current key
bool BioWatcherClient::requestConfig(String &response) {
    String command = "GETCONFIG ";
    command += deviceKey;

    if (!sendCommand(command, response)) {
        Serial.println("configuration request failed");
        return false;
    }

    response.trim();

    Serial.print("configuration response: ");
    Serial.println(response);

    return true;
}

// remove the invalid key, register again, then request the config again
bool BioWatcherClient::recoverFromInvalidKey(String &response) {
    Serial.println("saved device key is invalid");
    Serial.println("starting automatic device registration");

    if (!clearDeviceKey()) {
        client.stop();
        return false;
    }

    if (!registerDevice()) {
        Serial.println("automatic device registration failed");
        client.stop();
        return false;
    }

    if (!requestConfig(response)) {
        Serial.println("configuration request failed after registration");
        client.stop();
        return false;
    }

    return true;
}

// validate the "OK interval:<seconds>" response and apply the new interval
bool BioWatcherClient::applyConfigResponse(const String &response) {
    if (!response.startsWith("OK interval:")) {
        Serial.println("invalid configuration response");
        return false;
    }

    uint32_t newInterval = 0;

    if (!parseInterval(response, newInterval)) {
        return false;
    }

    if (newInterval == sendIntervalSeconds) {
        Serial.println("send interval unchanged");
        return true;
    }

    sendIntervalSeconds = newInterval;
    saveSendInterval(sendIntervalSeconds);

    Serial.print("send interval updated: ");
    Serial.print(sendIntervalSeconds);
    Serial.println(" seconds");

    return true;
}

// extract the interval (seconds) after the ':' and check it is a valid number
bool BioWatcherClient::parseInterval(const String &response, uint32_t &seconds) {
    const int separator = response.indexOf(':');

    if (separator < 0) {
        return false;
    }

    String value = response.substring(separator + 1);
    value.trim();

    if (value.length() == 0) {
        return false;
    }

    for (unsigned int i = 0; i < value.length(); i++) {
        if (!isDigit(value[i])) {
            Serial.println("invalid send interval");
            return false;
        }
    }

    // more than 6 digits is always out of range and could overflow toInt()
    if (value.length() > 6) {
        Serial.println("send interval out of range");
        return false;
    }

    const uint32_t parsed = value.toInt();

    if (parsed == 0 || parsed > MAX_SEND_INTERVAL_SECONDS) {
        Serial.println("send interval out of range");
        return false;
    }

    seconds = parsed;
    return true;
}

// ---------------------------------------------------------------------------
// low level protocol
// ---------------------------------------------------------------------------

bool BioWatcherClient::sendCommand(const String &command, String &response) {
    if (!client.connected()) {
        return false;
    }

    client.print(command);
    client.print('\n');

    return readLine(response, SERVER_RESPONSE_TIMEOUT_MS);
}

// read one line (up to '\n') from the server, false on timeout or empty line
bool BioWatcherClient::readLine(String &response, uint32_t timeoutMs) {
    response = "";

    const unsigned long startedAt = millis();

    while (millis() - startedAt < timeoutMs) {
        while (client.available()) {
            const char c = static_cast<char>(client.read());

            if (c == '\n') {
                response.trim();
                return true;
            }

            if (c != '\r') {
                response += c;
            }
        }

        if (!client.connected() && !client.available()) {
            break;
        }

        delay(1);
    }

    response.trim();

    return response.length() > 0;
}