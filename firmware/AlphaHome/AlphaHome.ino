/*
 * Alpha Home Automation — ESP32 firmware
 *
 * Web dashboard (HTTP :80) + WebSocket (:81) control of light, dim light,
 * fan and water pump, with automatic modes:
 *   - Fan   : ON when temperature >= threshold (DHT11)
 *   - Pump  : ON below tank-level threshold, OFF above 95 % (HC-SR04)
 *   - Cover : servo closes the rain cover when rain is detected
 *
 * Setup: copy secrets.example.h -> secrets.h and set your Wi-Fi credentials.
 */
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <ESPmDNS.h>
#include "DHT.h"
#include <ArduinoJson.h>
#include <ESP32Servo.h>

#include "config.h"
#include "secrets.h"
#include "web_ui.h"

const char* ssid     = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// ---------------- Objects ----------------
WebServer server(80);
WebSocketsServer webSocket(81);
DHT dht(DHTPIN, DHTTYPE);
Servo rainServo;

// ---------------- State ----------------
bool lightState    = false;
bool dimLightState = false;
bool fanState      = false;
bool fanAutoMode   = false;
bool motorState    = false;
bool motorAutoMode = false;
bool servoAutoMode = false;
bool servoState    = false;   // true = cover closed
bool lastRainState = false;
int  fanThresholdC     = DEFAULT_FAN_THRESHOLD_C;
int  motorThresholdPct = DEFAULT_MOTOR_THRESHOLD_PCT;

// ---------------- Wi-Fi auto-reconnect ----------------
unsigned long lastWiFiCheck      = 0;
unsigned long wifiCheckInterval  = 10000;
int           reconnectAttempts  = 0;
const int     maxReconnectAttempts = 5;

// ======================================================================
// Helpers
// ======================================================================
inline void writeRelay(uint8_t pin, bool on) {
  digitalWrite(pin, RELAY_ACTIVE_HIGH ? (on ? HIGH : LOW) : (on ? LOW : HIGH));
}

