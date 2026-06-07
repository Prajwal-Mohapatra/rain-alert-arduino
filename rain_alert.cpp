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