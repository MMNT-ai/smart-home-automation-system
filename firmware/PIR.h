#ifndef PIR_H
#define PIR_H
#include <Arduino.h>

class PIR {
private:
  byte pin;
  bool state;
public:
  PIR(byte pinNumber);
  bool isMotionDetected();
};
#endif