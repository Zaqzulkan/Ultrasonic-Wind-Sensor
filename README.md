# Ultrasonic Wind Sensor

A wind sensor without moving parts. It measures wind speed and direction with 40 kHz sound, one transmitter and three receivers. The PCB is my own, made in EasyEDA, and an ESP32-S3 does the math.

![Schematic](docs/schematic.png)

## How it works

The transmitter sits in the middle and the three receivers are around it, 30 mm away and 120 degrees apart. They all face the same way, so there has to be a flat plate above the board that bounces the sound back to the receivers. Wind pushes the sound along, so it arrives a bit earlier on one side and later on the other.

That difference is tiny. At 1 m/s it is only about 0.25 us, so I don't measure the time. I measure the phase, where 1 m/s is already 3.7 degrees.

Each receiver has its own CD4046:

- U1 is a PLL. It makes the 40 kHz for the transmitter and keeps changing the frequency until the phase at REC_N stays the same. This also takes out most of the temperature effect.
- U2 and U3 only use the XOR phase comparator. They compare REC2 and REC1 with the 40 kHz signal.
- An RC filter (10k and 1 uF) turns the XOR output into a DC voltage. 0 V is 0 degrees and the full supply is 180 degrees.

The ESP32-S3 reads those two voltages. Two voltages give two equations, and that is enough to solve the wind to the east and to the north.

## Wiring

The outputs can go up to the supply voltage, so with 5 V they need a divider before the ESP32-S3.

| Board | Through | ESP32-S3 |
|---|---|---|
| CN2 pin 1 (REC1) | 10k in series, then 20k to GND | GPIO1 |
| CN2 pin 2 (REC2) | 10k in series, then 20k to GND | GPIO2 |
| CN1 pin 2 (GND) | wire | GND |

CN1 pin 1 is the 5 V supply. The pin should never see more than 2.5 V. Check that with a multimeter before you connect the ESP32.

## Build and upload

It is a PlatformIO project with the Arduino framework. For an ESP32-S3 DevKitC-1:

```
pio run -t upload
pio device monitor
```

For a XIAO ESP32S3, add `-e seeed_xiao_esp32s3` to the first command.

## First run

1. Measure the voltage on CN1 and put it in `SUPPLY_MILLIVOLTS` in `src/settings.h`.
2. Open the serial monitor at 115200 and turn R4 until REC1 and REC2 are both near 90 degrees.
3. Cover the sensor so the air is still, then send `z`. The zero is saved in flash, so it is still there after a restart.
4. Point a fan from the middle towards REC1. The REC1 number should go up. If it goes down, change `SLOPE_REC1` to -1. Do the same for REC2.

After that it prints about two lines per second. For example, 3 m/s straight from REC_N, with a zero of 90 degrees, looks like this:

```
REC1 106.5 deg  REC2 106.5 deg  3.00 m/s from 0 deg
```

0 degrees is the REC_N side and 90 is the REC1 side, seen from above with the transducers facing up. If you mount the board upside down, set `TRANSDUCERS_FACE_DOWN` to `true`.

If a channel stays around 90 degrees and doesn't move when you blow on it, that receiver probably has no signal.

## Checking the math

`sim/wind_sim.cpp` calculates the voltages the board should give for a known wind and feeds them to the same code that runs on the ESP32:

```
g++ sim/wind_sim.cpp src/wind.cpp -o wind_sim && ./wind_sim
```

From 1 to 10 m/s in all directions, the speed is off by 5.2 % at most and the direction by less than 1 degree. That is only the math. This firmware has not run on the real board yet and nothing has been compared with a real anemometer.

## Limits

- The phase folds back at 0 and 180 degrees, so above roughly 12 m/s the reading can be wrong.
- Zero moves a little with temperature, about 0.3 m/s for 10 C in the simulation. Send `z` again when the weather changes a lot.

## Files

- `src/main.cpp` reads the ADC, saves the zero and prints
- `src/wind.cpp` turns two phases into speed and direction
- `src/settings.h` has the pins and everything you may want to change
- `hardware/` has the schematic, the BOM and the PCB layers as PDF

![Placement on top, top copper and the transducer side](docs/board.png)

From left to right: parts on top, top copper, and the side with the transducers.
