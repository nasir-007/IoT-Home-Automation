#pragma once
#include <WiFi.h>

// ---------------- Network ----------------
// Static IP (192.168.137.x is the default range of a Windows mobile hotspot)
static const IPAddress LOCAL_IP(192, 168, 137, 1);
static const IPAddress GATEWAY(192, 168, 137, 1);
static const IPAddress SUBNET(255, 255, 255, 0);
static const char* MDNS_NAME = "alpha";          // -> http://alpha.local

// ---------------- Pin map ----------------
#define LIGHT_PIN      14   // Relay: main light
#define DIM_LIGHT_PIN  27   // Relay: dim light
#define FAN_PIN        26   // Relay: fan
#define MOTOR_PIN      33   // Relay: water pump
#define SERVO_PIN      18   // Rain-cover servo
#define DHTPIN         12   // DHT11 data
#define DHTTYPE        DHT11
#define RAIN_PIN       13   // Rain sensor (digital out, LOW = rain)
#define US_TRIG_PIN    32   // HC-SR04 trigger
#define US_ECHO_PIN    35   // HC-SR04 echo (input-only pin)

// ---------------- Hardware settings ----------------
static const bool  RELAY_ACTIVE_HIGH = false;  // most relay modules are active-LOW
static const float TANK_HEIGHT_CM    = 40.0f;  // sensor-to-tank-bottom distance

// ---------------- Default thresholds (changeable from dashboard) ----------------
#define DEFAULT_FAN_THRESHOLD_C      25   // fan ON at/above this temperature (auto mode)
#define DEFAULT_MOTOR_THRESHOLD_PCT  20   // pump ON below this tank level (auto mode)
#define MOTOR_OFF_THRESHOLD_PCT      95   // pump OFF above this tank level (auto mode)
