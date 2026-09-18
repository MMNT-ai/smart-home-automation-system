#include "PIR.h"
PIR::PIR(byte pinNumber) {
  pin = pinNumber;
  state = false;
  pinMode(pin, INPUT);
}
bool PIR::isMotionDetected() {
  state = (digitalRead(pin) == HIGH);
  return state;
}