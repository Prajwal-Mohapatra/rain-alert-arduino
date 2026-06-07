# Rain-Triggered Automated Smart Home Alert System Using Arduino

> A BTech Microprocessor & Microcontroller Lab Mini Project

---

## Project Overview

The **Rain-Triggered Smart Alert System** is a simple and budget-friendly Arduino-based IoT project that detects rainfall and rising humidity using two sensors — an MH-RD rain sensor module and a DHT11 temperature & humidity sensor. Together they provide both early warning (rising humidity before rain begins) and real-time detection (actual raindrops on the sensing pad), alerting the user via an LED and buzzer to bring in dried clothes or close windows in time.

The project demonstrates core concepts of microcontroller interfacing including analog and digital sensor reading, I2C-less multi-sensor fusion, threshold-based decision logic, and actuator control — all implemented on an Arduino UNO.

---

## Objectives

- Detect rainfall in real time using the MH-RD rain sensor module
- Monitor ambient humidity using the DHT11 sensor as a pre-rain early warning indicator
- Classify system state into three alert levels: Clear, Humidity Warning, Rain Detected
- Alert the user through visual (LED) and audio (buzzer) indicators with distinct blink/beep patterns
- Demonstrate dual-sensor interfacing, threshold comparison, and multi-state decision logic on Arduino UNO

---

## Components Required

| Component           | Quantity | Specification                       |
|---------------------|----------|-------------------------------------|
| Arduino UNO         | 1        | ATmega328P, 5V, 14 digital I/O pins |
| Rain Sensor (MH-RD) | 1        | 3.3–5V, analog + digital output     |
| DHT11 Sensor        | 1        | 20–90% RH ±5%, 0–50°C ±2°C         |
| Red LED             | 1        | 5mm, 2V forward voltage, 20mA       |
| Active Buzzer       | 1        | 5V, 2.3kHz, ~85dB                   |
| Resistor 220Ω       | 1        | ¼W, for LED current limiting        |
| Resistor 10kΩ       | 1        | ¼W, DHT11 DATA pin pull-up          |
| Breadboard (half)   | 1        | 400 tie points                      |
| Jumper wires (M-M)  | 20       | Male-to-male                        |
| USB cable (Type-B)  | 1        | Power and programming               |

**Estimated Total Cost: ₹800 – ₹1100**

---

## Pin Connections

| From                    | To             | Note                              |
|-------------------------|----------------|-----------------------------------|
| Rain Sensor VCC         | Arduino 5V     | Power                             |
| Rain Sensor GND         | Arduino GND    | Ground                            |
| Rain Sensor A0 (analog) | Arduino A0     | Analog rain intensity value       |
| DHT11 Pin 1 (VCC)       | Arduino 5V     | Shared with rain sensor 5V        |
| DHT11 Pin 2 (DATA)      | Arduino A1     | With 10kΩ pull-up resistor to 5V  |
| DHT11 Pin 4 (GND)       | Arduino GND    | Shared GND rail                   |
| LED anode (+) → 220Ω    | Arduino D8     | Long leg of LED                   |
| LED cathode (−)         | Arduino GND    | Short leg                         |
| Buzzer (+)              | Arduino D9     | Marked + on buzzer top            |
| Buzzer (−)              | Arduino GND    | Ground                            |

> The 10kΩ pull-up resistor on DHT11 DATA pin is mandatory. Without it the sensor will return NaN readings.

---

## Working Principle

The system uses two sensors working together to provide layered detection:

**Rain Sensor (MH-RD)** — The sensing pad's copper traces change resistance when wet, which lowers the analog voltage read at A0. Lower raw values mean more water on the pad.

**DHT11** — Reads ambient relative humidity (%). As a rain event approaches, atmospheric humidity typically rises above 75%. This acts as an early warning before any actual drops hit the sensor.

### Decision Logic (Priority Order)

