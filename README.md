# Ultrasonic Parking Sensor (Arduino Uno & HC-SR04)

Non-blocking ultrasonic parking sensor simulated in Tinkercad Circuits using
`millis()` scheduling, a 5-sample median filter, CSV serial telemetry, and
oscilloscope waveform verification.

## Live Simulation
- [Open & Run in Tinkercad](https://www.tinkercad.com/things/c04FH1PciGf-parking-sensor?sharecode=rXezIv6by8g2FSKssPbUhtEuAAcSqMR7Go_D4YAesl0)

## Key Features
- Non-blocking control loop using `millis()` (no blocking `delay()` in loop logic)
- 65 ms HC-SR04 measurement cycle with a 30 ms `pulseIn()` timeout
- Fixed-size sliding-window median filter (`N = 5`, insertion sort, no dynamic allocation)
- Serial CSV telemetry (`raw_cm,median_cm` at 9600 baud) with `OOR` handling after 3 consecutive misses
- Zone behavior:
  - Above 100 cm (up to 400 cm): Green LED on, buzzer silent
  - 50–100 cm: Green and Red LEDs on, slow pulsing beep
  - 20–50 cm: Red LED on, faster pulsing beep (period scales down toward 150 ms)
  - Below 20 cm (down to 2 cm): Red LED on, continuous 2 kHz tone

## Pin Mapping
| Component | Arduino Uno Pin |
|---|---|
| HC-SR04 `ECHO` | `D2` |
| HC-SR04 `TRIG` | `D3` |
| Green LED (with resistor) | `D4` |
| Red LED (with resistor) | `D5` |
| Piezo Buzzer (`+`) | `D6` |
