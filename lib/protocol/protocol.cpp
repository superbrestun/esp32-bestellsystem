#include "protocol.h"
#include <ArduinoJson.h>
#include <utility>

namespace Protocol {
namespace {

/// Vergleicht die Textlänge mit der Länge bis zum ersten Nullzeichen.
/// @param text Zu prüfender Text, z. B. ein Artikelname.
/// @return true für einen nicht leeren Text ohne eingebettete Nullzeichen, sonst false.
bool isValidText(const String& text) {
    return text.length() > 0 && strlen(text.c_str()) == text.length();
}

/// Prüft die Schreibweise der Entscheidung des Sekretariats.
/// @param status Status als Text.
/// @return true nur für „angenommen“ oder „abgelehnt“, sonst false.
bool isValidStatus(const String& status) {
    return isValidText(status) &&
           (status == STATUS_ACCEPTED || status == STATUS_REJECTED);
}

/// Kopiert einen JSON-Text und erkennt anhand der Länge, ob er abgeschnitten wurde.
/// @param field JSON-Feld, das eine Zeichenkette enthalten soll.
/// @param[out] output Kopierter Text. Auch bei einem Fehler kann sich der Inhalt ändern.
/// @return true für einen vollständig kopierten, nicht leeren Text ohne Nullzeichen, sonst false.
bool readText(JsonVariantConst field, String& output) {
    if (!field.is<const char*>()) {
        return false;
    }
    JsonString text = field.as<JsonString>();
    output = text.c_str();
    return output.length() == text.size() && isValidText(output);
}

/// Wandelt ein JSON-Dokument in kompakten Text um und prüft dessen Länge.
/// @param doc JSON-Dokument mit den zu sendenden Daten.
/// @param[out] json Fertiger JSON-Text. Bleibt bei einem Fehler unverändert.
/// @return true bei vollständiger Ausgabe mit höchstens MAX_JSON_BYTES Bytes,
///         false bei Speicherüberlauf, zu langer oder unvollständiger Ausgabe.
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

/// Liest aufeinanderfolgende Ziffern von '0' bis '9'.
/// @param data Puffer mit den JSON-Daten.
/// @param length Gesamtzahl der Bytes im Puffer.
/// @param[in,out] pos Startindex. Zeigt danach auf die erste Nichtziffer oder das Pufferende.
/// @return true, wenn mindestens eine Ziffer gelesen wurde, sonst false.
bool readDigits(const uint8_t* data, size_t length, size_t& pos) {
    const size_t start = pos;
    while (pos < length && data[pos] >= '0' && data[pos] <= '9') {
        ++pos;
    }
    return pos > start;
}

/// Prüft Vorzeichen, Ziffern, Nachkommastellen und Exponent einer JSON-Zahl.
/// ArduinoJson würde etwa +1 und 01 als 1 einlesen.
/// @param data Puffer mit den JSON-Daten.
/// @param length Gesamtzahl der Bytes im Puffer.
/// @param[in,out] pos Startindex der Zahl (pos < length). Steht bei Erfolg direkt
///                     hinter der Zahl und kann auch bei einem Fehler vorrücken.
/// @return true, wenn die Zahl gültig ist und ein Trennzeichen oder das Pufferende folgt,
///         sonst false.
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

/// Prüft Zahlen und Zeichenketten vor dem Einlesen mit ArduinoJson.
/// So werden auch Schlüssel ohne doppelte Anführungszeichen abgewiesen.
/// @param payload MQTT-Nutzdaten mit dem JSON-Text.
/// @param length Anzahl der zu prüfenden Bytes.
/// @return true, wenn die Vorprüfung keinen Fehler erkennt, sonst false.
///         Die vollständige JSON-Struktur prüft anschließend ArduinoJson.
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

    /// Liest ohne Parameter das nächste Byte aus data und verringert remaining um eins.
    /// @return Das gelesene Byte (0 bis 255) oder -1, wenn keine Bytes mehr übrig sind.
    int read() {
        if (remaining == 0) {
            return -1;
        }
        --remaining;
        return *data++;
    }
};

/// Liest genau ein JSON-Objekt und erlaubt danach nur Leerraum.
/// @param payload MQTT-Nutzdaten ohne erforderliches Nullzeichen am Ende.
/// @param length Anzahl der Nutzbytes (1 bis MAX_JSON_BYTES).
/// @param[out] doc Eingelesenes Dokument. Kann bei einem Fehler bereits verändert sein.
/// @return true, wenn das Einlesen gelingt und „bestellId“ eine positive Ganzzahl
///         im Wertebereich von uint32_t ist, sonst false.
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

/// Prüft die Bestellung und schreibt die ersten itemCount Artikel als JSON.
/// @param order Bestellung mit positiver ID, Arbeitsplatz und 1 bis MAX_ITEMS Artikeln.
///              Jeder Artikel braucht einen Namen und eine positive Menge.
/// @param[out] json JSON-Text für das Sekretariat. Bleibt bei einem Fehler unverändert.
/// @return true, wenn die Bestellung gültig ist und vollständig geschrieben wurde, sonst false.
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

/// Liest eine Bestellung und prüft die Bestell-ID, den Arbeitsplatz und jeden Artikel.
/// @param payload MQTT-Nutzdaten vom Terminal. Ein Nullzeichen am Ende ist nicht nötig.
/// @param length Anzahl der Nutzbytes (1 bis MAX_JSON_BYTES).
/// @param[out] order Vollständige Bestellung. Bleibt bei einem Fehler unverändert.
/// @return true bei einer gültigen Bestellung mit 1 bis MAX_ITEMS Artikeln, sonst false.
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

/// Prüft die Entscheidung für die gesamte Bestellung und schreibt sie mit der ID als JSON.
/// @param response Positive Bestell-ID und Status „angenommen“ oder „abgelehnt“.
/// @param[out] json JSON-Text für das Terminal. Bleibt bei einem Fehler unverändert.
/// @return true, wenn ID und Status gültig sind und vollständig geschrieben wurden, sonst false.
bool serializeOrderStatus(const OrderStatus& response, String& json) {
    if (response.orderId == 0 || !isValidStatus(response.status)) {
        return false;
    }
    JsonDocument doc;
    doc[KEY_ORDER_ID] = response.orderId;
    doc[KEY_STATUS] = response.status;
    return writeJson(doc, json);
}

/// Liest die Entscheidung des Sekretariats. Das Terminal gleicht die ID mit der offenen Bestellung ab.
/// @param payload MQTT-Nutzdaten mit Bestell-ID und Status.
/// @param length Anzahl der Nutzbytes (1 bis MAX_JSON_BYTES).
/// @param[out] response Eingelesene Entscheidung. Bleibt bei einem Fehler unverändert.
/// @return true bei einer gültigen Nachricht mit positiver ID und dem Status
///         „angenommen“ oder „abgelehnt“, sonst false.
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
