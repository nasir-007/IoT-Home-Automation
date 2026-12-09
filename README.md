# Alpha Home Automation

An ESP32-based smart home system with a real-time web dashboard. Appliances are controlled
from any phone or browser on the local network, and three automatic modes (temperature-based
fan control, tank-level-based water pump control and a rain-triggered cover) run on the device itself.

> Undergraduate project, Department of Computer Science & Engineering, Khwaja Yunus Ali University.
> Supervisor: **Md. Hasibur Rahman**, Lecturer.

<!-- Add a prototype photo here, e.g. ![Prototype](media/images/prototype.jpg) -->

---

## Features

| Device | Manual control (dashboard) | Automatic mode |
|---|---|---|
| Light | ON/OFF | — |
| Dim light | ON/OFF | — |
| Fan | ON/OFF | ON when temperature ≥ threshold (default 25 °C, adjustable) |
| Water pump | ON/OFF | ON when tank level < threshold (default 20 %, adjustable), OFF above 95 % |
| Rain cover (servo) | Open/Close | Closes when rain is detected, reopens when dry |

- Live temperature, humidity, rain status and tank level on the dashboard
- Wi-Fi status and signal strength (RSSI) on the dashboard
- State is pushed to all connected clients every 1 s over WebSocket
- Accessible by IP or by mDNS at `http://alpha.local`
- Automatic Wi-Fi reconnection (5 attempts every 10 s, then retry every 60 s)

## System architecture

```
 Browser / Phone ──HTTP :80──▶  ESP32  ──▶ Relay module ──▶ Light, Dim light, Fan, Pump
        ▲                       │  ▲
        └────WebSocket :81──────┘  ├── DHT11            (temperature, humidity)
          (JSON state / commands)  ├── HC-SR04          (tank water level)
                                   ├── Rain sensor      (rain detection)
                                   └── Servo            (rain cover)
```

## Hardware

- ESP32 development board
- 4-channel relay module (active-LOW)
- DHT11 temperature & humidity sensor
- HC-SR04 ultrasonic sensor
- Rain sensor module (digital output)
- Servo motor (SG90/MG90)
- Bulbs, fan, water pump, 5 V regulated power supply, breadboard and jumper wires

### Pin map

| Function | ESP32 GPIO |
|---|---|
| Light relay | 14 |
| Dim light relay | 27 |
| Fan relay | 26 |
| Water pump relay | 33 |
| Servo signal | 18 |
| DHT11 data | 12 |
| Rain sensor (DO) | 13 |
| HC-SR04 TRIG | 32 |
| HC-SR04 ECHO | 35 |

All pins and settings are defined in [`firmware/AlphaHome/config.h`](firmware/AlphaHome/config.h).

<!-- Add the circuit diagram here, e.g. ![Circuit](media/images/circuit.png) -->

## Repository structure

```
.
├── firmware/
│   ├── AlphaHome/                 Main firmware (open AlphaHome.ino in Arduino IDE)
│   │   ├── AlphaHome.ino          Control logic, web & WebSocket servers
│   │   ├── config.h               Pins, network and threshold settings
│   │   ├── secrets.example.h      Wi-Fi credential template
│   │   └── web_ui.h               Dashboard (HTML/CSS/JS)
│   └── tests/                     Stand-alone sketches for testing each module
│       ├── dht11_test/
│       ├── rain_sensor_test/
│       ├── servo_test/
│       ├── wifi_test/
│       └── led_websocket_test/
└── media/
    ├── images/                    Photos, circuit diagram, screenshots
    └── videos/                    Demo videos
```

## Getting started

### 1. Software

- [Arduino IDE](https://www.arduino.cc/en/software) with the **ESP32 board package** (Espressif Systems)
- Libraries (install from *Library Manager*):
  - **DHT sensor library** (Adafruit) + **Adafruit Unified Sensor**
  - **WebSockets** (Markus Sattler)
  - **ArduinoJson**
  - **ESP32Servo**

`WiFi`, `WebServer` and `ESPmDNS` are included with the ESP32 board package.

### 2. Configure

```bash
cd firmware/AlphaHome
cp secrets.example.h secrets.h
```

Set `WIFI_SSID` and `WIFI_PASSWORD` in `secrets.h`. The device uses a static IP
(`192.168.137.1` by default); change `LOCAL_IP`, `GATEWAY` and `SUBNET` in `config.h`
to match your network. If your relay module is active-HIGH, set `RELAY_ACTIVE_HIGH = true`,
and set `TANK_HEIGHT_CM` to the distance from the sensor to the tank bottom.

### 3. Upload and use

1. Open `firmware/AlphaHome/AlphaHome.ino`, select your ESP32 board and port, and upload.
2. Open the Serial Monitor at **115200 baud** to see the IP address.
3. Open `http://<device-ip>` or `http://alpha.local` from a device on the same network.

## WebSocket protocol

The dashboard sends plain-text commands to port 81:

| Command | Action |
|---|---|
| `light_toggle`, `dim_toggle` | Toggle lights |
| `fan_auto_toggle`, `fan_manual_toggle` | Fan auto mode / manual ON-OFF |
| `motor_auto_toggle`, `motor_manual_toggle` | Pump auto mode / manual ON-OFF |
| `servo_auto_toggle`, `servo_manual_toggle` | Rain cover auto mode / manual open-close |
| `fan_manual_set:<°C>` | Set fan temperature threshold |
| `motor_manual_set:<%>` | Set pump tank-level threshold |

The device broadcasts its state as JSON, for example:

```json
{"t":28.5,"h":65,"rain":false,"tank":72,"light":true,"dim":false,
 "fan_auto":true,"fan_manual":true,"fan_threshold":25,
 "servo_auto":true,"servo_manual":false,
 "motor_auto":true,"motor_manual":false,"motor_threshold":20,
 "wifi_status":"Connected","wifi_rssi":-58}
```

(The values above are illustrative.)

## Demo

<!-- Add demo video link or GIF here (media/videos/) -->

## Author

[@nasir-007](https://github.com/nasir-007)
