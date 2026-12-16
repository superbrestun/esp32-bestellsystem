#include "station_network.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <protocol.h>

namespace StationNetwork {
namespace {

constexpr uint32_t WIFI_RETRY_MS = 15000;
constexpr uint32_t MQTT_RETRY_MS = 5000;
constexpr int32_t TCP_TIMEOUT_MS = 300;
constexpr uint16_t MQTT_TIMEOUT_SECONDS = 1;

// PubSubClient ruft connect() ohne Zeitlimit auf. Für den lokalen Broker
// verwenden wir die ESP32-Variante mit einem kurzen TCP-Verbindungsversuch.
class BrokerClient : public WiFiClient {
public:
    using WiFiClient::connect;

    int connect(const char* host, uint16_t port) override {
        return WiFiClient::connect(host, port, TCP_TIMEOUT_MS);
    }
};

BrokerClient tcp;
PubSubClient mqtt(tcp);
const char* clientId = nullptr;
const char* inputTopic = nullptr;
const char* outputTopic = nullptr;
MessageHandler handler = nullptr;
uint32_t lastWifiAttempt = 0;
uint32_t lastMqttAttempt = 0;
bool wifiWasConnected = false;
bool mqttWasConnected = false;

void receive(char* topic, uint8_t* payload, unsigned int length) {
    if (strcmp(topic, inputTopic) == 0 && length > 0 && length <= Protocol::MAX_JSON_BYTES) {
        handler(payload, length);
    }
}

} // namespace

bool begin(Station station, const Config& config, MessageHandler onMessage) {
    if (handler || !onMessage || !config.ssid || !config.ssid[0] ||
        !config.broker || !config.broker[0] || config.port == 0) {
        Serial.println("Netzwerk bereits gestartet oder Konfiguration ungültig.");
        return false;
    }
    if (!mqtt.setBufferSize(Protocol::MQTT_BUFFER_SIZE)) {
        Serial.println("MQTT-Puffer konnte nicht angelegt werden.");
        return false;
    }
    if (!WiFi.mode(WIFI_STA)) {
        Serial.println("WLAN-Station konnte nicht gestartet werden.");
        return false;
    }

    const bool office = station == Station::Office;
    clientId = office ? "smart-atiw-office" : "smart-atiw-terminal";
    inputTopic = office ? Protocol::TOPIC_ORDER : Protocol::TOPIC_STATUS;
    outputTopic = office ? Protocol::TOPIC_STATUS : Protocol::TOPIC_ORDER;

    mqtt.setSocketTimeout(MQTT_TIMEOUT_SECONDS);
    mqtt.setServer(config.broker, config.port);
    mqtt.setCallback(receive);

    WiFi.setAutoReconnect(false);
    if (WiFi.begin(config.ssid, config.password) == WL_CONNECT_FAILED) {
        Serial.println("WLAN-Verbindungsaufbau fehlgeschlagen.");
        return false;
    }
    Serial.println("WLAN-Verbindung wird aufgebaut.");
    handler = onMessage;
    lastWifiAttempt = millis();
    return true;
}

void loop() {
    if (!handler) {
        return;
    }

    const uint32_t now = millis();
    if (WiFi.status() != WL_CONNECTED) {
        if (wifiWasConnected) {
            Serial.println("WLAN-Verbindung verloren. MQTT getrennt.");
            wifiWasConnected = false;
            mqttWasConnected = false;
            tcp.stop();
        }
        if (now - lastWifiAttempt >= WIFI_RETRY_MS) {
            lastWifiAttempt = now;
            Serial.println("Neuer WLAN-Verbindungsversuch.");
            WiFi.reconnect();
        }
        return;
    }

    if (!wifiWasConnected) {
        Serial.println("WLAN verbunden.");
        wifiWasConnected = true;
        lastMqttAttempt = now - MQTT_RETRY_MS;
    }
    if (mqtt.loop()) {
        return;
    }
    if (mqttWasConnected) {
        Serial.printf("MQTT-Verbindung verloren (Code %d).\n", mqtt.state());
        mqttWasConnected = false;
    }
    if (now - lastMqttAttempt < MQTT_RETRY_MS) {
        return;
    }
    lastMqttAttempt = now;
    if (!mqtt.connect(clientId)) {
        Serial.printf("MQTT-Verbindung fehlgeschlagen (Code %d).\n", mqtt.state());
        return;
    }
    if (!mqtt.subscribe(inputTopic)) {
        Serial.println("MQTT-Abo konnte nicht angefordert werden.");
        mqtt.disconnect();
        return;
    }
    mqttWasConnected = true;
    Serial.printf("MQTT verbunden. Abo für %s angefordert.\n", inputTopic);
}

bool connected() {
    return handler && WiFi.status() == WL_CONNECTED && mqtt.connected();
}

bool publish(const String& json) {
    if (!connected() || json.length() == 0 || json.length() > Protocol::MAX_JSON_BYTES) {
        return false;
    }
    return mqtt.publish(outputTopic, reinterpret_cast<const uint8_t*>(json.c_str()), json.length());
}

} // namespace StationNetwork
