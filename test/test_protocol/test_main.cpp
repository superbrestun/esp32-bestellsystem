#include <Arduino.h>
#include <protocol.h>
#include <unity.h>

namespace {
using namespace Protocol;

constexpr char ORDER_JSON[] =
    R"({"bestellId":1,"arbeitsplatz":"A01","artikel":[{"name":"Widerstand","menge":5},{"name":"LED","menge":3}]})";

const uint8_t* bytes(const char* text) {
    return reinterpret_cast<const uint8_t*>(text);
}

Order sampleOrder() {
    Order order;
    order.orderId = 1;
    order.workstation = "A01";
    order.itemCount = 2;
    order.items[0] = {"Widerstand", 5};
    order.items[1] = {"LED", 3};
    return order;
}

void testOrderEncoding() {
    String json;
    TEST_ASSERT_TRUE(serializeOrder(sampleOrder(), json));
    TEST_ASSERT_EQUAL_STRING(ORDER_JSON, json.c_str());
}

void testOrderDecoding() {
    Order order;
    TEST_ASSERT_TRUE(deserializeOrder(bytes(ORDER_JSON), strlen(ORDER_JSON), order));
    TEST_ASSERT_EQUAL_UINT32(1, order.orderId);
    TEST_ASSERT_EQUAL_STRING("A01", order.workstation.c_str());
    TEST_ASSERT_EQUAL(2, order.itemCount);
    TEST_ASSERT_EQUAL_STRING("Widerstand", order.items[0].name.c_str());
    TEST_ASSERT_EQUAL(5, order.items[0].quantity);
    TEST_ASSERT_EQUAL_STRING("LED", order.items[1].name.c_str());
    TEST_ASSERT_EQUAL(3, order.items[1].quantity);
}

void testInvalidOrderEncoding() {
    Order order = sampleOrder();
    String json = "unveraendert";
    order.items[1].quantity = 0;
    TEST_ASSERT_FALSE(serializeOrder(order, json));
    order.items[1].quantity = 3;
    order.itemCount = MAX_ITEMS + 1;
    TEST_ASSERT_FALSE(serializeOrder(order, json));
    order.itemCount = 2;
    order.orderId = 0;
    TEST_ASSERT_FALSE(serializeOrder(order, json));
    TEST_ASSERT_EQUAL_STRING("unveraendert", json.c_str());
}

void testOrderLimits() {
    Order order = sampleOrder();
    order.orderId = UINT32_MAX;
    order.itemCount = MAX_ITEMS;
    for (auto& item : order.items) {
        item = {"LED", UINT16_MAX};
    }
    String json;
    TEST_ASSERT_TRUE(serializeOrder(order, json));
    Order result;
    TEST_ASSERT_TRUE(deserializeOrder(bytes(json.c_str()), json.length(), result));
    TEST_ASSERT_EQUAL_UINT32(UINT32_MAX, result.orderId);
    TEST_ASSERT_EQUAL(MAX_ITEMS, result.itemCount);
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, result.items[MAX_ITEMS - 1].quantity);

    json.remove(json.length() - 2);
    json += R"(,{"name":"LED","menge":1}]})";
    TEST_ASSERT_FALSE(deserializeOrder(bytes(json.c_str()), json.length(), result));
}

void expectInvalidOrder(const char* json) {
    Order order = sampleOrder();
    TEST_ASSERT_FALSE_MESSAGE(deserializeOrder(bytes(json), strlen(json), order), json);
    TEST_ASSERT_EQUAL_UINT32(1, order.orderId);
    TEST_ASSERT_EQUAL(2, order.itemCount);
    TEST_ASSERT_EQUAL_STRING("A01", order.workstation.c_str());
    TEST_ASSERT_EQUAL_STRING("LED", order.items[1].name.c_str());
    TEST_ASSERT_EQUAL(3, order.items[1].quantity);
}

