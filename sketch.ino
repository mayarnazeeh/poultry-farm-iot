// ===== Smart Poultry Farm: water and feed monitoring and control =====
// ESP32 + ThingSpeak, simulated in Wokwi.
// Team: Mayar (platform & control), Farah (feed), Raghad (water)

#include "secrets.h"
#include "pins.h"
#include "config.h"
#include "water.h"
#include "feed.h"
#include "comms.h"   // after water.h: MQTT commands call setPump()

unsigned long lastSend = 0;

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
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(ALARM_LED_PIN, OUTPUT);

  waterSetup();   // Raghad
  feedSetup();    // Farah
  connectWiFi();  // Mayar
  setupMqtt();    // Mayar
}

void loop() {
  maintainWiFi();   // reconnect if needed, never blocks
  maintainMqtt();   // receive pump commands from the dashboard

  waterUpdate();    // local water logic keeps running even offline
  feedUpdate();     // local feed logic keeps running even offline

  int fault = currentFault();
  updateAlarm(fault);

  if (lastSend == 0 || millis() - lastSend >= SEND_INTERVAL_MS) {
    lastSend = millis();
    Serial.printf("water=%d%%  feed=%d%%  pump=%d  feedLow=%d  fault=%d\n",
                  waterLevel, feedLevel, pumpState, feedLow, fault);
    sendToThingSpeak(waterLevel, feedLevel, pumpState, feedLow, fault);
  }
}