| Condition                        | State              | LED              | Buzzer               |
|----------------------------------|--------------------|------------------|----------------------|
| Rain sensor detects rain         | RAIN NOW           | Solid ON         | Rapid beeps (300ms)  |
| Humidity ≥ 85% (no rain yet)     | ALERT: Rain Soon   | Fast blink (200ms)| Double beep          |
| Humidity ≥ 75% (no rain yet)     | WARN: High Humidity| Fast blink (200ms)| Single beep every 5s |
| Humidity < 75% and no rain       | CLEAR              | Slow blink (1s)  | Silent               |

Rain detection always takes top priority regardless of humidity reading.

---

## Source Code

```cpp
#include <DHT.h>

#define RAIN_ANALOG_PIN  A0
#define DHT_PIN          A1   // using A1 as digital GPIO
#define RAIN_DIGITAL_PIN 2
#define LED_PIN          8
#define BUZZER_PIN       9    // shared with yellow LED via 100Ω in series

// Sensor objects
#define DHT_TYPE DHT11
DHT dht(DHT_PIN, DHT_TYPE);

// Thresholds (tune these to your environment)
const int   RAIN_THRESHOLD    = 500;  // A0 < 500 means rain detected (lower = wetter)
const float HUMIDITY_WARN     = 75.0; // % RH: pre-rain warning level
const float HUMIDITY_CRITICAL = 85.0; // % RH: near-certain rain

// State tracking
unsigned long lastRead     = 0;
unsigned long lastBuzz     = 0;
const int     READ_INTERVAL = 2000; // ms between sensor reads

void setup() {
  Serial.begin(9600);
  dht.begin();

  pinMode(LED_PIN,          OUTPUT);
  pinMode(BUZZER_PIN,       OUTPUT);
  pinMode(RAIN_DIGITAL_PIN, INPUT);

  // Startup blink — 3 flashes to confirm circuit is live
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_PIN, HIGH); tone(BUZZER_PIN, 2300, 100);
    delay(150);
    digitalWrite(LED_PIN, LOW);  noTone(BUZZER_PIN);
    delay(150);
  }
}

void loop() {
  unsigned long now = millis();
  if (now - lastRead < READ_INTERVAL) return;
  lastRead = now;

  // Read sensors
  float humidity    = dht.readHumidity();
  float temperature = dht.readTemperature();
  int   rainRaw     = analogRead(RAIN_ANALOG_PIN);
  bool  rainDigital = (digitalRead(RAIN_DIGITAL_PIN) == LOW); // LOW = rain detected

  // Validate DHT11 reading
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("DHT11 read failed");
    return;
  }

  // Debug output
  Serial.print("Rain raw: "); Serial.print(rainRaw);
  Serial.print(" | Humidity: "); Serial.print(humidity);
  Serial.print("% | Temp: "); Serial.print(temperature);
  Serial.print("C | Rain: "); Serial.println(rainDigital ? "YES" : "NO");

  // Decision logic — priority: RAIN > CRITICAL HUMIDITY > WARNING HUMIDITY > CLEAR
  if (rainDigital || rainRaw < RAIN_THRESHOLD) {
    setAlert(3);
  } else if (humidity >= HUMIDITY_CRITICAL) {
    setAlert(2);
  } else if (humidity >= HUMIDITY_WARN) {
    setAlert(1);
  } else {
    setAlert(0);
  }
}

void setAlert(int level) {
  noTone(BUZZER_PIN);
  switch (level) {

    case 0: // Clear
      digitalWrite(LED_PIN, LOW);
      Serial.println("STATUS: CLEAR");
      break;

    case 1: // Humidity warning
      digitalWrite(LED_PIN, HIGH);
      delay(200);
      digitalWrite(LED_PIN, LOW);
      Serial.println("STATUS: HUMIDITY WARNING");
      buzzPattern(1, 200, 1000);
      break;

    case 2: // Critical humidity
      digitalWrite(LED_PIN, HIGH);
      delay(100);
      digitalWrite(LED_PIN, LOW);
      Serial.println("STATUS: RAIN LIKELY SOON");
      buzzPattern(2, 150, 400);
      break;

    case 3: // Rain detected
      digitalWrite(LED_PIN, HIGH);
      Serial.println("STATUS: RAIN NOW — TAKE ACTION!");
      buzzPattern(3, 100, 200);
      break;
  }
}

void buzzPattern(int beeps, int onMs, int offMs) {
  for (int i = 0; i < beeps; i++) {
    tone(BUZZER_PIN, 2300, onMs);
    delay(onMs + offMs);
  }
}
```

