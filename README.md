# 🏡 ESP32 Smart Home Automation System
### *Modular Embedded Architecture with FreeRTOS, Object-Oriented C++, and Blynk IoT*

![Platform](https://img.shields.io/badge/Platform-ESP32-blue?style=for-the-badge&logo=espressif)
![RTOS](https://img.shields.io/badge/RTOS-FreeRTOS-orange?style=for-the-badge)
![Language](https://img.shields.io/badge/Language-C%2B%2B_(OOP)-00599C?style=for-the-badge&logo=c%2B%2B)
![Connectivity](https://img.shields.io/badge/IoT-Blynk_IoT_Cloud-24C586?style=for-the-badge)
![EDA](https://img.shields.io/badge/EDA-EasyEDA_|_Fritzing-critical?style=for-the-badge)
![License](https://img.shields.io/badge/License-MIT-green?style=for-the-badge)

---

<div align="center">
  <img src="assets/prototype-model.jpg" alt="Final Smart Home Prototype" width="650"/>
  <p><em>Figure 1: Fully assembled scale smart-home architectural prototype with embedded sub-systems.</em></p>
</div>

---

## 📌 Executive Summary

The **ESP32 Smart Home Automation System** is an integrated IoT-enabled smart environment prototype designed to monitor room occupancy, ambient light, temperature, and fire hazards[cite: 14]. 

The firmware deviates from traditional single-loop architectures by executing an **Object-Oriented Hardware Abstraction Layer (HAL)** scheduled over preemptive **FreeRTOS** tasks[cite: 9, 14]. The system features autonomous environmental regulation alongside manual override capabilities handled through a cloud-linked **Blynk IoT** dashboard[cite: 9, 14].

---

## ⚙️ Software Architecture

```
                                  +-------------------+
                                  |  ESP32 Controller |
                                  +---------+---------+
                                            |
         +-----------------+----------------+----------------+-----------------+
         |                 |                |                |                 |
         v                 v                v                v                 v
   [Priority 5]      [Priority 4]     [Priority 3]     [Priority 2]      [Priority 1]
    Fire Alarm         Lighting           Standby          Blynk           Temp & OLED
     (50 ms)           (50 ms)           (500 ms)         (15 ms)           (2s / 500ms)
```

### 1. FreeRTOS Task Scheduling & Prioritization
Tasks are organized deterministically according to safety criticality and response deadlines[cite: 14]:

| Task Name | Priority | Period | Function & Operational Scope |
| :--- | :---: | :---: | :--- |
| **`TaskFireAlarm`** | **5 (Max)** | 50 ms | Polls the flame sensor; instantly triggers the 2 kHz buzzer alarm on safety events[cite: 9, 14]. |
| **`TaskLighting`** | **4** | 50 ms | Reads PIR motion state and modulates LED PWM intensity via ambient LDR feedback[cite: 9, 14]. |
| **`TaskStandby`** | **3** | 500 ms | Software power-saving watchdog; initiates sleep state if room is inactive for 10 seconds[cite: 9, 14]. |
| **`TaskBlynk`** | **2** | 15 ms | Services network packets, updates telemetry at 2s intervals, and handles remote overrides[cite: 9, 14]. |
| **`TaskTemperature`** | **1** | 2000 ms | Reads DHT sensor and calculates piecewise fan-speed PWM curve[cite: 9, 14]. |
| **`TaskDisplay`** | **1** | 500 ms | Refreshes local operational metrics across the 0.96-inch I2C OLED screen[cite: 9, 14]. |

### 2. Object-Oriented Hardware Abstraction Layer (HAL)
Low-level pin operations and timing registers are strictly modularized inside discrete C++ classes[cite: 9, 14]:
* **`PIR`**: Debounces and returns physical occupancy states (`isMotionDetected()`)[cite: 9, 14].
* **`LDR`**: Samples the 12-bit ADC range ($0-4095$) and maps it dynamically to 8-bit LED PWM ($0-255$)[cite: 9, 14].
* **`FlameSensor`**: Evaluates digital logic signals from the optical flame detector (`isFireDetected()`)[cite: 9, 14].
* **`Buzzer`**: Encapsulates audio alerts and frequency modulation[cite: 9, 14].
* **`MotorDriver`**: Manages direction pins (`IN1`, `IN2`) and outputs 8-bit PWM to the L298N `ENA` pin[cite: 9, 14].
* **`DisplaySystem`**: Drives the SSD1306 OLED, parsing metrics into an intuitive GUI ("ALL CLEAR" vs "FIRE ALARM")[cite: 9, 14].

---

## 🎛️ Control Systems & Dynamic Logic

### 1. Automated Ambient Lighting
In **Auto Mode**, lighting strictly triggers upon detected motion[cite: 9, 14]. If occupancy is validated, LED brightness dynamically responds in inverse proportion to room luminescence[cite: 9, 14]:
$$\text{ADC Range: } 0 \to 4095 \implies \text{PWM Output: } 0 \to 255$$[cite: 14]

### 2. Piecewise Temperature-to-Fan Speed Mapping
The DC ventilation fan is driven by an L298N driver using three distinct thermal zones[cite: 9, 14]:

$$\text{Motor PWM} = 
\begin{cases} 
0 & T < 15^\circ\text{C} \quad (\text{Fan Off}) \\
\left(\frac{T - 15}{20}\right) \times 255 & 15^\circ\text{C} \le T \le 35^\circ\text{C} \quad (\text{Proportional Speed}) \\
255 & T > 35^\circ\text{C} \quad (\text{Max Boost})
\end{cases}$$[cite: 9, 14]

### 3. Software Standby Watchdog
To avoid wasteful actuator runtimes, the system monitors a 10-second inactivity window (`ROOM_TIMEOUT = 10000ms`)[cite: 9, 14]. If no motion or fire conditions occur, the firmware shuts down the LED, halts the motor, and places the OLED in a standby frame[cite: 9, 14]. Normal execution resumes instantly upon motion detection[cite: 9, 14].

---

## 📱 IoT Telemetry & Blynk Cloud Interface

<div align="center">
  <img src="assets/blynk-dashboard.jpg" alt="Blynk Dashboard Interface" width="300"/>
  <p><em>Figure 2: Mobile IoT interface providing real-time telemetry and dual-mode manual control.</em></p>
</div>

| Virtual Pin | Parameter / Widget | Direction | Range / Values | Function |
| :---: | :--- | :---: | :---: | :--- |
| **`V0`** | Temperature | Outgoing | $-40^\circ\text{C} \dots 80^\circ\text{C}$ | Ambient temperature telemetry[cite: 9, 14] |
| **`V1`** | Fan Speed | In / Out | $0 \dots 255$ | Manual fan slider (Manual Mode only)[cite: 9, 14] |
| **`V2`** | LED Brightness | In / Out | $0 \dots 255$ | Manual lighting slider (Manual Mode only)[cite: 9, 14] |
| **`V3`** | Motion Presence | Outgoing | $0 / 1$ | Occupancy status display[cite: 9, 14] |
| **`V4`** | Fire State | Outgoing | $0 / 1$ | Critical safety indicator[cite: 9, 14] |
| **`V5`** | System Power State | Outgoing | String | Telemetry state: `Awake` vs `Sleeping`[cite: 9, 14] |
| **`V6`** | Control Mode Switch | In / Out | $0 / 1$ | **`1 = Auto (Sensors)`**, **`0 = Manual (App)`**[cite: 9, 14] |

---

## 🔌 Hardware Architecture & Pin Configuration

| Subsystem Device | Module / Chip | ESP32 GPIO | Interface Type | Hardware Function |
| :--- | :--- | :---: | :---: | :--- |
| **Ambient LED** | High-Intensity 5mm LED | **GPIO 32** | PWM Output | Automated room illumination[cite: 9, 14] |
| **Light Sensor** | LDR Sensor Module | **GPIO 34** | Analog Input (ADC1) | Ambient light level acquisition[cite: 9, 14] |
| **Motion Sensor** | PIR (HC-SR501) | **GPIO 26** | Digital Input | Human occupancy detection[cite: 9, 14] |
| **Flame Sensor** | Optical IR Flame Sensor | **GPIO 27** | Digital Input | Real-time fire hazard detection[cite: 9, 14] |
| **Audible Alarm** | Passive Buzzer | **GPIO 25** | Digital / Tone Output | 2 kHz safety alarm emission[cite: 9, 14] |
| **Thermal Sensor** | DHT11 Module | **GPIO 4** | 1-Wire Digital | Temperature tracking[cite: 9, 14] |
| **Motor Enable** | L298N H-Bridge Driver | **GPIO 5** | PWM Output | Fan speed modulation (`ENA`)[cite: 9, 14] |
| **Motor Dir 1** | L298N H-Bridge Driver | **GPIO 19** | Digital Output | Direction control (`IN1`)[cite: 9, 14] |
| **Motor Dir 2** | L298N H-Bridge Driver | **GPIO 18** | Digital Output | Direction control (`IN2`)[cite: 9, 14] |
| **OLED Display** | 0.96" SSD1306 Screen | **I2C Bus** | I2C (SDA / SCL) | Local status & diagnostics HUD[cite: 14] |

---

## 🛠️ PCB Design & Simulation

The custom PCB was designed and routed to house the ESP32 breakout, sensor headers, display bus, and power terminals[cite: 14]:

<div align="center">
  <img src="assets/pcb-3d-view.png" width="48%" alt="3D PCB Model"/>
  <img src="assets/pcb-layout.png" width="48%" alt="2D PCB Routing"/>
  <p><em>Figure 3: Custom PCB 3D rendering and 2-layer routing layout designed in EasyEDA.</em></p>
</div>

* **Fritzing Circuit Model:** Hardware breadboard routing is documented in [`hardware/fritzing/Smart Home Automation.fzz`](hardware/fritzing/).
* **CAD Design Files:** Source schematics and routing archives are stored in [`hardware/pcb/Smart_Home_Automation.json`](hardware/pcb/) and [`hardware/pcb/PCB_Smart_Home_Automation.json`](hardware/pcb/)[cite: 15].
* **Interactive Online Simulation:** Validated via Wokwi ESP32 simulation environment. Access details are located in [`simulation/Wokwi Simulation Link.docx`](simulation/) and visual snapshot in [`simulation/simulation.jpg`](simulation/)[cite: 16].

---

## 👥 Project Contributors & Mentorship

* **Development Team:**[cite: 14]
  * **Mohamed Mostafa**[cite: 14]
  * **Ali Tamer**[cite: 14]
  * **Abdulrahman Muhammad**[cite: 14]
  * **Malak Salah**[cite: 14]
* **Program:** Maker Internship Program 2026 — *Egypt Makes Electronics (EME)*[cite: 14]
