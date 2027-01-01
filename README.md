# Turret radar on FRDM-KL25Z

![build](https://github.com/yusufcemalyilmaz/tank-turret-radar/actions/workflows/build.yml/badge.svg)

A small tank turret on two servos with an HC-SR04 ultrasonic sensor. Drive it with a joystick, or let it scan, lock onto a nearby object and look for it again when it moves. Bare metal C, no HAL.

This is a rewrite, with new features, of my EEE212 Microprocessors term project.

![radar](radar.png)

*The picture comes from the simulator (`pc/sim.c`), not from a real sensor.*

## Pipeline
One control tick every 60 ms:

```mermaid
flowchart LR
  ECHO[HC-SR04 echo] -->|input capture| CM[distance in cm]
  CM --> MED[median of 3]
  JOY[joystick] -->|ADC| FSM
  BTN[button] -->|interrupt| FSM
  MED --> FSM[mode state machine]
  FSM -->|PWM| SERVO[pan and tilt servos]
  FSM --> LED[RGB LED]
  FSM -->|UART| PC[radar screen on PC]
```

1. **Measure:** the sensor is pinged, and TPM1 timestamps both edges of the echo in an interrupt.
2. **Filter:** a median of the last three readings removes single glitches.
3. **Decide:** the state machine picks the next angles from the mode, distance and joystick.
4. **Act:** TPM0 updates the servos, the LED shows the state, one line goes to the PC.

## Code map
| File | What is in it |
|---|---|
| `src/radar.c` | turret logic, no hardware access |
| `src/main.c` | peripheral drivers and main loop |
| `src/startup.c`, `kl25z.ld` | vector table, flash config, memory layout |
| `tests/test_radar.c` | logic tests that run on a PC |
| `pc/radar.py`, `pc/sim.c` | radar screen and simulator |

## Modes
```mermaid
stateDiagram-v2
    [*] --> MANUAL
    MANUAL --> SCAN: button
    SCAN --> LOCK: 3 hits under 40 cm
    LOCK --> SEARCH: 4 misses
    SEARCH --> LOCK: found
    SEARCH --> SCAN: both sides covered
    SCAN --> MANUAL: button
    LOCK --> MANUAL: button
    SEARCH --> MANUAL: button
```
LED: green = far, yellow = under 40 cm, red = under 20 cm, blinking red = locked, blue = no echo.

## Wiring
| Part | Pin | Note |
|---|---|---|
| HC-SR04 TRIG | PTD4 | |
| HC-SR04 ECHO | PTA12 | 5 V output: use a 1k / 2k divider |
| Pan servo | PTC1 | servos on a separate 5 V supply, common ground |
| Tilt servo | PTC2 | |
| Joystick X / Y | PTB0 / PTB1 | power the joystick from 3V3 |
| Joystick button | PTD5 | to ground |

## Peripherals used
- TPM0: 50 Hz PWM for the servos
- TPM1: input capture interrupt measures the echo pulse
- ADC0: joystick, PORTD interrupt: button, SysTick: 1 ms time base
- UART0: telemetry `R,pan,tilt,cm,mode` at 115200 baud

Own startup code and linker script, including the KL25Z flash configuration field.

## Build and run
The turret logic is covered by tests on the PC, and CI builds the firmware on every push.

```sh
sh fetch_headers.sh     # vendor headers
make                    # radar.srec (needs arm-none-eabi-gcc)
make test               # logic tests on the PC
```
Copy `radar.srec` to the board's USB drive (OpenSDA mass storage firmware), then `python pc/radar.py COMx` for the live radar screen.

Simulated run: `make sim && ./sim | python pc/radar.py - radar.png`

## Limits
- One ultrasonic sensor has a wide beam, so angles are approximate and the lock tends to sit on the edge of an object.
- Tilt is manual only.
