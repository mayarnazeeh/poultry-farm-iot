#pragma once
// ===== Owner: Farah =====
// Feed level in the hopper (HC-SR04 ultrasonic) and the yellow "feed low" LED.
//
// DO NOT rename these variables or functions: sketch.ino and comms.h use them.
// Fill in the parts marked TODO. Do not use delay().

#include "pins.h"
#include "config.h"

int feedLevel = 0;            // feed in the hopper, in %, 0-100
int feedLow   = 0;            // 1 = feed is low (yellow LED on), 0 = enough feed
int feedFault = FAULT_NONE;   // FAULT_NONE or FAULT_FEED_SENSOR

void feedSetup() {
  pinMode(FEED_LED_PIN, OUTPUT);
  digitalWrite(FEED_LED_PIN, LOW);
  // TODO (Farah): pinMode for TRIG_PIN (OUTPUT) and ECHO_PIN (INPUT)
}

// Called on every loop.
void feedUpdate() {
  // TODO (Farah):
  //  1. Read the distance in cm from the HC-SR04 (use pulseIn with a timeout, e.g. 30000 us)
  //  2. Filter it: take the median of 5 readings
  //  3. No echo, or distance outside 2-400 cm -> feedFault = FAULT_FEED_SENSOR and return
  //     otherwise feedFault = FAULT_NONE
  //  4. Convert to %: HOPPER_EMPTY_CM = 0 %, HOPPER_FULL_CM = 100 % (use map() and constrain())
  //  5. feedLevel < FEED_LOW_PCT -> feedLow = 1 and yellow LED ON, otherwise feedLow = 0 and LED OFF

  feedLevel = 60;             // DUMMY value until the real code is written
  feedLow = (feedLevel < FEED_LOW_PCT) ? 1 : 0;
  digitalWrite(FEED_LED_PIN, feedLow ? HIGH : LOW);
}
