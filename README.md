# Smart-ATIW – Digitales Material-Bestellsystem

Smart-ATIW ist ein Schulprojekt für den IT-Unterricht. Lernende sollen fehlende Bauteile direkt vom Arbeitsplatz aus beim Schulsekretariat anfragen können. Zwei ESP32 tauschen Bestellungen und Rückmeldungen über WLAN und MQTT aus.

## Stand des Projekts

Der erste MQTT-Verbindungstest nutzt zwei Arduino-Sketches aus diesem Repository.

| Sketch | Aufgabe |
| --- | --- |
| [Publisher/Publisher.ino](Publisher/Publisher.ino) | Sendet etwa einmal pro Sekunde einen festen Testwert per MQTT. |
| [Subscriber/Subscriber.ino](Subscriber/Subscriber.ino) | Empfängt den Testwert und gibt ihn im seriellen Monitor aus. |

Warenkorb, OLED-Anzeigen und Rückmeldungen aus dem Sekretariat sind für den Prototyp geplant.

## MQTT-Verbindung testen

Ihr braucht zwei ESP32 mit USB-Datenkabeln, ein WLAN und einen von beiden Geräten erreichbaren MQTT-Broker. Für den Verbindungstest reicht die serielle Ausgabe.

1. Installiert in der **Arduino IDE** das Boardpaket **ESP32 von Espressif Systems** und die Bibliothek **PubSubClient**.
2. Öffnet die beiden Sketches und tragt in jedem die WLAN-Daten für euren Testaufbau ein. Setzt `mqtt_broker` und `mqtt_port` passend zu eurem Broker.
3. Tragt in beiden Sketches **denselben Wert für `topic`** ein, zum Beispiel `smart-atiw/demo/temperatur`. In der aktuellen Version unterscheiden sich die voreingestellten Topics.
4. Übertragt den Publisher auf die erste ESP32 und den Subscriber auf die zweite.
5. Öffnet den seriellen Monitor des Subscribers mit **115200 Baud**. Sobald beide Boards verbunden sind, sollte der Testwert etwa einmal pro Sekunde erscheinen.

## Geplanter Ablauf der Bestellung

1. Am **Bestellterminal** wählen die Lernenden Artikel und Mengen aus einem mehrseitigen Katalog. Sobald der Warenkorb mindestens eine Position enthält, können sie ihn als eine Bestellung absenden.
2. Die **Sekretariatsstation** zeigt die Bestellung auf ihrem OLED-Display an. Bei längeren Bestellungen lässt sich die Liste per Taste durchblättern. Solange eine Bestellung offen ist, ist der Versand einer neuen Bestellung gesperrt.
3. Das Sekretariat bestätigt oder lehnt die Bestellung per Taste ab. Das Bestellterminal zeigt die Entscheidung an und gibt den Versand wieder frei. Die Teile werden im Sekretariat abgeholt.

Für diese Version sind zwei Topics vorgesehen. Das Bestellterminal veröffentlicht Aufträge als JSON auf `smart-atiw/bestellung` und hört auf `smart-atiw/status`. Die Sekretariatsstation liest das Bestelltopic und sendet ihre Rückmeldung mit der passenden Bestellnummer auf dem Statustopic. Als Broker ist ein lokaler Mosquitto-Server vorgesehen.
