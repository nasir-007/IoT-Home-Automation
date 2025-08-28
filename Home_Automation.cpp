/*Bismillah Hir Rahmanir Raheem*/ 
/*Team Alpha Code Home Automation*/
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <ESPmDNS.h>
#include "DHT.h"
#include <Preferences.h>

// wifi 
const char* DEFAULT_SSID = "YOUR_WIFI_SSID";
const char* DEFAULT_PASS = "YOUR_WIFI_PASSWORD";
IPAddress DEFAULT_LOCAL_IP(192,168,1,50);
IPAddress DEFAULT_GATEWAY(192,168,1,1);
IPAddress DEFAULT_SUBNET(255,255,255,0);
const char* DEFAULT_MDNS = "alpha";

// pins definitions
#define LIGHT_PIN 33
#define DIM_LIGHT_PIN 27
#define FAN_PIN 26
#define MOTOR_PIN 14
const bool RELAY_ACTIVE_HIGH = true;
#define DHTPIN  13
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);
#define RAIN_PIN 34
// Sonar
#define US_TRIG_PIN 12
#define US_ECHO_PIN 35
const float TANK_HEIGHT_CM = 40.0f;
// Servers 
WebServer server(80);
WebSocketsServer webSocket(81);

// preference
Preferences prefs;
const char* PREF_NAMESPACE= "cfg";
String cfg_ssid;
String cfg_pass;
bool cfg_useStatic= true;
IPAddress cfg_localIP;
IPAddress cfg_gateway;
IPAddress cfg_subnet;
String cfg_mdns;
// states
bool lightState= false;
bool dimLightState= false;
bool motorState= false;
bool motorAutoMode= false;
bool fanState= false;   
bool fanAutoMode= false;  
int  fanThresholdC      = 25; 
int  motorThresholdPct  = 20;

// html-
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

.grid{display:grid;gap:4px;margin-top:8px;grid-template-columns:repeat(2,1fr);}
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

    <!Fan >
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
    <!Tank >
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

const btnLight=document.getElementById('light');
const btnDim=document.getElementById('dim');
btnLight.onclick=()=>{btnLight.classList.toggle("on")?btnLight.textContent="Light ON":btnLight.textContent="Light OFF";}
btnDim.onclick=()=>{btnDim.classList.toggle("on")?btnDim.textContent="Dim ON":btnDim.textContent="Dim OFF";}

const btnFanAuto=document.getElementById('fan_auto');
const btnFanManual=document.getElementById('fan_menual');
const fanSelect=document.getElementById('fanSelect');
const fanVal=document.getElementById('fanVal');
for(let i=20;i<=45;i++){ fanSelect.add(new Option(i+"°C",i)); }
let fanAutoMode=false, manualFanTemp=30;
function updateFanUI(){
  if(fanAutoMode){
    btnFanAuto.textContent="Auto ON"; btnFanAuto.classList.add("warn");
    btnFanManual.textContent="Auto Active"; btnFanManual.disabled=true; btnFanManual.classList.add("on");
    fanVal.textContent="Auto: Activated ("+manualFanTemp+"°C)";
  }else{
    btnFanAuto.textContent="Auto OFF"; btnFanAuto.classList.remove("warn");
    btnFanManual.textContent="Fan OFF"; btnFanManual.disabled=false; btnFanManual.classList.remove("on");
    fanVal.textContent="Auto: Defult Set "+manualFanTemp+"°C";
  }
}
btnFanAuto.onclick=()=>{ fanAutoMode=!fanAutoMode; updateFanUI(); };
btnFanManual.onclick=()=>{ if(fanAutoMode) return; btnFanManual.classList.toggle("on")?btnFanManual.textContent="Fan ON":btnFanManual.textContent="Fan OFF"; };
fanSelect.onchange=()=>{ if(fanAutoMode) return; manualFanTemp=parseInt(fanSelect.value); fanVal.textContent="You Selected "+manualFanTemp+"°C"; };
updateFanUI();

