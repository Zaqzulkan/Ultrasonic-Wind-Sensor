#pragma once

struct Wind {
  float speed;       // m/s
  float fromDegrees; // where the wind comes from, 0 = REC_N, 90 = east
};

float phaseFromMillivolts(float pinMillivolts);
bool phaseIsUsable(float phase);
Wind windFromPhases(float phase1, float phase2, float zero1, float zero2);
