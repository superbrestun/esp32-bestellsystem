#include "protocol.h"
#include <ArduinoJson.h>
#include <utility>

namespace Protocol {
namespace {

// Leere Texte und eingebettete Nullzeichen sind unzulässig.
bool isValidText(const String& text) {
    return text.length() > 0 && strlen(text.c_str()) == text.length();
}

// Nur „angenommen“ und „abgelehnt“ sind gültige Entscheidungen.
bool isValidStatus(const String& status) {
    return isValidText(status) &&
           (status == STATUS_ACCEPTED || status == STATUS_REJECTED);
}

// Der Längenvergleich erkennt beim Kopieren abgeschnittene JSON-Texte.
bool readText(JsonVariantConst field, String& output) {
    if (!field.is<const char*>()) {
        return false;
    }
    JsonString text = field.as<JsonString>();
    output = text.c_str();
    return output.length() == text.size() && isValidText(output);
}

// Übernimmt die Ausgabe nur, wenn das JSON vollständig ist und ins Größenlimit passt.
bool writeJson(const JsonDocument& doc, String& json) {
    if (doc.overflowed()) {
        return false;
    }
    const size_t length = measureJson(doc);
    if (length > MAX_JSON_BYTES) {
        return false;
    }
    String output;
    serializeJson(doc, output);
    if (output.length() != length) {
        return false;
    }
    json = std::move(output);
    return true;
}

bool readDigits(const uint8_t* data, size_t length, size_t& pos) {
    const size_t start = pos;
    while (pos < length && data[pos] >= '0' && data[pos] <= '9') {
        ++pos;
    }
    return pos > start;
}

// Erst die Schreibweise prüfen. ArduinoJson würde etwa +1 und 01 als 1 einlesen.
bool readJsonNumber(const uint8_t* data, size_t length, size_t& pos) {
    if (data[pos] == '-') {
        ++pos;
    }
    const size_t start = pos;
    if (!readDigits(data, length, pos) || (pos - start > 1 && data[start] == '0')) {
        return false;
    }
    if (pos < length && data[pos] == '.') {
        ++pos;
        if (!readDigits(data, length, pos)) {
            return false;
        }
    }
    if (pos < length && (data[pos] == 'e' || data[pos] == 'E')) {
        ++pos;
        if (pos < length && (data[pos] == '+' || data[pos] == '-')) {
            ++pos;
        }
        if (!readDigits(data, length, pos)) {
            return false;
        }
    }
    if (pos == length) {
        return true;
    }
    const uint8_t next = data[pos];
    return next == ',' || next == ']' || next == '}' ||
           next == ' ' || next == '\t' || next == '\r' || next == '\n';
}

// ArduinoJson akzeptiert auch unquotierte Schlüssel und einfache Anführungszeichen.
bool hasValidJsonTokens(const uint8_t* payload, size_t length) {
    bool inString = false;
    bool afterString = false;
    for (size_t i = 0; i < length; ++i) {
        const uint8_t c = payload[i];
        if (c == '"') {
            inString = !inString;
            afterString = !inString;
        } else if (inString) {
            if (c == '\\') {
                ++i;
                if (i == length || payload[i] == '\'') {
                    return false;
                }
            } else if (c < 0x20) {
                return false;
            }
        } else if (c == '-' || (c >= '0' && c <= '9')) {
            size_t end = i;
            if (!readJsonNumber(payload, length, end)) {
                return false;
            }
            i = end - 1;
            afterString = false;
        } else if (c == '+' || c == '.' || c == '\'' || (c == ':' && !afterString)) {
            return false;
        } else if (c != ' ' && c != '\t' && c != '\r' && c != '\n') {
            afterString = false;
        }
    }
    return !inString;
}

// ArduinoJson beendet das Lesen nach dem ersten Objekt. Die restlichen
// Bytes dürfen nur Leerzeichen, Tabulatoren oder Zeilenumbrüche sein.
struct MqttPayloadReader {
    const uint8_t* data;
    size_t remaining;

