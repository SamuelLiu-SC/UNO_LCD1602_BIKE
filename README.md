# UNO LCD1602 Bike RPM Display

Arduino UNO project that displays a greeting on an I2C LCD1602 and shows
live RPM calculated from a pulse sensor (e.g. a bike wheel/crank sensor).


![Project Screenshot](images/ee1864b9-332b-498b-a0cc-f98d227a1ce5.jpeg)

## Hardware

- Arduino UNO (or compatible, e.g. CH340-based clone)
- LCD1602 with I2C backpack (PCF8574), detected at address `0x27`
- Digital pulse sensor (active-high output), e.g. Hall-effect sensor with
  a magnet on the wheel/crank

### Wiring

| Component      | Pin          |
|-----------------|--------------|
| LCD SDA         | A4 (SDA)     |
| LCD SCL         | A5 (SCL)     |
| LCD VCC         | 5V           |
| LCD GND         | GND          |
| Sensor signal   | D2 (INT0)    |
| Sensor VCC/GND  | 5V / GND     |

D2 is used because it is one of the UNO's external interrupt pins,
allowing precise, non-blocking pulse timing on the rising edge.

## Behaviour

- Line 1 of the LCD always shows `hello`.
- Line 2 shows `RPM: <value>`, recalculated from the time between
  consecutive rising-edge pulses on D2 (more accurate at low speed than a
  fixed counting window).
- If no pulse is seen for 2 seconds, the display falls back to `RPM: 0`
  (sensor/wheel stopped).
- A pulse closer than 2 ms to the previous one is ignored as debounce/noise.

Key constants in [UNO_LCD1602_BIKE.ino](UNO_LCD1602_BIKE.ino) you may want
to tune:

| Constant                  | Meaning                                         |
|----------------------------|--------------------------------------------------|
| `PULSES_PER_REV`           | Sensor pulses per revolution (default `1`)       |
| `MIN_PULSE_INTERVAL_US`    | Debounce guard in microseconds (default `2000`)  |
| `ZERO_TIMEOUT_US`          | No-pulse timeout before showing 0 RPM (default `2000000`, i.e. 2 s) |
| `DISPLAY_UPDATE_MS`        | LCD refresh interval in milliseconds (default `250`) |

If your LCD backpack uses a different I2C address, update it in the
`LiquidCrystal_I2C lcd(0x27, 16, 2);` line. You can find the address with
an I2C scanner sketch if needed.

## Requirements

- [`arduino-cli`](https://arduino.github.io/arduino-cli/) installed and on `PATH`
- `arduino:avr` core installed (`arduino-cli core install arduino:avr`)
- `LiquidCrystal_I2C` library installed (`arduino-cli lib install "LiquidCrystal_I2C"`)
- User in the `dialout` group (or equivalent) for serial port access

## Build, upload, monitor

A [Makefile](Makefile) wraps the common `arduino-cli` commands. Defaults:

- `FQBN` = `arduino:avr:uno`
- `PORT` = `/dev/ttyUSB0`
- `BAUD` = `9600`

Override any of these on the command line if your setup differs, e.g.
`make upload PORT=/dev/ttyACM0`.

```sh
make build    # compile the sketch (output in build/)
make upload   # compile and flash to the board
make monitor  # open the serial monitor
make clean    # remove build/ artifacts
```
