#pragma once

#include <Arduino.h>

namespace Protocol {

    // MQTT-Topics
    constexpr char TOPIC_ORDER[] = "smart-atiw/bestellung";
    constexpr char TOPIC_STATUS[] = "smart-atiw/status";

    // JSON-Schlüssel
    constexpr char KEY_ORDER_ID[] = "bestellId";
    constexpr char KEY_WORKSTATION[] = "arbeitsplatz";
    constexpr char KEY_ITEMS[] = "artikel";
    constexpr char KEY_NAME[] = "name";
    constexpr char KEY_QUANTITY[] = "menge";
    constexpr char KEY_STATUS[] = "status";

    // Statuswerte
    constexpr char STATUS_ACCEPTED[] = "angenommen";
    constexpr char STATUS_REJECTED[] = "abgelehnt";

    // Grenzen für beide Stationen
    constexpr size_t MAX_ITEMS = 10;
    constexpr size_t MAX_JSON_BYTES = 1024;
    // Platz für MQTT-Header, Topic-Länge, Topic und Paket-ID
    constexpr uint16_t MQTT_BUFFER_SIZE = MAX_JSON_BYTES + 32;

    struct Item {
        String name;
        uint16_t quantity = 0;
    };

    struct Order {
        uint32_t orderId = 0;
        String workstation;
        Item items[MAX_ITEMS];
        size_t itemCount = 0;
    };

    struct OrderStatus {
        uint32_t orderId = 0;
        String status;
    };

    // Alle vier Funktionen geben bei Fehlern false zurück und lassen die Ausgabe unverändert.

    /// Prüft die Bestellung und erzeugt die JSON-Nachricht für das Sekretariat.
    bool serializeOrder(const Order& order, String& json);

    /// Schreibt die Bestell-ID und die Entscheidung des Sekretariats als JSON.
    bool serializeOrderStatus(const OrderStatus& response, String& json);

    /// Liest eine Bestellung aus genau length MQTT-Nutzbytes. Ein Nullzeichen am Ende ist nicht nötig.
    bool deserializeOrder(const uint8_t* payload, size_t length, Order& order);

    /// Liest die Entscheidung. Das Terminal muss die ID mit der offenen Bestellung abgleichen.
    bool deserializeOrderStatus(const uint8_t* payload, size_t length, OrderStatus& response);
}
