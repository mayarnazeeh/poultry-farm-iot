#pragma once
// ===== All pin numbers in one place, so nobody uses the same pin twice =====

// Feed section (Farah)
#define TRIG_PIN          5    // HC-SR04 trigger
#define ECHO_PIN          18   // HC-SR04 echo (real board: through a 1k/2k voltage divider, Echo is 5V)
#define FEED_LED_PIN      25   // yellow LED: feed is low

// Water section (Raghad)
#define WATER_SENSOR_PIN  34   // Water Level Sensor Model S, analog (Wokwi: potentiometer). Must be an ADC1 pin
#define PUMP_RELAY_PIN    26   // relay that drives the water pump
#define PUMP_LED_PIN      32   // blue LED: pump is running

// Control & safety (Mayar)
#define BUZZER_PIN        27   // local alarm buzzer
#define ALARM_LED_PIN     2    // red alarm LED
