#include <WiFi.h>
#include <PubSubClient.h>

// PRIVA MQTT HOME - ESP32-C3 Super Mini - Relay Node
// ESP32 Arduino core 3.x, PubSubClient. USB CDC On Boot: Enabled.
// Local MQTT only. NEVER expose port 1883 to the internet.

#define NODE_ID 1
#define RELAY_COUNT 1            // 1 to 4
#define RELAY_ACTIVE_LOW 1       // 1 = LOW turns relay ON
const uint8_t RELAY_PINS[4] = {5, 4, 6, 7};

const char* AP_SSID = "PRIVA-HOME";
const char* AP_PASS = "CHANGE_ME_12345"; // Replace locally: same password as S3 AP
IPAddress BROKER_IP(192, 168, 4, 1);
const uint16_t BROKER_PORT = 1883;

WiFiClient networkClient;
PubSubClient mqtt(networkClient);
String baseTopic, clientId;
bool relayStates[4] = {false, false, false, false};
unsigned long lastWiFiAttempt = 0, lastMqttAttempt = 0;
unsigned long lastHeartbeat = 0, lastStatusPrint = 0;
bool wasWiFiConnected = false, wasMqttConnected = false;

void setRelay(uint8_t index, bool on) {
  if (index >= RELAY_COUNT) return;
  digitalWrite(RELAY_PINS[index],
    RELAY_ACTIVE_LOW ? (on ? LOW : HIGH) : (on ? HIGH : LOW));
  relayStates[index] = on;
}
void allRelaysOff() {
  for (uint8_t i = 0; i < RELAY_COUNT; i++) {
    digitalWrite(RELAY_PINS[i], RELAY_ACTIVE_LOW ? HIGH : LOW);
    pinMode(RELAY_PINS[i], OUTPUT);
    setRelay(i, false);
  }
}
void publishRelayState(uint8_t index) {
  if (!mqtt.connected()) return;
  String topic = baseTopic + "/relay/" + String(index + 1) + "/state";
  mqtt.publish(topic.c_str(), relayStates[index] ? "ON" : "OFF", true);
}
void onMessage(char* topic, byte* payload, unsigned int length) {
  if (length == 0 || length > 3) return;
  String command;
  for (unsigned int i = 0; i < length; i++) command += (char)payload[i];
  if (command != "ON" && command != "OFF") return;

  String fullTopic(topic);
  String prefix = baseTopic + "/relay/";
  if (!fullTopic.startsWith(prefix) || !fullTopic.endsWith("/set")) return;

  String relayNumber = fullTopic.substring(prefix.length(), fullTopic.length() - 4);
  if (relayNumber.length() != 1 || relayNumber[0] < '1' ||
      relayNumber[0] > ('0' + RELAY_COUNT)) return;

  uint8_t index = relayNumber.toInt() - 1;
  bool on = (command == "ON");
  setRelay(index, on);
  publishRelayState(index);
  Serial.printf("Relay %u command: %s (GPIO %u)\n",
                index + 1, on ? "ON" : "OFF", RELAY_PINS[index]);
}
void connectMqtt() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return;
  if (lastMqttAttempt && millis() - lastMqttAttempt < 3000UL) return;
  lastMqttAttempt = millis();
  Serial.printf("Connecting to MQTT %s:%u ...\n",
                BROKER_IP.toString().c_str(), BROKER_PORT);

  String willTopic = baseTopic + "/availability";
  if (mqtt.connect(clientId.c_str(), willTopic.c_str(), 0, true, "offline")) {
    Serial.println("MQTT CONNECTED SUCCESS");
    String subscription = baseTopic + "/relay/+/set";
    bool subscribed = mqtt.subscribe(subscription.c_str());
    Serial.printf("Subscribe %s: %s\n",
                  subscription.c_str(), subscribed ? "OK" : "FAILED");
    mqtt.publish(willTopic.c_str(), "online", true);
    for (uint8_t i = 0; i < RELAY_COUNT; i++) publishRelayState(i);
  } else {
    Serial.printf("MQTT connection FAILED; state=%d\n", mqtt.state());
  }
}
void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\nPRIVA C3 RELAY NODE - STARTING");

  if (RELAY_COUNT < 1 || RELAY_COUNT > 4) {
    Serial.println("ERROR: RELAY_COUNT must be 1..4");
    while (true) delay(1000);
  }
  allRelaysOff();
  Serial.println("Relay outputs initialized OFF");
  baseTopic = "priva/node/" + String(NODE_ID);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);
  clientId = "priva-node-" + String(NODE_ID) + "-" + WiFi.macAddress();
  Serial.printf("Connecting Wi-Fi SSID: %s\n", AP_SSID);
  WiFi.begin(AP_SSID, AP_PASS);
  lastWiFiAttempt = millis();

  mqtt.setServer(BROKER_IP, BROKER_PORT);
  mqtt.setCallback(onMessage);
  mqtt.setBufferSize(256);
  mqtt.setKeepAlive(15);
}
void loop() {
  bool wifiNow = (WiFi.status() == WL_CONNECTED);
  if (wifiNow && !wasWiFiConnected) {
    Serial.printf("Wi-Fi CONNECTED, C3 IP: %s\n", WiFi.localIP().toString().c_str());
  }
  if (!wifiNow && wasWiFiConnected) Serial.println("Wi-Fi DISCONNECTED");
  wasWiFiConnected = wifiNow;

  if (!wifiNow && millis() - lastWiFiAttempt > 12000UL) {
    lastWiFiAttempt = millis();
    Serial.printf("Wi-Fi retry; status=%d\n", WiFi.status());
    WiFi.disconnect();
    WiFi.begin(AP_SSID, AP_PASS);
  }
  if (wifiNow) {
    connectMqtt();
    if (mqtt.connected()) {
      mqtt.loop();
      if (millis() - lastHeartbeat > 5000UL) {
        lastHeartbeat = millis();
        String heartbeat = String(millis() / 1000);
        mqtt.publish((baseTopic + "/heartbeat").c_str(), heartbeat.c_str());
      }
    }
  }
  bool mqttNow = mqtt.connected();
  if (!mqttNow && wasMqttConnected) Serial.println("MQTT DISCONNECTED");
  wasMqttConnected = mqttNow;

  if (millis() - lastStatusPrint > 5000UL) {
    lastStatusPrint = millis();
    Serial.printf("STATUS WiFi=%s MQTT=%s Node=%d\n",
      wifiNow ? "CONNECTED" : "OFFLINE",
      mqttNow ? "CONNECTED" : "OFFLINE", NODE_ID);
  }
  delay(5);
}
