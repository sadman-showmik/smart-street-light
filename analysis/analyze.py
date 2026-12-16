#!/usr/bin/env python3
"""
Smart Automatic Street Light - analysis of recorded data for the report.

Uses the CSV files downloaded from the local dashboard:
  noise.csv  (button "Noise test")      -> noise statistics + raw vs filtered plot
  run.csv    (button "Start recording") -> time plot, switching count with and
                                           without hysteresis, filter delay,
                                           on-time saved by the PIR
and your multimeter readings for the energy calculation.

Usage
  python analyze.py noise noise.csv
  python analyze.py run run.csv
  python analyze.py energy --awake 45.0 --asleep 38.0 --led-on 54.0 --led-off 45.0 --on-fraction 0.25
  python analyze.py all noise.csv run.csv --awake ... (everything in one go)

Results (PNG plots and results.md with tables to paste into the report)
are written to the folder given by --out (default: results/).

Requires: Python 3.8+, numpy, matplotlib   (pip install numpy matplotlib)
"""
import argparse
import csv
import os
import sys

import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

DARK, BRIGHT = 850, 900            # firmware thresholds
MID = (DARK + BRIGHT) / 2          # single threshold used for comparison
N = 8                              # moving-average window
VREF, BITS = 5.0, 10
LSB_MV = VREF / 2 ** BITS * 1000   # 4.88 mV
STATES = ["WARMUP", "OFF_BRIGHT", "DARK_WAIT", "ON", "HOLD"]

C_RAW, C_FILT, C_DARK, C_BRIGHT, C_LED = "#8A99A6", "#00A396", "#E0A030", "#5B6B78", "#FFE3A3"


def read_csv(path):
    with open(path, newline="") as f:
        rows = list(csv.DictReader(f))
    if not rows:
        sys.exit(f"{path}: no data rows")
    return {k: np.array([float(r[k]) for r in rows]) for k in rows[0]}


def style(ax):
    ax.spines[["top", "right"]].set_visible(False)
    ax.grid(axis="y", color="#E3E8EC", linewidth=0.8)
    ax.set_axisbelow(True)


def md_table(header, rows):
    out = "| " + " | ".join(header) + " |\n| " + " | ".join("---" for _ in header) + " |\n"
    for r in rows:
        out += "| " + " | ".join(str(c) for c in r) + " |\n"
    return out


