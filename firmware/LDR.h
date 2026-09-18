#ifndef LDR_H
#define LDR_H
#include <Arduino.h>

class LDR {
private:
  byte pin;
public:
  LDR(byte pinNumber);
  int readRaw();
  int getPWM(); // Replaces getPercentage for direct LED control
};
#endif