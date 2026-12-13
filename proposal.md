# Project Proposal – Smart Parking Assistant

**Student:** Yusuf Kacmaz
**Course:** Course Project 1 (Individual)

## Topic

A parking assistant built with Arduino: it measures the distance to an obstacle with an ultrasonic
sensor and warns the driver with LEDs, sound and an LCD screen, like the parking sensor of a car.

## Goals

1. Measure the distance to an obstacle between 2 cm and 2 m.
2. Show four zones (SAFE, SLOW DOWN, CLOSE, STOP) with three LEDs and text on an LCD.
3. Make the buzzer beep faster as the obstacle gets closer, with a continuous tone at the end.
4. Save measurements to a CSV file on a computer with a button press.
5. **Experiment:** check whether the sensor is equally accurate on different surfaces
   (cardboard, fabric, glass, mirror) and at different distances.

## Plan

| Step | Work |
|---|---|
| 1 | Choose components from the lab inventory, write this proposal |
| 2 | Design and test the circuit and the program in Wokwi |
| 3 | Show the Wokwi design to the teacher / lab assistant |
| 4 | Build the physical prototype, test every zone |
| 5 | Run the surface experiment, collect data with `logger.py`, analyse with `analyze.py` |
| 6 | Document with photos, chronology, block diagram; record a demo video |
| 7 | Final GitHub repository and GitHub Pages report, demonstration |

## Risks and solutions

| Risk | Solution |
|---|---|
| Wrong or missing echoes from the sensor | Median filter of 5 readings; "NO ECHO" shown instead of a wrong value |
| Soft or angled surfaces do not reflect sound | This is part of the experiment: measure and explain it |
| `delay()` makes the device slow | Non-blocking timing with `millis()` |
| Missed button presses | Button on an interrupt pin (D2) with debounce |
| LCD I2C address differs (0x27 / 0x3F) | Check with an I2C scanner sketch and change one constant |

## What I need

Arduino UNO, HC-SR04 ultrasonic sensor, LCD 1602 with I2C module, 3 LEDs (green, yellow, red),
3 × 220 Ω resistors, buzzer, push button, breadboard, jumper wires, USB cable, a ruler and test
surfaces (cardboard, fabric, glass, mirror).