float measureDistanceCM() {
  digitalWrite(US_TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(US_TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(US_TRIG_PIN, LOW);
  long duration = pulseIn(US_ECHO_PIN, HIGH, 40000UL);
  if (duration == 0) return NAN;
  return (duration * 0.0343f) / 2.0f;
}

void moveServo(bool closed) {
  Serial.print("Servo moving ");
  Serial.println(closed ? "CLOSED 90°" : "OPEN 0°");
  rainServo.write(closed ? 90 : 0);
  delay(800);
  servoState = closed;

  int currentPos = rainServo.read();
  Serial.print("Servo position: ");
  Serial.print(currentPos);
  Serial.println("°");
}

void checkWiFiConnection() {
  if (millis() - lastWiFiCheck < wifiCheckInterval) return;

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi disconnected, retrying...");
    reconnectAttempts++;

    if (reconnectAttempts <= maxReconnectAttempts) {
      Serial.print("Reconnect attempt ");
      Serial.print(reconnectAttempts);
      Serial.print("/");
      Serial.println(maxReconnectAttempts);

      WiFi.disconnect();
      delay(1000);
      WiFi.config(LOCAL_IP, GATEWAY, SUBNET);
      WiFi.begin(ssid, password);

      unsigned long connectStart = millis();
      while (WiFi.status() != WL_CONNECTED && (millis() - connectStart) < 15000) {
        Serial.print(".");
        delay(500);
      }

      if (WiFi.status() == WL_CONNECTED) {
        Serial.println();
        Serial.println("Wi-Fi reconnected");
        Serial.print("IP: ");
        Serial.println(WiFi.localIP());
        reconnectAttempts = 0;
        if (MDNS.begin(MDNS_NAME))
          Serial.println("mDNS: http://" + String(MDNS_NAME) + ".local");
      } else {
        Serial.println();
        Serial.println("Reconnect failed");
      }
    } else {
      Serial.println("Max attempts reached, next try after 60 s");
      wifiCheckInterval = 60000;
      reconnectAttempts = 0;
    }
  } else {
    if (wifiCheckInterval != 10000) {
      wifiCheckInterval = 10000;
      Serial.println("Wi-Fi stable");
    }
    reconnectAttempts = 0;
  }

  lastWiFiCheck = millis();
}

// ======================================================================
// State broadcast (JSON over WebSocket)
// ======================================================================
String makeJSON(float t, float h, int rain, float tankPct) {
  String json = "{";
  // Sensor data
  json += (isnan(t)) ? "\"t\":null" : "\"t\":" + String(t, 1);
  json += (isnan(h)) ? ",\"h\":null" : ",\"h\":" + String(h, 0);
  json += (rain < 0) ? ",\"rain\":\"NR\"" : ",\"rain\":" + String(rain == 0 ? "true" : "false");
  json += (isnan(tankPct)) ? ",\"tank\":\"NR\"" : ",\"tank\":" + String(tankPct, 0);
  // Device states
  json += ",\"light\":"           + String(lightState    ? "true" : "false");
  json += ",\"dim\":"             + String(dimLightState ? "true" : "false");
  json += ",\"fan_auto\":"        + String(fanAutoMode   ? "true" : "false");
  json += ",\"fan_manual\":"      + String(fanState      ? "true" : "false");
  json += ",\"fan_threshold\":"   + String(fanThresholdC);
  json += ",\"servo_auto\":"      + String(servoAutoMode ? "true" : "false");
  json += ",\"servo_manual\":"    + String(servoState    ? "true" : "false");
  json += ",\"motor_auto\":"      + String(motorAutoMode ? "true" : "false");
  json += ",\"motor_manual\":"    + String(motorState    ? "true" : "false");
  json += ",\"motor_threshold\":" + String(motorThresholdPct);
  // Wi-Fi status
  json += ",\"wifi_status\":\"" + String(WiFi.status() == WL_CONNECTED ? "Connected" : "Disconnected") + "\"";
  json += ",\"wifi_rssi\":" + String(WiFi.RSSI());
  json += "}";
  return json;
}

void broadcastState() {
  float temp     = dht.readTemperature();
  float humidity = dht.readHumidity();
  int   rainRaw  = digitalRead(RAIN_PIN);
  int   rainValue = (rainRaw == LOW) ? 0 : 1;

  float tankPercent = NAN;
  float distance = measureDistanceCM();
  if (!isnan(distance) && TANK_HEIGHT_CM > 1) {
    tankPercent = ((TANK_HEIGHT_CM - distance) * 100.0f) / TANK_HEIGHT_CM;
    tankPercent = constrain(tankPercent, 0, 100);
  }

  String stateJSON = makeJSON(temp, humidity, rainValue, tankPercent);
  webSocket.broadcastTXT(stateJSON);
}

// ======================================================================
// WebSocket command handler
// ======================================================================
void handleWebSocket(uint8_t clientNum, WStype_t type, uint8_t *payload, size_t length) {
  if (type != WStype_TEXT) return;

  String message = String((char*)payload);
  message.trim();

  // Lights
  if (message == "light_toggle") {
    lightState = !lightState;
    writeRelay(LIGHT_PIN, lightState);
  }
  else if (message == "dim_toggle") {
    dimLightState = !dimLightState;
    writeRelay(DIM_LIGHT_PIN, dimLightState);
  }

  // Fan
  else if (message == "fan_auto_toggle") {
    fanAutoMode = !fanAutoMode;
    if (!fanAutoMode) {
      fanState = false;
      writeRelay(FAN_PIN, fanState);
    }
  }
  else if (message == "fan_manual_toggle") {
    if (!fanAutoMode) {
      fanState = !fanState;
      writeRelay(FAN_PIN, fanState);
    }
  }

  // Rain-cover servo
  else if (message == "servo_auto_toggle") {
    servoAutoMode = !servoAutoMode;
    Serial.println("Servo auto mode: " + String(servoAutoMode ? "ON" : "OFF"));
  }
  else if (message == "servo_manual_toggle") {
    if (!servoAutoMode) {
      moveServo(!servoState);
    }
  }

  // Water pump
  else if (message == "motor_auto_toggle") {
    motorAutoMode = !motorAutoMode;
    if (!motorAutoMode) {
      motorState = false;
      writeRelay(MOTOR_PIN, motorState);
    }
  }
  else if (message == "motor_manual_toggle") {
    if (!motorAutoMode) {
      motorState = !motorState;
      writeRelay(MOTOR_PIN, motorState);
    }
  }

  // Threshold settings
  else if (message.startsWith("fan_manual_set:")) {
    fanThresholdC = message.substring(message.indexOf(":") + 1).toInt();
  }
  else if (message.startsWith("motor_manual_set:")) {
    motorThresholdPct = message.substring(message.indexOf(":") + 1).toInt();
  }

  broadcastState();
}

// ======================================================================
// Setup
// ======================================================================
void setup() {
  Serial.begin(115200);
  Serial.println("\nAlpha Home Automation: starting");

  pinMode(LIGHT_PIN, OUTPUT);
  pinMode(DIM_LIGHT_PIN, OUTPUT);
  pinMode(FAN_PIN, OUTPUT);
  pinMode(MOTOR_PIN, OUTPUT);
  pinMode(RAIN_PIN, INPUT);
  pinMode(US_TRIG_PIN, OUTPUT);
  pinMode(US_ECHO_PIN, INPUT);
  writeRelay(LIGHT_PIN, false);
  writeRelay(DIM_LIGHT_PIN, false);
  writeRelay(FAN_PIN, false);
  writeRelay(MOTOR_PIN, false);

  dht.begin();
  Serial.println("DHT11 ready");

  Serial.println("Servo ready");
  rainServo.attach(SERVO_PIN);
  delay(500);
  rainServo.write(0);
  delay(1500);
  servoState = false;

  int initialRainRaw = digitalRead(RAIN_PIN);
  lastRainState = (initialRainRaw == LOW);
  Serial.print("Initial rain state: ");
  Serial.println(lastRainState ? "RAINING" : "NO RAIN");

  // Wi-Fi
  WiFi.config(LOCAL_IP, GATEWAY, SUBNET);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(1000);
  }
  Serial.println();
  Serial.println("Wi-Fi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  delay(2000);

  if (MDNS.begin(MDNS_NAME)) {
    Serial.println("mDNS: http://" + String(MDNS_NAME) + ".local");
  } else {
    Serial.println("mDNS failed");
  }

  // HTTP server
  server.on("/", []() {
    server.send_P(200, "text/html", htmlPage);
  });
  server.begin();
  Serial.println("HTTP server on port 80");

  // WebSocket server
  webSocket.begin();
  webSocket.onEvent(handleWebSocket);
  Serial.println("WebSocket server on port 81");

  Serial.println("\nReady\n");
  Serial.println("Web:  http://" + WiFi.localIP().toString());
  Serial.println("mDNS: http://" + String(MDNS_NAME) + ".local");
}

// ======================================================================
// Loop
// ======================================================================
unsigned long lastBroadcast = 0;

void loop() {
  checkWiFiConnection();

  server.handleClient();
  webSocket.loop();

  // Fan: automatic mode
  if (fanAutoMode) {
    float temp = dht.readTemperature();
    if (!isnan(temp)) {
      bool shouldFanRun = (temp >= fanThresholdC);
      if (fanState != shouldFanRun) {
        fanState = shouldFanRun;
        writeRelay(FAN_PIN, fanState);
      }
    }
  }

  // Rain cover: automatic mode
  if (servoAutoMode) {
    int  rainRaw      = digitalRead(RAIN_PIN);
    bool rainDetected = (rainRaw == LOW);

    if (rainDetected != lastRainState) {
      Serial.print("Rain state changed: ");
      Serial.print(lastRainState ? "RAIN" : "NO RAIN");
      Serial.print(" -> ");
      Serial.println(rainDetected ? "RAIN" : "NO RAIN");

      if (rainDetected) {
        moveServo(true);
        Serial.println("Rain detected: cover closed");
      } else {
        moveServo(false);
        Serial.println("Rain stopped: cover opened");
      }
      lastRainState = rainDetected;
    }
  }

  // Water pump: automatic mode
  if (motorAutoMode) {
    float distance = measureDistanceCM();
    if (!isnan(distance) && TANK_HEIGHT_CM > 1) {
      float levelPercent = ((TANK_HEIGHT_CM - distance) * 100.0f) / TANK_HEIGHT_CM;
      levelPercent = constrain(levelPercent, 0, 100);
      const int motorOnThreshold  = motorThresholdPct;
      const int motorOffThreshold = MOTOR_OFF_THRESHOLD_PCT;
      bool shouldMotorRun = motorState;
      if (!motorState && levelPercent < motorOnThreshold) {
        shouldMotorRun = true;
      } else if (motorState && levelPercent > motorOffThreshold) {
        shouldMotorRun = false;
      }
      if (motorState != shouldMotorRun) {
        motorState = shouldMotorRun;
        writeRelay(MOTOR_PIN, motorState);
      }
    }
  }

  // Broadcast state every 1 s
  if (millis() - lastBroadcast > 1000) {
    broadcastState();
    lastBroadcast = millis();
  }
}