def moving_average(x, n=N):
    """Same as the firmware: window pre-filled with the first sample, integer division."""
    buf = [x[0]] * n
    out = []
    for v in x:
        buf.pop(0); buf.append(v)
        out.append(int(sum(buf)) // n)
    return np.array(out)


def count_toggles(values, low, high):
    """Number of DARK<->BRIGHT changes using thresholds low/high (low == high -> no hysteresis)."""
    dark = values[0] < low
    n = 0
    for v in values[1:]:
        if not dark and v < low:
            dark, n = True, n + 1
        elif dark and v > high:
            dark, n = False, n + 1
    return n


# ---------------------------------------------------------------- noise
def analyse_noise(path, out):
    d = read_csv(path)
    raw, filt = d["raw"], d["filtered"]
    t = d["index"] / 10.0                      # 10 Hz
    f_ok = filt[N:]                            # skip the filter fill-up
    rs, fs = raw.std(ddof=1), f_ok.std(ddof=1)

    fig, ax = plt.subplots(figsize=(9, 3.6), dpi=150)
    ax.plot(t, raw, color=C_RAW, lw=1, label="raw ADC")
    ax.plot(t, filt, color=C_FILT, lw=2.2, label=f"moving average (N = {N})")
    ax.set_xlabel("time (s)"); ax.set_ylabel("ADC counts")
    ax.set_title("LDR noise at constant light: raw vs filtered", loc="left", fontsize=12)
    ax.legend(frameon=False, loc="upper right"); style(ax)
    fig.tight_layout(); fig.savefig(os.path.join(out, "noise_raw_vs_filtered.png")); plt.close(fig)

    rows = [
        ["raw", f"{raw.mean():.1f}", f"{rs:.2f}", f"{rs * LSB_MV:.1f}", f"{raw.min():.0f}–{raw.max():.0f}"],
        ["filtered", f"{f_ok.mean():.1f}", f"{fs:.2f}", f"{fs * LSB_MV:.1f}", f"{f_ok.min():.0f}–{f_ok.max():.0f}"],
    ]
    red = (1 - fs / rs) * 100 if rs > 0 else 0
    gap = BRIGHT - DARK
    txt = "## Noise characterisation\n\n"
    txt += f"{len(raw)} samples at 10 Hz with constant light ({len(raw) / 10:.0f} s). ADC step (LSB) = {LSB_MV:.2f} mV.\n\n"
    txt += md_table(["signal", "mean (counts)", "std dev (counts)", "std dev (mV)", "min–max"], rows)
    txt += f"\n- Moving average reduces the noise standard deviation from **{rs:.2f} to {fs:.2f} counts ({red:.0f} % lower)**.\n"
    txt += f"- Hysteresis gap = {gap} counts = **{gap / rs:.1f} × the raw standard deviation**" if rs > 0 else "- Raw noise is zero"
    txt += " – noise alone cannot make the decision flicker.\n" if rs > 0 and gap / rs >= 6 else "\n"
    txt += f"- Filter cost: delay ≈ (N−1)/2 = {(N - 1) / 2:.1f} samples ({(N - 1) / 2:.1f} s at 1 Hz), memory {N} × 2 bytes + 4-byte sum, "
    txt += "one add, one subtract and one divide by 8 per sample.\n\n![noise](noise_raw_vs_filtered.png)\n"
    return txt


# ---------------------------------------------------------------- run
def analyse_run(path, out):
    d = read_csv(path)
    t = d["uptime_s"] - d["uptime_s"][0]
    raw, filt, led, pir = d["raw"], d["filtered"], d["led"], d["pir"]

    fig, ax = plt.subplots(figsize=(10, 4), dpi=150)
    on = led > 0.5
    for i in np.where(on)[0]:
        ax.axvspan(t[i] - 0.5, t[i] + 0.5, color=C_LED, lw=0)
    ax.plot(t, raw, color=C_RAW, lw=1, label="raw ADC")
    ax.plot(t, filt, color=C_FILT, lw=2.2, label="filtered (moving average)")
    ax.axhline(DARK, color=C_DARK, ls="--", lw=1.2, label="dark < 850")
    ax.axhline(BRIGHT, color=C_BRIGHT, ls="--", lw=1.2, label="bright > 900")
    pt = t[pir > 0.5]
    ax.plot(pt, np.full(len(pt), min(raw.min(), DARK) - 25), "|", color="#7A4FD0", ms=8, label="PIR motion")
    ax.plot([], [], color=C_LED, lw=8, label="LED on")
    ax.set_xlabel("time (s)"); ax.set_ylabel("ADC counts")
    ax.set_title("Recorded run: light level, motion and LED state", loc="left", fontsize=12)
    ax.legend(frameon=False, ncol=3, fontsize=8, loc="upper center", bbox_to_anchor=(0.5, -0.18))
    style(ax); fig.tight_layout(); fig.savefig(os.path.join(out, "run_timeline.png")); plt.close(fig)

    # switching comparison on the same recorded raw data
    t_raw = count_toggles(raw, MID, MID)
    t_filt = count_toggles(moving_average(raw), MID, MID)
    t_hyst = count_toggles(moving_average(raw), DARK, BRIGHT)

    # measured filter delay at each crossing of the mid threshold
    delays = []
    for i in range(1, len(raw)):
        if (raw[i - 1] - MID) * (raw[i] - MID) < 0:
            direction = np.sign(raw[i] - MID)
            for j in range(i, min(i + 20, len(filt))):
                if np.sign(filt[j] - MID) == direction:
                    delays.append(t[j] - t[i]); break

    # Timer1 accuracy: board seconds (uptime) vs PC clock over the whole run
    pc = d["pc_time_s"]
    timer_txt = ""
    if pc[-1] - pc[0] > 30:
        ratio = (d["uptime_s"][-1] - d["uptime_s"][0]) / (pc[-1] - pc[0])
        timer_txt = (f"\n### Timer1 time base\n\nBoard uptime advanced {d['uptime_s'][-1] - d['uptime_s'][0]:.0f} s while the PC clock "
                     f"advanced {pc[-1] - pc[0]:.1f} s: rate **{ratio:.4f}** ({(ratio - 1) * 1e6:+.0f} ppm). "
                     "This confirms the 10 Hz CTC configuration (16 MHz / 64 / 25000). "
                     "USB and browser delays add up to a few hundred ms of uncertainty at the ends.\n")
    dark_s = int(d["dark"].sum()); on_s = int(on.sum())
    led_switch = int(np.sum(np.diff(led) > 0.5))
    states = [STATES[int(s)] for s in d["state"]]
    seen = sorted(set(states), key=STATES.index)

    txt = "## Recorded run\n\n"
    txt += f"Duration {t[-1]:.0f} s, {len(t)} samples. States visited: {', '.join(seen)}.\n\n"
    txt += "### Effect of filtering and hysteresis on the dark/bright decision\n\n"
    txt += md_table(["decision method (same raw data)", "dark/bright changes"],
                    [[f"raw ADC, single threshold {MID:.0f}", t_raw],
                     [f"moving average, single threshold {MID:.0f}", t_filt],
                     ["moving average + hysteresis 850/900 (used)", t_hyst]])
    if delays:
        txt += f"\nMeasured filter delay at threshold crossings: mean **{np.mean(delays):.1f} s** (min {min(delays):.0f}, max {max(delays):.0f}, {len(delays)} crossings). "
    txt += f"Theory: (N−1)/2 = {(N - 1) / 2:.1f} s. A street light can easily tolerate this.\n\n"
    txt += "### On-time\n\n"
    txt += md_table(["quantity", "value"],
                    [["time it was dark (LDR-only light would be on)", f"{dark_s} s"],
                     ["time the LED was on (LDR + PIR)", f"{on_s} s"],
                     ["on-time saved by the PIR", f"{dark_s - on_s} s ({(1 - on_s / dark_s) * 100:.0f} %)" if dark_s else "n/a (never dark)"],
                     ["LED switch-ons", led_switch]])
    txt += timer_txt
    txt += "\n![run](run_timeline.png)\n"
    return txt, (on_s / len(t) if len(t) else None)


# ---------------------------------------------------------------- energy
def analyse_energy(a, on_fraction, out):
    txt = "## Energy\n\n"
    v = a.voltage
    # LED current from Ohm's law (estimate)
    i_led_calc = (v - a.vf) / a.r_led * 1000
    txt += f"Estimated LED current (Ohm's law): (5 V − {a.vf} V) / {a.r_led:.0f} Ω = **{i_led_calc:.1f} mA** "
    txt += f"→ {v * i_led_calc:.0f} mW. This is an estimate; the measured value is below if given.\n\n"

    rows = []
    if a.awake is not None and a.asleep is not None:
        saved = a.awake - a.asleep
        rows.append(["board, LED off, sleep disabled (z0)", f"{a.awake:.1f} mA", f"{a.awake * v:.0f} mW"])
        rows.append(["board, LED off, idle sleep (z1)", f"{a.asleep:.1f} mA", f"{a.asleep * v:.0f} mW"])
        rows.append(["**saved by idle sleep**", f"**{saved:.1f} mA ({saved / a.awake * 100:.0f} %)**", f"**{saved * v:.0f} mW**"])
    if a.led_on is not None and a.led_off is not None:
        rows.append(["board, LED on", f"{a.led_on:.1f} mA", f"{a.led_on * v:.0f} mW"])
        rows.append(["LED share (on − off)", f"{a.led_on - a.led_off:.1f} mA", f"{(a.led_on - a.led_off) * v:.0f} mW"])
    if rows:
        txt += "### Measured currents (multimeter in series with the 5 V supply)\n\n"
        txt += md_table(["condition", "current", "power at 5 V"], rows)
    else:
        txt += "_No measured currents given yet: run with --awake/--asleep/--led-on/--led-off._\n"

    if on_fraction is not None and a.led_on is not None and a.led_off is not None:
        base = a.asleep if a.asleep is not None else a.led_off
        i_led = a.led_on - a.led_off
        i_avg_pir = base + i_led * on_fraction
        dark_frac = a.dark_fraction
        txt += "\n### Average current (section 7.5 formula)\n\n"
        txt += "I_avg = I_base + I_LED × (fraction of time the LED is on)\n\n"
        r2 = [["LED on for the recorded fraction (LDR + PIR)", f"{on_fraction * 100:.0f} %", f"{i_avg_pir:.1f} mA"]]
        if dark_frac is not None:
            i_avg_ldr = base + i_led * dark_frac
            r2.append(["LDR only (on whenever dark)", f"{dark_frac * 100:.0f} %", f"{i_avg_ldr:.1f} mA"])
        txt += md_table(["case", "LED on", "I_avg"], r2)
        if a.battery:
            txt += f"\nWith a {a.battery:.0f} mAh battery: {a.battery / i_avg_pir:.0f} h (LDR + PIR)"
            if dark_frac is not None:
                txt += f" vs {a.battery / (base + i_led * dark_frac):.0f} h (LDR only)"
            txt += ".\n"
    return txt


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("mode", choices=["noise", "run", "energy", "all"])
    p.add_argument("files", nargs="*", help="noise.csv and/or run.csv")
    p.add_argument("--out", default="results")
    p.add_argument("--voltage", type=float, default=5.0)
    p.add_argument("--awake", type=float, help="mA, LED off, sleep disabled (command z0)")
    p.add_argument("--asleep", type=float, help="mA, LED off, sleep enabled (command z1)")
    p.add_argument("--led-on", type=float, help="mA, LED on")
    p.add_argument("--led-off", type=float, help="mA, LED off (same sleep setting as --led-on)")
    p.add_argument("--on-fraction", type=float, help="fraction of time LED on (taken from run.csv in 'all')")
    p.add_argument("--dark-fraction", type=float, help="fraction of time dark (taken from run.csv in 'all')")
    p.add_argument("--battery", type=float, help="battery capacity in mAh for a battery-life example")
    p.add_argument("--vf", type=float, default=2.0, help="LED forward voltage (V), for the estimate")
    p.add_argument("--r-led", type=float, default=330.0, help="LED series resistor (ohm)")
    a = p.parse_args()
    os.makedirs(a.out, exist_ok=True)

    report = "# Measurement results\n\n_Generated by analysis/analyze.py from recorded data._\n\n"
    on_frac = a.on_fraction
    files = list(a.files)
    if a.mode in ("noise", "all"):
        if not files: sys.exit("give noise.csv")
        report += analyse_noise(files.pop(0), a.out) + "\n"
    if a.mode in ("run", "all"):
        if not files: sys.exit("give run.csv")
        path = files.pop(0)
        txt, frac = analyse_run(path, a.out)
        report += txt + "\n"
        if on_frac is None: on_frac = frac
        if a.dark_fraction is None:
            dd = read_csv(path)["dark"]; a.dark_fraction = float(dd.mean())
    if a.mode in ("energy", "all"):
        report += analyse_energy(a, on_frac, a.out)

    with open(os.path.join(a.out, "results.md"), "w", encoding="utf-8") as f:
        f.write(report)
    print(report)
    print(f"\nSaved plots and results.md in {os.path.abspath(a.out)}")


if __name__ == "__main__":
    main()
