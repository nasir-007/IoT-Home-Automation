#define RAIN_PIN 13
bool lastRainState = false;
void setup() {
  Serial.begin(115200);
  Serial.println("\nrain sensor");
  pinMode(RAIN_PIN, INPUT);

  int rainRaw = digitalRead(RAIN_PIN);
  lastRainState = (rainRaw == LOW);
  
  Serial.print("Initial State: ");
  Serial.println(lastRainState ? "yes" : "no");
  Serial.println("\nmonitor\n");
}

void loop() {
  int rainRaw = digitalRead(RAIN_PIN);
  bool rainDetected = (rainRaw == LOW);

  Serial.print("sensor");
  Serial.print(rainDetected ? "bristy aice" : "bristy nai");
  Serial.print(" value"); 
  Serial.println(rainRaw);

  if (rainDetected != lastRainState) {
    Serial.println("\nstate change");
    Serial.print("age");
    Serial.println(lastRainState ? "bristy ase" : "bristy nai");
    Serial.print("akn");
    Serial.println(rainDetected ? "bristy ase" : "bristy nai");
    Serial.println();
    
    lastRainState = rainDetected;
  }
  
  delay(500);
}