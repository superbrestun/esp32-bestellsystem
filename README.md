# Smart-ATIW – Digitales Material-Bestellsystem

Smart-ATIW ist ein Schulprojekt für den IT-Unterricht. Lernende sollen Bauteile direkt am Arbeitsplatz bestellen können. Das Sekretariat entscheidet über die Bestellung und schickt die Antwort an das Terminal zurück.

## Aktueller Stand

Beide Stationen geben beim Start einmal ihren Namen im seriellen Monitor aus. Die Hauptschleife wartet jeweils 10 Millisekunden. WLAN, MQTT, die Bedienung der Geräte und die Bestelllogik sind noch nicht implementiert.

| Station | Zuständig | Hardware | Quellcode |
| --- | --- | --- | --- |
| Sekretariat (`office`) | Illia | ESP32 mit kleinem LCD, drei Tasten und einer LED | [src/office/main.cpp](src/office/main.cpp) |
| Bestellterminal (`terminal`) | Oleksandr | Elecrow CrowPanel 5″ (DIS07050H V3.0) mit ESP32-S3 und integriertem Touchscreen | [src/terminal/main.cpp](src/terminal/main.cpp) |

Die Pinbelegung im Sekretariat ist vorläufig. Das LCD-Modell und der GPIO für die LED sind noch offen.

## Mit PlatformIO starten

Öffnet den Projektordner mit der [platformio.ini](platformio.ini) in VS Code mit PlatformIO. Beide Stationen verwenden Arduino C++. Jede PlatformIO-Umgebung wählt über `build_src_filter` den Quellordner der jeweiligen Station aus.

Führt im PlatformIO-Terminal den passenden Befehl aus, um die Firmware zu kompilieren. Dafür muss keine Platine angeschlossen sein.

| Station | Befehl zum Kompilieren | Erwartete Startmeldung |
| --- | --- | --- |
| Sekretariat | `pio run -e office` | `Sekretariatsstation gestartet.` |
| Bestellterminal | `pio run -e terminal` | `Bestellterminal gestartet.` |

Zum Prüfen der Startmeldung muss die passende Firmware bereits auf der Platine sein. Öffnet den seriellen Monitor am zugehörigen USB-Port mit **115200 Baud** und drückt kurz die Reset-Taste. Die Meldung erscheint im Monitor. Die Displays bleiben vorerst ungenutzt.

## Geplanter Bestellablauf

1. Am Touchscreen wählen die Lernenden mindestens einen Artikel aus und geben für jeden Artikel eine positive Stückzahl an. Nach dem Absenden sperrt das Terminal weitere Bestellungen.
2. Im Sekretariat leuchtet die LED auf. Das LCD zeigt den Arbeitsplatz, den aktuellen Artikel und die Stückzahl. Mit der ersten Taste blättert das Sekretariat durch die Artikel.
3. Mit der zweiten Taste nimmt das Sekretariat die gesamte Bestellung an, mit der dritten lehnt es sie ab. Die Station sendet die Entscheidung und schaltet anschließend die LED aus.
4. Das Terminal zeigt die Entscheidung zur offenen Bestellung an und gibt danach den Versand wieder frei. Die Stationen ignorieren doppelte Nachrichten und Antworten mit einer fremden Bestell-ID.

## Geplante MQTT-Nachrichten

Die Stationen sollen JSON-Nachrichten über WLAN und einen lokalen Mosquitto-Broker austauschen. Die gemeinsamen Definitionen sind für [lib/protokol/protokol.h](lib/protokol/protokol.h) vorgesehen.

| MQTT-Topic | Richtung | Inhalt |
| --- | --- | --- |
| `smart-atiw/bestellung` | Terminal → Sekretariat | Feste Arbeitsplatz-ID, Bestell-ID und Artikelliste mit Stückzahlen |
| `smart-atiw/status` | Sekretariat → Terminal | Dieselbe Bestell-ID und der Status `angenommen` oder `abgelehnt` |

Für den aktuellen Stand sind keine Zugangsdaten erforderlich. Für die spätere WLAN- und MQTT-Verbindung dient [include/secrets.example.h](include/secrets.example.h) als Vorlage. Speichert Zugangsdaten nur lokal in `include/secrets.h`. Git ignoriert diese Datei.
