// Checks src/wind.cpp without the board. It works out what the board would put
// on the two pins for a known wind, then lets the firmware find that wind back.
#include "../src/settings.h"
#include "../src/wind.h"
#include <math.h>
#include <stdio.h>

const double PI_D = 3.14159265358979;
// Taken as 0 to 80 kHz over the full supply, so 40 kHz sits at 90 degrees.
const double VCO_HZ_PER_DEGREE = 80000.0 / 180.0;

double soundSpeedAt(double celsius) {
  return 331.3 * sqrt(1.0 + celsius / 273.15);
}

// Sound goes up to the plate and back down. With a mirror image of the
// transmitter that is one straight line. The air carries the sound along, so
// the time is the answer of |path - wind * t| = c * t.
double travelTime(double angleDegrees, double east, double north, double soundSpeed,
                  double plateHeight) {
  double pathEast = RECEIVER_DISTANCE_M * sin(angleDegrees * PI_D / 180.0);
  double pathNorth = RECEIVER_DISTANCE_M * cos(angleDegrees * PI_D / 180.0);
  double pathUp = 2.0 * plateHeight;

  double a = soundSpeed * soundSpeed - east * east - north * north;
  double b = pathEast * east + pathNorth * north;
  double c = pathEast * pathEast + pathNorth * pathNorth + pathUp * pathUp;
  return (-b + sqrt(b * b + a * c)) / a;
}

// Average output of the XOR gate, in degrees. It folds back at 0 and at 180.
double foldPhase(double phase) {
  double wrapped = fmod(phase, 360.0);
  if (wrapped < 0.0) {
    wrapped = wrapped + 360.0;
  }
  if (wrapped > 180.0) {
    wrapped = 360.0 - wrapped;
  }
  return wrapped;
}

// What the ESP32 measures on one pin, rounded to whole millivolts.
float pinMillivolts(double angleDegrees, double mismatch, double east, double north,
                    double celsius, double plateHeight) {
  double soundSpeed = soundSpeedAt(celsius);
  double stillTime = travelTime(0.0, 0.0, 0.0, soundSpeedAt(20.0), plateHeight);
  double northTime = travelTime(0.0, east, north, soundSpeed, plateHeight);
  double time = travelTime(angleDegrees, east, north, soundSpeed, plateHeight);
  double stillTurns = ULTRASOUND_HZ * stillTime;

  // U1 settles where the VCO makes the frequency that its own phase asks for:
  //   frequency / VCO_HZ_PER_DEGREE = 90 - 360 * (frequency * northTime - stillTurns)
  double frequency = (90.0 + 360.0 * stillTurns) / (1.0 / VCO_HZ_PER_DEGREE + 360.0 * northTime);

  double phase = 90.0 + mismatch - 360.0 * (frequency * time - stillTurns);
  return round(foldPhase(phase) / 180.0 * SUPPLY_MILLIVOLTS * DIVIDER_RATIO);
}

bool runCase(const char *name, double mismatch1, double mismatch2, double celsius,
             double plateHeight, double speedLimit, double directionLimit) {
  float zero1 = phaseFromMillivolts(pinMillivolts(120.0, mismatch1, 0.0, 0.0, celsius, plateHeight));
  float zero2 = phaseFromMillivolts(pinMillivolts(240.0, mismatch2, 0.0, 0.0, celsius, plateHeight));

  double worstSpeed = 0.0;
  double worstDirection = 0.0;
  int outOfRange = 0;

  for (int speed = 1; speed <= 10; speed++) {
    for (int from = 0; from < 360; from = from + 15) {
      double east = -speed * sin(from * PI_D / 180.0);
      double north = -speed * cos(from * PI_D / 180.0);
      float phase1 = phaseFromMillivolts(pinMillivolts(120.0, mismatch1, east, north, celsius, plateHeight));
      float phase2 = phaseFromMillivolts(pinMillivolts(240.0, mismatch2, east, north, celsius, plateHeight));
      if (!phaseIsUsable(phase1) || !phaseIsUsable(phase2)) {
        outOfRange = outOfRange + 1;
        continue;
      }

      Wind wind = windFromPhases(phase1, phase2, zero1, zero2);
      double speedError = fabs(wind.speed - speed) / speed * 100.0;
      double directionError = fabs(wind.fromDegrees - from);
      if (directionError > 180.0) {
        directionError = 360.0 - directionError;
      }
      worstSpeed = fmax(worstSpeed, speedError);
      worstDirection = fmax(worstDirection, directionError);
    }
  }

  bool passed = worstSpeed < speedLimit && worstDirection < directionLimit && outOfRange == 0;
  printf("%-28s speed off by %4.1f %%, direction by %3.1f deg, out of range %d  %s\n",
         name, worstSpeed, worstDirection, outOfRange, passed ? "ok" : "FAIL");
  return passed;
}

int main() {
  bool passed = true;
  passed = runCase("20 C, equal paths", 0.0, 0.0, 20.0, 0.05, 6.0, 3.0) && passed;
  passed = runCase("20 C, plate at 80 mm", 0.0, 0.0, 20.0, 0.08, 6.0, 3.0) && passed;
  passed = runCase("20 C, paths not equal", 15.0, -10.0, 20.0, 0.05, 6.0, 3.0) && passed;
  passed = runCase("0 C, zero taken at 0 C", 0.0, 0.0, 0.0, 0.05, 6.0, 3.0) && passed;
  passed = runCase("40 C, zero taken at 40 C", 0.0, 0.0, 40.0, 0.05, 6.0, 3.0) && passed;

  // Zero at 20 C and then a warmer day without a new zero.
  float zero = phaseFromMillivolts(pinMillivolts(120.0, 0.0, 0.0, 0.0, 20.0, 0.05));
  float warm = phaseFromMillivolts(pinMillivolts(120.0, 0.0, 0.0, 0.0, 30.0, 0.05));
  Wind drift = windFromPhases(warm, warm, zero, zero);
  printf("still air, 10 C warmer than the zero: reads %.2f m/s\n", drift.speed);

  if (!passed) {
    return 1;
  }
  return 0;
}
