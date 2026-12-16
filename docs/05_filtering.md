# 5. Filtering and edge processing

Two methods are combined, both from the table in guide section 7.3.

## 5.1 Moving average (noise)

$$y[n] = \frac{x[n] + x[n-1] + \dots + x[n-7]}{8}$$

- **Why:** the raw LDR reading jitters from electrical noise and from flicker in room
  lighting. Unfiltered, a reading near the threshold would switch the light on and off.
- **Implementation:** a ring buffer of 8 samples and a running sum. Each new sample
  subtracts the oldest value and adds the newest, so the cost does not grow with N.
  The buffer is pre-filled with the first reading at start-up, so there is no start-up
  transient.
- **Cost:**

| Cost | Value |
|---|---|
| Delay | (N − 1) / 2 = **3.5 samples = 3.5 s** at 1 Hz (measured value: `results.md`) |
| Memory | 8 × 2 bytes buffer + 4-byte sum + 1-byte index = 21 bytes of 2048 bytes RAM |
| CPU | one subtraction, one addition, one division by 8 per second (a few µs) |

A delay of a few seconds is harmless for a street light: daylight changes over minutes.
Motion is not filtered, so reaction to people stays instant.

## 5.2 Hysteresis (decision flicker)

| Rule | Value |
|---|---|
| Become DARK | filtered < **850** |
| Become BRIGHT | filtered > **900** |
| Between 850 and 900 | keep the previous decision |

- **Why:** even filtered, a slowly changing light level (dusk) sits near any single
  threshold for a long time, and noise moves it back and forth across the line.
- **Choosing the gap:** the gap must be several times the noise. With the measured raw
  standard deviation σ (noise test), gap / σ is reported in `results.md`. A gap of at
  least 6σ means noise alone practically cannot cross it.

## 5.3 Evidence (filled in from measurements)

> Run the bench session in `11_measurement_guide.md`, then `python analysis/analyze.py all ...`.
> Copy the tables and plots from `results/results.md` here.

| Quantity | Value |
|---|---|
| Raw noise standard deviation (constant light) | **TODO** counts (TODO mV) |
| Filtered noise standard deviation | **TODO** counts |
| Noise reduction | **TODO** % |
| Hysteresis gap / raw σ | **TODO** |
| Dark/bright changes in the slow-dusk test, raw + single threshold 875 | **TODO** |
| … moving average + single threshold 875 | **TODO** |
| … moving average + hysteresis 850/900 (used) | **TODO** |
| Measured filter delay | **TODO** s |

Plots: `results/noise_raw_vs_filtered.png`, `results/run_timeline.png`.

## 5.4 Local data aggregation

The board also aggregates locally: it accumulates on-time, energy (Wh) and cost
on-board, and the energy an LDR-only light would have used. The PC receives totals
once per second instead of having to reconstruct them.
