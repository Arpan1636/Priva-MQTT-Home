#include <WiFi.h>
#include <PubSubClient.h>

// ESP32-C3 Super Mini — PRIVA HOME Node 1
// Install PubSubClient, ESP32 Arduino core 3.x.
#define NODE_ID 1
#define RELAY_COUNT 1          // 1..4
#define RELAY_ACTIVE_LOW 1     // Many relay modules use active LOW
const uint8_t RELAY_PINS[4] = {5,4,6,7};
const char* AP_SSID = "PRIVA-HOME";
const char* AP_PASS = "CHANGE_ME_12345"; // Must match S3 AP password.
IPAddress BROKER(192,168,4,1);
WiFiClient socketClient;
PubSubClient mqtt(socketClient);
bool states[4] = {false,false,false,false};
unsigned long lastWifiTry=0, lastMqttTry=0, lastBeat=0;
String base;

void safeOff() {
  for (int r=0;r<RELAY_COUNT;r++) {
    digitalWrite(RELAY_PINS[r], RELAY_ACTIVE_LOW ? HIGH : LOW);
    pinMode(RELAY_PINS[r], OUTPUT);
  }
}
void handleMessage(char* topic, byte* payload, unsigned int len) {
  if(len==0 || len>3) return;
  String content;
  for (unsigned i=0;i<len;i++)content+=(char)payload[i];
  if(content!="ON" && content!="OFF")return;
  String t(topic), head=base+"/relay/";
  if(!t.startsWith(head) || !t.endsWith("/set"))return;
  String rid=t.substring(head.length(),t.length()-4);
  if(rid.length()!=1 || rid[0]<'1' || rid[0]>('0'+RELAY_COUNT))return;
  int idx=rid.toInt()-1;
  bool on=content=="ON";
  digitalWrite(RELAY_PINS[idx], RELAY_ACTIVE_LOW ? (on?LOW:HIGH) : (on?HIGH:LOW));
  states[idx]=on;
  mqtt.publish((base+"/relay/"+rid+"/state").c_str(),on?"ON":"OFF",true);
}
void connectBroker() {
  if(WiFi.status()!=WL_CONNECTED || mqtt.connected()) return;
  if(millis()-lastMqttTry<3000UL && lastMqttTry) return;
  lastMqttTry=millis();
  String cid="priva-node-"+String(NODE_ID)+"-"+WiFi.macAddress();
  if(mqtt.connect(cid.c_str(),(base+"/availability").c_str(),0,true,"offline")) {
    mqtt.subscribe((base+"/relay/+/set").c_str());
    mqtt.publish((base+"/availability").c_str(),"online",true);
    for(int r=0;r<RELAY_COUNT;r++)
      mqtt.publish((base+"/relay/"+String(r+1)+"/state").c_str(),states[r]?"ON":"OFF",true);
    Serial.println("MQTT connected");
  }
}
void setup() {
  Serial.begin(115200);
  safeOff();
  base="priva/node/"+String(NODE_ID);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(AP_SSID,AP_PASS);
  lastWifiTry=millis();
  mqtt.setServer(BROKER,1883);
  mqtt.setCallback(handleMessage);
  mqtt.setBufferSize(256);
}
void loop() {
  if(WiFi.status()!=WL_CONNECTED && (!lastWifiTry || millis()-lastWifiTry>12000UL)) {
    lastWifiTry=millis();WiFi.disconnect();WiFi.begin(AP_SSID,AP_PASS);
  }
  connectBroker();
  if(mqtt.connected()) {
    mqtt.loop();
    if(millis()-lastBeat>5000UL) {
      lastBeat=millis();
      mqtt.publish((base+"/heartbeat").c_str(),String(millis()/1000).c_str());
    }
  }
  delay(5);
}
