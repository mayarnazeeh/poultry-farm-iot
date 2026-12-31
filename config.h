#pragma once
// ===== Shared settings: thresholds, timings and fault codes =====

// Relays: most real relay modules switch ON when their IN pin is LOW (active-low).
// The Wokwi relay is active-high. Set to true on the real board if the pump works backwards.
#define RELAY_ACTIVE_LOW   false
#define RELAY_ON   (RELAY_ACTIVE_LOW ? LOW : HIGH)
#define RELAY_OFF  (RELAY_ACTIVE_LOW ? HIGH : LOW)

// Timing
#define SEND_INTERVAL_MS   20000UL   // send to ThingSpeak every 20 s (free plan allows one update per 15 s)
#define WIFI_RETRY_MS      10000UL   // try to reconnect every 10 s when Wi-Fi is lost

// Feed (Farah) - HC-SR04 mounted above the feed hopper
#define HOPPER_EMPTY_CM    30        // distance from sensor to the bottom of an empty hopper
#define HOPPER_FULL_CM     5         // distance from sensor to the feed when the hopper is full
#define FEED_LOW_PCT       25        // below this the yellow LED turns on and the dashboard alerts

// Water (Raghad) - Water Level Sensor Model S
#define WATER_RAW_EMPTY    0         // analog reading (0-4095) when the tank is empty (calibrate on the real sensor)
#define WATER_RAW_FULL     3700      // analog reading when the tank is full (calibrate on the real sensor)
#define WATER_LOW_PCT      20        // below this: low-water alert
#define WATER_FULL_PCT     95        // at this: tank full, pump turns OFF automatically
#define PUMP_TIMEOUT_MS    120000UL  // pump may not run longer than 2 minutes
#define AUTO_MODE_DEFAULT  1         // 1 = AUTO at start-up: pump ON below WATER_LOW_PCT, OFF at WATER_FULL_PCT

// Fault codes (sent to ThingSpeak field 5)
#define FAULT_NONE           0
#define FAULT_FEED_SENSOR    1       // HC-SR04: no echo or impossible distance
#define FAULT_WATER_SENSOR   2       // Model S: impossible reading
#define FAULT_PUMP_TIMEOUT   3       // pump ran longer than PUMP_TIMEOUT_MS
