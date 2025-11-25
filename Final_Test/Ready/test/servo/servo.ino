#include <ESP32Servo.h>
#define SERVO_PIN 18
Servo rainServo;

void setup() {
  Serial.begin(115200);
  Serial.println("\nservo test");
  
  // Attach servo
  rainServo.attach(SERVO_PIN);
  delay(500);

  rainServo.write(0);
  Serial.println("servo 0 te");
  delay(1500);
}
void loop() {
  Serial.println("\nbondho");
  Serial.println("90 a");
  rainServo.write(90);
  delay(800);
  
  int pos = rainServo.read();
  Serial.print("akn ");
  Serial.print(pos);
  Serial.println(" te");
  
  delay(3000);
  
  Serial.println("\nopen holio");
  Serial.println("move 0 ");
  rainServo.write(0);
  delay(800);
  
  pos = rainServo.read();
  Serial.print("akn ");
  Serial.print(pos);
  Serial.println(" te");
  
  delay(3000);
}