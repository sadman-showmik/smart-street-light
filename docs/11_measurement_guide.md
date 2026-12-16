# 11. Bench session: collect every number the report needs

About **90 minutes**. You need: the board and parts, a PC with Chrome or Edge, a
multimeter (mA range) and a USB charger. Save every downloaded file into `data/`.

## 0. Prepare (10 min)

1. Wire as in the README. LDR on **A0**, PIR OUT on **D2**. Point the LDR **away** from the LED.
2. Upload `firmware/StreetLight/StreetLight.ino` (board: Arduino Uno). Close the Serial Monitor.
3. Open `dashboard/StreetLight_Dashboard.html` in Chrome/Edge → **Connect to board**.
4. Wait for the state to leave **WARMUP** (60 s). → Test **T9**: the LED stayed off.

## 1. Sensor and noise (10 min) → T1, T2

1. Note the **raw** ADC values (under "Ambient") with: LDR covered, room light, phone flashlight. → T1
2. Put the setup somewhere the light is steady (don't move, no shadows).
   Click **Noise test (30 s)**. `noise.csv` downloads automatically.
   The page shows the mean, the standard deviation and the reduction. → T2

## 2. Recorded run (15 min) → T3–T8, T10, T11, T17

Click **Start recording**, then do the following, in this order, without stopping:

| Step | Do | Checks |
|---|---|---|
| a | 60 s bright, wave at the PIR now and then | T10: LED never on |
| b | Cover the LDR, keep still for 20 s | DARK_WAIT, LED off |
| c | Wave at the PIR | T6: LED on at once |
| d | Keep still 40 s | T7: HOLD, then off after ~30 s |
| e | Wave again, then shine the flashlight on the LDR | T8: off within ~4 s |
| f | **Slow dusk**: over 30–60 s slowly move a hand/paper over the LDR so the reading crosses 850–900 gradually, with occasional motion | T3/T4: compare switchings |
| g | Dark, wave so the LED is on, leave it on 2 min, keep waving now and then | T11: reading stays below 900 |
| h | Let it run to at least **10 minutes** in total | T17, T12 |

During the run, click **Latency test (20 pings)** once. → T13

Click **Stop recording** → **Download run.csv**, then **Download comms.csv**.
Write down the Communication panel: lines OK, checksum errors, lost lines. → T12

## 3. Commands (3 min) → T15

Type in the Serial Monitor instead, or use the dashboard's settings: price 20 → Set,
power 50 → Set, Reset counters, and untick then tick "CPU idle sleep". Check that the
event log confirms each one.

## 4. Current measurements (20 min) → T16

Put the multimeter (mA) **in series with the board's 5 V supply** (USB power meter, or a
USB cable with the red wire through the meter). Write down the meter model.

| # | Set-up | Record |
|---|---|---|
| M1 | Bright light on the LDR (LED off), dashboard: **untick** "CPU idle sleep" | mA |
| M2 | Same, **tick** "CPU idle sleep" | mA |
| M3 | Cover the LDR + wave (LED **on**), sleep ticked | mA |
| M4 | LED off again, sleep ticked (repeat of M2) | mA |

Wait about 10 s at each step for a stable reading. If the reading jumps, note the range.

## 5. Without the PC (5 min) → T14, T18

Power the board from a USB charger instead of the PC. Repeat steps 2c–2e and check the
LED behaves the same. Press RESET while the LED is on: it goes off and WARMUP starts. → T18

## 6. Analyse (10 min)

```bash
pip install numpy matplotlib
python analysis/analyze.py all data/noise.csv data/run.csv --awake M1 --asleep M2 --led-on M3 --led-off M4 --battery 2000
```

Copy the tables from `results/results.md` into `docs/05_filtering.md`,
`docs/06_communication.md`, `docs/07_energy.md` and the report, and fill in
`docs/08_test_plan.md`. Add the two plots to the report.

## 7. Evidence checklist

- [ ] `data/noise.csv`, `data/run.csv`, `data/comms.csv`
- [ ] `results/results.md`, `results/noise_raw_vs_filtered.png`, `results/run_timeline.png`
- [ ] M1–M4 written down, with the meter model
- [ ] Photos: wiring, LED on in the dark, meter connected
- [ ] Short video of the demo (backup for the presentation)
- [ ] Test plan filled in
