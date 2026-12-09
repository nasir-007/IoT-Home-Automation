#include <ESP32Servo.h>
#define SERVO_PIN 18
Servo rainServo;

void setup() {
  Serial.begin(115200);
  Serial.println("\nServo test");
  
  // Attach servo
  rainServo.attach(SERVO_PIN);
  delay(500);

  rainServo.write(0);
  Serial.println("Servo at 0°");
  delay(1500);
}
void loop() {
  Serial.println("\nClosing");
  Serial.println("Moving to 90°");
  rainServo.write(90);
  delay(800);
  
  int pos = rainServo.read();
  Serial.print("Position: ");
  Serial.print(pos);
  Serial.println("°");
  
  delay(3000);
  
  Serial.println("\nOpening");
  Serial.println("Moving to 0°");
  rainServo.write(0);
  delay(800);
  
  pos = rainServo.read();
  Serial.print("Position: ");
  Serial.print(pos);
  Serial.println("°");
  
  delay(3000);
}
