# Smart Poultry Farm (IoT project)

ESP32 system that monitors the drinking-water tank and the feed hopper in a poultry farm, alerts the farmer when water or feed is low, stops the pump when the tank is full, and lets the farmer switch the pump on or off from the ThingSpeak dashboard.

Simulated in **Wokwi**. IoT platform: **ThingSpeak** (HTTP).

## Team
| Member | Part | File |
|---|---|---|
| Mayar | Connectivity, ThingSpeak, remote pump control, alarms, failure handling | `comms.h`, `sketch.ino` |
| Farah | Feed: HC-SR04 hopper level, yellow LED | `feed.h` |
| Raghad | Water: Water Level Sensor Model S, pump relay, blue LED | `water.h` |

## Files
- `sketch.ino`: main program
- `pins.h`: every pin number
- `config.h`: thresholds, timings, fault codes
- `comms.h`: Wi-Fi and ThingSpeak
- `water.h`, `feed.h`: the two subsystems
- `secrets.example.h`: copy to `secrets.h` and add your ThingSpeak Write API Key

## ThingSpeak fields
| Field | Data |
|---|---|
| 1 | water_level (%) |
| 2 | feed_level (%) |
| 3 | pump_state (0/1) |
| 4 | feed_low (0/1) |
| 5 | fault_code (0 = OK, 1 feed sensor, 2 water sensor, 3 pump timeout) |

## Run it
1. Open the Wokwi project (link to be added).
2. Create `secrets.h` from `secrets.example.h` and add the Write API Key.
3. Start the simulation; readings appear on the ThingSpeak channel every 20 s.
