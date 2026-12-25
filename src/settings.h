#pragma once

// GPIO1 and GPIO2 are ADC pins on both the DevKitC-1 and the XIAO.
const int PIN_REC1 = 1; // CN2 pin 1
const int PIN_REC2 = 2; // CN2 pin 2

// Voltage on CN1. Measure it, because the output of the board scales with it.
const float SUPPLY_MILLIVOLTS = 5000.0;

// The board already has 10k in series with each output (R5 and R8). With 10k
// and 20k outside the board that makes 20 / (10 + 10 + 20).
const float DIVIDER_RATIO = 0.5;

// Center of the transmitter to the center of each receiver, from the PCB.
const float RECEIVER_DISTANCE_M = 0.030;

const float ULTRASOUND_HZ = 40000.0;
const float SOUND_SPEED = 343.2; // m/s in dry air at 20 C

// Wind towards a receiver should make its phase go up. If one goes down, its
// path is about half a wave off and it needs -1 here.
const float SLOPE_REC1 = 1.0;
const float SLOPE_REC2 = 1.0;

// Upside down, east and west trade places.
const bool TRANSDUCERS_FACE_DOWN = false;

// The phase folds back at 0 and 180 degrees, so stay away from both ends.
const float LOWEST_PHASE = 10.0;
const float HIGHEST_PHASE = 170.0;

// Below this speed the direction is mostly noise.
const float CALM_SPEED = 0.3;

const int SAMPLES_PER_READING = 500;
const int READINGS_FOR_ZERO = 10;
