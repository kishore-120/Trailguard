# Wiring

## Parts for the bench prototype

- ESP32 development board
- HLK-LD2451 radar
- Amber LEDs rated for 5 V (strip or module)
- Logic-level MOSFET module (works from 3.3 V)
- Active buzzer module (works from 3.3 V)
- LDR (light sensor) and a 10 kΩ resistor
- 5 V power bank that can give at least 1 A

## Connections

| From | To |
| --- | --- |
| Radar VIN | 5 V |
| Radar GND | GND |
| Radar TX | ESP32 GPIO16 |
| Radar RX | ESP32 GPIO17 |
| 3V3 → LDR → GPIO34 | and 10 kΩ from GPIO34 to GND |
| ESP32 GPIO25 | MOSFET module signal input |
| MOSFET module | switches the amber LEDs on the 5 V supply |
| ESP32 GPIO26 | Buzzer signal |

Join all grounds together. Do not power the LEDs from an ESP32 pin.

## Light sensor setting

Read `light=` in the Serial Monitor in daylight and in the dark. Set `darkBelow`
and `lightAbove` in `warning_logic.h` to values between those two readings.

## Radar mounting

Point it straight back and fix it firmly. Use a plastic cover, not metal.

## Battery and solar (later stage)

Use a power bank for the demo. For a solar version, use protected Li-ion cells and
a charger made for solar input. Check that the panel's open-circuit voltage is within
the charger's limit.
