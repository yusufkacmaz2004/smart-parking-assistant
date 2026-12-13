// Smart Parking Assistant
// Arduino UNO + HC-SR04 ultrasonic sensor + 3 LEDs + buzzer + LCD 1602 (I2C) + button
//
// The sensor measures the distance to an obstacle. LEDs, the buzzer and the
// LCD warn the driver like a car parking sensor. Pressing the button sends one
// measurement to the Serial port as a CSV line, so experiments can be logged
// on a computer (see tools/logger.py).

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "logic.h"

// ---------- pins ----------
const int PIN_BUTTON     = 2;
const int PIN_LED_GREEN  = 4;
const int PIN_LED_YELLOW = 5;
const int PIN_LED_RED    = 6;
const int PIN_BUZZER     = 8;
const int PIN_TRIG       = 9;
const int PIN_ECHO       = 10;

// ---------- settings ----------
const int  SAMPLES_PER_READING = 5;     // readings combined with a median filter
const int  BUZZER_FREQ_HZ      = 2000;
const int  BEEP_LENGTH_MS      = 60;
const unsigned long LCD_REFRESH_MS = 250;
const unsigned long DEBOUNCE_MS    = 200;

LiquidCrystal_I2C lcd(0x27, 16, 2);

float distanceCm = -1;
unsigned long lastBeepMs = 0;
unsigned long lastLcdMs = 0;
unsigned long sampleNumber = 0;

// Set by the interrupt when the LOG button is pressed. An interrupt is used
// because one loop takes ~100 ms (5 measurements): a short press could happen
// between two checks and be missed if the button were only polled.
volatile bool logRequested = false;
volatile unsigned long lastPressMs = 0;

// One raw measurement with the HC-SR04.
float measureOnceCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  // 30 ms timeout ~ 5 m, longer than the sensor range
  unsigned long echoUs = pulseIn(PIN_ECHO, HIGH, 30000UL);
  return echoToCm(echoUs);
}

// Several measurements combined with a median filter to remove wrong echoes.
float measureFilteredCm() {
  float readings[SAMPLES_PER_READING];
  for (int i = 0; i < SAMPLES_PER_READING; i++) {
    readings[i] = measureOnceCm();
    delay(10);  // let the previous echo fade out
  }
  return medianOfValid(readings, SAMPLES_PER_READING);
}

void showLeds(Zone zone) {
  digitalWrite(PIN_LED_GREEN,  zone == ZONE_FAR);
  digitalWrite(PIN_LED_YELLOW, zone == ZONE_NEAR);
  digitalWrite(PIN_LED_RED,    zone == ZONE_CLOSE || zone == ZONE_STOP);
}

// Non-blocking buzzer: beeps faster as the obstacle gets closer.
void updateBuzzer(float cm, unsigned long now) {
  int interval = beepIntervalMs(cm);
  if (interval < 0) {
    noTone(PIN_BUZZER);
  } else if (interval == 0) {
    tone(PIN_BUZZER, BUZZER_FREQ_HZ);
  } else if (now - lastBeepMs >= (unsigned long)interval) {
    tone(PIN_BUZZER, BUZZER_FREQ_HZ, BEEP_LENGTH_MS);
    lastBeepMs = now;
  }
}

void updateLcd(float cm, Zone zone) {
  lcd.setCursor(0, 0);
  if (isValidDistance(cm)) {
    lcd.print("Dist: ");
    lcd.print(cm, 1);
    lcd.print(" cm    ");
  } else {
    lcd.print("Dist: ---       ");
  }
  lcd.setCursor(0, 1);
  lcd.print(zoneLabel(zone));
  lcd.print("                ");  // clear the rest of the line
}

// Sends one CSV line: LOG,sample,time_ms,distance_cm,zone
void logMeasurement(float cm, Zone zone) {
  sampleNumber++;
  Serial.print("LOG,");
  Serial.print(sampleNumber);
  Serial.print(',');
  Serial.print(millis());
  Serial.print(',');
  Serial.print(cm, 1);
  Serial.print(',');
  Serial.println(zoneLabel(zone));

  lcd.setCursor(11, 1);
  lcd.print("SAVED");
}

// Interrupt handler: runs immediately when the button pin goes LOW.
// Presses closer than DEBOUNCE_MS are ignored (contact bounce).
void onButtonPress() {
  unsigned long now = millis();
  if (now - lastPressMs > DEBOUNCE_MS) {
    logRequested = true;
    lastPressMs = now;
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_BUTTON), onButtonPress, FALLING);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Smart Parking");
  lcd.setCursor(0, 1);
  lcd.print("Assistant");

  // Startup self-test: every LED and the buzzer once.
  digitalWrite(PIN_LED_GREEN, HIGH);
  delay(250);
  digitalWrite(PIN_LED_YELLOW, HIGH);
  delay(250);
  digitalWrite(PIN_LED_RED, HIGH);
  tone(PIN_BUZZER, BUZZER_FREQ_HZ, 150);
  delay(700);
  showLeds(ZONE_NONE);
  lcd.clear();

  Serial.println("HEADER,sample,time_ms,distance_cm,zone");
}

void loop() {
  unsigned long now = millis();

  distanceCm = measureFilteredCm();
  Zone zone = zoneFor(distanceCm);

  showLeds(zone);
  updateBuzzer(distanceCm, now);

  if (now - lastLcdMs >= LCD_REFRESH_MS) {
    updateLcd(distanceCm, zone);
    lastLcdMs = now;
  }

  if (logRequested) {
    logRequested = false;
    logMeasurement(distanceCm, zone);
  }
}
