#include "DisplaySystem.h"

DisplaySystem::DisplaySystem() : display(128, 64, &Wire, -1) {}

void DisplaySystem::init() {
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 20);
  display.println("System Booting...");
  display.display();
}

void DisplaySystem::updateScreen(bool fire, float temp, int motorSpeed, bool motion, int ledBrightness) {
  display.clearDisplay();
  
  // Row 1: Fire Status
  display.setCursor(0, 0);
  display.setTextSize(2);
  if (fire) {
    display.println("FIRE ALARM");
  } else {
    display.println("ALL CLEAR");
  }

  // Row 2 & 3: Variables
  display.setTextSize(1);
  display.setCursor(0, 24);
  display.print("Temp: ");
  display.print(temp, 1); // The '1' restricts it to 1 decimal place
  display.println(" C");
  
  display.setCursor(0, 36);
  display.print("Fan PWM: ");
  display.println(motorSpeed);
  
  display.setCursor(0, 48);
  if (motion) {
    display.print("Motion: YES | LED: ");
    display.println(ledBrightness);
  } else {
    display.println("Motion: NO  | LED: 0");
  }

  display.display();
}