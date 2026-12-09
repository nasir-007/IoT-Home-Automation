#include <WiFi.h>
#include <ESPmDNS.h>
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

IPAddress local_IP(192, 168, 1, 1);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);

const char* MDNS_NAME = "alpha";

void setup() {
  Serial.begin(115200);
  Serial.println("\nwifi test\n");
  
  // Configure static IP
  if (!WiFi.config(local_IP, gateway, subnet)) {
    Serial.println("Static IP configuration failed!");
  } else {
    Serial.println("Static IP configured");
  }
  
  // Connect to WiFi
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  Serial.println();
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi Connected Successfully!");
    Serial.println("\n--- Connection Details ---");
    Serial.print("📶 SSID: ");
    Serial.println(WiFi.SSID());
    Serial.print("🌐 IP Address: ");
    Serial.println(WiFi.localIP());
    Serial.print("📡 Gateway: ");
    Serial.println(WiFi.gatewayIP());
    Serial.print("🔒 Subnet Mask: ");
    Serial.println(WiFi.subnetMask());
    Serial.print("📊 Signal Strength (RSSI): ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
    Serial.print("📍 MAC Address: ");
    Serial.println(WiFi.macAddress());
    
    // Start mDNS
    if (MDNS.begin(MDNS_NAME)) {
      Serial.print("\n✅ mDNS started: http://");
      Serial.print(MDNS_NAME);
      Serial.println(".local");
    } else {
      Serial.println("\n❌ mDNS failed to start");
    }
  } else {
    Serial.println("\n❌ WiFi Connection Failed!");
    Serial.println("Please check:");
    Serial.println("  - WiFi credentials");
    Serial.println("  - Router is ON");
    Serial.println("  - Signal strength");
  }
}

void loop() {
  // Monitor WiFi status
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi: Connected | RSSI: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  } else {
    Serial.println("❌ WiFi: Disconnected");
  }
  
  delay(5000); // Check every 5 seconds
}