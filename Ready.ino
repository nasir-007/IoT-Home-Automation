// This code is for an ESP32 microcontroller to run a home automation web server.
// It serves an HTML/CSS/JS page and communicates with it via WebSockets.
// This version is updated to precisely match the user's provided front-end logic,
// including the auto-mode simulation and fixes the WebSocket communication.

#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <ESPmDNS.h>
#include "DHT.h"
#include <ArduinoJson.h>

// ===== WiFi & mDNS =====
const char* ssid = "YOUR_WIFI_SSID"; // Your WiFi SSID
const char* password = "YOUR_WIFI_PASSWORD"; // Your WiFi password
IPAddress local_IP(192,168,1,50);
IPAddress gateway(192,168,1,1);
IPAddress subnet(255,255,255,0);
const char* MDNS_NAME = "alpha";

// ===== Pins =====
#define LIGHT_PIN 33
#define DIM_LIGHT_PIN 27
#define FAN_PIN 26
#define MOTOR_PIN 14
const bool RELAY_ACTIVE_HIGH = true;

#define DHTPIN 13
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

#define RAIN_PIN 34

// Sonar
#define US_TRIG_PIN 12
#define US_ECHO_PIN 35
const float TANK_HEIGHT_CM = 40.0f;

// ===== Servers =====
WebServer server(80);
WebSocketsServer webSocket(81);

// ===== States =====
bool lightState = false;
bool dimLightState = false;
bool fanState = false;
bool fanAutoMode = false;
bool motorState = false;
bool motorAutoMode = false;
int fanThresholdC = 25;
int motorThresholdPct = 20;

