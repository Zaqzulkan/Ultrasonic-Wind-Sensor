#include "settings.h"
#include "wind.h"
#include <Arduino.h>
#include <Preferences.h>

Preferences storage;

float phase1 = 0.0;
float phase2 = 0.0;
float zero1 = 0.0;
float zero2 = 0.0;
bool hasZero = false;

// Takes about half a second.
void readPhases() {
  float sum1 = 0.0;
  float sum2 = 0.0;

  for (int i = 0; i < SAMPLES_PER_READING; i++) {
    sum1 = sum1 + analogReadMilliVolts(PIN_REC1);
    sum2 = sum2 + analogReadMilliVolts(PIN_REC2);
    delay(1);
  }

  phase1 = phaseFromMillivolts(sum1 / SAMPLES_PER_READING);
  phase2 = phaseFromMillivolts(sum2 / SAMPLES_PER_READING);
}

void loadZero() {
  hasZero = storage.isKey("zero1") && storage.isKey("zero2");
  if (hasZero) {
    zero1 = storage.getFloat("zero1");
    zero2 = storage.getFloat("zero2");
  }
}

// The two paths are never exactly the same length, so still air does not give
// the same phase on every board. This stores what still air looks like here.
void saveZero() {
  Serial.println("Measuring zero, keep the air still...");

  float sum1 = 0.0;
  float sum2 = 0.0;
  for (int i = 0; i < READINGS_FOR_ZERO; i++) {
    readPhases();
    sum1 = sum1 + phase1;
    sum2 = sum2 + phase2;
  }
  float newZero1 = sum1 / READINGS_FOR_ZERO;
  float newZero2 = sum2 / READINGS_FOR_ZERO;

  if (!phaseIsUsable(newZero1) || !phaseIsUsable(newZero2)) {
    Serial.printf("Not saved, REC1 is at %.1f deg and REC2 at %.1f deg. "
                  "Turn R4 until both are near 90.\n",
                  newZero1, newZero2);
    return;
  }

  zero1 = newZero1;
  zero2 = newZero2;
  hasZero = true;
  storage.putFloat("zero1", zero1);
  storage.putFloat("zero2", zero2);
  Serial.printf("Zero saved, REC1 %.1f deg, REC2 %.1f deg\n", zero1, zero2);
}

void printWind() {
  Serial.printf("REC1 %5.1f deg  REC2 %5.1f deg  ", phase1, phase2);

  if (!hasZero) {
    Serial.println("no zero yet, send z in still air");
    return;
  }
  if (!phaseIsUsable(phase1) || !phaseIsUsable(phase2)) {
    Serial.println("out of range");
    return;
  }

  Wind wind = windFromPhases(phase1, phase2, zero1, zero2);
  if (wind.speed < CALM_SPEED) {
    Serial.printf("%.2f m/s, calm\n", wind.speed);
  } else {
    Serial.printf("%.2f m/s from %.0f deg\n", wind.speed, wind.fromDegrees);
  }
}

void setup() {
  Serial.begin(115200);

  // The widest input range, because the pins see up to 2.5 V.
  analogSetPinAttenuation(PIN_REC1, ADC_11db);
  analogSetPinAttenuation(PIN_REC2, ADC_11db);

  storage.begin("wind", false);
  loadZero();
}

void loop() {
  if (Serial.available() > 0) {
    char command = Serial.read();
    if (command == 'z') {
      saveZero();
    }
  }

  readPhases();
  printWind();
}
