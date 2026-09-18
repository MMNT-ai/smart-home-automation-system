#ifndef MOTORDRIVER_H
#define MOTORDRIVER_H
#include <Arduino.h>

class MotorDriver {
private:
  byte enPin;
  byte in1Pin;
  byte in2Pin;
public:
  MotorDriver(byte en, byte in1, byte in2);
  void init();
  void setSpeed(int speed); // Speed from 0 to 255
};
#endif