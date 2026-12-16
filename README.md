# Smart-ATIW – Digitales Material-Bestellsystem

Smart-ATIW ist ein Schulprojekt für den IT-Unterricht. Lernende sollen Bauteile direkt am Arbeitsplatz bestellen können. Das Sekretariat entscheidet über die Bestellung und schickt die Antwort an das Terminal zurück.

## Aktueller Stand

Die gemeinsamen Bibliotheken für das JSON-Protokoll und die Verbindung über WLAN und MQTT liegen in `lib/`. Beide `main.cpp` enthalten bisher nur den Startcode. Die Stationen melden sich im seriellen Monitor und warten in jedem Schleifendurchlauf 10 Millisekunden. Die Anbindung der Bibliotheken, die Bedienung der Geräte und die Bestelllogik stehen noch aus.

| Station | Zuständig | Hardware | Quellcode |
| --- | --- | --- | --- |
| Sekretariat (`office`) | Illia | ESP32 mit kleinem LCD, drei Tasten und einer LED | [src/office/main.cpp](src/office/main.cpp) |
| Bestellterminal (`terminal`) | Oleksandr | Elecrow CrowPanel 5″ (DIS07050H V3.0) mit ESP32-S3 und integriertem Touchscreen | [src/terminal/main.cpp](src/terminal/main.cpp) |

Die Pinbelegung im Sekretariat ist vorläufig. Das LCD-Modell und der GPIO für die LED sind noch offen.

## Zusammenarbeit in Git

| Branch | Inhalt |
| --- | --- |
| `main` | Gemeinsame Bibliotheken, Tests, Projektkonfiguration, Dokumentation und zusammengeführte Stationsstände |
| `office` | Illias Arbeit am Sekretariat in `src/office/` |
| `terminal` | Oleksandrs Arbeit am Bestellterminal in `src/terminal/` |

Legt neue Stationsbranches auf Basis des aktuellen `main` an. Übernehmt bei bestehenden Branches die gemeinsamen Änderungen aus `main`, bevor ihr die Bibliotheken einbindet. Stimmt Änderungen am Nachrichtenformat miteinander ab, damit beide Stationen dieselben Felder und Topics verwenden.

## Mit PlatformIO starten

Öffnet den Projektordner mit der [platformio.ini](platformio.ini) in VS Code mit PlatformIO. Beide Stationen verwenden Arduino C++. Jede PlatformIO-Umgebung wählt über `build_src_filter` den Quellordner der jeweiligen Station aus.

Führt im PlatformIO-Terminal den passenden Befehl aus, um die Firmware zu kompilieren. Dafür muss keine Platine angeschlossen sein.

| Station | Befehl zum Kompilieren | Erwartete Startmeldung |
| --- | --- | --- |
| Sekretariat | `pio run -e office` | `Sekretariatsstation gestartet.` |
| Bestellterminal | `pio run -e terminal` | `Bestellterminal gestartet.` |

Zum Prüfen der Startmeldung muss die passende Firmware bereits auf der Platine sein. Öffnet den seriellen Monitor am zugehörigen USB-Port mit **115200 Baud** und drückt kurz die Reset-Taste. Die Meldung erscheint im Monitor. Die Displays bleiben vorerst ungenutzt.

## Tests auf dem Office-ESP32

**Jeder der folgenden Testbefehle ersetzt die aktuelle Firmware auf der angeschlossenen Platine.** Schließt den seriellen Monitor und verbindet den Office-ESP32 per USB. Ersetzt in den Befehlen `COM6` durch den Port eurer Platine. Beide Testprogramme laufen unabhängig von `src/office/main.cpp`.

### Protokoll ohne WLAN testen

Die [14 Protokolltests](test/test_protocol/test_main.cpp) benötigen weder Zugangsdaten noch einen Broker.

```sh
pio test -e office -f test_protocol --upload-port COM6 --test-port COM6 -v
```

### Bestellung mit MQTT Explorer senden

