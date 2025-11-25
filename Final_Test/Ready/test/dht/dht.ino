#include "DHT.h"

#define DHTPIN 12
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  Serial.println("\ntest dht");
  
  dht.begin();
  Serial.println("dht suru");
  delay(2000);
}

void loop() {

  float temp = dht.readTemperature();
  float humidity = dht.readHumidity();
  
  // Check if reading failed
  if (isnan(temp) || isnan(humidity)) {
    Serial.println("sensor error");
  } else {
    Serial.println("\ndata read");
    Serial.print("temp ");
    Serial.print(temp);
    Serial.println("c");
    
    Serial.print("humidity ");
    Serial.print(humidity);
    Serial.println(" %");

//read 2 sec por por
  delay(2000);
}