    // ArduinoJson erwartet am Ende der MQTT-Nutzdaten den Wert -1.
    int read() {
        if (remaining == 0) {
            return -1;
        }
        --remaining;
        return *data++;
    }
};

// Beide Nachrichtentypen erfordern genau ein JSON-Objekt mit positiver Bestell-ID.
bool readJson(const uint8_t* payload, size_t length, JsonDocument& doc) {
    if (!payload || length == 0 || length > MAX_JSON_BYTES || !hasValidJsonTokens(payload, length)) {
        return false;
    }
    MqttPayloadReader reader{payload, length};
    if (deserializeJson(doc, reader) || !doc.is<JsonObject>()) {
        return false;
    }
    while (reader.remaining > 0) {
        const int c = reader.read();
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n') {
            return false;
        }
    }
    return doc[KEY_ORDER_ID].is<uint32_t>() && doc[KEY_ORDER_ID].as<uint32_t>() > 0;
}

} // namespace

// Nur die ersten itemCount Einträge des Arrays gehören zur Bestellung.
bool serializeOrder(const Order& order, String& json) {
    if (order.orderId == 0 || !isValidText(order.workstation) ||
        order.itemCount == 0 || order.itemCount > MAX_ITEMS) {
        return false;
    }

    JsonDocument doc;
    doc[KEY_ORDER_ID] = order.orderId;
    doc[KEY_WORKSTATION] = order.workstation;
    JsonArray items = doc[KEY_ITEMS].to<JsonArray>();
    for (size_t i = 0; i < order.itemCount; ++i) {
        const Item& item = order.items[i];
        if (!isValidText(item.name) || item.quantity == 0) {
            return false;
        }
        JsonObject entry = items.add<JsonObject>();
        entry[KEY_NAME] = item.name;
        entry[KEY_QUANTITY] = item.quantity;
    }
    return writeJson(doc, json);
}

// Ein einziger ungültiger Artikel macht die gesamte Bestellung ungültig.
bool deserializeOrder(const uint8_t* payload, size_t length, Order& order) {
    JsonDocument doc;
    if (!readJson(payload, length, doc)) {
        return false;
    }
    JsonArrayConst items = doc[KEY_ITEMS].as<JsonArrayConst>();
    if (items.size() == 0 || items.size() > MAX_ITEMS) {
        return false;
    }

    // Erst nach vollständiger Prüfung die bisherige Bestellung ersetzen.
    Order parsed;
    parsed.orderId = doc[KEY_ORDER_ID].as<uint32_t>();
    if (!readText(doc[KEY_WORKSTATION], parsed.workstation)) {
        return false;
    }
    for (JsonVariantConst entry : items) {
        Item& item = parsed.items[parsed.itemCount];
        if (!readText(entry[KEY_NAME], item.name) ||
            !entry[KEY_QUANTITY].is<uint16_t>()) {
            return false;
        }
        item.quantity = entry[KEY_QUANTITY].as<uint16_t>();
        if (item.quantity == 0) {
            return false;
        }
        ++parsed.itemCount;
    }
    order = std::move(parsed);
    return true;
}

// Die Entscheidung gilt für alle Artikel derselben Bestell-ID.
bool serializeOrderStatus(const OrderStatus& response, String& json) {
    if (response.orderId == 0 || !isValidStatus(response.status)) {
        return false;
    }
    JsonDocument doc;
    doc[KEY_ORDER_ID] = response.orderId;
    doc[KEY_STATUS] = response.status;
    return writeJson(doc, json);
}

// Prüft ID und Status unabhängig davon, welche Bestellung am Terminal offen ist.
bool deserializeOrderStatus(const uint8_t* payload, size_t length, OrderStatus& response) {
    JsonDocument doc;
    OrderStatus parsed;
    if (!readJson(payload, length, doc) || !readText(doc[KEY_STATUS], parsed.status) ||
        !isValidStatus(parsed.status)) {
        return false;
    }
    parsed.orderId = doc[KEY_ORDER_ID].as<uint32_t>();
    response = std::move(parsed);
    return true;
}

} // namespace Protocol
