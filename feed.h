#pragma once
// ===== Owner: Farah =====
// Feed level with two HC-SR04 ultrasonic sensors and the yellow "feed low" LED:
//   Sensor 1 (TRIG_PIN / ECHO_PIN)           -> BIG feeder
//   Sensor 2 (TRAY_TRIG_PIN / TRAY_ECHO_PIN) -> SMALL feeder
//
// DO NOT rename feedLevel, feedLow, feedFault, feedSetup(), feedUpdate():
// sketch.ino and comms.h use them.
// No delay(): one reading is taken every FEED_SAMPLE_MS, and the median of the
// last 5 readings is used, so the rest of the program never waits.

#include <Arduino.h>
#include "pins.h"
#include "config.h"

// Small feeder limits (the hopper limits are in config.h)
#ifndef TRAY_EMPTY_CM
#define TRAY_EMPTY_CM   15     // distance from sensor 2 to the bottom of the empty small feeder
#endif
#ifndef TRAY_FULL_CM
#define TRAY_FULL_CM    3      // distance from sensor 2 to the feed when the small feeder is full
#endif
#ifndef TRAY_LOW_PCT
#define TRAY_LOW_PCT    25     // below this the small feeder is low
#endif
#define RANGE_MARGIN_CM 5      // reading deeper than the feeder bottom + 5 cm = sensor fault
                               // (sensor tilted, feeder moved, or it is reading the floor)
#define FEED_SAMPLE_MS  100    // take one reading every 100 ms (5 readings = 0.5 s)
#define FEED_SAMPLES    5

// ===== Feed Variables =====
int feedLevel = 0;             // big feeder, in %, 0-100
int feedLow   = 0;             // 1 = big OR small feeder is low (yellow LED on)
int feedFault = FAULT_NONE;    // FAULT_NONE or FAULT_FEED_SENSOR

int trayLevel = 0;             // small feeder, in %, 0-100
int trayLow   = 0;             // 1 = small feeder is low

String feedStatus = "EMPTY";   // EMPTY / LOW / MEDIUM / FULL / SENSOR ERROR (for the big feeder)

float hopperReadings[FEED_SAMPLES];
float trayReadings[FEED_SAMPLES];
int sampleIndex = 0;
int samplesTaken = 0;
unsigned long lastFeedSample = 0;
int lastPrintedFault = -1;

// ===== Read one HC-SR04 distance in cm (-1 = no echo or impossible distance) =====
float readDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, 30000);   // wait at most 30 ms
  if (duration == 0) return -1;

  float distance = duration * 0.0343 / 2.0;
  if (distance < 2 || distance > 400) return -1;
  return distance;
}

// ===== Median of 5 readings (-1 if any reading failed) =====
float median5(float values[]) {
  float sorted[FEED_SAMPLES];
  for (int i = 0; i < FEED_SAMPLES; i++) {
    if (values[i] < 0) return -1;
    sorted[i] = values[i];
  }
  for (int i = 0; i < FEED_SAMPLES; i++) {
    for (int j = i + 1; j < FEED_SAMPLES; j++) {
      if (sorted[i] > sorted[j]) { float t = sorted[i]; sorted[i] = sorted[j]; sorted[j] = t; }
    }
  }
  return sorted[FEED_SAMPLES / 2];
}

// ===== Distance -> % =====
int distanceToPercent(float distance, int emptyCm, int fullCm) {
  int pct = map((long)(distance * 10), emptyCm * 10, fullCm * 10, 0, 100);
  return constrain(pct, 0, 100);
}

// ===== Feed Setup =====
void feedSetup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(TRAY_TRIG_PIN, OUTPUT);
  pinMode(TRAY_ECHO_PIN, INPUT);
  pinMode(FEED_LED_PIN, OUTPUT);

  digitalWrite(TRIG_PIN, LOW);
  digitalWrite(TRAY_TRIG_PIN, LOW);
  digitalWrite(FEED_LED_PIN, LOW);

  Serial.println("Feed System Initialized (2 sensors: big + small feeder)");
}

// ===== Update Feed System (called on every loop) =====
void feedUpdate() {
  if (millis() - lastFeedSample < FEED_SAMPLE_MS) return;   // not time yet: return immediately
  lastFeedSample = millis();

  // 1. Take one reading from each sensor
  hopperReadings[sampleIndex] = readDistance(TRIG_PIN, ECHO_PIN);
  trayReadings[sampleIndex]   = readDistance(TRAY_TRIG_PIN, TRAY_ECHO_PIN);
  sampleIndex = (sampleIndex + 1) % FEED_SAMPLES;
  if (samplesTaken < FEED_SAMPLES) { samplesTaken++; return; }   // wait for the first 5 readings

  // 2. Filter: median of the last 5 readings
  float hopperCm = median5(hopperReadings);
  float trayCm   = median5(trayReadings);

  // 3. Sensor error:
  //    - no echo / impossible distance (2-400 cm), or
  //    - distance deeper than the feeder bottom + RANGE_MARGIN_CM (sensor tilted or reading the floor)
  const char* error = NULL;
  if (hopperCm < 0)                                    error = "big feeder sensor (HC-SR04 #1): no echo";
  else if (hopperCm > HOPPER_EMPTY_CM + RANGE_MARGIN_CM) error = "big feeder sensor (HC-SR04 #1): distance out of range";
  else if (trayCm < 0)                                 error = "small feeder sensor (HC-SR04 #2): no echo";
  else if (trayCm > TRAY_EMPTY_CM + RANGE_MARGIN_CM)   error = "small feeder sensor (HC-SR04 #2): distance out of range";

  if (error != NULL) {
    feedFault  = FAULT_FEED_SENSOR;
    feedStatus = "SENSOR ERROR";
    feedLow    = 0;            // level unknown: report the fault, not "feed low"
    trayLow    = 0;
    digitalWrite(FEED_LED_PIN, LOW);
    if (lastPrintedFault != feedFault) {
      Serial.print("FEED ERROR: ");
      Serial.println(error);
      lastPrintedFault = feedFault;
    }
    return;
  }
  feedFault = FAULT_NONE;
  if (lastPrintedFault != feedFault) {
    if (lastPrintedFault != -1) Serial.println("Feed sensors OK again");
    lastPrintedFault = feedFault;
  }

  // 4. Convert to %
  feedLevel = distanceToPercent(hopperCm, HOPPER_EMPTY_CM, HOPPER_FULL_CM);
  trayLevel = distanceToPercent(trayCm, TRAY_EMPTY_CM, TRAY_FULL_CM);

  // 5. Status and low-feed alert
  if (feedLevel == 0)                feedStatus = "EMPTY";
  else if (feedLevel < FEED_LOW_PCT) feedStatus = "LOW";
  else if (feedLevel < 75)           feedStatus = "MEDIUM";
  else                               feedStatus = "FULL";

  trayLow = (trayLevel < TRAY_LOW_PCT) ? 1 : 0;
  feedLow = (feedLevel < FEED_LOW_PCT || trayLow) ? 1 : 0;
  digitalWrite(FEED_LED_PIN, feedLow ? HIGH : LOW);
}
