// =====================================================================
// BLYNK CREDENTIALS — Must be defined before any Blynk includes
// =====================================================================
#define BLYNK_TEMPLATE_ID   "Put_Your_ID"
#define BLYNK_TEMPLATE_NAME "Put_TEMPLATE_NAME"
#define BLYNK_AUTH_TOKEN    "PUT_Your_Token"

#define BLYNK_PRINT Serial

#include <Arduino.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>

#include "LDR.h"
#include "PIR.h"
#include "BUZZ.h"
#include "FlameSensor.h"
#include "MotorDriver.h"
#include "DisplaySystem.h"

// --- Wi-Fi Credentials ---
char wifiSsid[] = "Your_SSID";
char wifiPass[] = "WIFIPASS";

// --- Pin Definitions ---
const int ledPin    = 32;
const int ldrPin    = 34;
const int pirPin    = 26;
const int flamePin  = 27;
const int buzzerPin = 25;
const int dhtPin    = 4;
const int motorIn1  = 19;
const int motorIn2  = 18;
const int motorEna  = 5;

// --- Software Standby Configuration ---
const unsigned long ROOM_TIMEOUT = 10000; 
const unsigned long BLYNK_PUSH_INTERVAL = 2000; 

// --- Blynk Virtual Pins ---
#define VPIN_TEMP        V0
#define VPIN_MOTOR_SPEED V1
#define VPIN_LED_BRIGHT  V2
#define VPIN_MOTION      V3
#define VPIN_FIRE        V4
#define VPIN_STATE       V5
#define VPIN_MODE        V6  // NEW: Auto/Manual Switch

// --- Sensor & Peripherals Object Instantiation ---
LDR myLDR(ldrPin);
PIR myPIR(pirPin);
Buzzer myBuzzer(buzzerPin);
FlameSensor myFlame(flamePin);
MotorDriver fanMotor(motorEna, motorIn1, motorIn2);
DisplaySystem oled;
DHT dht(dhtPin, DHT11);

// --- Shared Global State Variables ---
volatile bool isMotion = false;
volatile int ledBrightness = 0;
volatile bool isFire = false;
volatile float currentTemp = 0.0;
volatile int currentMotorSpeed = 0;

volatile bool isSleeping = false;
volatile bool fireEventLogged = false;

// NEW: Auto/Manual Mode Flag (True = Sensors control, False = App controls)
volatile bool autoMode = true; 

// --- Task Prototypes ---
void TaskFireAlarm(void *pvParameters);
void TaskLighting(void *pvParameters);
void TaskTemperature(void *pvParameters);
void TaskDisplay(void *pvParameters);
void TaskStandby(void *pvParameters);
void TaskBlynk(void *pvParameters);

// =========================================================
// BLYNK APP INPUT HANDLERS (Execute instantly on slider drag)
// =========================================================

// V6: Auto / Manual Switch
BLYNK_WRITE(VPIN_MODE) {
  autoMode = (param.asInt() == 1);
  Serial.println(autoMode ? "Mode: AUTO (Sensors)" : "Mode: MANUAL (App)");
}

// V1: Fan Speed Slider
BLYNK_WRITE(VPIN_MOTOR_SPEED) {
  if (!autoMode && !isSleeping) {
    currentMotorSpeed = param.asInt();
    fanMotor.setSpeed(currentMotorSpeed);
  }
}

// V2: LED Brightness Slider
BLYNK_WRITE(VPIN_LED_BRIGHT) {
  if (!autoMode && !isSleeping) {
    ledBrightness = param.asInt();
    analogWrite(ledPin, ledBrightness);
  }
}
// =========================================================

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(ledPin, OUTPUT);
  analogWrite(ledPin, 0);

  fanMotor.init();
  dht.begin();
  oled.init();

  Serial.println("Connecting to Wi-Fi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(wifiSsid, wifiPass);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi Connected! Connecting to Blynk...");

  Blynk.config(BLYNK_AUTH_TOKEN);
  Blynk.connect();

  // Sync the app switch to match the ESP32's starting state
  Blynk.virtualWrite(VPIN_MODE, 1);

  xTaskCreate(TaskFireAlarm, "FireTask", 2048, NULL, 5, NULL);   
  xTaskCreate(TaskLighting,  "LightTask", 2048, NULL, 4, NULL);   
  xTaskCreate(TaskStandby,   "StandbyTask", 2048, NULL, 3, NULL); 
  xTaskCreate(TaskBlynk,     "BlynkTask", 4096, NULL, 2, NULL);   
  xTaskCreate(TaskTemperature,"TempTask", 4096, NULL, 1, NULL);  
  xTaskCreate(TaskDisplay,   "DisplayTask", 4096, NULL, 1, NULL); 

  vTaskDelete(NULL); 
}

