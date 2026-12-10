#pragma once
// ===== Owner: Raghad =====
// Water tank level (Water Level Sensor Model S) and the pump (relay + blue LED).
//
// DO NOT rename these variables or functions: sketch.ino and comms.h use them.
// Fill in the parts marked TODO. Do not use delay().

#include "pins.h"
#include "config.h"

int  waterLevel = 0;            // tank level in %, 0-100
int  waterLow   = 0;            // 1 = below WATER_LOW_PCT (low-water alert)
int  tankFull   = 0;            // 1 = at or above WATER_FULL_PCT
int  pumpState  = 0;            // 1 = pump ON, 0 = pump OFF
int  waterFault = FAULT_NONE;   // FAULT_NONE, FAULT_WATER_SENSOR or FAULT_PUMP_TIMEOUT
unsigned long pumpStartedAt = 0;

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
  // TODO (Raghad):
  //  1. Read analogRead(WATER_SENSOR_PIN) and convert it to % with
  //     map(raw, WATER_RAW_EMPTY, WATER_RAW_FULL, 0, 100) and constrain(0, 100)
  //  2. Impossible reading -> waterFault = FAULT_WATER_SENSOR and setPump(false)
  //  3. waterLow = 1 when waterLevel < WATER_LOW_PCT
  //  4. tankFull = 1 when waterLevel >= WATER_FULL_PCT, and then setPump(false)
  //  5. Pump ON longer than PUMP_TIMEOUT_MS -> setPump(false) and waterFault = FAULT_PUMP_TIMEOUT

  waterLevel = 60;              // DUMMY value until the real code is written
  waterLow = (waterLevel < WATER_LOW_PCT) ? 1 : 0;
  tankFull = (waterLevel >= WATER_FULL_PCT) ? 1 : 0;
  if (tankFull && pumpState) setPump(false);
}
