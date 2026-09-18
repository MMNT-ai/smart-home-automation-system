#include "LDR.h"
LDR::LDR(byte pinNumber) {
  pin = pinNumber;
}
int LDR::readRaw() {
  return analogRead(pin);
}
int LDR::getPWM() {
  int rawValue = analogRead(pin);
  // ESP32 ADC is 0-4095. Mapped to 0-255 for LED brightness.
  int pwm = map(rawValue, 0, 4095, 0, 255);
  return constrain(pwm, 0, 255);
}