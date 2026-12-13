# Smart Parking Assistant

Course Project 1 (Individual) – Riga Nordic University
Author: Yusuf Kacmaz

**Project page (GitHub Pages):** https://yusufkacmaz2004.github.io/smart-parking-assistant/

An Arduino device that works like the parking sensor of a car. An HC-SR04 ultrasonic sensor
measures the distance to an obstacle; three LEDs, a buzzer and an LCD warn the driver. A LOG button
sends measurements to a computer, which I use for an experiment about sensor accuracy on
different surfaces.

| Zone | Distance | LED | Buzzer | LCD |
|---|---|---|---|---|
| SAFE | > 50 cm | green | silent | `SAFE` |
| SLOW DOWN | 20–50 cm | yellow | beep every 800 → 250 ms | `SLOW DOWN` |
| CLOSE | 8–20 cm | red | beep every 250 → 80 ms | `CLOSE` |
| STOP | ≤ 8 cm | red | continuous tone | `STOP!` |

## Repository structure

```
firmware/smart_parking/   Arduino sketch (.ino) and logic.h (pure logic, testable on a PC)
wokwi/                    Wokwi simulation: diagram.json + libraries.txt
tools/logger.py           saves LOG button measurements from the serial port to CSV
tools/analyze.py          error per surface -> docs/results.json (shown on the web page)
tests/                    unit tests for logic.h and the Python tools
docs/                     GitHub Pages project report
proposal.md               project proposal (topic, goals, plan, risks, needs)
```

## Hardware connections

| Part | Pin | Arduino |
|---|---|---|
| HC-SR04 | VCC / GND / TRIG / ECHO | 5V / GND / D9 / D10 |
| LCD 1602 I2C (0x27) | VCC / GND / SDA / SCL | 5V / GND / A4 / A5 |
| Green / yellow / red LED | anode via 220 Ω | D4 / D5 / D6 |
| Buzzer | + / − | D8 / GND |
| LOG button | two sides | D2 (INPUT_PULLUP, interrupt) / GND |

## How to run

**Real Arduino:** open `firmware/smart_parking/smart_parking.ino` in the Arduino IDE, install the
*LiquidCrystal I2C* library (Library Manager), choose *Arduino Uno* and upload.

**Wokwi simulation:** create a new Arduino Uno project on [wokwi.com](https://wokwi.com), then
replace `sketch.ino` with `smart_parking.ino`, add a new file `logic.h`, replace `diagram.json`,
and add the *LiquidCrystal I2C* library. Click the sensor to change the distance.

**Logging an experiment:**

```bash
pip install pyserial
python tools/logger.py --port /dev/cu.usbmodem1101 --surface cardboard --true-cm 30
# press LOG on the device for every sample, Ctrl+C to stop
python tools/analyze.py          # prints the table and writes docs/results.json
```

## Tests

```bash
g++ -std=c++11 -I firmware/smart_parking tests/test_logic.cpp -o test_logic && ./test_logic
python3 -m unittest discover tests
```

## Design choices

- **Median of 5 readings:** ultrasonic sensors sometimes return a wrong echo. The median ignores
  one or two wrong values, while an average would be pulled away by them.
- **Non-blocking buzzer (`millis()`):** with `delay()` the program would stop while beeping and the
  distance would not be updated.
- **Interrupt for the LOG button:** one loop takes ~100 ms, so a short button press could be
  missed when the button was only polled. This was found in the Wokwi simulation.
- **`logic.h` without Arduino code:** the zone and beep logic can be unit-tested on a PC.
