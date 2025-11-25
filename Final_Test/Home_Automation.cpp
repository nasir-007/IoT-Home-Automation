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
const char htmlPage[] PROGMEM = R"HTML(
//html content here
)HTML";

inline void writeRelay() {
//relay write function
}

float measureDistanceCM() {
 //ultrasonic distance measure function
}

void moveServo() {
//servo move function
}

String makeJSON() {
 // json banano lagbe
  return json;
}

void broadcastState() {
  // data read and broadcast function
 
}
void handleWebSocket() {
 //websocket handle function and call broadcastState
    broadcastState();
  }


void setup() {
  Serial.begin(115200);
  Serial.println("\nsuru hoice...");
  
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
  Serial.println("relay gulo initialize hoice");

  dht.begin();
  Serial.println("dht reary");

  Serial.println("  servo ready");
  rainServo.attach(SERVO_PIN);
  delay(100);
 
  Serial.println("  Testing servo movement:");
  rainServo.write(0);  
  delay(1000);
  Serial.println("servo at 0");
  
  rainServo.write(90);   
  delay(1000);
  Serial.println("servo opened to 90");
  
  rainServo.write(0);   
  delay(1000);
  Serial.println("return servo");
  
}
void loop() {
  webSocket.loop();
  checkWiFiConnection();      
  //fan auto
  if (fanAutoMode) {
    float temp = dht.readTemperature();
    if (!isnan(temp)) {
      bool shouldFanRun = (temp >= fanThresholdC);
      if (fanState != shouldFanRun) {
        fanState = shouldFanRun;
        writeRelay(FAN_PIN, fanState);
      }  }


  
}
}