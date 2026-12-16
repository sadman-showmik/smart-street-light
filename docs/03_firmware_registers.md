# 3. Bare-metal firmware: registers

All register work is in `firmware/StreetLight/StreetLight.ino`. The Arduino core is
used only for `Serial` (UART driver) and `setup()/loop()`. `analogRead`, `digitalWrite`,
`pinMode`, `millis` and `delay` are **not** used. Bit names and addresses are from the
ATmega328P datasheet.

## 3.1 Register table

| Peripheral | Register | Value written | Bits set and why |
|---|---|---|---|
| ADC | `ADMUX` | `0x40` | REFS1:0 = 01 → AVcc (5 V) reference, matching the 5 V LDR divider. ADLAR = 0 → right-adjusted 10-bit result in ADCL/ADCH (read as `ADC`). MUX3:0 = 0000 → channel ADC0 = A0 |
| ADC | `ADCSRA` | `0x87`, then `0xC7` | ADEN = 1 → ADC on. ADPS2:0 = 111 → clock 16 MHz / 128 = 125 kHz, inside the 50–200 kHz range needed for full 10-bit accuracy. ADSC = 1 (`0xC7`) starts one conversion; the code waits until hardware clears ADSC |
| ADC | `ADCSRA` | `0x00` after reading | ADEN = 0 → ADC switched off between samples (energy). Because it is re-enabled each time, every conversion is a "first conversion": 25 ADC clocks ≈ 200 µs |
| ADC | `DIDR0` | `0x3F` | ADC5D..ADC0D = 1 → digital input buffers off on A0–A5: less leakage current and no noise from the analog voltage on a digital input |
| GPIO | `DDRB` | bit DDB0 = 1 | PB0 (D8) is an output for the LED |
| GPIO | `PORTB` | bit PORTB0 | 1 = LED on, 0 = LED off. Cleared first in `setup()` → safe state |
| GPIO | `DDRD`, `PORTD` | DDD2 = 0, PORTD2 = 0 | PD2 (D2) is an input, internal pull-up off (the PIR actively drives the line) |
| GPIO | `PIND` | read bit PIND2 | current PIR output level |
| Timer1 | `TCCR1A` | `0x00` | no output-compare pins, WGM11:10 = 00 |
| Timer1 | `TCCR1B` | `0x0B` | WGM12 = 1 → mode 4, CTC with TOP = OCR1A. CS12:0 = 011 → prescaler 64 → 250 kHz timer clock |
| Timer1 | `OCR1A` | `24999` | f = 16 MHz / (64 × (1 + 24999)) = **10.000 Hz** → 100 ms tick |
| Timer1 | `TIMSK1` | `0x02` | OCIE1A = 1 → interrupt `TIMER1_COMPA_vect` at every compare match |
| Ext. interrupt | `PCICR` | bit PCIE2 = 1 | enables pin-change interrupt group 2 (pins PD0–PD7) |
| Ext. interrupt | `PCMSK2` | bit PCINT18 = 1 | only PD2 (D2) triggers `PCINT2_vect` → the PIR wakes the CPU on every change |
| Sleep | `SMCR` | `0x01` before `SLEEP`, `0x00` after | SM2:0 = 000 → **idle** mode (CPU clock stopped; Timer1, UART and pin-change logic keep running so they can wake it). SE = 1 → sleep enabled only around the SLEEP instruction, as the datasheet recommends |
| Power | `PRR` | `0xE4` | PRTWI, PRTIM2, PRTIM0, PRSPI = 1 → clocks to I2C, Timer2, Timer0 and SPI stopped. PRTIM1, PRUSART0, PRADC = 0 → Timer1, UART and ADC stay powered |
| Power | `TIMSK0` | `0x00` | the Arduino core's 1 kHz Timer0 overflow interrupt is disabled, so the CPU is not woken 1000 times per second. Consequence: `millis()`/`delay()` are not available, and the firmware keeps time with Timer1 |
| Power | `ACSR` | bit ACD = 1 | analog comparator off (unused) |

## 3.2 Interrupt service routines

```c
ISR(TIMER1_COMPA_vect) { tickFlag = 1; }   // every 100 ms
ISR(PCINT2_vect)       { pirFlag  = 1; }   // PIR output on D2 changed
```

Following guide section 7.2, both ISRs only set a flag. The main loop copies and clears
the flags with interrupts disabled (`cli()` … `sei()`), then does the work: every tick it
counts down the hold timer, and every 10th tick it samples, filters, decides and reports.

## 3.3 Sleep sequence (race-free)

```c
cli();
if (tickFlag || pirFlag || Serial.available()) { sei(); return; }  // work pending: don't sleep
SMCR = (1 << SE);   // idle mode, sleep enabled
sei();              // the instruction after SEI always runs before any interrupt...
sleep_cpu();        // ...so no interrupt can be lost between the check and SLEEP
SMCR = 0;
```

## 3.4 How the behaviour is verified

| Register setup | Verification | Test |
|---|---|---|
| Timer1 10 Hz | board uptime vs PC clock over a 10-minute recording (`analyze.py run` prints the rate in ppm) | T17 |
| ADC channel, reference, prescaler | known light levels give the expected counts (≈ 760 covered, ≈ 950 room, ≈ 1010 flashlight); 300-sample noise test | T1, T2 |
| GPIO output (LED) | LED follows the state machine; the `led` field in the data line matches what is seen | T6–T10 |
| Pin-change interrupt | LED turns on within the same 100 ms tick as motion, even with sleep enabled (event log timestamps) | T6 |
| Sleep + PRR | supply current with `z0` (sleep off) vs `z1` (sleep on), multimeter in series | T16 |
| `DIDR0` | (included in the current measurement; no separate test) | – |

## 3.5 What the Arduino core still does

- `Serial` (HardwareSerial) configures USART0 (UBRR0, UCSR0B/C) and uses the UART RX and
  UDRE interrupts. That part is library code and is **not** claimed as bare-metal work.
- `main()` from the core calls `setup()` once and `loop()` repeatedly.
