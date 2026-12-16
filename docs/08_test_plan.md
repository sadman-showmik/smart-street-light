# 8. Test plan and results

Fill in **Result** and **Pass/Fail** during the bench session (`11_measurement_guide.md`).
Keep the CSV files and the event log as evidence.

| ID | Requirement | Procedure | Expected | Result | Pass/Fail |
|---|---|---|---|---|---|
| T1 | F1 | Read the raw ADC at three light levels: LDR covered, room light, flashlight | ≈ 760 / 950 / 1010 counts (earlier tests) | | |
| T2 | F1, F6 | Noise test (`n`) at constant room light, 300 samples | raw σ a few counts; filtered σ clearly lower | | |
| T3 | F6 | Hold the light at a level between 850 and 900 for 30 s | decision does not change (no LED flicker) | | |
| T4 | F6 | "Slow dusk": cover the LDR slowly over about 30 s while recording | moving average + hysteresis changes fewer times than raw + single threshold (`analyze.py run`) | | |
| T5 | F2 | Walk past the PIR at 1, 2 and 3 m in daylight | log shows "Motion detected (bright, LED stays OFF)" each time | | |
| T6 | F3, N6 | Dark (LDR covered), then wave at the PIR | DARK_WAIT → ON in the same second; LED on | | |
| T7 | F4 | After T6, keep still | ON → HOLD, then HOLD → DARK_WAIT about 30 s later; LED off | | |
| T8 | F5 | LED on, then shine a light on the LDR | LED off within about 4 s (filter delay) | | |
| T9 | N4 | Power on with the LDR covered and motion present | LED stays off for 60 s (WARMUP) | | |
| T10 | F3 | Bright light and continuous motion for 60 s | LED never turns on | | |
| T11 | closed loop | Dark + motion, LED on, LDR placed as in the final build, 2 min | reading stays below 900, no on/off oscillation | | |
| T12 | F7, N2 | Record 10 minutes, dashboard Communication panel | about 600 lines, 0 checksum errors, 0 lost lines | | |
| T13 | 6.5 | Latency test (20 pings) | all replies; round trip a few to tens of ms | | |
| T14 | N3 | Close the dashboard / unplug the PC, power the board from a USB charger, repeat T6–T8 | light behaves the same without the PC | | |
| T15 | F8 | Send `p20`, `w50`, `r`, `z0`, `z1`, `xyz` | settings change as logged; `xyz` is ignored | | |
| T16 | N5 | Supply current: `z0` vs `z1` (LED off), LED on vs off | sleep and LED-off currents lower (values in `07_energy.md`) | | |
| T17 | N1, N7 | 10-minute recording: board uptime vs PC time (`analyze.py run`) | rate 1.000 ± 0.01 | | |
| T18 | N4 | Press RESET while the LED is on | LED off immediately, WARMUP again | | |

## Summary

| Passed | Failed | Not run |
|---|---|---|
| **TODO** | **TODO** | **TODO** |
