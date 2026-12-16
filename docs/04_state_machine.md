# 4. Control logic: state machine

## 4.1 Diagram

```mermaid
stateDiagram-v2
  [*] --> WARMUP : power-on (LED off)
  WARMUP --> OFF_BRIGHT : 60 s passed and BRIGHT
  WARMUP --> DARK_WAIT : 60 s passed and DARK
  OFF_BRIGHT --> DARK_WAIT : DARK
  DARK_WAIT --> OFF_BRIGHT : BRIGHT
  DARK_WAIT --> ON : motion
  ON --> HOLD : PIR output low
  ON --> OFF_BRIGHT : BRIGHT
  HOLD --> ON : motion again
  HOLD --> DARK_WAIT : 30 s without motion
  HOLD --> OFF_BRIGHT : BRIGHT
```

**LED on in ON and HOLD only.** In every other state the LED is off.

## 4.2 States

| State | LED | Meaning |
|---|---|---|
| WARMUP | off | first 60 s after power-on; the HC-SR501 output is unreliable while it settles, so it is ignored |
| OFF_BRIGHT | off | filtered light > 900 (or not yet below 850 after being bright) |
| DARK_WAIT | off | dark, nobody detected: the street stays unlit (energy saving) |
| ON | on | dark and the PIR output is high |
| HOLD | on | dark, PIR output went low; the hold timer counts down 30 s (300 ticks) |

## 4.3 Events

| Event | Source | Definition |
|---|---|---|
| DARK | filtered LDR | filtered < 850 (stays DARK until filtered > 900) |
| BRIGHT | filtered LDR | filtered > 900 (stays BRIGHT until filtered < 850) |
| motion | PIR | PIND2 = 1, read on every tick and on every pin-change interrupt |
| 30 s without motion | hold timer | `holdTicks` reaches 0 (decremented every 100 ms tick in HOLD) |
| 60 s passed | uptime | `uptimeS ≥ 60` |

## 4.4 Safe state

The LED is **off** at power-on (PORTB0 cleared before anything else), during WARMUP, after
a reset, and whenever it is bright. If the PC link fails the state machine keeps
running unchanged; commands can only change settings (price, power, sleep), never force
the LED on.

## 4.5 Firmware structure

```mermaid
flowchart TB
  subgraph ISR["Interrupts (short)"]
    T1["TIMER1_COMPA: tickFlag = 1"]
    P2["PCINT2: pirFlag = 1"]
    RX["UART RX (Arduino core): store byte"]
  end
  subgraph LOOP["Main loop"]
    A["read commands"] --> B["copy + clear flags (cli/sei)"]
    B --> C{"tick?"}
    C -- yes --> D["hold timer −1<br/>noise test sample"]
    D --> E{"10th tick?"}
    E -- yes --> F["ADC sample → moving average → hysteresis<br/>energy accounting → state machine → data line"]
    C -- "no, PIR edge" --> G["state machine (instant reaction)"]
    E -- no --> H
    F --> H["idle sleep until next interrupt"]
    G --> H
    H --> A
  end
  T1 -. wakes .-> H
  P2 -. wakes .-> H
  RX -. wakes .-> H
```

There are no blocking delays. The only busy wait is the ≈ 200 µs ADC conversion once
per second.
