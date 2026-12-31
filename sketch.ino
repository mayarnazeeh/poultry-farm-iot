// ===== Smart Poultry Farm: water and feed monitoring and control =====
// ESP32 + ThingSpeak + Node-RED (MQTT), simulated in Wokwi.
// Team: Mayar (platform & control), Farah (feed), Raghad (water)

#include <esp_task_wdt.h>
#include <esp_arduino_version.h>
#include "secrets.h"
#include "pins.h"
#include "config.h"
#include "water.h"
#include "feed.h"
#include "comms.h"   // after water.h: MQTT commands call setPump()

#define WDT_TIMEOUT_S  30   // if loop() is stuck for 30 s, the ESP32 restarts by itself

unsigned long lastSend = 0;

// ---------- Watchdog ----------
// Restarts the ESP32 if the program hangs. After a restart every actuator starts OFF (safe state).
void setupWatchdog() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  esp_task_wdt_config_t cfg = { .timeout_ms = WDT_TIMEOUT_S * 1000, .idle_core_mask = 0, .trigger_panic = true };
  esp_task_wdt_reconfigure(&cfg);
#else
  esp_task_wdt_init(WDT_TIMEOUT_S, true);
#endif
  esp_task_wdt_add(NULL);   // watch the loop() task
}

// Tells why the ESP32 started: normal power-on, or a watchdog restart
void printResetReason() {
  esp_reset_reason_t r = esp_reset_reason();
  if (r == ESP_RST_TASK_WDT || r == ESP_RST_INT_WDT || r == ESP_RST_WDT) {
    Serial.println(">>> Restarted by the WATCHDOG (program was stuck). Pump starts OFF.");
  } else {
    Serial.println(">>> Normal start");
  }
}

// ---------- Test commands (type them in the Wokwi Serial Monitor) ----------
//   wifi off : drop Wi-Fi for 30 s to test offline mode, then it reconnects by itself
//   hang     : freeze the program to test the watchdog restart
void handleTestCommands() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd == "wifi off") {
    Serial.println("TEST: Wi-Fi OFF for 30 s (local control keeps running)");
    WiFi.disconnect();
    wifiTestPauseUntil = millis() + 30000;
  } else if (cmd == "hang") {
    Serial.println("TEST: program stuck... the watchdog should restart the ESP32 in 30 s");
    while (true) { }   // never feeds the watchdog
  } else if (cmd.length() > 0) {
    Serial.println("Commands: wifi off | hang");
  }
}

// One fault code for the whole system
int currentFault() {
  if (waterFault != FAULT_NONE) return waterFault;
  if (feedFault  != FAULT_NONE) return feedFault;
  return FAULT_NONE;
}

// Local alarm: works even with no internet
void updateAlarm(int fault) {
  if (fault != FAULT_NONE) {
    digitalWrite(ALARM_LED_PIN, HIGH);
    tone(BUZZER_PIN, 1000);
  } else {
    digitalWrite(ALARM_LED_PIN, LOW);
    noTone(BUZZER_PIN);
  }
}

void setup() {
  Serial.begin(115200);
  printResetReason();
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(ALARM_LED_PIN, OUTPUT);

  waterSetup();   // Raghad (pump starts OFF)
  feedSetup();    // Farah
  connectWiFi();  // Mayar
  setupMqtt();    // Mayar
  setupWatchdog();
}

void loop() {
  esp_task_wdt_reset();   // "I am alive" signal to the watchdog
  handleTestCommands();

  maintainWiFi();   // reconnect if needed, never blocks
  maintainMqtt();   // receive pump commands from the dashboard

  waterUpdate();    // local water logic keeps running even offline
  feedUpdate();     // local feed logic keeps running even offline

  int fault = currentFault();
  updateAlarm(fault);

  // Tell the dashboard at once when the pump changes by itself (AUTO, tank full, timeout, fault)
  static int lastPumpState = -1;
  if (pumpState != lastPumpState && mqtt.connected()) {
    mqtt.publish(MQTT_STATE_TOPIC, pumpState ? "ON" : "OFF", true);
    lastPumpState = pumpState;
  }

  if (lastSend == 0 || millis() - lastSend >= SEND_INTERVAL_MS) {
    lastSend = millis();
    Serial.printf("water=%d%%  bigFeeder=%d%% (%s)  smallFeeder=%d%%  pump=%d (%s)  feedLow=%d  fault=%d  wifi=%s\n",
                  waterLevel, feedLevel, feedStatus.c_str(), trayLevel, pumpState, autoMode ? "AUTO" : "MANUAL", feedLow, fault,
                  WiFi.status() == WL_CONNECTED ? "online" : "OFFLINE");
    sendToThingSpeak(waterLevel, feedLevel, pumpState, feedLow, fault, trayLevel);
  }
}