const btnMotorAuto=document.getElementById('mauto');
const btnMotorManual=document.getElementById('motor');
const motorSelect=document.getElementById('motorSelect');
const motorVal=document.getElementById('motorVal');
for(let i=5;i<=100;i+=5){ motorSelect.add(new Option(i+"%",i)); }
let motorAutoMode=false, manualMotorLevel=20;
function updateMotorUI(){
  if(motorAutoMode){
    btnMotorAuto.textContent="Auto ON"; btnMotorAuto.classList.add("warn");
    btnMotorManual.textContent="Auto Active"; btnMotorManual.disabled=true; btnMotorManual.classList.add("on");
    motorVal.textContent="Auto: Activated ("+manualMotorLevel+"%)";
  }else{
    btnMotorAuto.textContent="Auto OFF"; btnMotorAuto.classList.remove("warn");
    btnMotorManual.textContent="Motor OFF"; btnMotorManual.disabled=false; btnMotorManual.classList.remove("on");
    motorVal.textContent="Auto: Defult Set "+manualMotorLevel+"%";
  }
}
btnMotorAuto.onclick=()=>{ motorAutoMode=!motorAutoMode; updateMotorUI(); };
btnMotorManual.onclick=()=>{ if(motorAutoMode) return; btnMotorManual.classList.toggle("on")?btnMotorManual.textContent="Motor ON":btnMotorManual.textContent="Motor OFF"; };
motorSelect.onchange=()=>{ if(motorAutoMode) return; manualMotorLevel=parseInt(motorSelect.value); motorVal.textContent="You Selected "+manualMotorLevel+"%"; };
updateMotorUI();
</script>
</body>
</html>
)HTML";

// helper
inline void writeRelay(uint8_t pin, bool on){
  if (RELAY_ACTIVE_HIGH)
  digitalWrite(pin, on ? HIGH : LOW);
  else
  digitalWrite(pin, on ? LOW  : HIGH);
}

static inline float measureDistanceCM() {
  digitalWrite(US_TRIG_PIN, LOW); delayMicroseconds(2);
  digitalWrite(US_TRIG_PIN, HIGH); delayMicroseconds(10);
  digitalWrite(US_TRIG_PIN, LOW);
  long dur = pulseIn(US_ECHO_PIN, HIGH, 40UL*1000UL);
  if (dur == 0) return NAN;
  return (dur * 0.0343f) / 2.0f;
}

String makeJSON(float t, float h, int rain, float tankPct){
  String j = "{";
  if (isnan(t)) j += "\"t\":null"; else j += "\"t\":" + String(t,1);
  if (isnan(h)) j += ",\"h\":null"; else j += ",\"h\":" + String(h,0);
  if (rain < 0) j += ",\"rain\":\"NR\""; else j += ",\"rain\":" + String(rain==0 ? "true":"false");
  if (isnan(tankPct)) j += ",\"tank\":\"NR\""; else j += ",\"tank\":" + String(tankPct,0);

  j += ",\"light\":" + String(lightState ? "true":"false");
  j += ",\"dim\":"   + String(dimLightState ? "true":"false");
  j += ",\"fan\":"   + String(fanAutoMode ? "true":"false");   
  j += ",\"fan_manual\":" + String(fanState ? "true":"false"); 
  j += ",\"motor\":" + String(motorState ? "true":"false");
  j += ",\"auto\":"  + String(motorAutoMode ? "true":"false");
  j += ",\"fan_set\":" + String(fanThresholdC);
  j += ",\"motor_set\":" + String(motorThresholdPct);
  j += "}";
  return j;
}

