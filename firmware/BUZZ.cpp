#include "BUZZ.h"
Buzzer::Buzzer(byte pinNumber) {
  pin = pinNumber;
  pinMode(pin, OUTPUT);
}
void Buzzer::on(unsigned int frequency) {
  tone(pin, frequency); // ESP32 core >3.0 supports tone()
}
void Buzzer::off() {
  noTone(pin);
}