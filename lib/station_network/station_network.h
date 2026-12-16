#pragma once

#include <Arduino.h>

namespace StationNetwork {

enum class Station { Office, Terminal };

struct Config {
    const char* ssid;
    const char* password;
    const char* broker;
    uint16_t port;
};

// Die Nutzdaten direkt im Handler mit Protocol auslesen. MQTT verwendet den Puffer erneut.
using MessageHandler = void (*)(const uint8_t* payload, size_t length);

/// Einmal in setup() aufrufen. Der Brokername muss dauerhaft gültig bleiben.
/// true bedeutet, dass der Verbindungsaufbau gestartet wurde.
bool begin(Station station, const Config& config, MessageHandler onMessage);

/// In jedem Arduino-loop() aufrufen, auch wenn die Verbindung unterbrochen ist.
void loop();

bool connected();

/// Sendet das JSON von Protocol auf dem Ausgangstopic der Station, ohne Warteschlange.
bool publish(const String& json);

} // namespace StationNetwork