void loop() {}

// ---------------------------------------------------------
// TASK 1: Fire Alarm 
// ---------------------------------------------------------
void TaskFireAlarm(void *pvParameters) {
  for (;;) { 
    isFire = myFlame.isFireDetected();

    if (isFire) {
      myBuzzer.on(2000);
    } else {
      myBuzzer.off();
      fireEventLogged = false; 
    }
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

// ---------------------------------------------------------
// TASK 2: Lighting Control 
// ---------------------------------------------------------
void TaskLighting(void *pvParameters) {
  for (;;) {
    isMotion = myPIR.isMotionDetected();

    // ONLY overwrite the LED if we are in Auto Mode
    if (autoMode) {
      if (isMotion && !isSleeping) {
        ledBrightness = myLDR.getPWM();
        analogWrite(ledPin, ledBrightness);
      } else {
        ledBrightness = 0;
        analogWrite(ledPin, 0);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

// ---------------------------------------------------------
// TASK 3: Software Standby Handler 
// ---------------------------------------------------------
void TaskStandby(void *pvParameters) {
  unsigned long lastActivityTime = millis();

  for (;;) {
    if (isMotion || isFire) {
      lastActivityTime = millis();
    }

    bool roomEmpty = !isMotion && !isFire && (millis() - lastActivityTime >= ROOM_TIMEOUT);

    if (roomEmpty && !isSleeping) {
      isSleeping = true;
      analogWrite(ledPin, 0);
      fanMotor.setSpeed(0);
      oled.updateScreen(false, currentTemp, 0, false, 0);
    } else if (!roomEmpty && isSleeping) {
      isSleeping = false;
    }
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

// ---------------------------------------------------------
// TASK 4: Blynk Telemetry 
// ---------------------------------------------------------
void TaskBlynk(void *pvParameters) {
  unsigned long lastPush = 0;

  for (;;) {
    Blynk.run();

    if (Blynk.connected() && (millis() - lastPush >= BLYNK_PUSH_INTERVAL)) {
      lastPush = millis();

      Blynk.virtualWrite(VPIN_TEMP, currentTemp);
      Blynk.virtualWrite(VPIN_MOTION, isMotion ? 1 : 0);
      Blynk.virtualWrite(VPIN_FIRE, isFire ? 1 : 0);
      Blynk.virtualWrite(VPIN_STATE, isSleeping ? "Sleeping" : "Awake");

      // Only push sensor values to the dashboard if we are in Auto mode.
      // If in Manual mode, we stop pushing so the user's slider isn't interrupted.
      if (autoMode) {
        Blynk.virtualWrite(VPIN_MOTOR_SPEED, isSleeping ? 0 : currentMotorSpeed);
        Blynk.virtualWrite(VPIN_LED_BRIGHT, isSleeping ? 0 : ledBrightness);
      }

      if (isFire && !fireEventLogged) {
        Blynk.logEvent("fire_alarm", "CRITICAL ALERT: Fire detected!");
        fireEventLogged = true;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(15));
  }
}

// ---------------------------------------------------------
// TASK 5: Temperature & Motor Control 
// ---------------------------------------------------------
void TaskTemperature(void *pvParameters) {
  for (;;) {
    float temp = dht.readTemperature();

    if (!isnan(temp)) {
      currentTemp = temp;

      // ONLY overwrite the Fan speed if we are in Auto Mode
      if (autoMode) {
        if (currentTemp < 15.0) {
          currentMotorSpeed = 0;
        } else if (currentTemp >= 15.0 && currentTemp <= 35.0) {
          currentMotorSpeed = map(currentTemp, 15, 35, 0, 255);
        } else {
          currentMotorSpeed = 255;
        }

        if (!isSleeping) {
          fanMotor.setSpeed(currentMotorSpeed);
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}

// ---------------------------------------------------------
// TASK 6: OLED Display 
// ---------------------------------------------------------
void TaskDisplay(void *pvParameters) {
  for (;;) {
    if (!isSleeping) {
      oled.updateScreen(isFire, currentTemp, currentMotorSpeed, isMotion, ledBrightness);
    }
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}