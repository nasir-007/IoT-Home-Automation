# IoT-Based Home Automation & Hybrid Control System  

**Team Name:** Team Alpha  
**Project Name:** Alpha Home Automation  
**Product Name:** Alpha House  
**Supervisor:** Md. Hasibur Rahman, Lecturer  
Department of Computer Science & Engineering  
Khwaja Yunus Ali University  

---

## 📖 Overview  
This project demonstrates a **smart IoT-based home automation system** using the **ESP32 NodeMCU** with **hybrid control**.  

The system enables both **manual** and **remote/web-based** operation of home appliances. It also provides **automatic functionalities** such as water pump control and rain protection.  

Key highlights:  
- Control **2 bulbs, 1 fan, 1 water pump** via physical switches or IoT dashboard (mobile/web).  
- **Automatic water pump control** using ultrasonic sensor (tank water level).  
- **Rain detection & auto rain cover** using servo motor.  
- **Temperature & humidity monitoring** with DHT11.  
- Real-time system updates and monitoring through ESP32 web server.  

The goal is to provide a **low-cost, reliable, and user-friendly smart home solution**.  

---

## ⚡ Features  
- ✅ Control 2 bulbs, 1 fan, and 1 water pump (manual + IoT/web)  
- ✅ Automatic water pump ON/OFF based on ultrasonic water level sensor  
- ✅ Rain detection + automatic servo-based rain cover system  
- ✅ Temperature & humidity monitoring with DHT11  
- ✅ Manual override using physical switches  
- ✅ Real-time IoT dashboard (mobile/web) via ESP32 Wi-Fi  
- ✅ Hybrid control → local + remote access  

---

## 🛠 Hardware Components  
- **ESP32 NodeMCU** (main controller)  
- **Ultrasonic Sensor (HC-SR04)** → water level measurement  
- **Rain Sensor Module** → rainfall detection  
- **Servo Motor (SG90/MG90)** → automatic rain cover  
- **DHT11 Sensor** → temperature & humidity monitoring  
- **4-Channel Relay Module** → control bulbs, fan, pump  
- **4 Manual Switches** → physical override  
- **Mobile/Web Dashboard** → remote control (IoT interface)  
- **Bulbs (x2), Fan (x1), Water Pump (x1)**  
- **Breadboard & Jumper Wires** → connections  
- **Resistors (330Ω)** → sensor/LED protection  
- **5V Regulated Power Supply**  
- **Cork Sheet** → prototype house  

---

## 💻 Software Requirements  
- Arduino IDE (with ESP32 board support)  
- Libraries:  
  - `WiFi.h`  
  - `AsyncTCP.h`  
  - `ESPAsyncWebServer.h`  
- GitHub for version control  
- Optional: Flutter/Android Studio (for mobile app), Web dashboard  

---

## ⚙️ System Workflow  
1. **Manual Mode** → Appliances controlled via physical switches.  
2. **IoT/Web Mode** → Control appliances and monitor status via ESP32 web server/mobile.  
3. **Automatic Pump** → Ultrasonic sensor monitors water level → relay activates pump.  
4. **Rain Cover System** → Rain sensor detects water → servo closes cover. When dry → servo reopens.  
5. **Environmental Monitoring** → DHT11 continuously updates temperature & humidity on dashboard.  

---

## 📂 Repository Structure  
/Alpha-Home-Automation
│── /code → Arduino/ESP32 source code
│── /mobile-app → Flutter/Android app 
│── /web-dashboard → Web interface
│── /docs → Project report, diagrams, references
│── README.md → Project description
