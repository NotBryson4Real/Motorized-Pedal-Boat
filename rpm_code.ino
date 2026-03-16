#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <FastLED.h>

// === Pins and Constants ===
const int thermistorPin = A0;
const int batteryVoltagePin = A9;
const int phasePin = 2;  // Motor PWM signal input pin

#define LED_PIN     6
#define NUM_LEDS    300
#define COLOR_ORDER GRB
#define LED_TYPE    WS2812B
#define BRIGHTNESS  25

CRGB leds[NUM_LEDS];

// === Thermistor Constants ===
const float seriesResistor = 10000.0;
const float nominalResistance = 100000.0;
const float nominalTemperature = 25.0;
const float bCoefficient = 3950.0;
const int adcMax = 1023;

// === LCD Instances ===
LiquidCrystal_I2C lcd1(0x21, 16, 2);  // Battery Temp
LiquidCrystal_I2C lcd2(0x25, 16, 2);  // Battery Voltage
LiquidCrystal_I2C lcd3(0x20, 16, 2);  // RPM

// === RPM Variables ===
const float polePairs = 5.0;       // 10 poles = 5 pairs
const float alpha = 0.1;           // Smoothing factor
float filteredRPM = 0;

void setup() {
  Serial.begin(9600);

  // Initialize LEDs
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);

  // Initialize all LCDs
  lcd1.init(); lcd1.backlight();
  lcd2.init(); lcd2.backlight();
  lcd3.init(); lcd3.backlight();

  lcd1.setCursor(0, 0); lcd1.print("First Screen Up");
  lcd2.setCursor(0, 0); lcd2.print("Second Screen Up");
  lcd3.setCursor(0, 0); lcd3.print("Third Screen Up");

  delay(50);

  lcd1.clear();
  lcd2.clear();
  lcd3.clear();
}

void loop() {
  BatteryTemp();
  BatteryVoltage();
  RPM();      // Now actually reads and shows RPM
  LEDs();
}

// ===============================
// === Helper Function Sections ===
// ===============================

void BatteryTemp() {
  int adcValue = analogRead(thermistorPin);

  float voltage = adcValue * (5.0 / adcMax);
  float resistance = seriesResistor * ((5.0 / voltage) - 1.0);

  float steinhart = resistance / nominalResistance;
  steinhart = log(steinhart);
  steinhart /= bCoefficient;
  steinhart += 1.0 / (nominalTemperature + 273.15);
  steinhart = 1.0 / steinhart;

  float tempC = steinhart - 273.15;
  float tempF = (tempC * 9.0 / 5.0) + 32.0;

  Serial.print("Temperature: ");
  Serial.print(tempF);
  Serial.println(" °F");

  lcd1.clear();
  lcd1.setCursor(0, 0);
  lcd1.print("Temp:");
  lcd1.setCursor(6, 0);
  lcd1.print(tempF, 1);
  lcd1.print(" F");
  delay(200);
}

void BatteryVoltage() {
  const float R1 = 10000.0;
  const float R2 = 1000.0;

  int adcValue = analogRead(batteryVoltagePin);
  float voltage = adcValue * (5.0 / 1023.0);
  float batteryVoltage = voltage * ((R1 + R2) / R2);

  Serial.print("Battery Voltage: ");
  Serial.print(batteryVoltage, 2);
  Serial.println(" V");

  lcd2.clear();
  lcd2.setCursor(0, 0);
  lcd2.print("Battery Volt:");
  lcd2.setCursor(0, 1);
  lcd2.print(batteryVoltage, 2);
  lcd2.print(" V");
  delay(200);
}

void RPM() {
  float rpm = getRPM();  // Read filtered RPM

  Serial.print("Filtered RPM: ");
  Serial.println(rpm);

  lcd3.clear();
  lcd3.setCursor(0, 0);
  lcd3.print("RPM:");
  lcd3.setCursor(5, 0);
  lcd3.print(rpm, 0);
  delay(200);
}

float getRPM() {
  unsigned long highTime = pulseIn(phasePin, HIGH, 20000);
  unsigned long lowTime  = pulseIn(phasePin, LOW, 20000);

  if (highTime == 0 || lowTime == 0) return filteredRPM;

  unsigned long period = highTime + lowTime;
  if (period < 200 || period > 50000) return filteredRPM;

  float freq = 1e6 / period;
  float rpm = (60.0 * freq) / polePairs;

  if (rpm < 50 || rpm > 10000) return filteredRPM;

  filteredRPM = alpha * rpm + (1.0 - alpha) * filteredRPM;
  return filteredRPM;
}

void LEDs() {
  CRGB color = CRGB::Green;

  float time = millis() / 1000.0;
  for (int index = 0; index < NUM_LEDS; index++) {
    float wave = sin(2.0 * PI / 10.0 * index + 2.0 * PI * time / 5.0);
    leds[index] = wave >= 0.5 ? color : CRGB::Black;
  }

  FastLED.show();
}
