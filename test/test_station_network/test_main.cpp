#include <Arduino.h>
#include <protocol.h>
#include <station_network.h>
#include <unity.h>

#if __has_include("secrets.h")
#include "secrets.h"

namespace {
constexpr uint32_t TEST_ORDER_ID = 731942;
bool received = false;

void onMessage(const uint8_t* payload, size_t length) {
    // Auf dem öffentlichen Broker nur die vereinbarte Testbestellung beantworten.
    Protocol::Order order;
    if (Protocol::deserializeOrder(payload, length, order) &&
        order.orderId == TEST_ORDER_ID && order.workstation == "TEST-01" &&
        order.itemCount == 1 && order.items[0].name == "LED" &&
        order.items[0].quantity == 5) {
        received = true;
    }
}

void testOfficeConnection() {
    const StationNetwork::Config config{WIFI_SSID, WIFI_PASSWORD, MQTT_BROKER, MQTT_PORT};
    TEST_ASSERT_TRUE(StationNetwork::begin(StationNetwork::Station::Office, config, onMessage));
    const uint32_t start = millis();
    while (!StationNetwork::connected() && millis() - start < 60000) {
        StationNetwork::loop();
        delay(10);
    }
    TEST_ASSERT_TRUE_MESSAGE(StationNetwork::connected(), "Keine MQTT-Verbindung nach 60 Sekunden.");
}

void testOrderAndReply() {
    if (!StationNetwork::connected()) {
        TEST_IGNORE_MESSAGE("MQTT nicht verbunden.");
    }
    Serial.println("Testbestellung 731942 innerhalb von 3 Minuten senden.");
    const uint32_t start = millis();
    while (!received && millis() - start < 180000) {
        StationNetwork::loop();
        delay(10);
    }
    TEST_ASSERT_TRUE_MESSAGE(received, "Keine passende Testbestellung empfangen.");
    Protocol::OrderStatus response;
    response.orderId = TEST_ORDER_ID;
    response.status = Protocol::STATUS_ACCEPTED;
    String json;
    TEST_ASSERT_TRUE(Protocol::serializeOrderStatus(response, json));
    TEST_ASSERT_TRUE(StationNetwork::publish(json));
}
} // namespace
#else
void testOfficeConnection() {
    TEST_IGNORE_MESSAGE("Lokale include/secrets.h fehlt.");
}
#endif

void setUp() {}
void tearDown() {}

void setup() {
    Serial.begin(115200);
    delay(2000);
    UNITY_BEGIN();
    RUN_TEST(testOfficeConnection);
#if __has_include("secrets.h")
    RUN_TEST(testOrderAndReply);
#endif
    UNITY_END();
}

void loop() {
    delay(1000);
}
