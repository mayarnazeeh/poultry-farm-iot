
#pragma once

#include <Arduino.h>
#include "config.h"

// ===== Feed Sensor Pins =====
#ifndef FEED_TRIG_PIN
#define FEED_TRIG_PIN 5
#endif

#ifndef FEED_ECHO_PIN
#define FEED_ECHO_PIN 18
#endif

#ifndef FEED_LED_PIN
#define FEED_LED_PIN 25
#endif

// ===== Feed Variables =====
int feedLevel = 0;
int feedLow = 0;
int feedFault = FAULT_NONE;

String feedStatus = "EMPTY";

// ===== Read HC-SR04 Distance =====
float readFeedDistance() {

  digitalWrite(FEED_TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(FEED_TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(FEED_TRIG_PIN, LOW);

  unsigned long duration =
      pulseIn(FEED_ECHO_PIN, HIGH, 30000);

  if (duration == 0) return -1;

  float distance = duration * 0.0343 / 2.0;

  if (distance < 2 || distance > 400) return -1;

  return distance;
}

// ===== Median Filter: 5 Readings =====
float getFeedMedian() {

  float readings[5];

  for (int i = 0; i < 5; i++) {

    readings[i] = readFeedDistance();

    if (readings[i] < 0) return -1;

    delay(50);
  }

  // Sort readings
  for (int i = 0; i < 5; i++) {

    for (int j = i + 1; j < 5; j++) {

      if (readings[i] > readings[j]) {

        float temp = readings[i];
        readings[i] = readings[j];
        readings[j] = temp;
      }
    }
  }

  // Return middle reading
  return readings[2];
}

// ===== Feed Setup =====
void feedSetup() {

  pinMode(FEED_TRIG_PIN, OUTPUT);
  pinMode(FEED_ECHO_PIN, INPUT);
  pinMode(FEED_LED_PIN, OUTPUT);

  digitalWrite(FEED_TRIG_PIN, LOW);
  digitalWrite(FEED_LED_PIN, LOW);

  feedLevel = 0;
  feedLow = 0;
  feedFault = FAULT_NONE;
  feedStatus = "EMPTY";

  Serial.println("Feed System Initialized");
}

// ===== Update Feed System =====
void feedUpdate() {

  float distance = getFeedMedian();
  Serial.print("Distance: ");
Serial.println(distance);

Serial.print("Feed Level: ");
Serial.println(feedLevel);

Serial.print("Feed Fault: ");
Serial.println(feedFault);

  // Sensor Error
  if (distance < 0) {

    feedFault = FAULT_FEED_SENSOR;
    feedLevel = 0;
    feedLow = 0;
    feedStatus = "SENSOR ERROR";

    digitalWrite(FEED_LED_PIN, LOW);

    Serial.println("FEED ERROR: HC-SR04 Sensor Fault");

    return;
  }

  feedFault = FAULT_NONE;

  // Calculate Feed Percentage
  feedLevel = map(
      (long)(distance * 10),
      HOPPER_EMPTY_CM * 10,
      HOPPER_FULL_CM * 10,
      0,
      100
  );

  feedLevel = constrain(feedLevel, 0, 100);

  // Determine Feed Status
  if (feedLevel == 0) {

    feedStatus = "EMPTY";

  } else if (feedLevel < FEED_LOW_PCT) {

    feedStatus = "LOW";

  } else if (feedLevel < 75) {

    feedStatus = "MEDIUM";

  } else {

    feedStatus = "FULL";
  }

  // Low Feed Alert
  feedLow = (feedLevel < FEED_LOW_PCT) ? 1 : 0;

  digitalWrite(FEED_LED_PIN, feedLow ? HIGH : LOW);

  // Print Results
  Serial.println("========== FEED STATUS ==========");

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  Serial.print("Feed Level: ");
  Serial.print(feedLevel);
  Serial.println("%");

  Serial.print("Feed Status: ");
  Serial.println(feedStatus);

  Serial.print("Feed Low Alert: ");
  Serial.println(feedLow ? "YES" : "NO");

  Serial.print("Yellow LED: ");
  Serial.println(feedLow ? "ON" : "OFF");

  Serial.println("=================================");
}
