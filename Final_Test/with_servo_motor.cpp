#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <ESPmDNS.h>
#include "DHT.h"
#include <ArduinoJson.h>
#include <ESP32Servo.h>  
//wifi credentials
const char* ssid = "YOUR_WIFI_SSID"; 
const char* password = "YOUR_WIFI_PASSWORD"; 
IPAddress local_IP(192,168,1,50);
IPAddress gateway(192,168,1,1);
IPAddress subnet(255,255,255,0);
const char* MDNS_NAME = "alpha";

//pin configuration
#define LIGHT_PIN 14
#define DIM_LIGHT_PIN 27
#define FAN_PIN 26
#define MOTOR_PIN 33
#define SERVO_PIN 18    
#define DHTPIN 12
#define DHTTYPE DHT11
#define RAIN_PIN 13
#define US_TRIG_PIN 32
#define US_ECHO_PIN 35

const bool RELAY_ACTIVE_HIGH = false;
const float TANK_HEIGHT_CM = 40.0f;

//objects
WebServer server(80);
WebSocketsServer webSocket(81);
DHT dht(DHTPIN, DHTTYPE);
Servo rainServo;

//state variables
bool lightState = false;
bool dimLightState = false;
bool fanState = false;
bool fanAutoMode = false;
bool motorState = false;
bool motorAutoMode = false;
bool servoAutoMode = true;   
bool servoState = false;    
bool lastRainState = false;  
int fanThresholdC = 25;
int motorThresholdPct = 20;

//web interface html
const char htmlPage[] PROGMEM = R"HTML(
//html
)HTML";

// Helper functions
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
  Serial.print("🔄 Moving servo to: ");
  
  if (closed) {
    Serial.println("90° (CLOSED) - Rain protection activated");
    rainServo.write(90);
  } else {
    Serial.println("0° (OPEN) - Normal position");  
    rainServo.write(0);
  }
  
  delay(600);  // Give servo time to move
  servoState = closed;
  
  // Verify position
  int currentPos = rainServo.read();
  Serial.print("✓ Servo position confirmed: ");
  Serial.print(currentPos);
  Serial.println("°");
}

String makeJSON() {
 
  return json;
}

void broadcastState() {
 
}

void handleWebSocket() {
// Handle WebSocket events
    broadcastState();
  
}

void setup() {
  Serial.begin(115200);
  Serial.println("\nStarting Alpha Smart Home System...");
  
  // Initialize pins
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
  Serial.println("Relay pins initialized");
  

  dht.begin();
  Serial.println(" DHT sensor initialized");
  
  Serial.println("Initializing servo motor...");
  rainServo.attach(SERVO_PIN);
  delay(100);
  
  Serial.println("Testing servo movement...");
  rainServo.write(0);  
  delay(1000);
  Serial.println("  Moved to 0");
  
  rainServo.write(90);  
  delay(1000);
  Serial.println(" Moved to 90");
  
  rainServo.write(0);  
  delay(1000);
  Serial.println("Returned to 0");
  
  servoState = false;   
  Serial.println("Servo initialization complete!");
  
  // WiFi connection
  WiFi.config(local_IP, gateway, subnet);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  
  Serial.println();
  Serial.println("WiFi Connected!");
  Serial.print("iP Address: ");
  Serial.println(WiFi.localIP());
  
  // Initialize mDNS
  if (!MDNS.begin(MDNS_NAME)) {
    Serial.println("Error starting mDNS");
  } else {
    Serial.println("mDNS started: " + String(MDNS_NAME) + ".local");
  }
  
  // Start web server
  server.on("/", []() {
    server.send_P(200, "text/html", htmlPage);
  });
  server.begin();
  Serial.println("Web server started on port 80");
  
  // Start WebSocket server
  webSocket.begin();
  webSocket.onEvent(handleWebSocket);
  Serial.println("WebSocket server started on port 81");
  

}

unsigned long lastBroadcast = 0;
unsigned long lastSerialUpdate = 0;

void loop() {
  // Handle web server and WebSocket
  server.handleClient();
  webSocket.loop();
  
  // Auto Fan Control
  if (fanAutoMode) {
    float temp = dht.readTemperature();
    if (!isnan(temp)) {
      bool shouldFanRun = (temp >= fanThresholdC);
      if (fanState != shouldFanRun) {
        fanState = shouldFanRun;
        writeRelay(FAN_PIN, fanState);
        Serial.println("Auto Fan: " + String(fanState ? "ON" : "OFF") + " (Temp: " + String(temp, 1) + "°C)");
      }
    }
  }



  if (servoAutoMode) {
    int rainRaw = digitalRead(RAIN_PIN);
    bool rainDetected = (rainRaw == LOW);  
    

    if (rainDetected != lastRainState) {
      if (rainDetected) {
        moveServo(true); 
        Serial.println("bristy aice");
      } else {
        moveServo(false);  
        Serial.println("bristy nai");
      }
      lastRainState = rainDetected;
    }
  }





  // Auto Motor Control
  if (motorAutoMode) {
    float distance = measureDistanceCM();
    if (!isnan(distance) && TANK_HEIGHT_CM > 1) {
      float levelPercent = ((TANK_HEIGHT_CM - distance) * 100.0f) / TANK_HEIGHT_CM;
      levelPercent = constrain(levelPercent, 0, 100);

      const int motorOnThreshold = motorThresholdPct;
      const int motorOffThreshold = 95;
      
      bool shouldMotorRun = motorState;
      
      if (!motorState && levelPercent < motorOnThreshold) {
        shouldMotorRun = true;
        Serial.println("Auto Motor: ON (Tank: " + String(levelPercent, 1) + "%)");
      }
      else if (motorState && levelPercent > motorOffThreshold) {
        shouldMotorRun = false;
        Serial.println("Auto Motor: OFF (Tank: " + String(levelPercent, 1) + "%)");
      }
      
      if (motorState != shouldMotorRun) {
        motorState = shouldMotorRun;
        writeRelay(MOTOR_PIN, motorState);
      }
    }
  }

  // Broadcast state every 1 second
  if (millis() - lastBroadcast > 1000) {
    broadcastState();
    lastBroadcast = millis();
  }
  
}
