# Smart Automatic Street Light

A cyber-physical street-light prototype for the Cyber-Physical Systems course.
The light turns **on only when it is dark AND someone is moving nearby**, stays on
30 s after the last movement, and reports its state, on-time, energy and cost to a
local web dashboard over USB.

```
 Environment ──► LDR (A0) ──┐
 (light, people)            ├─► ATmega328P ──► LED (D8) ──► light on the street
             PIR (D2) ──────┘   filter, hysteresis,           │
                                state machine, sleep          ▼
                                     │ UART 9600 (USB)   environment changes
                                     ▼
                           Local web dashboard (PC)
```

## What is in this repository

| Folder / file | Contents |
|---|---|
| `firmware/StreetLight/StreetLight.ino` | Final firmware (Arduino Uno / Keyestudio PLUS, ATmega328P) |
| `dashboard/StreetLight_Dashboard.html` | Local web dashboard (Chrome / Edge, Web Serial), with measurement tools |
| `analysis/analyze.py` | Turns recorded data into plots and tables for the report |
| `docs/` | Requirements, architecture, registers, state machine, filtering, communication, energy, tests, risks, debugging log |
| `docs/11_measurement_guide.md` | **Step-by-step bench session to collect every number the report needs** |
| `TEAM.md`, `HOURS.md`, `CONTRIBUTIONS.md` | Team agreement, hours log, contribution statement |

## Hardware

| Part | Connection |
|---|---|
| Keyestudio PLUS (Arduino Uno compatible, ATmega328P 16 MHz) | USB-C to PC |
| LDR + 10 kΩ divider | LDR 5V → A0, 10 kΩ A0 → GND |
| LED + 330 Ω | D8 → 330 Ω → LED anode, cathode → GND |
| PIR HC-SR501 | VCC → 5V, GND → GND, OUT → D2 |

Voltage switch on the board: **5V**. Point the LDR away from the LED (see `docs/02_architecture.md`, closed loop).

## Build and run

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Open `firmware/StreetLight/StreetLight.ino`, choose **Tools → Board → Arduino Uno** and the board's COM port, click **Upload**.
3. **Close the Serial Monitor** (only one program can use the COM port).
4. Open `dashboard/StreetLight_Dashboard.html` in **Chrome or Edge**, click **Connect to board**, choose the COM port.
5. Wait 60 s (PIR warm-up, LED stays off). Cover the LDR and wave a hand at the PIR: the LED turns on.

No board? Click **Demo mode** on the dashboard (simulated data, same protocol).

### Serial commands (dashboard buttons, or Serial Monitor at 9600 baud, line ending "Newline")

| Command | Action |
|---|---|
| `s` | summary line |
| `r` | reset on-time, energy and cost counters |
| `n` | noise test: 300 raw samples at 10 Hz |
| `p12.5` | electricity price 12.5 c/kWh |
| `w100` | lamp power 100 W (the breadboard LED is about 0.045 W) |
| `z0` / `z1` | CPU idle sleep off / on (for current measurements) |
| `e<id>` | echo (latency test) |
| `h` | help |

### Analysis

```bash
pip install numpy matplotlib
python analysis/analyze.py all noise.csv run.csv --awake <mA> --asleep <mA> --led-on <mA> --led-off <mA>
```
Writes plots and `results/results.md`.

## How the requirements are met

| Course requirement | Where |
|---|---|
| Sensor | LDR (analog) + PIR (digital) – `docs/02_architecture.md` |
| Actuator with control logic | LED, 5-state machine – `docs/04_state_machine.md` |
| Communication | UART 9600 8N1, checksum + sequence number – `docs/06_communication.md` |
| Edge processing | moving average (N = 8) + hysteresis 850/900 – `docs/05_filtering.md` |
| Energy efficiency | idle sleep, Timer0/I2C/SPI/Timer2 clocks off, ADC off between reads, 1 Hz sampling, PIR-gated LED – `docs/07_energy.md` |
| Bare-metal firmware | ADC, GPIO, Timer1 interrupt, pin-change interrupt, sleep, PRR – `docs/03_firmware_registers.md` |
| Testing | `docs/08_test_plan.md` |

## Team

See `TEAM.md`.
