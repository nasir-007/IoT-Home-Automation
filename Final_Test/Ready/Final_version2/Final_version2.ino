/*Bismillahhir Rahmanir Raheem*/ 
/*Dev by Team Alpha*/
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <ESPmDNS.h>
#include "DHT.h"
#include <ArduinoJson.h>
#include <ESP32Servo.h> 
//wifi
const char* ssid = "YOUR_WIFI_SSID"; 
const char* password = "YOUR_WIFI_PASSWORD"; 
IPAddress local_IP(192,168,137,1);
IPAddress gateway(192,168,137,1);
IPAddress subnet(255,255,255,0);
const char* MDNS_NAME = "alpha";
//pin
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
bool servoAutoMode = false;  
bool servoState = false;      
bool lastRainState = false; 
int fanThresholdC = 25;
int motorThresholdPct = 20;
//auto wifi re connect
unsigned long lastWiFiCheck = 0;
unsigned long wifiCheckInterval = 10000;
int reconnectAttempts = 0;
const int maxReconnectAttempts = 5;
//UI
const char htmlPage[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 Smart Home - Team Alpha</title>
<style>
:root{
  --bg:#0b1220;--card:#0f172a;--fg:#e5e7eb;
  --ok:#22c55e;--bad:#ef4444;--warn:#f59e0b;
}
*{box-sizing:border-box}
html,body{margin:0;padding:0;background:var(--bg);color:var(--fg);font-family:system-ui,-apple-system,Segoe UI,Roboto,Ubuntu,Arial}
.wrap{max-width:1200px;margin:0 auto;padding:4px}
.weather{display:grid;gap:4px;grid-template-columns:repeat(4,1fr);background:linear-gradient(90deg,#07125600,#07125600);border:6px solid #04eeeabc;border-radius:30px;padding:4px 4px;box-shadow:0 12px 28px rgba(0,0,0,.25);}
.pill{display:flex;flex-direction:column;align-items:center;justify-content:center;padding:18px;border-radius:24px;background:#062e4a59}
.pill .k{font-size:16px;color:#94a3b8}
.pill .v{font-size:16px;margin-top:8px}
.pill.ok .v{color:var(--ok)} .pill.bad .v{color:var(--bad)} .pill.warn .v{color:var(--warn)}

.grid{display:grid;gap:6px;margin-top:8px;grid-template-columns:repeat(2,1fr);}
.card{background:var(--card);border-radius:30px;padding:6px;border:6px solid #04eeeabc;box-shadow:0 12px 28px rgba(0,0,0,.25);}
h2{margin:0 0 4px;font-size:20px;color:#cbd5e1;}
.row{display:flex;gap:4px;flex-wrap:wrap;}
button{flex:1 1 120px;border:0;border-radius:18px;padding:14px 12px;font-size:18px;cursor:pointer;color:#fff;background:#1e293b;transition:.15s}
button.auto{flex:1 1 60px;border-radius:18px;padding:12px 10px;font-size:18px;font-weight:600;cursor:pointer;color:#fff;background:#1e293b;transition:.15s}
button.on{background:var(--ok);color:#fff} 
button.warn{background:var(--warn);color:#000}
.tank{margin-top:1px;border-radius:18px;background:#0b1328;border:2px solid #1f2937;padding:2px;}
.bar{height:45px;background:#0b1220;border-radius:18px;overflow:hidden;}
.bar>span{display:block;height:100%;width:0%;background:linear-gradient(90deg,#ff0000,#00ff00);}
.hint{opacity:.4;font-size:14px;margin-top:0px;}
.foot{opacity:.65;text-align:center;font-size:14px;margin-top:10px;}
select{background:#1e293b;color:#fff;border:none;padding:6px;border-radius:8px;}
@media(max-width:820px){.weather{grid-template-columns:repeat(2,1fr)}}
</style>
</head>
<body>
<h2 style="text-align:center; margin-top:10px; color:#00ff04;">🏠Welcome To Alpha Smart Home🏠</h2>

<div class="wrap">
  <!-- Sensor Status -->
  <div class="weather">
    <div class="pill" id="tP"><div class="k">🌡Temperature🌡</div><div class="v" id="temp">-- °C</div></div>
    <div class="pill" id="hP"><div class="k">💧Humidity💧</div><div class="v" id="hum">-- %</div></div>
    <div class="pill" id="rP"><div class="k">🌧Rain🌧</div><div class="v" id="rain">--</div></div>
    <div class="pill" id="wsP"><div class="k">📡Status📡</div><div class="v" id="ws">Connecting…</div></div>
  </div>

  <div class="grid">
    <!-- Left Column: Lights, Fan, Servo -->
    <div class="card">
      <!-- Lights -->
   <h2>💡 Lights Control</h2>
      <div class="row" style="margin-top:2px;">
        <button id="light">Light OFF</button>
        </div>
        <div class="row" style="margin-top: 4px;">
        <button id="dim">Dim OFF</button>
      </div>
      <div class="row">
         <div class="hint">Green = ON, Gray = OFF</div>
      </div>

      <!-- Fan Control -->
      <div class="row" style="margin-top:1px;">
        <h2>🌀 Fan Control</h2>
      </div>
      <div class="row">
        <button id="fan_auto" class="auto">Auto OFF</button>
        <select id="fanSelect"></select>
      </div>
      <div class="row">
        <div id="fanVal" class="hint">Defult 25°C</div>
      </div>
      <div class="row" style="margin-top:4px;">
        <button id="fan_manual">Fan OFF</button>
      </div> 
    </div>
    <!-- Right Column: Tank & Motor -->
    <div class="card">
      <h2>🔋 Tank Status</h2>
      <div class="tank">
        <div style="font-size: 18px;margin-top:2px;padding:6px"><b>Level: </b><b id="tank">--%</b></div>
        <div class="bar" style="margin-top: 10px;"><span id="tankbar"></span></div>
      </div>
       <div class="row">
       <div class="hint">Recommend Auto Mode</div>
        </div>
      <!-- Motor Control -->
      <div class="row" style="margin-top:1px;">
        <h2>🚰 Water Pump</h2>
      </div>
      <div class="row">
        <button id="motor_auto" class="auto">Auto OFF</button>
        <select id="motorSelect"></select>
      </div>
      <div class="row">
        <div id="motorVal" class="hint">Defult 20%</div>
      </div>
      <div class="row" style="margin-top:4px;">
        <button id="motor_manual">Motor OFF</button>
      </div>  
    </div>
  </div>
    <!-- Servo Control -->    
     <div class="card" style="margin-top:6px;">
        <h2>☔ Rain Protection</h2>
      <div class="row">
        <button id="servo_auto" class="auto">Auto ON</button>
        <button id="servo_manual">Cover Open</button>
      </div>
      <div class="row">
        <div id="servoVal" class="hint">Auto Rain Protection Active</div>
      </div>
      </div>
  <div class="foot">🌐Host: <span id="host"></span>|Alpha Automation</div>
</div>
<script>
// Initialize connection
const hostEl = document.getElementById('host'); 
hostEl.textContent = location.host;
const ws = new WebSocket('ws://' + location.hostname + ':81/');

// Get all UI elements
const btnLight = document.getElementById('light');
const btnDim = document.getElementById('dim');
const btnFanAuto = document.getElementById('fan_auto');
const btnFanManual = document.getElementById('fan_manual');
const fanSelect = document.getElementById('fanSelect');
const fanVal = document.getElementById('fanVal');
const btnServoAuto = document.getElementById('servo_auto');
const btnServoManual = document.getElementById('servo_manual');
const servoVal = document.getElementById('servoVal');
const btnMotorAuto = document.getElementById('motor_auto');
const btnMotorManual = document.getElementById('motor_manual');
const motorSelect = document.getElementById('motorSelect');
const motorVal = document.getElementById('motorVal');

//Send WS message
function sendMsg(msg){
  if(ws.readyState === WebSocket.OPEN){
    ws.send(msg);
    console.log('Sent: ' + msg);
  } else {
    console.error('WebSocket not connected');
  }
}

//Handle incoming WS messages
ws.onmessage = (event) => {
  try {
    let data = JSON.parse(event.data);
    //update sensor readings
    document.getElementById('temp').textContent = (data.t !== null) ? data.t + " °C" : "-- °C";
    document.getElementById('hum').textContent = (data.h !== null) ? data.h + " %" : "-- %";
    document.getElementById('rain').textContent = (data.rain === true) ? "Yes" : (data.rain === false) ? "No" : "--";
    
    //update tank level
    if(data.tank !== "NR") { 
      document.getElementById('tank').textContent = data.tank + "%";
      document.getElementById('tankbar').style.width = data.tank + "%"; 
    }
    //update lights
    btnLight.classList.toggle("on", data.light);
    btnLight.textContent = data.light ? "Light ON" : "Light OFF";
    btnDim.classList.toggle("on", data.dim);
    btnDim.textContent = data.dim ? "Dim ON" : "Dim OFF";

    //update fan
    fanSelect.value = data.fan_threshold;
    updateFanUI(data.fan_auto, data.fan_manual, data.fan_threshold);

    //update servo
    updateServoUI(data.servo_auto, data.servo_manual);

    //update motor
    motorSelect.value = data.motor_threshold;
    updateMotorUI(data.motor_auto, data.motor_manual, data.motor_threshold);
    
  } catch(e) {
    console.error('JSON parse error:', e);
  }
};
//update Fan UI
function updateFanUI(isAuto, isManualOn, thresholdTemp){
  if(isAuto){
    btnFanAuto.textContent = "Auto ON"; 
    btnFanAuto.classList.add("warn");
    btnFanManual.textContent = "Auto Active"; 
    btnFanManual.disabled = true; 
    btnFanManual.classList.add("on");
    fanVal.textContent = "Activated at: " + thresholdTemp + "°C";
  } else {
    btnFanAuto.textContent = "Auto OFF"; 
    btnFanAuto.classList.remove("warn");
    btnFanManual.disabled = false;
    fanVal.textContent = "Set Tempareture: " + thresholdTemp + "°C";
    btnFanManual.classList.toggle("on", isManualOn);
    btnFanManual.textContent = isManualOn ? "Fan ON" : "Fan OFF";
  }
}
//update Servo UI
function updateServoUI(isAuto, servoPosition){
  if(isAuto){
    btnServoAuto.textContent = "Auto ON";
    btnServoAuto.classList.add("warn");
    btnServoManual.textContent = "Auto Active";
    btnServoManual.disabled = true;
    btnServoManual.classList.add("on");
    servoVal.textContent = "Auto Rain Protection Activated";
  } else {
    btnServoAuto.textContent = "Auto OFF";
    btnServoAuto.classList.remove("warn");
    btnServoManual.disabled = false;
    servoVal.textContent = "Manual Control Mode";
    btnServoManual.classList.toggle("on", servoPosition);
    btnServoManual.textContent = servoPosition ? "Cover Closed" : "Cover Open";
  }
}

//update Motor UI  
function updateMotorUI(isAuto, isManualOn, thresholdLevel){
  if(isAuto){
    btnMotorAuto.textContent = "Auto ON";
    btnMotorAuto.classList.add("warn");
    btnMotorManual.textContent = "Auto Active";
    btnMotorManual.disabled = true;
    btnMotorManual.classList.add("on");
    motorVal.textContent = "Activated at: " + thresholdLevel + "%";
  } else {
    btnMotorAuto.textContent = "Auto OFF";
    btnMotorAuto.classList.remove("warn");
    btnMotorManual.disabled = false;
    motorVal.textContent = "Set Water Level: " + thresholdLevel + "%";
    btnMotorManual.classList.toggle("on", isManualOn);
    btnMotorManual.textContent = isManualOn ? "Motor ON" : "Motor OFF";
  }
}

//dropdown options
for(let i = 20; i <= 45; i++){ 
  fanSelect.add(new Option(i + "°C", i)); 
}
for(let i = 5; i <= 100; i += 5){ 
  motorSelect.add(new Option(i + "%", i)); 
}
//event listeners
btnLight.onclick = () => sendMsg("light_toggle");
btnDim.onclick = () => sendMsg("dim_toggle");
btnFanAuto.onclick = () => sendMsg("fan_auto_toggle");
btnFanManual.onclick = () => sendMsg("fan_manual_toggle");
fanSelect.onchange = () => sendMsg("fan_manual_set:" + fanSelect.value);
btnServoAuto.onclick = () => sendMsg("servo_auto_toggle");
btnServoManual.onclick = () => sendMsg("servo_manual_toggle");
btnMotorAuto.onclick = () => sendMsg("motor_auto_toggle");
btnMotorManual.onclick = () => sendMsg("motor_manual_toggle");
motorSelect.onchange = () => sendMsg("motor_manual_set:" + motorSelect.value);
// WebSocket connection status
ws.onopen = () => {
  document.getElementById('ws').textContent = "Connected";
  console.log('WebSocket Connected');
};

ws.onclose = () => {
  document.getElementById('ws').textContent = "Disconnected";
  console.log('WebSocket Disconnected');
};

ws.onerror = (error) => {
  console.error('WebSocket Error:', error);
};
</script>
</body>
</html>
)HTML";
// Helper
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
// IMPROVED SERVO
void moveServo(bool closed) {
  Serial.print("Servo moving ");
  Serial.println(closed ? "CLOSED 90°" : "OPEN 0°");
  if (closed) {
    rainServo.write(90);
  } else {
    rainServo.write(0);
  }
  delay(800);
  servoState = closed;
//check pos
  int currentPos = rainServo.read();
  Serial.print("Servo pos  sure");
  Serial.print(currentPos);
  Serial.println("°");
}
//wifi reconnect
void checkWiFiConnection() {
  if (millis() - lastWiFiCheck >= wifiCheckInterval) {
    if (WiFi.status() != WL_CONNECTED) {
    Serial.println("wifi disconnect hoice try again ");
    reconnectAttempts++;
  if (reconnectAttempts <= maxReconnectAttempts) {
   Serial.print("Reconnect attempt ");
    Serial.print(reconnectAttempts);
  Serial.print("/");
  Serial.println(maxReconnectAttempts);
WiFi.disconnect();
delay(1000);
  WiFi.config(local_IP, gateway, subnet);
WiFi.begin(ssid, password);
 unsigned long connectStart = millis();
   while (WiFi.status() != WL_CONNECTED && (millis() - connectStart) < 15000) {
 Serial.print(".");
  delay(500); }


 if (WiFi.status() == WL_CONNECTED) {
  Serial.println();
   Serial.println("eibar wifi connected holo");
   Serial.print("ip: ");
 Serial.println(WiFi.localIP());
 reconnectAttempts = 0; 




          if (MDNS.begin(MDNS_NAME))
    Serial.println("amader mdns http://" + String(MDNS_NAME) + ".local");
     
        } else {
          Serial.println();
          Serial.println("reconect hoynai");
        }
      } else {
        Serial.println("Max try wifi reconet after 60 sec");
        wifiCheckInterval = 60000;
        reconnectAttempts = 0;
      }

    } else {
if (wifiCheckInterval != 10000) {
  wifiCheckInterval = 10000;
 Serial.println("WiFi stable");
      }
      reconnectAttempts = 0;
    }


    lastWiFiCheck = millis();
  }

}

String makeJSON(float t, float h, int rain, float tankPct) {
  String json = "{";
  // Sensor data
  json += (isnan(t)) ? "\"t\":null" : "\"t\":" + String(t, 1);
  json += (isnan(h)) ? ",\"h\":null" : ",\"h\":" + String(h, 0);
  json += (rain < 0) ? ",\"rain\":\"NR\"" : ",\"rain\":" + String(rain == 0 ? "true" : "false");
  json += (isnan(tankPct)) ? ",\"tank\":\"NR\"" : ",\"tank\":" + String(tankPct, 0);
  // Device states
  json += ",\"light\":" + String(lightState ? "true" : "false");
  json += ",\"dim\":" + String(dimLightState ? "true" : "false");
  json += ",\"fan_auto\":" + String(fanAutoMode ? "true" : "false");
  json += ",\"fan_manual\":" + String(fanState ? "true" : "false"); 
  json += ",\"fan_threshold\":" + String(fanThresholdC);
  json += ",\"servo_auto\":" + String(servoAutoMode ? "true" : "false");
  json += ",\"servo_manual\":" + String(servoState ? "true" : "false");
  json += ",\"motor_auto\":" + String(motorAutoMode ? "true" : "false");
  json += ",\"motor_manual\":" + String(motorState ? "true" : "false"); 
  json += ",\"motor_threshold\":" + String(motorThresholdPct);
  // WiFi status - ADDED
  json += ",\"wifi_status\":\"" + String(WiFi.status() == WL_CONNECTED ? "Connected" : "Disconnected") + "\"";
  json += ",\"wifi_rssi\":" + String(WiFi.RSSI());
  json += "}";
  return json;
}
void broadcastState() {
  //Read sensors
  float temp = dht.readTemperature();
    float humidity = dht.readHumidity();
  int rainRaw = digitalRead(RAIN_PIN);
  
          int rainValue = (rainRaw == LOW) ? 0 : 1;


  // Calculate tank level
  float tankPercent = NAN;
  float distance = measureDistanceCM();
  if (!isnan(distance) && TANK_HEIGHT_CM > 1) {
    tankPercent = ((TANK_HEIGHT_CM - distance) * 100.0f) / TANK_HEIGHT_CM;
    tankPercent = constrain(tankPercent, 0, 100);
  }


  //Send JSON
  String stateJSON = makeJSON(temp, humidity, rainValue, tankPercent);
  webSocket.broadcastTXT(stateJSON);
}


void handleWebSocket(uint8_t clientNum, WStype_t type, uint8_t *payload, size_t length) {
  if (type == WStype_TEXT) {
    String message = String((char*)payload);
    message.trim();
   // Serial.print("WS cmd");
   // Serial.println(message);




    //Light
    if (message == "light_toggle") {
      lightState = !lightState;
      writeRelay(LIGHT_PIN, lightState);
     // Serial.println("Light: " + String(lightState ? "ON" : "OFF"));
    }
    else if (message == "dim_toggle") {
      dimLightState = !dimLightState;
     writeRelay(DIM_LIGHT_PIN, dimLightState);
      //Serial.println("Dim Light: " + String(dimLightState ? "ON" : "OFF"));
    }




    //Fan
    else if (message == "fan_auto_toggle") {
   fanAutoMode = !fanAutoMode;
      if (!fanAutoMode) {
  fanState = false;
        writeRelay(FAN_PIN, fanState);
      }
     // Serial.println("Fan Auto Mode: " + String(fanAutoMode ? "ON" : "OFF"));
    }
    else if (message == "fan_manual_toggle") {
      if (!fanAutoMode) {
     fanState = !fanState;
   writeRelay(FAN_PIN, fanState);
       //Serial.println("Fan Manual: " + String(fanState ? "ON" : "OFF"));
      }
    }



    //Servo
    else if (message == "servo_auto_toggle") {
      servoAutoMode = !servoAutoMode;
      Serial.println("Servo Auto Mode: " + String(servoAutoMode ? "ON" : "OFF"));
    }
    else if (message == "servo_manual_toggle") {
      if (!servoAutoMode) {
        moveServo(!servoState);
      } }

  
    //Motor
    else if (message == "motor_auto_toggle") {
      motorAutoMode = !motorAutoMode;
      if (!motorAutoMode) {
     motorState = false;
     writeRelay(MOTOR_PIN, motorState);
      }
     // Serial.println("motor auto: " + String(motorAutoMode ? "ON" : "OFF"));
    }
    else if (message == "motor_manual_toggle") {
      if (!motorAutoMode) {
   motorState = !motorState;
 writeRelay(MOTOR_PIN, motorState);
        //Serial.println("motor manual: " + String(motorState ? "ON" : "OFF"));
      }  }

    // Settings
    else if (message.startsWith("fan_manual_set:")) {
     
   fanThresholdC = message.substring(message.indexOf(":") + 1).toInt();
      //Serial.println("Fan threshold set to: " + String(fanThresholdC) + "°C");
    }
    else if (message.startsWith("motor_manual_set:")) {
   motorThresholdPct = message.substring(message.indexOf(":") + 1).toInt();
      //Serial.println("Motor threshold set to: " + String(motorThresholdPct) + "%");
    }


    //Broadcast
         broadcastState();
  }
}
//main
void setup() {
  Serial.begin(115200);
  Serial.println("\nReady Seady Go");
  //pin initialize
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
  //dht11
  dht.begin();
  Serial.println("dht reary");

  Serial.println("servo ready");
  rainServo.attach(SERVO_PIN);
   delay(500);  
rainServo.write(0); 
    delay(1500); 
servoState = false; 
 

  int initialRainRaw = digitalRead(RAIN_PIN);
  lastRainState = (initialRainRaw == LOW);
  Serial.print("ini open servo");
 
       Serial.println(lastRainState ? "RAINING" : "NO RAIN");
  
  // WiFi connection
  WiFi.config(local_IP, gateway, subnet);
  WiFi.begin(ssid, password);
  Serial.print("connecting");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(1000);
  }
  Serial.println();
  Serial.println("wifi connected!");
  Serial.print("ip address: ");
  Serial.println(WiFi.localIP());
 
  delay(2000);


  if (MDNS.begin(MDNS_NAME)) {
    Serial.println("amader mdns http://" + String(MDNS_NAME) + ".local");
  } else {
    Serial.println("mdns fail hoice");
  }




  //start web
  server.on("/", []() {
    server.send_P(200, "text/html", htmlPage);
  });
  server.begin();
  Serial.println("server port 80");
  //start socket
  webSocket.begin();
  webSocket.onEvent(handleWebSocket);
  Serial.println("socket port 81");
  Serial.println("\nready\n");
  Serial.println("web http://" + WiFi.localIP().toString());
  Serial.println("mDNS http://" + String(MDNS_NAME) + ".local");
}

unsigned long lastBroadcast = 0;
unsigned long lastSerialUpdate = 0;
void loop() {
  //wifi reconnect
  checkWiFiConnection();
  
  //server and socket
  server.handleClient();
  webSocket.loop();
  
  //fan auto
  if (fanAutoMode) {
    float temp = dht.readTemperature();
    if (!isnan(temp)) {
      bool shouldFanRun = (temp >= fanThresholdC);
      if (fanState != shouldFanRun) {
  fanState = shouldFanRun;
     writeRelay(FAN_PIN, fanState);
       // Serial.println("auto fan: " + String(fanState ? "ON" : "OFF") + " (Temp: " + String(temp, 1) + "°C)");
      }  } }

  if (servoAutoMode) {
    int rainRaw = digitalRead(RAIN_PIN);
    bool rainDetected = (rainRaw == LOW);  
    
    
    if (rainDetected != lastRainState) {
      Serial.print("rain state change hoice");
     Serial.print("ager  ta");
   Serial.print(lastRainState ? "RAIN" : "NO RAIN");
     Serial.print(" -> Current: ");
        Serial.println(rainDetected ? "RAIN" : "NO RAIN");
      
      if (rainDetected) {
        moveServo(true); 
        Serial.println("bristy aice servo off");
      } else {
        moveServo(false);
        Serial.println("bristy gelo servo on");
      }
      lastRainState = rainDetected;
    } }
  
  //motor control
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
        //Serial.println("Motor auto: ON (Tank: " + String(levelPercent, 1) + "%)");
      }
      else if (motorState && levelPercent > motorOffThreshold) {
        shouldMotorRun = false;
        //Serial.println("Motor auto: OFF (Tank: " + String(levelPercent, 1) + "%)");
      }
      if (motorState != shouldMotorRun) {
        motorState = shouldMotorRun;
        writeRelay(MOTOR_PIN, motorState);
      } } }

  // 1 sec por por broadcast
  if (millis() - lastBroadcast > 1000) {
   broadcastState();
  lastBroadcast = millis();
  }
  
}