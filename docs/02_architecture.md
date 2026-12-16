# 2. System architecture

## 2.1 Physical process

The system controls the **illumination of a street** (modelled by an LED). Two physical
quantities are sensed:

- **Ambient light**: the LDR's resistance falls as light increases. In a divider with a
  10 kΩ resistor to GND, a brighter scene gives a higher voltage on A0, so a higher ADC
  value. Measured: finger covering ≈ 760, room light ≈ 950, flashlight ≈ 1010 counts.
- **Presence of people**: the PIR sensor detects the change in infrared radiation
  caused by a warm body moving through its field of view.

The actuator (LED) changes the environment: the street becomes lit. That new state is
sensed again by the LDR, which closes the loop (section 2.5).

## 2.2 Block diagram

```mermaid
flowchart LR
  ENV["Environment<br/>ambient light, people"]
  LDR["LDR + 10 kΩ divider<br/>analog 0–5 V"]
  PIR["PIR HC-SR501<br/>digital 0 / 3.3 V"]
  subgraph MCU["ATmega328P (bare-metal firmware)"]
    ADC["ADC<br/>1 sample/s"]
    FILT["Moving average N=8"]
    HYS["Hysteresis 850 / 900"]
    SM["State machine<br/>dark AND motion"]
    TIM["Timer1 10 Hz ISR"]
    PCI["Pin-change ISR (D2)"]
    PWR["Idle sleep, PRR"]
  end
  LED["LED + 330 Ω<br/>D8"]
  UART["UART 9600 8N1<br/>USB bridge"]
  PC["Local web dashboard<br/>(Chrome / Edge)"]

  ENV -->|light| LDR -->|voltage| ADC --> FILT --> HYS -->|dark/bright| SM
  ENV -->|motion| PIR -->|level| PCI --> SM
  TIM -->|tick| SM
  SM -->|on/off| LED -->|light| ENV
  SM -->|data line 1/s| UART -->|USB| PC
  PC -->|commands| UART --> SM
```

Solid arrows are data flow. The control flow (who triggers what) is: **Timer1 interrupt
every 100 ms** → main loop runs the 1-second step (sample, filter, decide, report) →
CPU sleeps until the next interrupt. A **pin-change interrupt on D2** wakes the CPU
immediately when the PIR output changes, so the light reacts to motion without waiting
for the next tick.

## 2.3 Time-critical and non-time-critical work

| Work | Where | Timing |
|---|---|---|
| Timer tick, PIR edge flag | ISRs (a few instructions) | immediate |
| Motion → LED on | main loop after PCINT wake | < 1 ms after the PIR output changes |
| ADC sample, filter, hysteresis, energy accounting | main loop, every 10th tick | 1 Hz |
| Data line to PC | main loop | 1 Hz, ≈ 90 ms of UART time |
| Commands from PC | main loop, woken by UART RX interrupt | on demand |
| Dashboard drawing, CSV export, spot price | PC (browser) | not time-critical |

## 2.4 Interface table

| # | From → To | Signal | Physical form | Unit / range | Rate | Notes |
|---|---|---|---|---|---|---|
| I1 | LDR divider → ATmega A0 (PC0) | ambient light | analog voltage | 0–5 V → 0–1023 counts (LSB 4.88 mV) | 1 Hz (10 Hz in noise test) | AVcc reference, digital buffer disabled |
| I2 | PIR OUT → ATmega D2 (PD2) | motion | digital | LOW / HIGH (HC-SR501 drives about 3.3 V; ATmega HIGH threshold at 5 V is 3.0 V) | event, pin-change interrupt | no pull-up |
| I3 | ATmega D8 (PB0) → LED | light on/off | digital output | 0 / 5 V, ≈ 9 mA estimated | on state change | 330 Ω series resistor |
| I4 | ATmega TX → PC | data line `D,...*CS` | UART 9600 8N1 via USB bridge | ASCII, ≈ 87 bytes | 1 Hz | checksum + sequence number |
| I5 | ATmega TX → PC | events `[hh:mm:ss] ...`, noise `N,...`, echo `E,...` | UART | ASCII | on event | |
| I6 | PC → ATmega RX | commands (`r`, `p12.5`, `w100`, `z0`, `n`, `e<id>`, `s`, `h`) | UART | ASCII line ending `\n` | on demand | max 23 characters |
| I7 | Timer1 → CPU | tick | internal interrupt | 10 Hz | 10 Hz | CTC, OCR1A = 24999 |
| I8 | Spot-price API → dashboard | electricity price | HTTPS JSON (optional) | c/kWh | every 15 min | forwarded to the board as `p<value>` |

## 2.5 The closed loop and self-illumination

The LED lights the scene that the LDR is measuring. If the LED's own light reaches the
LDR, switching the LED on can raise the reading above 900 → BRIGHT → LED off → reading
falls → DARK → LED on again: an oscillation.

Prevention:
1. **Mechanical**: the LDR faces away from the LED (or sits in a short tube) so it sees
   ambient light, not the lamp, as real street-light photocells do.
2. **Hysteresis**: the 50-count gap between 850 and 900 absorbs a small rise from stray LED light.
3. **Test T11** checks it: with the LED on in the dark, the reading must stay below 900.

## 2.6 Hardware notes

- The LED (≈ 9 mA) is driven directly from a GPIO pin (limit 40 mA, recommended ≤ 20 mA).
  A real lamp would need a transistor or MOSFET driver (guide section 7.6).
- The board has **no** ESP8266. Wi-Fi is future work (an external ESP8266/ESP32 module).
- Pins D0/D1 are the USB-serial link and must stay free.
