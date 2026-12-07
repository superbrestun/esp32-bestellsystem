
#include <WiFi.h> //Wifi Bibliothek
#include <PubSubClient.h>//MQTT Bibliothek

// WiFi
const char *ssid = "ATIW-IoT"; // Enter your WiFi name
const char *password = "ATIW-IoT";  // Enter WiFi password

// MQTT Broker
const char *mqtt_broker = "test.mosquitto.org";
const char *topic = "OLE/temp";
const char *mqtt_username = "";
const char *mqtt_password = "";
const int mqtt_port = 1883;

WiFiClient espClient;
PubSubClient client(espClient);

String tempString;

//callback Methode für den Empfang der Nachrichten
void callback(char* topic, byte* payload, unsigned int length) {
 
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  int i=0;
  String tempString="";
  for (i;i<length;i++) {
    tempString+=(char)payload[i];
  }

  Serial.println(tempString);

  float temp = tempString.toFloat();

  Serial.println(temp);

}

void setup() {
  Serial.begin(115200);

  // connecting to a WiFi network
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.println(WiFi.status());
    Serial.println("Connecting to WiFi..");
  }
  Serial.println("Connected to the WiFi network");
  //connecting to a mqtt broker
  client.setServer(mqtt_broker, mqtt_port);
  while (!client.connected()) {
    String client_id = "esp32-client-";
    client_id += String(WiFi.macAddress());
    Serial.printf("The client %s connects to the local mqtt broker\n", client_id.c_str());
    if (client.connect(client_id.c_str(), mqtt_username, mqtt_password)) {
      Serial.println("Local broker connected");
    } else {
      Serial.print("failed with state ");
      Serial.print(client.state());
      delay(2000);
    }
   
  }
  client.subscribe(topic);
  client.setCallback(callback);
}

void loop() {
  // put your main code here, to run repeatedly:
 
   client.loop();   
  
}
