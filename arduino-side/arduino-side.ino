#include <Servo.h>

Servo myServo;
const int btnPin = 2;
const int servoPin = 9;

void setup() {
  pinMode(btnPin, INPUT_PULLUP);
  myServo.attach(servoPin);
  myServo.write(0); // starting position
}

void loop() {
  if (digitalRead(btnPin) == LOW) { // pressed
    myServo.write(90); // move to "open"
  } else {
    myServo.write(0); // back to "closed"
  }
}
