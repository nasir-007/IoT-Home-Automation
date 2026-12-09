#define RAIN_PIN 13
bool lastRainState = false;
void setup() {
  Serial.begin(115200);
  Serial.println("\nRain sensor test");
  pinMode(RAIN_PIN, INPUT);

  int rainRaw = digitalRead(RAIN_PIN);
  lastRainState = (rainRaw == LOW);
  
  Serial.print("Initial State: ");
  Serial.println(lastRainState ? "RAIN" : "NO RAIN");
  Serial.println("\nMonitoring...\n");
}

void loop() {
  int rainRaw = digitalRead(RAIN_PIN);
  bool rainDetected = (rainRaw == LOW);

  Serial.print("Sensor: ");
  Serial.print(rainDetected ? "RAIN" : "NO RAIN");
  Serial.print(" | raw value: "); 
  Serial.println(rainRaw);

  if (rainDetected != lastRainState) {
    Serial.println("\nState changed");
    Serial.print("Previous: ");
    Serial.println(lastRainState ? "RAIN" : "NO RAIN");
    Serial.print("Current:  ");
    Serial.println(rainDetected ? "RAIN" : "NO RAIN");
    Serial.println();
    
    lastRainState = rainDetected;
  }
  
  delay(500);
}
