#pragma once
// Web dashboard served at "/" (HTML + CSS + JS).
// Live data and commands are exchanged over the WebSocket on port 81.

const char htmlPage[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Alpha Home Automation</title>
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
