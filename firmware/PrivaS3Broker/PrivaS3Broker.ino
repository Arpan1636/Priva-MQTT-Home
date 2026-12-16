#include <WiFi.h>
#include <WebServer.h>
#include <PicoMQTT.h>

// PRIVA MQTT HOME - ESP32-S3 N16R8
// LOCAL NETWORK PROTOTYPE: Do not forward TCP port 1883 to the internet.
// Libraries: PicoMQTT 1.3.x; ESP32 Arduino core 3.x
const char* HOME_SSID = "ENTER_HOME_WIFI_SSID";
const char* HOME_PASS = "ENTER_HOME_WIFI_PASSWORD";
const char* AP_SSID = "PRIVA-HOME";
const char* AP_PASS = "CHANGE_ME_12345";  // Change before flashing (8+ chars).
static const uint8_t AP_CHANNEL = 6;

PicoMQTT::Server broker;
WebServer server(80);
unsigned long lastWifiTry = 0, lastPrint = 0;

void apiStatus() {
  String s = "{\"name\":\"Priva MQTT Home\",\"broker\":true,\"brokerPort\":1883,";
  s += "\"apIp\":\"" + WiFi.softAPIP().toString() + "\",";
  s += "\"homeConnected\":";
  s += (WiFi.status() == WL_CONNECTED ? "true" : "false");
  s += ",\"homeIp\":\"" + (WiFi.status()==WL_CONNECTED ? WiFi.localIP().toString() : "") + "\"}";
  server.send(200, "application/json", s);
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);
  if (!WiFi.softAP(AP_SSID, AP_PASS, AP_CHANNEL)) Serial.println("AP start FAILED");
  WiFi.begin(HOME_SSID, HOME_PASS);
  lastWifiTry = millis();

  server.on("/api/status", HTTP_GET, apiStatus);
  server.begin();
  broker.begin();
  Serial.println("PRIVA MQTT Broker started. MQTT TCP 1883 (LAN only)");
  Serial.println("Node Wi-Fi: PRIVA-HOME");
  Serial.print("MQTT broker AP address: ");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();
  broker.loop();
  if (WiFi.status() != WL_CONNECTED && millis() - lastWifiTry > 15000UL) {
    lastWifiTry = millis();
    WiFi.disconnect();
    WiFi.begin(HOME_SSID, HOME_PASS);
  }
  if (millis() - lastPrint > 15000UL) {
    lastPrint = millis();
    Serial.printf("AP=%s clients=%d homeWiFi=%s homeIP=%s\n",
      WiFi.softAPIP().toString().c_str(),
      WiFi.softAPgetStationNum(),
      WiFi.status() == WL_CONNECTED ? "online" : "offline",
      WiFi.localIP().toString().c_str());
  }
  delay(2);
}