void testInvalidOrderFields() {
    const char* invalid[] = {
        R"({"bestellId":0,"arbeitsplatz":"A02","artikel":[{"name":"A","menge":1}]})",
        R"({"bestellId":-1,"arbeitsplatz":"A02","artikel":[{"name":"A","menge":1}]})",
        R"({"bestellId":4294967296,"arbeitsplatz":"A02","artikel":[{"name":"A","menge":1}]})",
        R"({"bestellId":"2","arbeitsplatz":"A02","artikel":[{"name":"A","menge":1}]})",
        R"({"arbeitsplatz":"A02","artikel":[{"name":"A","menge":1}]})",
        R"({"bestellId":2,"arbeitsplatz":"","artikel":[{"name":"A","menge":1}]})",
        R"({"bestellId":2,"artikel":[{"name":"A","menge":1}]})",
        R"({"bestellId":2,"arbeitsplatz":"A02","artikel":[]})",
        R"({"bestellId":2,"arbeitsplatz":"A02"})",
        R"({"bestellId":2,"arbeitsplatz":"A02","artikel":1})"
    };
    for (const char* json : invalid) {
        expectInvalidOrder(json);
    }
}

void testInvalidSecondItem() {
    const char* invalid[] = {
        R"({"name":"B","menge":0})", R"({"name":"B","menge":-1})",
        R"({"name":"B","menge":2.5})", R"({"name":"B","menge":65536})",
        R"({"name":"B","menge":"1"})", R"({"name":"B","menge":true})",
        R"({"name":"B"})", R"({"name":"","menge":1})", R"({"menge":1})",
        R"({"name":1,"menge":1})", R"({"name":"x\u0000y","menge":1})",
        R"({name:"B","menge":1})", R"({"name":'B',"menge":1})"
    };
    for (const char* item : invalid) {
        String json = R"({"bestellId":2,"arbeitsplatz":"A02","artikel":[{"name":"A","menge":1},)";
        json += item;
        json += "]}";
        expectInvalidOrder(json.c_str());
    }
}

void testMalformedJson() {
    expectInvalidOrder("not-json");
    expectInvalidOrder("[]");
    expectInvalidOrder(R"({bestellId:2,"arbeitsplatz":"A02","artikel":[{"name":"A","menge":1}]})");
    expectInvalidOrder(R"({'bestellId':2,'arbeitsplatz':'A02','artikel':[{'name':'A','menge':1}]})");
    expectInvalidOrder((String(ORDER_JSON) + "{}").c_str());
    expectInvalidOrder((String(ORDER_JSON) + "x").c_str());
    Order order;
    TEST_ASSERT_FALSE(deserializeOrder(nullptr, 10, order));
    TEST_ASSERT_FALSE(deserializeOrder(bytes(ORDER_JSON), 0, order));
    TEST_ASSERT_FALSE(deserializeOrder(bytes(ORDER_JSON), strlen(ORDER_JSON) - 1, order));
}

void testInvalidNumberSyntax() {
    const char* invalid[] = {
        "+1", "01", "00", "-01", ".5", "1.", "1e", "1e+", "1E-", "1.2.3", "1-2"
    };
    for (const char* number : invalid) {
        String json = R"({"bestellId":2,"arbeitsplatz":"A02","artikel":[{"name":"LED","menge":)";
        json += number;
        json += "}]}";
        expectInvalidOrder(json.c_str());

        // Auch in Zusatzfeldern muss die Schreibweise gültig sein.
        json = R"({"bestellId":2,"status":"angenommen","extra":)";
        json += number;
        json += "}";
        OrderStatus response{42, STATUS_REJECTED};
        TEST_ASSERT_FALSE_MESSAGE(deserializeOrderStatus(bytes(json.c_str()), json.length(), response), number);
        TEST_ASSERT_EQUAL_UINT32(42, response.orderId);
        TEST_ASSERT_EQUAL_STRING(STATUS_REJECTED, response.status.c_str());
    }
    expectInvalidOrder(R"({"bestellId":+1,"arbeitsplatz":"A02","artikel":[{"name":"LED","menge":1}]})");
    expectInvalidOrder(R"({"bestellId":-)");
    expectInvalidOrder(R"({"bestellId":1e+)");
}

void testValidNumberSyntax() {
    const char json[] =
        R"({"bestellId":10,"arbeitsplatz":"01","artikel":[{"name":"LED +1.5V","menge":20}],)"
        R"("extra":[0,-1,0.5,-0.25,1e+2,2E-3]})";
    Order order;
    TEST_ASSERT_TRUE(deserializeOrder(bytes(json), strlen(json), order));
    TEST_ASSERT_EQUAL_STRING("01", order.workstation.c_str());
    TEST_ASSERT_EQUAL_STRING("LED +1.5V", order.items[0].name.c_str());
    TEST_ASSERT_EQUAL_UINT16(20, order.items[0].quantity);
}

