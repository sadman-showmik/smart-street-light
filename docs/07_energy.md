# 7. Energy efficiency

## 7.1 Strategies used

| # | Strategy (guide 4.4) | Implementation | Expected effect |
|---|---|---|---|
| E1 | **Actuator optimisation**: switch the actuator off when not needed | LED only when dark AND motion, 30 s hold | the largest saving: lamp energy scales with on-time. Measured as LDR-only vs LDR + PIR on-time |
| E2 | **Sleep mode** | CPU in idle sleep between interrupts (10 Hz tick, PIR edge, UART byte) | lower MCU current; measured with `z0` / `z1` |
| E3 | **Disabling unused peripherals** | PRR: I2C, SPI, Timer0, Timer2 clocks off; analog comparator off; digital input buffers off on A0–A5 | small current reduction (included in E2's measurement) |
| E4 | **Disabling a peripheral between uses** | ADC enabled for ≈ 200 µs per second, otherwise off | ADC current only 0.02 % of the time |
| E5 | **Reduced sampling rate** | light sampled at 1 Hz (light changes over minutes) | fewer conversions and wake-ups |
| E6 | **No wasted wake-ups** | Arduino's 1 kHz Timer0 interrupt disabled; own 10 Hz Timer1 tick | CPU wakes 10 times per second instead of 1000 |

## 7.2 Estimate (before measuring)

LED current from Ohm's law, assuming a red LED forward voltage of about 2.0 V:

I_LED = (5 V − 2.0 V) / 330 Ω ≈ **9.1 mA** → P = 5 V × 9.1 mA ≈ **45 mW** *(estimate)*

The board itself (USB-serial chip, voltage regulator, power LED) draws current all the
time that the firmware cannot switch off. Idle sleep therefore reduces only the
ATmega328P's share. This is a limitation of a development board, not of the method;
a battery node would use a bare microcontroller and power-down sleep.

## 7.3 Measurement method

Multimeter in **series with the 5 V supply** (USB power meter or a cut USB cable, mA range).
State the meter model and its accuracy in the report.

| # | Condition | How to set it | Measured current |
|---|---|---|---|
| M1 | LED off, sleep **off** | bright light on the LDR, command `z0` | **TODO** mA |
| M2 | LED off, sleep **on** | bright light, command `z1` | **TODO** mA |
| M3 | LED on, sleep on | dark + wave at the PIR, `z1` | **TODO** mA |
| M4 | LED off, sleep on | (= M2) | **TODO** mA |

Derived:
- Saved by idle sleep = M1 − M2
- LED share = M3 − M4

Then run:
```bash
python analysis/analyze.py all noise.csv run.csv --awake M1 --asleep M2 --led-on M3 --led-off M4 --battery 2000
```

## 7.4 Average current and savings (guide 7.5 formula)

I_avg = I_base + I_LED × f_on

where f_on is the fraction of time the LED is on. The recorded run gives f_on for
LDR + PIR, and the fraction of time it was dark (what an LDR-only light would use).

| Case | f_on | I_avg | Battery life (2000 mAh) |
|---|---|---|---|
| LDR only (on whenever dark) | **TODO** | **TODO** mA | **TODO** h |
| LDR + PIR (this design) | **TODO** | **TODO** mA | **TODO** h |

### Scaled to a real street lamp

The dashboard scales the measured on-time to a lamp power (default 100 W, a typical LED
street lamp). For each second on, E += P × 1 s and cost += E × price. With the PIR, the
on-time saving (E1) applies directly to the lamp's energy. From the recording:

| Quantity | Value |
|---|---|
| Energy, LDR only | **TODO** Wh |
| Energy, LDR + PIR | **TODO** Wh |
| Saved | **TODO** Wh (**TODO** %) |

The real saving depends on how often people pass. On a quiet street at night the light
may be off most of the time, while a busy street gives a smaller saving.
