#include "wind.h"
#include "settings.h"
#include <math.h>

const float PI_VALUE = 3.14159265;

// The phase comparator is an XOR gate. Its average output goes from 0 V at
// 0 degrees to the full supply at 180 degrees.
float phaseFromMillivolts(float pinMillivolts) {
  float boardMillivolts = pinMillivolts / DIVIDER_RATIO;
  return boardMillivolts / SUPPLY_MILLIVOLTS * 180.0;
}

bool phaseIsUsable(float phase) {
  return phase > LOWEST_PHASE && phase < HIGHEST_PHASE;
}

Wind windFromPhases(float phase1, float phase2, float zero1, float zero2) {
  // Wind along the path changes the travel time by distance * wind / c^2.
  // The height of the plate drops out, only the sideways distance counts.
  float degreesPerSpeed = 360.0 * ULTRASOUND_HZ * RECEIVER_DISTANCE_M /
                          (SOUND_SPEED * SOUND_SPEED);

  // The loop of U1 is only stable where the XOR output drops when the sound
  // comes later. So sound that comes earlier gives a higher reading.
  float change1 = (phase1 - zero1) * SLOPE_REC1;
  float change2 = (phase2 - zero2) * SLOPE_REC2;

  // U1 holds the phase at REC_N still, so each channel shows the wind towards
  // its own receiver minus the wind towards REC_N.
  float difference1 = change1 / degreesPerSpeed;
  float difference2 = change2 / degreesPerSpeed;

  // REC_N points to (0, 1), REC1 to (sin 120, cos 120) and REC2 to
  // (-sin 120, cos 120). That gives two equations with two unknowns:
  //   difference1 =  sin120 * east - 1.5 * north
  //   difference2 = -sin120 * east - 1.5 * north
  float sin120 = sin(120.0 * PI_VALUE / 180.0);
  float east = (difference1 - difference2) / (2.0 * sin120);
  float north = -(difference1 + difference2) / 3.0;

  if (TRANSDUCERS_FACE_DOWN) {
    east = -east;
  }

  // The minus signs turn "blows to" into "comes from".
  float fromDegrees = atan2(-east, -north) * 180.0 / PI_VALUE;
  if (fromDegrees < 0.0) {
    fromDegrees = fromDegrees + 360.0;
  }

  Wind wind;
  wind.speed = sqrt(east * east + north * north);
  wind.fromDegrees = fromDegrees;
  return wind;
}
