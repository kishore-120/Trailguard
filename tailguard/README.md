# TailGuard

A rear warning unit for stopped or slow tractor-trolleys and trucks at night.
It blinks amber in the dark, and the warning gets stronger as a vehicle closes in from behind.

**Theme:** Safer Speeds on Rural Roads and Highways.

## Warning levels

| Level | When | Lamp | Buzzer |
| --- | --- | --- | --- |
| Off | Daylight | off | off |
| 1 | Dark, nobody closing fast | blinks once a second, dim | off |
| 2 | 6 s or less to reach | 2 times a second, brighter | off |
| 3 | 3.5 s or less to reach | 4 times a second, full | on |

Time to reach = distance ÷ closing speed. A raised level is held for 2 seconds.

## Try it without hardware

Open `simulator/index.html` in a browser and press **Start approach**.
It is a simulation of the logic and uses no real sensor data.

## Run the tests

Needs `g++` and `node`. Run from this folder.

```
g++ -std=c++11 -Wall -Wextra tests/test_logic.cpp -o test_logic && ./test_logic
node tests/test_simulator.js
```

## Run on an ESP32

1. Install the Arduino IDE and add the **esp32** board package by Espressif.
2. Open `firmware/tailguard/tailguard.ino`.
3. Wire the parts as in [docs/wiring.md](docs/wiring.md).
4. Choose your ESP32 board and port, then upload.
5. Open the Serial Monitor at 115200 baud.

No radar yet? Set `SIMULATE_RADAR` to `1` near the top of the sketch. A made-up
vehicle then approaches every 12 seconds. Set `FORCE_DARK` to `1` for indoor demos.

## First check with a real radar

The protocol document says direction byte `00` means approaching. Confirm this:
move towards the radar faster than 5 km/h and read `dir=` in the Serial Monitor.
If it shows `1`, set `approachingByte` to `0x01` in `warning_logic.h`.

The radar data format is from Hi-Link's
[LD2451 serial protocol V1.02](https://d.hlktech.net/download/HLK-LD2451/1/HLK-LD2451%20Serial%20port%20communication%20protocol%20V1.02.pdf).

## What is tested and what is not

| Item | Status |
| --- | --- |
| Frame parser and warning logic | Tested on a PC |
| Simulator levels | Tested against the same cases |
| ESP32 build and wiring | Not yet tested |
| Radar range, false alerts, battery life | Not yet measured (see [docs/test-log.md](docs/test-log.md)) |

## Known limits

- The angle filter (±10°) only drops targets well off to one side. At long range it
  cannot tell one lane from the next, so passing vehicles may raise false alerts.
- Level 3 is a last alert. The Level 1 blink has to give the early warning.
- Daytime fog is not handled: the unit switches on only in the dark.
- Lamp colour and flash rate must be checked against vehicle lighting rules before road use.