// ===== HTML (UI) =====
const char htmlPage[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 Home Automation</title>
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
button.setValue{flex:1 1 30px;border-radius:15px;padding:12px 10px;font-size:18px;cursor:pointer;color:#fff;background:#1e293b;transition:.15s}
button.on{background:var(--ok);color:#fff} 
button.warn{background:var(--warn);color:#000}
.tank{margin-top:10px;border-radius:18px;background:#0b1328;border:2px solid #1f2937;padding:2px;}
.bar{height:45px;background:#0b1220;border-radius:18px;overflow:hidden;}
.bar>span{display:block;height:100%;width:0%;background:linear-gradient(90deg,#ff0000,#00ff00);}
.hint{opacity:.4;font-size:14px;margin-top:0px;}
.foot{opacity:.65;text-align:center;font-size:14px;margin-top:10px;}
select{background:#1e293b;color:#fff;border:none;padding:6px;border-radius:8px;}
@media(max-width:820px){.weather{grid-template-columns:repeat(2,1fr)}}
</style>
</head>
<body>
<h2 style="text-align:center; margin-top:10px; color:#00ff04;">Welcome To Alpha House</h2>

<div class="wrap">
  <div class="weather">
    <div class="pill" id="tP"><div class="k">🌡Temperature🌡</div><div class="v" id="temp">-- °C</div></div>
    <div class="pill" id="hP"><div class="k">💧Humidity💧</div><div class="v" id="hum">-- %</div></div>
    <div class="pill" id="rP"><div class="k">🌧Rain🌧</div><div class="v" id="rain">--</div></div>
    <div class="pill" id="wsP"><div class="k">📡Status📡</div><div class="v" id="ws">Connecting…</div></div>
  </div>

  <div class="grid">
    <!-- Lights -->
    <div class="card">
      <h2>💡Lights</h2>
      <div class="row" style="margin-top:10px;">
        <button id="light">Light OFF</button>
        <button id="dim">Dim OFF</button>
      </div>
      <div class="row">
         <div  class="hint">Note: Green Means ON</div>
      </div>

    <!-- Fan -->
     <div class="row" style="margin-top:10px;">
        <h2>🌀Fan</h2>
     </div>
      <div class="row">
        <button id="fan_auto" class="auto">Auto OFF</button>
        <select id="fanSelect"></select>
      </div>
        <div class="row">
        <div id="fanVal" class="hint"></div>
      </div>
        <div class="row" style="margin-top:4px;">
        <button id="fan_menual">Fan OFF</button>
      </div>
    </div>



    <!-- Tank -->
    <div class="card">
      <h2>🔋Tank Status</h2>
      <div class="tank">
        <div style="font-size: 18px;margin-top:2px;padding:6px"><b>Level: </b><b id="tank">--%</b></div>
        <div class="bar" style="margin-top: 12px;"><span id="tankbar"></span></div>
      </div>
      <div class="row"><div class="hint">Tips: Recommend Auto</div></div>
      <!-- Motor -->
       <div class="row" style="margin-top:10px;">
      <h2>🚰Water Pump</h2>
      </div>
      <div class="row">
        <button id="mauto" class="auto">Auto OFF</button>
        <select id="motorSelect"></select>
        </div>
        <div class="row">
        <div id="motorVal" class="hint"></div>
      </div>
        <div class="row" style="margin-top:4px;">
        <button id="motor">Motor OFF</button>
      </div>  
    </div>

  <div class="foot">Host: <span id="host"></span></div>
</div>

<script>
const hostEl=document.getElementById('host'); hostEl.textContent=location.host;
const ws = new WebSocket('ws://'+location.hostname+':81/');

const btnLight = document.getElementById('light');
const btnDim = document.getElementById('dim');
const btnFanAuto = document.getElementById('fan_auto');
const btnFanManual = document.getElementById('fan_menual');
const fanSelect = document.getElementById('fanSelect');
const fanVal = document.getElementById('fanVal');
const btnMotorAuto = document.getElementById('mauto');
const btnMotorManual = document.getElementById('motor');
const motorSelect = document.getElementById('motorSelect');
const motorVal = document.getElementById('motorVal');

// Function to send messages to ESP32
function sendMsg(msg){
  if(ws.readyState === WebSocket.OPEN){
    ws.send(msg);
  } else {
    console.error("WebSocket not connected.");
  }
}

// Update UI based on data from ESP32
ws.onmessage = (event)=>{
  let data = JSON.parse(event.data);
  
  // Update sensor values
  document.getElementById('temp').textContent = (data.t !== null) ? data.t + " °C" : "-- °C";
  document.getElementById('hum').textContent = (data.h !== null) ? data.h + " %" : "-- %";
  document.getElementById('rain').textContent = (data.rain === true) ? "Yes" : (data.rain === false) ? "No" : "--";
  if(data.tank !== "NR") { 
    document.getElementById('tank').textContent = data.tank + "%";
    document.getElementById('tankbar').style.width = data.tank + "%"; 
  }

  // Update device states and UI based on received data
  btnLight.classList.toggle("on", data.light);
  btnLight.textContent = data.light ? "Light ON" : "Light OFF";

  btnDim.classList.toggle("on", data.dim);
  btnDim.textContent = data.dim ? "Dim ON" : "Dim OFF";

  // Fan UI Logic
  // Set the correct threshold value in the dropdown
  fanSelect.value = data.fan_threshold;
  updateFanUI(data.fan_auto, data.fan_manual, data.fan_threshold);

  // Motor UI Logic
  // Set the correct threshold value in the dropdown
  motorSelect.value = data.motor_threshold;
  updateMotorUI(data.motor_auto, data.motor_manual, data.motor_threshold);
};

// Functions to update UI for auto mode
function updateFanUI(isAuto, isManualOn, thresholdTemp){
  // Update local state variables based on broadcast from ESP32
  // We don't need local variables here anymore as we rely on the broadcasted state
  if(isAuto){
    btnFanAuto.textContent="Auto ON"; 
    btnFanAuto.classList.add("warn");
    btnFanManual.textContent="Auto Active"; 
    btnFanManual.disabled=true; 
    btnFanManual.classList.add("on");
    fanVal.textContent="Auto: Activated ("+thresholdTemp+"°C)";
  }else{
    btnFanAuto.textContent="Auto OFF"; 
    btnFanAuto.classList.remove("warn");
    btnFanManual.disabled=false;
    fanVal.textContent="Auto: Default Set "+thresholdTemp+"°C";
    // Check manual fan state
    btnFanManual.classList.toggle("on", isManualOn);
    btnFanManual.textContent = isManualOn ? "Fan ON" : "Fan OFF";
  }
}

function updateMotorUI(isAuto, isManualOn, thresholdLevel){
  if(isAuto){
    btnMotorAuto.textContent="Auto ON";
    btnMotorAuto.classList.add("warn");
    btnMotorManual.textContent="Auto Active";
    btnMotorManual.disabled=true;
    btnMotorManual.classList.add("on");
    motorVal.textContent="Auto: Activated less ("+thresholdLevel+"%)";
  }else{
    btnMotorAuto.textContent="Auto OFF";
    btnMotorAuto.classList.remove("warn");
    btnMotorManual.disabled=false;
    motorVal.textContent="Auto: Default Set "+thresholdLevel+"%";
    // Check manual motor state
    btnMotorManual.classList.toggle("on", isManualOn);
    btnMotorManual.textContent = isManualOn ? "Motor ON" : "Motor OFF";
  }
}

// Populate select options
for(let i=20;i<=45;i++){ fanSelect.add(new Option(i+"°C",i)); }
for(let i=5;i<=100;i+=5){ motorSelect.add(new Option(i+"%",i)); }

// Assign event handlers to send commands
btnLight.onclick = () => { sendMsg("light_toggle"); };
btnDim.onclick = () => { sendMsg("dim_toggle"); };
btnFanAuto.onclick = () => { sendMsg("fan_auto_toggle"); };
btnFanManual.onclick = () => { sendMsg("fan_manual_toggle"); };
fanSelect.onchange = () => { 
  sendMsg("fan_manual_set:" + fanSelect.value); 
};
btnMotorAuto.onclick = () => { sendMsg("motor_auto_toggle"); };
btnMotorManual.onclick = () => { sendMsg("motor_manual_toggle"); };
motorSelect.onchange = () => { 
  sendMsg("motor_manual_set:" + motorSelect.value); 
};

// Initial WebSocket connection status
ws.onopen = () => { document.getElementById('ws').textContent = "Connected"; };
ws.onclose = () => { document.getElementById('ws').textContent = "Disconnected"; };
</script>
</body>
</html>
)HTML";

// ===== Helpers =====
inline void writeRelay(uint8_t pin, bool on){
  if (RELAY_ACTIVE_HIGH) digitalWrite(pin, on ? HIGH : LOW);
  else                    digitalWrite(pin, on ? LOW  : HIGH);
}

static inline float measureDistanceCM() {
  digitalWrite(US_TRIG_PIN, LOW); delayMicroseconds(2);
  digitalWrite(US_TRIG_PIN, HIGH); delayMicroseconds(10);
  digitalWrite(US_TRIG_PIN, LOW);
  long dur = pulseIn(US_ECHO_PIN, HIGH, 40000UL);
  if (dur == 0) return NAN;
  return (dur * 0.0343f) / 2.0f;
}

String makeJSON(float t, float h, int rain, float tankPct){
  String j = "{";
  if(isnan(t)) j += "\"t\":null"; else j += "\"t\":"+String(t,1);
  if(isnan(h)) j += ",\"h\":null"; else j += ",\"h\":"+String(h,0);
  if(rain<0) j += ",\"rain\":\"NR\""; else j += ",\"rain\":" + String(rain==0?"true":"false");
  if(isnan(tankPct)) j += ",\"tank\":\"NR\""; else j += ",\"tank\":"+String(tankPct,0);

  j += ",\"light\":"+String(lightState?"true":"false");
  j += ",\"dim\":"+String(dimLightState?"true":"false");
  j += ",\"fan_auto\":"+String(fanAutoMode?"true":"false");
  j += ",\"fan_manual\":"+String(fanState?"true":"false"); // fanState now represents manual state when auto is off
  j += ",\"fan_threshold\":"+String(fanThresholdC); 
  j += ",\"motor_auto\":"+String(motorAutoMode?"true":"false");
  j += ",\"motor_manual\":"+String(motorState?"true":"false"); // motorState now represents manual state when auto is off
  j += ",\"motor_threshold\":"+String(motorThresholdPct); 
  j += "}";
  return j;
}

void broadcastState(){
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  int rRaw = digitalRead(RAIN_PIN);
  int rainVal = (rRaw == LOW) ? 0 : 1;
  float tankP = NAN;
  float d = measureDistanceCM();
  if(!isnan(d) && TANK_HEIGHT_CM>1){
    tankP = (TANK_HEIGHT_CM - d)*100.0f/TANK_HEIGHT_CM;
    if(tankP>100) tankP=100;
    if(tankP<0) tankP=0;
  }

  String stateJSON = makeJSON(t, h, rainVal, tankP);
  webSocket.broadcastTXT(stateJSON);
}

// ===== WebSocket Handler =====
void handleWS(uint8_t clientNum, WStype_t type, uint8_t *payload, size_t length){
  if(type==WStype_TEXT){
    String msg = String((char*)payload);
    msg.trim();

    if(msg=="light_toggle"){ lightState=!lightState; writeRelay(LIGHT_PIN, lightState); }
    if(msg=="dim_toggle"){ dimLightState=!dimLightState; writeRelay(DIM_LIGHT_PIN, dimLightState); }

    if(msg=="fan_auto_toggle"){ 
      fanAutoMode=!fanAutoMode; 
      if(!fanAutoMode) { // If turning auto mode OFF
        fanState = false; // Turn fan off
        writeRelay(FAN_PIN, fanState);
      }
    }
    if(msg=="fan_manual_toggle"){
      if(!fanAutoMode){
        fanState=!fanState;
        writeRelay(FAN_PIN, fanState);
      }
    }

    if(msg=="motor_auto_toggle"){ 
      motorAutoMode=!motorAutoMode; 
      if(!motorAutoMode) { // If turning auto mode OFF
        motorState = false; // Turn motor off
        writeRelay(MOTOR_PIN, motorState);
      }
    }
    if(msg=="motor_manual_toggle"){
      if(!motorAutoMode){
        motorState=!motorState; 
        writeRelay(MOTOR_PIN, motorState);
      }
    }

    // Manual set values
    if(msg.startsWith("fan_manual_set:")){
      fanThresholdC = msg.substring(msg.indexOf(":")+1).toInt();
    }
    if(msg.startsWith("motor_manual_set:")){
      motorThresholdPct = msg.substring(msg.indexOf(":")+1).toInt();
    }

    broadcastState();
  }
}

// ===== Setup =====
void setup() {
  Serial.begin(115200);

  // Pins
  pinMode(LIGHT_PIN, OUTPUT);
  pinMode(DIM_LIGHT_PIN, OUTPUT);
  pinMode(FAN_PIN, OUTPUT);
  pinMode(MOTOR_PIN, OUTPUT);
  pinMode(RAIN_PIN, INPUT);
  pinMode(US_TRIG_PIN, OUTPUT);
  pinMode(US_ECHO_PIN, INPUT);
  
  writeRelay(LIGHT_PIN,false);
  writeRelay(DIM_LIGHT_PIN,false);
  writeRelay(FAN_PIN,false);
  writeRelay(MOTOR_PIN,false);

  dht.begin();

  // WiFi
  WiFi.config(local_IP, gateway, subnet);
  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi");
  while(WiFi.status()!=WL_CONNECTED){ Serial.print("."); delay(500);}
  Serial.println("\nWiFi Connected: "+WiFi.localIP().toString());

  // mDNS
  if(!MDNS.begin(MDNS_NAME)) Serial.println("Error starting mDNS");

  // Server
  server.on("/", [](){ server.send_P(200, "text/html", htmlPage); });
  server.begin();

  // WebSocket
  webSocket.begin();
  webSocket.onEvent(handleWS);
}

// ===== Loop =====
unsigned long lastBroadcast = 0;
void loop() {
  server.handleClient();
  webSocket.loop();

  // Auto fan
  if(fanAutoMode){
    float temp = dht.readTemperature();
    if(!isnan(temp)) fanState = (temp >= fanThresholdC);
    writeRelay(FAN_PIN, fanState);
  } else {
    // In manual mode, the fanState is controlled only by the manual toggle.
    // We already do the writeRelay in handleWS, so nothing to do here.
  }

  
// Auto motor
  if(motorAutoMode){
    float d = measureDistanceCM();
    float levelPct = (TANK_HEIGHT_CM - d)*100.0f/TANK_HEIGHT_CM;
    if(levelPct<0) levelPct=0; if(levelPct>100) levelPct=100;
    motorState = (levelPct < motorThresholdPct);
    writeRelay(MOTOR_PIN, motorState);
  } else {
    // In manual mode, the motorState is controlled only by the manual toggle.
    // We already do the writeRelay in handleWS, so nothing to do here.
  }

  // Broadcast every 2 seconds
  if(millis() - lastBroadcast > 2000){
    broadcastState();
    lastBroadcast = millis();
  }
}