Beim [Netzwerktest](test/test_station_network/test_main.cpp) übernimmt MQTT Explorer die Rolle des Terminals. Für den späteren Betrieb ist ein lokaler Mosquitto-Broker vorgesehen. Für den hier beschriebenen Test verwenden wir den [öffentlichen Testbroker von Mosquitto](https://test.mosquitto.org/). Port `1883` ist unverschlüsselt. Andere Teilnehmer können Nachrichten lesen und senden. Verwendet nur die fiktiven Testdaten und ein für das Projekt freigegebenes Netz.

1. Kopiert [secrets.example.h](include/secrets.example.h) bei Bedarf nach `include/secrets.h`. Tragt dort lokal die WLAN-Daten ein. Setzt `MQTT_BROKER` auf `"test.mosquitto.org"` und `MQTT_PORT` auf `1883`. Ohne die lokale Datei überspringt PlatformIO den Verbindungstest und führt den Nachrichtenaustausch nicht aus.
2. Wählt in MQTT Explorer `mqtt://`, denselben Host und Port, ohne TLS, Benutzername oder Passwort. Abonniert unter **Advanced** ausdrücklich `smart-atiw/status` und optional `smart-atiw/bestellung`. Verbindet euch vor dem Test, damit ihr die Antwort seht.
3. Bereitet unter **Publish** das Topic `smart-atiw/bestellung` mit **JSON**, **QoS 0** und ausgeschaltetem **Retain** vor. Kopiert diese Bestellung in das Eingabefeld und wartet mit dem Senden.

   ```json
   {
     "bestellId": 731942,
     "arbeitsplatz": "TEST-01",
     "artikel": [{"name": "LED", "menge": 5}]
   }
   ```

4. Startet den Netzwerktest im PlatformIO-Terminal.

   ```sh
   pio test -e office -f test_station_network --upload-port COM6 --test-port COM6 -v
   ```

5. Die Platine hat 60 Sekunden für den Verbindungsaufbau. Sobald `Testbestellung 731942 innerhalb von 3 Minuten senden.` erscheint, klickt innerhalb von **180 Sekunden** einmal auf **Publish**.
6. Prüft in MQTT Explorer unter `smart-atiw/status` die neueste Nachricht in **History**. Die erwartete Antwort lautet `{"bestellId":731942,"status":"angenommen"}`.

**Pro Durchlauf beantwortet die Testfirmware genau eine passende Bestellung.** Eine andere ID wie `731943`, ein anderer Arbeitsplatz oder eine geänderte Artikelliste lösen keine Antwort aus. Für eine Wiederholung drückt **EN/Reset**, wartet auf die Verbindung und sendet dieselbe Bestellung erneut. Der Inhalt der Antwort bleibt gleich. In **History** erkennt ihr den neuen Eintrag. Für einen neuen PlatformIO-Testbericht führt ihr den Testbefehl erneut aus.

### Bisherige Ergebnisse

| Prüfung | Ergebnis |
| --- | --- |
| Startcode und separate Beispiele mit beiden Bibliotheken | Für ESP32 und ESP32-S3 kompiliert |
| `test_protocol` auf dem Office-ESP32 | 14 von 14 bestanden |
| `test_station_network` auf dem Office-ESP32 | 2 von 2 bestanden, Antwort zusätzlich in MQTT Explorer empfangen |

Die automatische Wiederverbindung nach einem Verbindungsabbruch und der Austausch zwischen zwei physischen Stationen stehen noch aus.

## Geplanter Bestellablauf

1. Am Touchscreen wählen die Lernenden mindestens einen Artikel aus und geben für jeden Artikel eine positive Stückzahl an. Nach dem Absenden sperrt das Terminal weitere Bestellungen.
2. Im Sekretariat leuchtet die LED auf. Das LCD zeigt den Arbeitsplatz, den aktuellen Artikel und die Stückzahl. Mit der ersten Taste blättert das Sekretariat durch die Artikel.
3. Mit der zweiten Taste nimmt das Sekretariat die gesamte Bestellung an, mit der dritten lehnt es sie ab. Die Station sendet die Entscheidung und schaltet anschließend die LED aus.
4. Das Terminal zeigt die Entscheidung zur offenen Bestellung an und gibt danach den Versand wieder frei. Die Stationen ignorieren doppelte Nachrichten und Antworten mit einer fremden Bestell-ID.

## Kommunikationsprotokoll – Entwurf 1.0

Die Stationen tauschen laut Entwurf JSON-Nachrichten über WLAN und einen lokalen Mosquitto-Broker aus. Die Rolle der Station bestimmt, welches Topic sie abonniert und auf welches sie sendet.

| MQTT-Topic | Richtung | Inhalt |
| --- | --- | --- |
| `smart-atiw/bestellung` | Terminal → Sekretariat | Feste Arbeitsplatz-ID, Bestell-ID und Artikelliste mit Stückzahlen |
| `smart-atiw/status` | Sekretariat → Terminal | Dieselbe Bestell-ID und der Status `angenommen` oder `abgelehnt` |

### Bestellung

Das Terminal sendet die Bestellung auf `smart-atiw/bestellung`. Alle aufgeführten Felder sind Pflichtfelder. Die Groß- und Kleinschreibung der Feldnamen ist verbindlich.

```json
{
  "bestellId": 1,
  "arbeitsplatz": "A01",
  "artikel": [
    { "name": "Widerstand", "menge": 5 },
    { "name": "LED", "menge": 3 }
  ]
}
```

| Feld | JSON-Typ | Regel |
| --- | --- | --- |
| `bestellId` | Zahl | Eindeutige ganze Zahl von 1 bis 4 294 967 295 (`uint32_t`) |
| `arbeitsplatz` | String | Feste, nicht leere Kennung des Terminals, hier `A01` |
| `artikel` | Array | 1 bis 10 Artikelobjekte |
| `artikel[].name` | String | Nicht leerer Name des Bauteils |
| `artikel[].menge` | Zahl | Ganze Zahl von 1 bis 65 535 (`uint16_t`) |

### Bestellstatus

Das Sekretariat sendet die Entscheidung für die gesamte Bestellung auf `smart-atiw/status`. Beide Felder sind Pflichtfelder.

```json
{
  "bestellId": 1,
  "status": "angenommen"
}
```

| Feld | JSON-Typ | Regel |
| --- | --- | --- |
| `bestellId` | Zahl | Dieselbe ganze Zahl wie in der Bestellung |
| `status` | String | Genau `angenommen` oder `abgelehnt` |

### Verarbeitung und Wiederholungen

1. Der Entwurf geht von einem Terminal aus. Es vergibt für jede neue Bestellung die nächste ID und speichert sie vor dem ersten Senden mit `Preferences` im nichtflüchtigen Speicher (NVS). Schlägt das Speichern fehl, sendet es die Bestellung nicht. Bei einer erneuten Übertragung bleiben ID und Inhalt unverändert.
2. Beide Stationen verwerfen ungültiges JSON und Nachrichten mit fehlenden oder ungültigen Pflichtfeldern. Der Zustand der laufenden Bestellung bleibt dabei unverändert.
3. Solange eine Bestellung offen ist, legt das Sekretariat für dieselbe ID keinen zweiten Vorgang an. Hat es bereits entschieden, sendet es bei einer Wiederholung die gespeicherte Entscheidung erneut. Eine weitere Eingabe ist dafür nicht erforderlich.
4. Das Terminal verarbeitet eine Antwort nur, wenn die ID zur offenen Bestellung gehört. Erst nachdem es die Entscheidung angezeigt hat, gibt es die nächste Bestellung frei. Weitere Antworten zur abgeschlossenen Bestellung ignoriert es.

### Offene Fragen für die Stationen

- Wie stellen die Stationen nach einem Neustart eine offene Bestellung oder die letzte Entscheidung wieder her? Der gespeicherte ID-Zähler allein enthält diese Informationen nicht.
- Wann wiederholt das Terminal eine Bestellung, wenn die Antwort ausbleibt?

## Gemeinsame Bibliotheken

### Protocol

[protocol.h](lib/protocol/protocol.h) definiert `Item`, `Order`, `OrderStatus`, Topics und Grenzwerte. [protocol.cpp](lib/protocol/protocol.cpp) prüft und erzeugt JSON mit ArduinoJson. Alle vier Funktionen geben bei einem Fehler `false` zurück und lassen die Ausgabe unverändert.

| Funktion | Station | Aufgabe |
| --- | --- | --- |
| `serializeOrder(order, json)` | Terminal | Bestellung prüfen und als JSON schreiben |
| `deserializeOrder(payload, length, order)` | Sekretariat | Bestellung samt allen Artikeln einlesen |
| `serializeOrderStatus(response, json)` | Sekretariat | ID und Entscheidung als JSON schreiben |
| `deserializeOrderStatus(payload, length, response)` | Terminal | ID und Entscheidung einlesen |

Eine Nachricht darf höchstens 1024 Byte umfassen. Für ID und Menge sind positive ganze Zahlen vorgeschrieben. Schreibweisen wie `+1` und `01` sind als JSON-Zahlen ungültig. Die Arbeitsplatzkennung `"01"` ist als Text zulässig. Die [Protokolltests](test/test_protocol/test_main.cpp) prüfen unter anderem diese Fälle, die Größenlimits und den Erhalt der bisherigen Daten bei Fehlern.

### StationNetwork

[station_network.h](lib/station_network/station_network.h) definiert die Schnittstelle. [station_network.cpp](lib/station_network/station_network.cpp) verwaltet WLAN und PubSubClient. Jede Rolle hat eine eigene MQTT-Client-ID. Der Entwurf sieht eine Station pro Rolle vor.

| Funktion | Verwendung |
| --- | --- |
| `begin(station, config, onMessage)` | Einmal in `setup()` aufrufen. Prüft den MQTT-Puffer von 1056 Byte und startet die Verbindung. Bei `false` die Meldung im seriellen Monitor prüfen. |
| `loop()` | In jedem Durchlauf der Hauptschleife aufrufen. Empfängt Nachrichten, stellt Verbindungen wieder her und fordert das Abo nach jeder neuen MQTT-Verbindung an. |
| `connected()` | Gibt an, ob WLAN und MQTT verbunden sind. |
| `publish(json)` | Sendet auf dem Ausgangstopic der Rolle. Bei `false` muss die Station selbst entscheiden, wann sie erneut sendet. |

MQTT verwendet QoS 0. Auch bei `publish() == true` fehlt eine Empfangsbestätigung der Gegenstelle. Die Bibliothek führt keine Warteschlange. Verarbeitet die Nutzdaten direkt in `onMessage`, da PubSubClient den Puffer wiederverwendet.

Der serielle Monitor zeigt Verbindungswechsel und Fehlercodes. Bei fehlendem WLAN versucht die Bibliothek alle 15 Sekunden einen neuen Verbindungsaufbau. Sobald WLAN verfügbar ist, startet der erste MQTT-Versuch, danach folgen bei Bedarf weitere Versuche im Abstand von 5 Sekunden. Für den lokalen Broker gelten 300 ms für den TCP-Verbindungsversuch und 1 Sekunde für das Warten auf die MQTT-Antwort. PubSubClient arbeitet synchron. Einzelne Aufrufe können daher die Bedienung kurz verzögern.

## Beispiele für beide Stationen

Die folgenden Ausschnitte zeigen die Einbindung in den jeweiligen Entwicklungszweig. Kombiniert den gemeinsamen Teil mit dem Abschnitt für eure Station. Die Beispiele verwenden den seriellen Monitor als Anzeige. Die Tasten, die Vergabe und Speicherung der IDs sowie die Wiederholung von Nachrichten sind im Stationscode zu ergänzen.

### Gemeinsamer Start und Zugangsdaten

Für den aktuellen Startcode sind keine Zugangsdaten erforderlich. Für die Beispiele kopiert ihr [include/secrets.example.h](include/secrets.example.h) lokal nach `include/secrets.h` und tragt die Daten des freigegebenen WLANs und Brokers ein. Git ignoriert die lokale Datei. Verwendet für `MQTT_BROKER` ein dauerhaft gültiges Zeichenkettenliteral, etwa die lokale IP-Adresse als Text.

```cpp
#include <Arduino.h>
#include <protocol.h>
#include <station_network.h>
#include "secrets.h"

void onMessage(const uint8_t* payload, size_t length);

void startNetwork(StationNetwork::Station station) {
    Serial.begin(115200);
    const StationNetwork::Config config{WIFI_SSID, WIFI_PASSWORD, MQTT_BROKER, MQTT_PORT};
    if (!StationNetwork::begin(station, config, onMessage)) {
        Serial.println("Netzwerkstart fehlgeschlagen.");
    }
}

void loop() {
    StationNetwork::loop();
}
```

### Terminal · Oleksandr

Ruft `sendOrder(order)` nach dem Speichern der neuen ID auf. Das Terminal merkt sich die ID, bis es die passende Entscheidung angezeigt hat. Bei einem Sendefehler bleibt der Aufrufer für die Bestellung zuständig.

```cpp
uint32_t pendingId = 0;

void setup() {
    startNetwork(StationNetwork::Station::Terminal);
}

bool sendOrder(const Protocol::Order& order) {
    String json;
    if (pendingId != 0 || !Protocol::serializeOrder(order, json) ||
        !StationNetwork::publish(json)) {
        return false;
    }
    pendingId = order.orderId;
    return true;
}

void onMessage(const uint8_t* payload, size_t length) {
    Protocol::OrderStatus response;
    if (Protocol::deserializeOrderStatus(payload, length, response) &&
        response.orderId == pendingId) {
        Serial.println(response.status);
        pendingId = 0;
    }
}
```

### Sekretariat · Illia

Die ID 0 bedeutet, dass keine Bestellung offen ist. Während eine Bestellung offen ist, bleibt sie bei weiteren Nachrichten unverändert. Die Entscheidungstasten rufen später `sendDecision(true)` oder `sendDecision(false)` auf. Für erneute Anfragen nach dem Abschluss muss das Sekretariat zusätzlich die letzte Entscheidung samt ID speichern.

```cpp
Protocol::Order pendingOrder;

void setup() {
    startNetwork(StationNetwork::Station::Office);
}

void onMessage(const uint8_t* payload, size_t length) {
    if (pendingOrder.orderId == 0 &&
        Protocol::deserializeOrder(payload, length, pendingOrder)) {
        Serial.println(pendingOrder.workstation);
    }
}

bool sendDecision(bool accepted) {
    Protocol::OrderStatus response;
    response.orderId = pendingOrder.orderId;
    response.status = accepted ? Protocol::STATUS_ACCEPTED : Protocol::STATUS_REJECTED;
    String json;
    if (!Protocol::serializeOrderStatus(response, json) || !StationNetwork::publish(json)) {
        return false;
    }
    pendingOrder.orderId = 0;
    return true;
}
```
