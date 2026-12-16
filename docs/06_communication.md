# 6. Communication

## 6.1 Choice: UART over USB

| Option | Suitable? | Reason |
|---|---|---|
| **UART (chosen)** | yes | built into the ATmega328P, already connected to the board's USB bridge, no extra hardware, a browser can read it directly (Web Serial API) |
| Wi-Fi | not now | the Keyestudio PLUS has no Wi-Fi module; needs an external ESP8266/ESP32 and uses much more energy (guide 7.4) |
| BLE | not now | needs an extra module |
| I2C / SPI | no | meant for chips on the same board, not for a link to a PC |

Settings: **9600 baud, 8 data bits, no parity, 1 stop bit**. That is 10 bits per byte, so
the link carries at most 960 bytes/s.

## 6.2 Message formats

Every machine-readable line ends with `*` and a two-digit hexadecimal checksum, then `\n`.

**Checksum:** XOR of every character from the first letter up to, but not including, `*`
(the same idea as NMEA GPS sentences). The dashboard recomputes it and rejects the line
if it differs.

### Data line (board → PC, once per second)

Example: `D,213,1,0,950,950,0,1,5,55,3,214,1.52778,0.018333,4.49999,0.054000,12.000,100.000,0*42`

| # | Field | Unit / values |
|---|---|---|
| 0 | `D` | line type |
| 1 | seq | sequence number, +1 per data line (detects lost lines) |
| 2 | state | 0 WARMUP, 1 OFF_BRIGHT, 2 DARK_WAIT, 3 ON, 4 HOLD |
| 3 | led | 0 / 1 |
| 4 | raw | ADC counts 0–1023 |
| 5 | filtered | ADC counts (moving average) |
| 6 | dark | 0 / 1 (after hysteresis) |
| 7 | pir | PIR output 0 / 1 |
| 8 | session | s, current or last on-period |
| 9 | total | s, total on-time |
| 10 | switch_ons | count |
| 11 | uptime | s since power-on (Timer1) |
| 12 | energy | Wh used by the lamp |
| 13 | cost | cents |
| 14 | dark_energy | Wh an LDR-only light would have used |
| 15 | dark_cost | cents, LDR-only |
| 16 | price | c/kWh |
| 17 | power | W lamp power |
| 18 | sleep | 0 / 1 |

Size: ≈ 87 bytes → ≈ 91 ms on the wire → about **9 % of the link capacity** at one line per second.

### Other lines

| Line | Direction | Example | Purpose |
|---|---|---|---|
| `N,index,raw,filtered*CS` | board → PC | `N,0,950,950*52` | noise test, 300 lines at 10 Hz |
| `E,id*CS` | board → PC | `E,42*6F` | echo reply for latency measurement |
| `[hh:mm:ss] text` | board → PC | `[00:02:11] DARK_WAIT -> ON | ADC 760` | human-readable events (log) |
| commands | PC → board | `p12.5\n` | see README; max 23 characters, unknown commands ignored |

## 6.3 Data flow (sequence diagram)

```mermaid
sequenceDiagram
  participant T as Timer1 ISR
  participant M as Main loop (ATmega)
  participant U as UART / USB bridge
  participant D as Dashboard (browser)
  T->>M: tickFlag (every 100 ms)
  Note over M: 10th tick: ADC, filter, hysteresis, state machine
  M->>U: "D,seq,...*CS\n" (≈ 91 ms at 9600 baud)
  U->>D: bytes over USB
  Note over D: split lines, verify checksum, check seq, update page
  D->>U: "e1003\n" (latency test)
  U->>M: RX interrupt wakes the CPU
  M->>U: "E,1003*CS\n"
  U->>D: echo
  Note over D: round-trip time = now − send time
```

## 6.4 Behaviour when the link fails

| Failure | What happens |
|---|---|
| PC/dashboard disconnected or closed | the board keeps controlling the light; data lines are simply not read. Nothing on the board depends on the PC |
| Corrupted line (noise, partial line after connecting) | checksum fails → the dashboard rejects it and counts a checksum error |
| Lost line | gap in the sequence number → the dashboard counts lost lines |
| Garbage command | ignored; the command buffer is limited to 23 characters |
| Opening the port | the Uno resets (USB DTR line), counters restart from zero. This is documented, not hidden |

## 6.5 Measured behaviour (fill in)

Use the dashboard's **Communication quality** panel and **Latency test** during a
10-minute recording, then click **Download comms.csv**.

| Quantity | Value |
|---|---|
| Data lines received in 10 min | **TODO** (expected ≈ 600) |
| Checksum errors | **TODO** |
| Lost lines (sequence gaps) | **TODO** |
| Line rate | **TODO** lines/s (expected 1.00) |
| Round-trip latency, 20 pings | min **TODO** / mean **TODO** / max **TODO** ms |

The round trip includes USB polling and browser scheduling, not only the UART time
(≈ 6 bytes each way ≈ 6 ms).

## 6.6 Limitations

- Range: USB cable length only. A real installation would need RS-485, LoRa or Wi-Fi.
- Two devices only (point-to-point).
- 9600 baud limits the data rate. Higher rates are possible, but not needed at 1 line/s.
