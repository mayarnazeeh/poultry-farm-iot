# Smart Poultry Farm (IoT project)

ESP32 system that monitors the drinking-water tank and two feeders (big and small) in a poultry farm.
It alerts the farmer when water or feed is low, runs the pump automatically in AUTO mode (ON below 20%, OFF at 95%),
detects sensor faults, and lets the farmer switch the pump on or off remotely from a Node-RED dashboard over MQTT.

- **Simulation:** Wokwi – https://wokwi.com/projects/482403502759913473
- **IoT platform:** ThingSpeak channel 3608602 (public view), data sent over HTTP
- **Control:** MQTT (HiveMQ public broker; local Eclipse Mosquitto broker with a bridge)
- **Dashboard:** Node-RED + Dashboard 2.0

## Team
| Member | Part | Files |
|---|---|---|
| Mayar Nazeeh | Platform & control: Wi-Fi, ThingSpeak, MQTT, Node-RED, Mosquitto, alarms, watchdog, merging | `comms.h`, `sketch.ino`, `node-red/` |
| Raghad Sad Aldeen | Water: Water Level Sensor Model S, pump relay, blue LED, pump safety | `water.h` |
| Farah Shaheen | Feed: two HC-SR04 sensors (big + small feeder), median filter, yellow LED, sensor faults | `feed.h` |

## Architecture
```
Sensors (water sensor, 2x HC-SR04) --> ESP32 --HTTP every 20 s--> ThingSpeak --HTTP read--> Node-RED dashboard --> Farmer
Relay/pump, LEDs, buzzer <-------- ESP32 <==MQTT pump/cmd, pump/state==> MQTT broker <==> Node-RED
```

## Files
| File | Content |
|---|---|
| `sketch.ino` | Main loop, watchdog, local alarm, serial test commands |
| `pins.h` | Every pin number in one place |
| `config.h` | Thresholds, timings, fault codes, relay polarity |
| `comms.h` | Wi-Fi reconnect, ThingSpeak HTTP upload, MQTT commands |
| `water.h` | Tank level, low/full flags, pump control and safety rules |
| `feed.h` | Two ultrasonic sensors, median of 5, feed level/status, sensor faults |
| `diagram.json` | Wokwi circuit (breadboard, all parts) |
| `libraries.txt` | PubSubClient |
| `secrets.example.h` | Copy to `secrets.h` and add your Wi-Fi and ThingSpeak Write API key (`secrets.h` is never committed) |
| `poultry-farm-flow.json` | Node-RED flow (dashboard + MQTT control) |
| `node-red/history-and-log.json` | Node-RED add-on: history chart + local CSV log |
| `node-red/auto-mode-and-small-feeder.json` | Node-RED add-on: AUTO/MANUAL switch + small feeder gauge |
| `mosquitto/poultry.conf` | Local Mosquitto broker with a bridge to HiveMQ |

## Pins
| Part | Pin(s) |
|---|---|
| HC-SR04 #1 (big feeder) | Trig 5, Echo 18 |
| HC-SR04 #2 (small feeder) | Trig 21, Echo 19 |
| Yellow LED (feed low) | 25 |
| Water sensor (potentiometer in Wokwi) | 34 |
| Pump relay | 26 |
| Blue LED (pump on) | 32 |
| Buzzer | 27 |
| Red LED (fault) | 2 |

On real hardware each HC-SR04 Echo goes through a 1 kΩ / 2 kΩ voltage divider (5 V to about 3.3 V).

## ThingSpeak fields
| Field | Data |
|---|---|
| 1 | water_level (%) |
| 2 | feed_level (%, big feeder) |
| 3 | pump_state (0/1) |
| 4 | feed_low (0/1) |
| 5 | fault_code (0 OK, 1 feed sensor, 2 water sensor, 3 pump timeout) |
| 6 | small_feeder (%) |

## MQTT topics
| Topic | Publisher | Subscriber | Payload |
|---|---|---|---|
| `poultry-farm-3608602/pump/cmd` | Node-RED | ESP32 | `ON` / `OFF` |
| `poultry-farm-3608602/pump/state` (retained) | ESP32 | Node-RED | `ON` / `OFF` |
| `poultry-farm-3608602/pump/mode` | Node-RED | ESP32 | `AUTO` / `MANUAL` |
| `poultry-farm-3608602/pump/modestate` (retained) | ESP32 | Node-RED | `AUTO` / `MANUAL` |

## Reproduce the demo
1. Open the Wokwi link and press **Play** (Wi-Fi: Wokwi-GUEST). Readings reach ThingSpeak every 20 s.
2. For your own channel: copy `secrets.example.h` to `secrets.h` and set `TS_WRITE_API_KEY`.
3. Install Node.js and Node-RED (`npm install -g node-red`), then in Node-RED install `@flowfuse/node-red-dashboard`.
4. Import `poultry-farm-flow.json` (and the two add-ons in `node-red/`), set the ThingSpeak **Read** API key in the HTTP request node, and **Deploy**.
5. Open `http://127.0.0.1:1880/dashboard/farm`.
6. Optional local broker: install Mosquitto, run `mosquitto -c poultry.conf -v`, and set the Node-RED MQTT broker to `localhost:1883`.

## Test it (in Wokwi)
| Action | Expected |
|---|---|
| Potentiometer low (< 20%) in AUTO | `AUTO: water low, pump ON` |
| Potentiometer near the top (≥ 95%, not fully up) | Tank full, pump OFF, dashboard ON refused |
| Potentiometer low (< 20%) | Low-water alert |
| Potentiometer fully up (4095) | fault=2, buzzer + red LED, pump forced OFF |
| Big feeder distance 27 cm | Feed LOW, yellow LED on |
| Big feeder distance 100 cm | fault=1 (out of range), buzzer + red LED |
| Dashboard pump switch | Relay + blue LED follow, state confirmed on the dashboard |
| Serial: `wifi off` | Offline mode for 30 s, then automatic reconnect |
| Serial: `hang` | Watchdog restarts the ESP32 after 30 s, pump starts OFF |
| Stop the simulation | Dashboard shows OFFLINE after 60 s |

## Real hardware notes
- Most relay modules are active-low: set `RELAY_ACTIVE_LOW true` in `config.h` if the pump works backwards.
- Calibrate `WATER_RAW_EMPTY` / `WATER_RAW_FULL` and the feeder depths in `config.h` / `feed.h`.
- Power the pump from a separate 5 V supply through the relay, never from an ESP32 pin.