// brodcast
void broadcastState(){
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  int rRaw = digitalRead(RAIN_PIN);
  int rainVal = (rRaw == LOW) ? 0 : 1;
  float tankP = NAN;
  float d = measureDistanceCM();
  if (!isnan(d) && TANK_HEIGHT_CM > 1){
    tankP = (TANK_HEIGHT_CM - d) * 100.0f / TANK_HEIGHT_CM;
    tankP = constrain(tankP, 0, 100);
  }
  String jsonData = makeJSON(t, h, rainVal, tankP);
  webSocket.broadcastTXT(jsonData);
}

// message 
void onWs(uint8_t num, WStype_t type, uint8_t* payload, size_t len){
  if (type != WStype_TEXT) 
  return;
  String msg((char*)payload, len);
  if (msg == "get_state"){
    broadcastState();
    return;
  }

  if (msg == "light_toggle"){ lightState = !lightState; writeRelay(LIGHT_PIN, lightState); }
  else if (msg == "dim_toggle"){ dimLightState = !dimLightState; writeRelay(DIM_LIGHT_PIN, dimLightState); }
  else if (msg == "motor_toggle"){
    if (!motorAutoMode){ motorState = !motorState; writeRelay(MOTOR_PIN, motorState); }
  }
  else if (msg == "motor_auto_toggle"){
    motorAutoMode = !motorAutoMode;
    if (motorAutoMode){
      float d = measureDistanceCM();
      if (!isnan(d) && TANK_HEIGHT_CM > 1){
        float p = (TANK_HEIGHT_CM - d) * 100.0f / TANK_HEIGHT_CM;
        p = constrain(p, 0, 100);
        if (p < motorThresholdPct) { motorState = true;  writeRelay(MOTOR_PIN, true);  }
        if (p > 90.0)  { motorState = false; writeRelay(MOTOR_PIN, false); }
      }
    } else {
      motorState = false; writeRelay(MOTOR_PIN, false);
    }
  }
  else if (msg == "fan_auto_toggle"){
    fanAutoMode = !fanAutoMode;
    if (fanAutoMode){
      float t = dht.readTemperature();
      if (!isnan(t)){
        if (t >= fanThresholdC) { fanState = true;  writeRelay(FAN_PIN, true);  }
        else  { fanState = false; writeRelay(FAN_PIN, false); }
      }
    } else {

      fanState = false; writeRelay(FAN_PIN, false);
    }
  }
  else if (msg == "fan_toggle"){
    if (!fanAutoMode) { fanState = !fanState; writeRelay(FAN_PIN, fanState); }
  }
  else if (msg.startsWith("fan_manual_set:")){
    int v = msg.substring(strlen("fan_manual_set:")).toInt();
    if (v < 20) v = 20; if (v > 45) v = 45;
    fanThresholdC = v;
    if (!fanAutoMode){
      float t = dht.readTemperature();
      if (!isnan(t)){
        if (t >= fanThresholdC) { fanState = true;  writeRelay(FAN_PIN, true);  }
        else  { fanState = false; writeRelay(FAN_PIN, false); }
      }
    }
  }
  else if (msg.startsWith("motor_manual_set:")){
    int v = msg.substring(strlen("motor_manual_set:")).toInt();
    if (v < 5) v = 5; if (v > 100) v = 100;
    motorThresholdPct = v;
    if (!motorAutoMode){
      float d = measureDistanceCM();
      if (!isnan(d) && TANK_HEIGHT_CM > 1){
        float p = (TANK_HEIGHT_CM - d) * 100.0f / TANK_HEIGHT_CM;
        p = constrain(p, 0, 100);
        if (p < motorThresholdPct) { motorState = true;  writeRelay(MOTOR_PIN, true);  }
        else   { motorState = false; writeRelay(MOTOR_PIN, false); }
      }
    }
  }

  broadcastState();
}

