#pragma once
// ===== Owner: Mayar =====
// Wi-Fi connection, automatic reconnect, sending readings to ThingSpeak over HTTP,
// and receiving pump ON/OFF commands from the Node-RED dashboard over MQTT.
// Must be included AFTER water.h (it calls setPump()).

#include <WiFi.h>
#include <HTTPClient.h>
#include <PubSubClient.h>
#include "secrets.h"
#include "config.h"

// MQTT (public HiveMQ broker, same one Node-RED uses)
#define MQTT_BROKER        "broker.hivemq.com"
#define MQTT_PORT          1883
#define MQTT_CMD_TOPIC     "poultry-farm-3608602/pump/cmd"     // Node-RED -> ESP32: "ON" / "OFF"
#define MQTT_STATE_TOPIC   "poultry-farm-3608602/pump/state"   // ESP32 -> Node-RED: confirmation
#define MQTT_MODE_TOPIC    "poultry-farm-3608602/pump/mode"    // Node-RED -> ESP32: "AUTO" / "MANUAL"
#define MQTT_MODESTATE_TOPIC "poultry-farm-3608602/pump/modestate" // ESP32 -> Node-RED: current mode

WiFiClient   mqttNet;      // socket used only by MQTT
WiFiClient   httpNet;      // separate socket for ThingSpeak, so an upload never touches the MQTT connection
PubSubClient mqtt(mqttNet);

unsigned long lastWiFiRetry = 0;
unsigned long lastMqttRetry = 0;
unsigned long wifiTestPauseUntil = 0;   // set by the "wifi off" test command
bool mqttWasConnected = false;

// First connection at start-up. Waits at most 15 s, then continues without Wi-Fi (offline mode).
void connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL);   // channel 6 in Wokwi, 0 on real hardware
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(300);
    Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected! IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("\nWiFi failed, will retry later");
  }
}

// Called every loop: if Wi-Fi is lost, try again every WIFI_RETRY_MS without blocking the farm logic.
void maintainWiFi() {
  if (millis() < wifiTestPauseUntil) return;   // test mode: Wi-Fi deliberately off
  if (WiFi.status() != WL_CONNECTED && millis() - lastWiFiRetry >= WIFI_RETRY_MS) {
    lastWiFiRetry = millis();
    Serial.println("WiFi lost, reconnecting...");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL);
  }
}

// Sends all six values in ONE request (ThingSpeak accepts one update per 15 s).
void sendToThingSpeak(int waterLevel, int feedLevel, int pumpState, int feedLow, int faultCode, int smallFeeder) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("No WiFi, skipping send (local control keeps running)");
    return;
  }

  String url = "http://api.thingspeak.com/update?api_key=" + String(TS_WRITE_API_KEY) +
               "&field1=" + String(waterLevel) +
               "&field2=" + String(feedLevel) +
               "&field3=" + String(pumpState) +
               "&field4=" + String(feedLow) +
               "&field5=" + String(faultCode) +
               "&field6=" + String(smallFeeder);

  HTTPClient http;
  http.setReuse(false);
  http.begin(httpNet, url);
  int httpCode = http.GET();
  String response = http.getString();
  http.end();

  // ThingSpeak returns the new entry number on success, or 0 if it rejected the update
  if (httpCode == 200 && response.toInt() > 0) {
    Serial.println("Sent OK, entry #" + response);
  } else {
    Serial.println("Send failed, HTTP " + String(httpCode) + ", response: " + response);
  }
}

// ---------- MQTT: remote pump control ----------

// Runs when a message arrives on MQTT_CMD_TOPIC
void publishMode() {
  mqtt.publish(MQTT_MODESTATE_TOPIC, autoMode ? "AUTO" : "MANUAL", true);
}

void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  String cmd;
  for (unsigned int i = 0; i < length; i++) cmd += (char)payload[i];
  cmd.trim();

  // Mode switch from the dashboard
  if (String(topic) == MQTT_MODE_TOPIC) {
    if (cmd == "AUTO" || cmd == "MANUAL") {
      autoMode = (cmd == "AUTO") ? 1 : 0;
      Serial.println("Mode set to " + cmd);
    }
    publishMode();
    return;
  }

  Serial.println("MQTT command received: " + cmd);

  // A manual ON/OFF from the farmer overrides AUTO
  if ((cmd == "ON" || cmd == "OFF") && autoMode) {
    autoMode = 0;
    Serial.println("Manual command: mode set to MANUAL");
    publishMode();
  }

  bool done = false;
  if (cmd == "ON")       done = setPump(true);    // setPump refuses if the tank is full or the sensor is faulty
  else if (cmd == "OFF") done = setPump(false);
  else Serial.println("Unknown command, ignored");

  // Tell the dashboard what really happened
  mqtt.publish(MQTT_STATE_TOPIC, pumpState ? "ON" : "OFF", true);
  if (!done) Serial.println("Command not executed (safety rule)");
}

void setupMqtt() {
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(onMqttMessage);
  mqtt.setKeepAlive(30);
}

// Called every loop: keeps the MQTT connection alive, reconnects every 5 s, never blocks for long.
void maintainMqtt() {
  if (WiFi.status() != WL_CONNECTED) return;

  // Log why the connection dropped (-3 = connection lost, -4 = timeout)
  if (mqttWasConnected && !mqtt.connected()) {
    Serial.println("MQTT disconnected, reason code: " + String(mqtt.state()));
    mqttWasConnected = false;
  }

  if (!mqtt.connected() && millis() - lastMqttRetry >= 5000) {
    lastMqttRetry = millis();
    String clientId = "poultry-esp32-3608602-" + String((uint32_t)ESP.getEfuseMac(), HEX);   // stable, unique per board
    Serial.print("Connecting to MQTT... ");
    if (mqtt.connect(clientId.c_str())) {
      Serial.println("connected");
      mqttWasConnected = true;
      mqtt.subscribe(MQTT_CMD_TOPIC, 1);
      mqtt.subscribe(MQTT_MODE_TOPIC, 1);
      mqtt.publish(MQTT_STATE_TOPIC, pumpState ? "ON" : "OFF", true);
      publishMode();
    } else {
      Serial.println("failed, rc=" + String(mqtt.state()));
    }
  }
  mqtt.loop();
}
