#ifndef BUZZ_H
#define BUZZ_H
#include <Arduino.h>

class Buzzer {
private:
  byte pin;
public:
  Buzzer(byte pinNumber);
  void on(unsigned int frequency);
  void off();
};
#endif