// load
void loadConfigFromPrefs(){
  prefs.begin(PREF_NAMESPACE, true);
  String s = prefs.getString("ssid", String(DEFAULT_SSID));
  cfg_ssid = s;
  String p = prefs.getString("pass", String(DEFAULT_PASS));
  cfg_pass = p;
  cfg_useStatic = prefs.getBool("useStatic", true);

  // IP resarved
  String lip = prefs.getString("local", String(DEFAULT_LOCAL_IP.toString()));
  String gw  = prefs.getString("gateway", String(DEFAULT_GATEWAY.toString()));
  String sm  = prefs.getString("subnet", String(DEFAULT_SUBNET.toString()));
  cfg_localIP.fromString(lip);
  cfg_gateway.fromString(gw);
  cfg_subnet.fromString(sm);
  String md = prefs.getString("mdns", String(DEFAULT_MDNS));
  cfg_mdns = md;
  prefs.end();
}

void saveConfigToPrefs(){
  prefs.begin(PREF_NAMESPACE, false);
  prefs.putString("ssid", cfg_ssid);
  prefs.putString("pass", cfg_pass);
  prefs.putBool("useStatic", cfg_useStatic);
  prefs.putString("local", cfg_localIP.toString());
  prefs.putString("gateway", cfg_gateway.toString());
  prefs.putString("subnet", cfg_subnet.toString());
  prefs.putString("mdns", cfg_mdns);
  prefs.end();
}

//config
String htmlEscape(const String &s){
  String out = s;
  out.replace("&", "&amp;");
  out.replace("<", "&lt;");
  out.replace(">", "&gt;");
  out.replace("\"", "&quot;");
  return out;
}

void handleConfigPage(){
  String page = "<!doctype html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>ESP32 Config</title>";
  page += "<style>body{font-family:Arial,Helvetica,sans-serif;background:#0b1220;color:#e5e7eb;padding:20px} label{display:block;margin-top:10px} input{padding:8px;width:100%;max-width:420px} .btn{margin-top:12px;padding:10px 16px;border:none;background:#3b82f6;color:#fff;border-radius:6px;cursor:pointer}</style>";
  page += "</head><body>";
  page += "<h2>Device Network Configuration</h2>";
  page += "<form method='POST' action='/saveConfig'>";
  page += "<label>SSID<input name='ssid' value='" + htmlEscape(cfg_ssid) + "'></label>";
  page += "<label>Password<input name='pass' value='" + htmlEscape(cfg_pass) + "'></label>";
  page += "<label><input type='checkbox' name='useStatic' " + String(cfg_useStatic ? "checked":"") + "> Use Static IP</label>";
  page += "<label>Local IP<input name='local' value='" + cfg_localIP.toString() + "'></label>";
  page += "<label>Gateway<input name='gateway' value='" + cfg_gateway.toString() + "'></label>";
  page += "<label>Subnet<input name='subnet' value='" + cfg_subnet.toString() + "'></label>";
  page += "<label>mDNS name<input name='mdns' value='" + htmlEscape(cfg_mdns) + "'></label>";
  page += "<button class='btn' type='submit'>Save & Reboot</button>";
  page += "</form>";
  page += "<p style='opacity:.7;margin-top:12px'>After saving the device will reboot and apply the settings.</p>";
  page += "</body></html>";
  server.send(200, "text/html", page);
}

void handleSaveConfig(){
  if (server.method() != HTTP_POST) { server.send(405); return; }
  String ssid_v = server.arg("ssid");
  String pass_v = server.arg("pass");
  String useStatic_v = server.arg("useStatic"); // "on" if checked
  String local_v = server.arg("local");
  String gateway_v = server.arg("gateway");
  String subnet_v = server.arg("subnet");
  String mdns_v = server.arg("mdns");
  if (ssid_v.length() > 0) cfg_ssid = ssid_v;
  if (pass_v.length() >= 0) cfg_pass = pass_v;
  cfg_useStatic = (useStatic_v == "on");
  IPAddress tmp;
  if (tmp.fromString(local_v)) cfg_localIP = tmp;
  if (tmp.fromString(gateway_v)) cfg_gateway = tmp;
  if (tmp.fromString(subnet_v)) cfg_subnet = tmp;
  if (mdns_v.length() > 0) cfg_mdns = mdns_v;
  saveConfigToPrefs();
  String resp = "<!doctype html><html><body style='background:#0b1220;color:#e5e7eb;font-family:system-ui;padding:20px;'>";
  resp += "<h2>Saved — Rebooting</h2><p>Applying new settings... device will reboot now.</p>";
  resp += "</body></html>";
  server.send(200, "text/html", resp);

  delay(500);
  ESP.restart();
}

