
#include "BioWatcherClient.h"
#include "AppConfig.h"
#include <Preferences.h>

static const char *PREFERENCES_NAMESPACE = "biowatcher";
static const char *PREFERENCES_KEY = "device_key";
static const char *PREFERENCES_INTERVAL_KEY = "sendInterval";

static const uint32_t DEFAULT_SEND_INTERVAL_SECONDS = MEASURE_INTERVAL_MS / 1000;
static const uint32_t CONFIG_REFRESH_INTERVAL_MS = 60000;

void BioWatcherClient::begin() {
    Preferences preferences;
    preferences.begin(PREFERENCES_NAMESPACE, true);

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

    connectWiFi();

    if (WiFi.status() == WL_CONNECTED) {
        connectServer();
    }
}

void BioWatcherClient::loop() {
    if (WiFi.status() != WL_CONNECTED) {
        if (millis() - lastWifiAttempt >= 10000) {
            connectWiFi();
        }
        return;
    }

    if (!client.connected() &&
        millis() - lastServerAttempt >= 5000) {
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
           millis() - startedAt < 15000) {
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

bool BioWatcherClient::registerDevice() {
    String command = "AUTOREGISTER ";
    command += DEVICE_TYPE;
    command += " ";
    command += SENSOR_LIST;
    command += " ";
    command += String(DEVICE_LONGITUDE, 6);
    command += " ";
    command += String(DEVICE_LATITUDE, 6);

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

    response.trim();

    if (!response.startsWith("OK ")) {
        Serial.println("server rejected device registration");
        client.stop();
        return false;
    }

    const int lastComma = response.lastIndexOf(',');

    if (lastComma < 0) {
        Serial.println("registration response does not contain a device key");
        client.stop();
        return false;
    }

    String newDeviceKey = response.substring(lastComma + 1);
    newDeviceKey.trim();

    if (newDeviceKey.length() == 0) {
        Serial.println("received device key is empty");
        client.stop();
        return false;
    }

    deviceKey = newDeviceKey;

    Preferences preferences;

    if (!preferences.begin(PREFERENCES_NAMESPACE, false)) {
        Serial.println("failed to open preferences");
        deviceKey = "";
        client.stop();
        return false;
    }

    const size_t savedBytes = preferences.putString(
        PREFERENCES_KEY,
        deviceKey
    );

    preferences.end();

    if (savedBytes == 0) {
        Serial.println("failed to save device key");
        deviceKey = "";
        client.stop();
        return false;
    }

    Serial.print("device registered, key saved: ");
    Serial.println(deviceKey);

    return true;
}

bool BioWatcherClient::refreshConfig() {
    if (!isConnected()) {
        return false;
    }

    // request configuration using the saved device key
    String command = "GETCONFIG ";
    command += deviceKey;

    String response;

    lastConfigAttempt = millis();

    if (!sendCommand(command, response)) {
        Serial.println("configuration request failed");
        client.stop();
        return false;
    }

    response.trim();

    Serial.print("configuration response: ");
    Serial.println(response);

    // check whether the saved device key is still valid
    if (response.startsWith("ERR invalid module key")) {
        Serial.println("saved device key is invalid");
        Serial.println("starting automatic device registration");

        // remove the invalid key from preferences
        if (!clearDeviceKey()) {
            client.stop();
            return false;
        }

        // register the device again
        if (!registerDevice()) {
            Serial.println("automatic device registration failed");
            client.stop();
            return false;
        }

        // request configuration again with the new key
        command = "GETCONFIG ";
        command += deviceKey;

        if (!sendCommand(command, response)) {
            Serial.println("configuration request failed after registration");
            client.stop();
            return false;
        }

        response.trim();

        Serial.print("new configuration response: ");
        Serial.println(response);
    }

    // validate configuration response
    if (!response.startsWith("OK interval:")) {
        Serial.println("invalid configuration response");
        return false;
    }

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

    const uint32_t newInterval = value.toInt();

    if (newInterval == 0 || newInterval > 86400) {
        Serial.println("send interval out of range");
        return false;
    }

    if (newInterval != sendIntervalSeconds) {
        sendIntervalSeconds = newInterval;

        Preferences preferences;

        if (preferences.begin(PREFERENCES_NAMESPACE, false)) {
            preferences.putUInt(
                PREFERENCES_INTERVAL_KEY,
                sendIntervalSeconds
            );
            preferences.end();
        }

        Serial.print("send interval updated: ");
        Serial.print(sendIntervalSeconds);
        Serial.println(" seconds");
    } else {
        Serial.println("send interval unchanged");
    }

    return true;
}

bool BioWatcherClient::sendMeasurement(const char *type, float value) {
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

bool BioWatcherClient::sendCommand(
    const String &command,
    String &response
) {
    if (!client.connected()) {
        return false;
    }

    client.print(command);
    client.print('\n');

    return readLine(response, 10000);
}

bool BioWatcherClient::readLine(
    String &response,
    uint32_t timeoutMs
) {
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
