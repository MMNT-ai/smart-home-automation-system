#include "FlameSensor.h"
FlameSensor::FlameSensor(byte pinNumber) {
  pin = pinNumber;
  pinMode(pin, INPUT);
}
bool FlameSensor::isFireDetected() {
  return digitalRead(pin) == HIGH;
}