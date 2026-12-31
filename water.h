#pragma once
// ===== Owner: Raghad =====
// Water tank level (Water Level Sensor Model S) and the pump (relay + blue LED).
//
// DO NOT rename these variables or functions: sketch.ino and comms.h use them.
// Do not use delay().

#include "pins.h"
#include "config.h"

int  waterLevel = 0;            // tank level in %, 0-100
int  waterLow   = 0;            // 1 = below WATER_LOW_PCT (low-water alert)
int  tankFull   = 0;            // 1 = at or above WATER_FULL_PCT
int  pumpState  = 0;            // 1 = pump ON, 0 = pump OFF
int  waterFault = FAULT_NONE;   // FAULT_NONE, FAULT_WATER_SENSOR or FAULT_PUMP_TIMEOUT
unsigned long pumpStartedAt = 0;
int  autoMode   = AUTO_MODE_DEFAULT;   // 1 = AUTO (the ESP32 runs the pump by itself), 0 = MANUAL (dashboard only)

// Turns the pump on or off. Used by the dashboard ON/OFF commands too.
// Safety: refuses to turn ON when the tank is full or the sensor is faulty. Returns true if done.
bool setPump(bool on) {
  if (on && (tankFull || waterFault == FAULT_WATER_SENSOR)) {
    Serial.println("Pump ON refused: tank full or sensor fault");
    return false;
  }
  if (on && !pumpState) pumpStartedAt = millis();
  pumpState = on ? 1 : 0;
  digitalWrite(PUMP_RELAY_PIN, on ? RELAY_ON : RELAY_OFF);
  digitalWrite(PUMP_LED_PIN, on ? HIGH : LOW);
  return true;
}

void waterSetup() {
  pinMode(PUMP_RELAY_PIN, OUTPUT);
  pinMode(PUMP_LED_PIN, OUTPUT);
  setPump(false);               // pump always starts OFF (safe state)
}

// Called on every loop.
void waterUpdate() {
  // 1. Read the sensor (0-4095)
  int raw = analogRead(WATER_SENSOR_PIN);

  // 2. Impossible reading: report a sensor fault and stop the pump
  if (raw > 4090) {
    waterFault = FAULT_WATER_SENSOR;
    setPump(false);
    return;
  }
  if (waterFault == FAULT_WATER_SENSOR) waterFault = FAULT_NONE;   // sensor works again

  // 3. Convert the reading to % and check the low and full limits
  waterLevel = constrain(map(raw, WATER_RAW_EMPTY, WATER_RAW_FULL, 0, 100), 0, 100);
  waterLow = (waterLevel < WATER_LOW_PCT) ? 1 : 0;
  tankFull = (waterLevel >= WATER_FULL_PCT) ? 1 : 0;

  // 4. Tank full: stop the pump automatically (AUTO and MANUAL)
  if (tankFull && pumpState) setPump(false);

  // 5. Pump ran too long: stop it and report a fault.
  //    The fault clears when the pump is started again or the tank is full.
  if (waterFault == FAULT_PUMP_TIMEOUT && (pumpState || tankFull)) waterFault = FAULT_NONE;
  if (pumpState && millis() - pumpStartedAt > PUMP_TIMEOUT_MS) {
    setPump(false);
    waterFault = FAULT_PUMP_TIMEOUT;
  }

  // 6. AUTO mode: water low -> start the pump by itself (it stops at WATER_FULL_PCT, step 4).
  //    Never after a fault: a pump timeout waits for the farmer.
  if (autoMode && waterLow && !pumpState && waterFault == FAULT_NONE) {
    Serial.println("AUTO: water low, pump ON");
    setPump(true);
  }
}
