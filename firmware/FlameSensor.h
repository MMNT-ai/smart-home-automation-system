#ifndef FLAMESENSOR_H
#define FLAMESENSOR_H
#include <Arduino.h>

class FlameSensor {
private:
  byte pin;
public:
  FlameSensor(byte pinNumber);
  bool isFireDetected();
};
#endif