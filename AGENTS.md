# AGENTS.md

## Projekt und Einstieg

Smart-ATIW ist ein Schulprojekt für ein digitales Material-Bestellsystem mit zwei ESP32. Die vorhandenen Arduino-Sketches dienen derzeit dem MQTT-Verbindungstest. Der geplante Bestellablauf steht in der README.

- `Publisher/Publisher.ino` gehört zum Bestellterminal.
- `Subscriber/Subscriber.ino` gehört zur Station im Sekretariat.
- Beide Sketches verwenden den Arduino-ESP32-Core und `PubSubClient`.

## Regeln für den Bestellablauf

- Eine Bestellung kann eine oder mehrere Positionen enthalten. Bei leerem Warenkorb bleibt der Versand gesperrt.
- Es darf jeweils nur eine Bestellung offen sein. Nach dem Absenden gibt das Terminal den Versand erst wieder frei, wenn es eine Bestätigung oder Ablehnung zur passenden Bestell-ID erhält.
- Das Sekretariat kann die Positionen durchblättern und den Auftrag per Taste bestätigen oder ablehnen.
- Bestellungen und Rückmeldungen laufen über getrennte MQTT-Topics. Änderungen an Topics, JSON-Feldern oder Statuswerten müssen in beiden Sketches zusammenpassen.

## Änderungen und Prüfung

- Halte Änderungen auf die jeweilige Aufgabe beschränkt. Aktualisiere die README, wenn sich Einrichtung oder Bedienung ändern.
- Halte WLAN- und Broker-Zugangsdaten aus Commits und serieller Ausgabe heraus.
- Kompiliere bei Änderungen an der MQTT-Schnittstelle beide Sketches, wenn die ESP32-Toolchain verfügbar ist.
- Prüfe bei Änderungen am Bestellablauf einen leeren Warenkorb, eine Bestellung mit einer Position und eine Bestellung mit mehreren Positionen. Prüfe auch die Versandsperre und die Freigabe nach Bestätigung und Ablehnung.
- Gib an, welche Prüfungen du tatsächlich durchgeführt hast. Ein Test auf zwei ESP32 ist ein eigener Prüfschritt.
