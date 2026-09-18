#include "MotorDriver.h"
MotorDriver::MotorDriver(byte en, byte in1, byte in2) {
  enPin = en;
  in1Pin = in1;
  in2Pin = in2;
}
void MotorDriver::init() {
  pinMode(enPin, OUTPUT);
  pinMode(in1Pin, OUTPUT);
  pinMode(in2Pin, OUTPUT);
  digitalWrite(in1Pin, HIGH); // Hardcoded forward
  digitalWrite(in2Pin, LOW);
  analogWrite(enPin, 0);
}
void MotorDriver::setSpeed(int speed) {
  analogWrite(enPin, constrain(speed, 0, 255));
}