// main
unsigned long lastBroadcast = 0;
unsigned long lastAutoCheck = 0;

void setup(){
  Serial.begin(115200);
  pinMode(LIGHT_PIN, OUTPUT);
  pinMode(DIM_LIGHT_PIN, OUTPUT);
  pinMode(MOTOR_PIN, OUTPUT);
  pinMode(FAN_PIN, OUTPUT);
  writeRelay(LIGHT_PIN, false);
  writeRelay(DIM_LIGHT_PIN, false);
  writeRelay(MOTOR_PIN, false);
  writeRelay(FAN_PIN, false);
  pinMode(RAIN_PIN, INPUT);
  pinMode(US_TRIG_PIN, OUTPUT);
  pinMode(US_ECHO_PIN, INPUT);
  dht.begin();
  prefs.begin(PREF_NAMESPACE, true);
  loadConfigFromPrefs();
  prefs.end();
  Serial.println("Connecting WiFi...");
  WiFi.mode(WIFI_STA);
  if(cfg_useStatic){
    if (!WiFi.config(cfg_localIP, cfg_gateway, cfg_subnet)){
      Serial.println("WiFi.config failed");
    } else {
      Serial.print("Using static IP: "); Serial.println(cfg_localIP);
    }
  }

  WiFi.begin(cfg_ssid.c_str(), cfg_pass.c_str());
  Serial.print("Connecting to WiFi");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000){
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED){
    Serial.print("WiFi connected. IP: "); Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi connect failed. Starting anyway (you can configure via /config)");
  }
  // mDNS
  if (MDNS.begin(cfg_mdns.c_str())) {
    Serial.printf("mDNS started → http://%s.local\n", cfg_mdns.c_str());
  } else {
    Serial.println("mDNS failed");
  }
  // server
  server.on("/", [](){ server.send_P(200, "text/html", htmlPage); });
  server.on("/config", handleConfigPage);
  server.on("/saveConfig", handleSaveConfig);
  server.onNotFound([](){ server.send(404, "text/plain", "Not found"); });
  server.begin();
  Serial.println("HTTP server (80)");

  webSocket.begin();
  webSocket.onEvent(onWs);
  Serial.println("WebSocket server (81)");
}

void loop(){
  server.handleClient();
  webSocket.loop();
  unsigned long now = millis();
  if (now - lastBroadcast > 2000){
    lastBroadcast = now;
    broadcastState();
  }
  if (now - lastAutoCheck > 1000){
    lastAutoCheck = now;
    if (motorAutoMode){
      float d = measureDistanceCM();
      if (!isnan(d) && TANK_HEIGHT_CM > 1){
        float p = (TANK_HEIGHT_CM - d) * 100.0f / TANK_HEIGHT_CM;
        p = constrain(p, 0, 100);
        if (p < motorThresholdPct && !motorState){ motorState = true;  writeRelay(MOTOR_PIN, true);  }
        if (p > 90.0           &&  motorState){   motorState = false; writeRelay(MOTOR_PIN, false); }
      }
    }
    if (fanAutoMode){
      float t = dht.readTemperature();
      if (!isnan(t)){
        bool shouldOn = (t >= fanThresholdC);
        if (shouldOn != fanState){
          fanState = shouldOn;
          writeRelay(FAN_PIN, fanState);
        }
      }
    }
  }
}