---

## Setup & Installation

### Prerequisites
- Arduino IDE (v1.8 or later) — [Download here](https://www.arduino.cc/en/software)
- USB Type-B cable
- Required libraries (install via Sketch → Include Library → Manage Libraries):
  - `DHT sensor library` by Adafruit
  - `Adafruit Unified Sensor` by Adafruit

### Steps
1. Assemble the circuit on the breadboard as per the pin connection table above
2. Place the 10kΩ resistor between DHT11 DATA pin and the 5V rail before powering on
3. Connect the Arduino to your PC via USB
4. Open Arduino IDE → Select **Board: Arduino UNO**
5. Select the correct **COM port** under Tools → Port
6. Install required libraries via Library Manager
7. Paste the source code and click **Upload**
8. Open **Serial Monitor** at **9600 baud** to observe live sensor readings

---

## Calibration

### Rain Sensor
Open Serial Monitor at 9600 baud and observe `Rain raw:` values:
1. **Dry sensor** — note the value (usually 800–1023)
2. **Lightly wet** — drizzle water on sensing pad, note value (usually 400–600)
3. **Heavily wet** — more water, note value (usually 100–300)

Adjust `RAIN_THRESHOLD` in the code to just above your observed dry-air value.

### Humidity Thresholds
If you are in a high-humidity region (e.g. coastal or eastern India), consider raising `HUMIDITY_WARN` to 80% and `HUMIDITY_CRITICAL` to 88% to reduce false alerts during naturally humid days.

---

## Important Precautions

- **Keep the rain sensing pad away from all electronics** — it is meant to get wet; water on the Arduino or breadboard causes a short circuit. Keep them at least 15–20 cm apart
- **DHT11 pull-up resistor is not optional** — without the 10kΩ resistor between DATA and 5V, readings will constantly return NaN
- **Do not reverse LED polarity** — long leg (anode) connects to D8 via 220Ω, short leg (cathode) to GND
- **3-blink startup test** — on power-up the LED and buzzer blink 3 times; if this does not happen, recheck all connections before troubleshooting code
- **DHT11 minimum read interval** — the sensor needs at least 2 seconds between readings; do not reduce `READ_INTERVAL` below 2000ms

---

## Alert Behaviour Summary

```
CLEAR         →  LED slow blink (1s)       Buzzer silent
HUMID WARN    →  LED fast blink (200ms)    Buzzer 1 beep every 5s
RAIN SOON     →  LED fast blink (100ms)    Buzzer 2 quick beeps
RAIN NOW      →  LED solid ON              Buzzer rapid beeps (3 beeps, 100ms)
```

---

## Project Details

| Field          | Details                                                                           |
|----------------|-----------------------------------------------------------------------------------|
| Project Title  | Rain-Triggered Smart Alert System for Clothes and Window Management Using Arduino |
| Subject        | Microprocessor & Microcontroller Lab                                              |
| Platform       | Arduino UNO (ATmega328P)                                                          |
| Sensors Used   | MH-RD Rain Sensor Module, DHT11 Temperature & Humidity Sensor                    |
| Actuators Used | Red LED, Active Buzzer                                                            |
| Total Cost     | ₹800 – ₹1100                                                                      |
| Difficulty     | Beginner                                                                          |

---

## 📁 File Structure

```
rain-alert-arduino/
├── README.md
└── rain_alert.ino
```

---

## License

This project is open source and free to use for educational purposes.