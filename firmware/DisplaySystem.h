#ifndef DISPLAYSYSTEM_H
#define DISPLAYSYSTEM_H
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

class DisplaySystem {
private:
  Adafruit_SSD1306 display;
public:
  DisplaySystem();
  void init();
  void updateScreen(bool fire, float temp, int motorSpeed, bool motion, int ledBrightness);
};
#endif