void testQuotedName() {
    const char json[] = R"({"bestellId" : 2,"arbeitsplatz":"A02","artikel":[{"name":"A's: \"LED\" \\","menge":1}]})";
    Order order;
    TEST_ASSERT_TRUE(deserializeOrder(bytes(json), strlen(json), order));
    TEST_ASSERT_EQUAL_STRING("A's: \"LED\" \\", order.items[0].name.c_str());
}

void checkStatus(const char* status, const char* expected) {
    OrderStatus response{42, status};
    String json;
    TEST_ASSERT_TRUE(serializeOrderStatus(response, json));
    TEST_ASSERT_EQUAL_STRING(expected, json.c_str());
    OrderStatus result;
    TEST_ASSERT_TRUE(deserializeOrderStatus(bytes(expected), strlen(expected), result));
    TEST_ASSERT_EQUAL_UINT32(42, result.orderId);
    TEST_ASSERT_EQUAL_STRING(status, result.status.c_str());
}

void testAccepted() {
    checkStatus(STATUS_ACCEPTED, R"({"bestellId":42,"status":"angenommen"})");
}

void testRejected() {
    checkStatus(STATUS_REJECTED, R"({"bestellId":42,"status":"abgelehnt"})");
}

void testInvalidStatus() {
    String output;
    TEST_ASSERT_FALSE(serializeOrderStatus({1, "unknown"}, output));
    OrderStatus response{42, STATUS_REJECTED};
    const char* invalid[] = {
        R"({"bestellId":1,"status":"unknown"})", R"({"bestellId":1})",
        R"({"bestellId":0,"status":"angenommen"})", R"({"bestellId":1,"status":true})",
        R"({"bestellId":01,"status":"angenommen"})", R"({"bestellId":+1,"status":"abgelehnt"})",
        R"({bestellId:1,"status":"angenommen"})", R"({"bestellId":1,"status":'angenommen'})"
    };
    for (const char* json : invalid) {
        TEST_ASSERT_FALSE_MESSAGE(deserializeOrderStatus(bytes(json), strlen(json), response), json);
        TEST_ASSERT_EQUAL_UINT32(42, response.orderId);
        TEST_ASSERT_EQUAL_STRING(STATUS_REJECTED, response.status.c_str());
    }
}

void testPayloadSize() {
    // MQTT liefert die Länge separat. Der Puffer hat kein Nullzeichen.
    uint8_t buffer[MAX_JSON_BYTES + 1];
    memset(buffer, ' ', sizeof(buffer));
    memcpy(buffer, ORDER_JSON, strlen(ORDER_JSON));
    Order order;
    TEST_ASSERT_TRUE(deserializeOrder(buffer, MAX_JSON_BYTES, order));
    TEST_ASSERT_FALSE(deserializeOrder(buffer, sizeof(buffer), order));
    order.workstation = String(reinterpret_cast<const char*>(buffer), MAX_JSON_BYTES);
    String json;
    TEST_ASSERT_FALSE(serializeOrder(order, json));
}
} // namespace

void setUp() {}
void tearDown() {}

void setup() {
    Serial.begin(115200);
    delay(2000);
    UNITY_BEGIN();
    RUN_TEST(testOrderEncoding);
    RUN_TEST(testOrderDecoding);
    RUN_TEST(testInvalidOrderEncoding);
    RUN_TEST(testOrderLimits);
    RUN_TEST(testInvalidOrderFields);
    RUN_TEST(testInvalidSecondItem);
    RUN_TEST(testMalformedJson);
    RUN_TEST(testInvalidNumberSyntax);
    RUN_TEST(testValidNumberSyntax);
    RUN_TEST(testQuotedName);
    RUN_TEST(testAccepted);
    RUN_TEST(testRejected);
    RUN_TEST(testInvalidStatus);
    RUN_TEST(testPayloadSize);
    UNITY_END();
}

void loop() {
    delay(1000);
}
