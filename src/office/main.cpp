#include <Arduino.h>
#include <protocol.h>
#include <station_network.h>
#include <utility>

#if __has_include("secrets.h")
#include "secrets.h"
#endif

Protocol::Order pendingOrder;
Protocol::OrderStatus pendingDecision;
Protocol::OrderStatus lastDecision;
bool repeatLastDecision = false;

void printOrder(const Protocol::Order& order) {
    Serial.println("Neue Bestellung eingegangen!");
    Serial.print("Bestell-ID: ");
    Serial.println(order.orderId);
    Serial.print("Arbeitsplatz: ");
    Serial.println(order.workstation);

    for (size_t i = 0; i < order.itemCount; ++i) {
        const Protocol::Item& item = order.items[i];
        Serial.print("Artikel: ");
        Serial.print(item.name);
        Serial.print(" | Menge: ");
        Serial.println(item.quantity);
    }
    Serial.println("Gesamte Bestellung annehmen (j) oder ablehnen (n)?");
}

void onMessage(const uint8_t* payload, size_t length) {
    Protocol::Order order;
    if (!Protocol::deserializeOrder(payload, length, order)) {
        return;
    }

    if (order.orderId == lastDecision.orderId) {
        repeatLastDecision = true;
        return;
    }
    if (order.orderId < lastDecision.orderId || pendingOrder.orderId != 0) {
        return;
    }

    pendingOrder = std::move(order);
    printOrder(pendingOrder);
}

void decideOrder(bool accepted) {
    if (pendingOrder.orderId == 0 || pendingDecision.orderId != 0) {
        return;
    }

    pendingDecision.orderId = pendingOrder.orderId;
    pendingDecision.status = accepted ? Protocol::STATUS_ACCEPTED : Protocol::STATUS_REJECTED;
    Serial.print("Entscheidung gespeichert: ");
    Serial.println(pendingDecision.status);
}

void readSerialInput() {
    while (Serial.available() > 0) {
        const int key = Serial.read();
        if (key == 'j' || key == 'J') {
            decideOrder(true);
        } else if (key == 'n' || key == 'N') {
            decideOrder(false);
        }
    }
}

bool publishDecision(const Protocol::OrderStatus& decision) {
    String json;
    if (!Protocol::serializeOrderStatus(decision, json) || !StationNetwork::publish(json)) {
        Serial.println("Senden fehlgeschlagen. Neuer Versuch folgt.");
        return false;
    }
    Serial.print("Status gesendet für Bestellung ");
    Serial.println(decision.orderId);
    return true;
}

void sendDecisions() {
    if (!repeatLastDecision && pendingDecision.orderId == 0) {
        return;
    }

    static uint32_t lastAttempt = 0;
    const uint32_t now = millis();
    if (!StationNetwork::connected() || now - lastAttempt < 1000) {
        return;
    }
    lastAttempt = now;

    // Eine erneute Anfrage darf die offene Bestellung nicht verändern.
    if (repeatLastDecision) {
        if (!publishDecision(lastDecision)) {
            return;
        }
        repeatLastDecision = false;
    }

    if (pendingDecision.orderId != 0 && publishDecision(pendingDecision)) {
        lastDecision = std::move(pendingDecision);
        pendingDecision = Protocol::OrderStatus{};
        pendingOrder = Protocol::Order{};
    }
}

void setup() {
    Serial.begin(115200);
    Serial.println("Sekretariatsstation gestartet.");

#if __has_include("secrets.h")
    const StationNetwork::Config config{WIFI_SSID, WIFI_PASSWORD, MQTT_BROKER, MQTT_PORT};
    if (!StationNetwork::begin(StationNetwork::Station::Office, config, onMessage)) {
        Serial.println("Netzwerkstart fehlgeschlagen.");
    }
#else
    Serial.println("Netzwerk deaktiviert. Bitte include/secrets.h anlegen.");
#endif
}

void loop() {
    readSerialInput();
    StationNetwork::loop();
    sendDecisions();

    static uint32_t lastWaitingMessage = 0;
    const uint32_t now = millis();
    if (pendingOrder.orderId == 0 && StationNetwork::connected() &&
        now - lastWaitingMessage >= 1000) {
        Serial.println("Warte auf Bestellung...");
        lastWaitingMessage = now;
    }
    delay(10);
}
