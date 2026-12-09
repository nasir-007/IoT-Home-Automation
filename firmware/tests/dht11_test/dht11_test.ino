#include "DHT.h"

#define DHTPIN 12
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  Serial.println("\nDHT11 test");
  
  dht.begin();
  Serial.println("DHT11 started");
  delay(2000);
}

void loop() {

  float temp = dht.readTemperature();
  float humidity = dht.readHumidity();
  
  // Check if reading failed
  if (isnan(temp) || isnan(humidity)) {
    Serial.println("Sensor read error");
  } else {
    Serial.println("\nReading");
    Serial.print("Temperature: ");
    Serial.print(temp);
    Serial.println(" C");
    
    Serial.print("Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");
  }

  // read every 2 s
  delay(2000);
}
