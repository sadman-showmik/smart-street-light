# 1. Requirements

## 1.1 Problem

Conventional street lights stay on all night at full power, including when nobody is
on the street. The system should provide light only when it is needed, and make the
light's on-time and energy cost visible.

## 1.2 Functional requirements

| ID | Requirement | Verified by |
|---|---|---|
| F1 | Measure ambient light with an LDR on an ADC input, once per second | T1, T2 |
| F2 | Detect people with a PIR motion sensor | T5 |
| F3 | Turn the LED **on only when it is dark AND motion is detected** | T6, T10 |
| F4 | Keep the LED on for 30 s after the last motion | T7 |
| F5 | Turn the LED off immediately when it becomes bright | T8 |
| F6 | Filter the light reading so noise cannot make the light flicker | T3, T4 |
| F7 | Report state, readings, on-time, energy and cost to a PC once per second | T12 |
| F8 | Accept commands from the PC: reset, price, lamp power, sleep on/off, noise test, echo | T15 |
| F9 | Show the data on a local dashboard with on-time, cost and savings | T12 |

## 1.3 Non-functional requirements

| ID | Requirement | Verified by |
|---|---|---|
| N1 | At least one important function written at register level (ADC, GPIO, Timer1, interrupts, sleep, PRR) | `03_firmware_registers.md`, T17 |
| N2 | Detect corrupted and lost messages (checksum and sequence number) | T12 |
| N3 | Keep working when the PC or dashboard is disconnected | T14 |
| N4 | Safe state: LED off at start-up, during PIR warm-up and on reset | T9, T18 |
| N5 | Deliberate energy strategy with a stated, measured effect | T16, `07_energy.md` |
| N6 | Reaction to motion in the dark in less than 0.2 s | T6 |
| N7 | Time base accurate to better than 1 % (on-time counting) | T17 |

## 1.4 Constraints

- Hardware: Keyestudio PLUS (ATmega328P, 16 MHz, 5 V, no Wi-Fi on board), LDR, HC-SR501 PIR, LED.
- Communication: USB-serial only (no wireless module available).
- The LED stands in for a street-light load; energy and cost are scaled with a
  configurable lamp power (default 100 W).

## 1.5 Minimum viable system and extensions

| Level | Content | Status |
|---|---|---|
| Minimum viable system | LDR → filter → hysteresis → LED, UART status | done (proof of concept) |
| Core system | + PIR, dark AND motion state machine, sleep, checksummed protocol | firmware done, **to be tested** |
| Extensions | Local web dashboard, cost tracking, live spot price, PIR savings | done, **to be tested** |
| Future work | Wi-Fi module (ESP8266/ESP32), PWM dimming, fault detection, EEPROM totals | not started |
