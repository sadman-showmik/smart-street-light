# 9. Risk register

Review weekly. Likelihood and impact: L = low, M = medium, H = high.

| # | Risk | L | I | Mitigation | Status |
|---|---|---|---|---|---|
| R1 | Planned Wi-Fi hardware not available (the board has no ESP8266) | – | H | Use UART + local web dashboard; Wi-Fi moved to future work | **happened, mitigated** |
| R2 | LED light reaches the LDR → on/off oscillation | M | H | LDR faces away from the LED, 50-count hysteresis, test T11 | open – verify T11 |
| R3 | PIR false triggers (warm-up, heat sources, floating pin) | M | M | 60 s warm-up with LED off, wire firmly to D2, keep away from heaters/sunlight | open |
| R4 | Thresholds 850/900 wrong in a different room or light | M | M | Re-measure at the demo location; thresholds are constants at the top of the firmware | open |
| R5 | COM port busy (Serial Monitor open) blocks the dashboard or upload | H | L | Close the Serial Monitor; disconnect the page before uploading (README) | mitigated |
| R6 | Opening the port resets the board and its counters | H | L | Documented; record only after connecting | accepted |
| R7 | Arduino IDE background-service error (ECONNREFUSED) | L | M | Restart the IDE, end leftover processes; IDE 1.8.19 as fallback | mitigated |
| R8 | Current measurement not possible (no meter) | M | H | Borrow from the lab early; otherwise a clearly labelled datasheet estimate | open |
| R9 | One member overloaded or absent | M | M | Pair on critical tasks; everything documented in the repo | open |
| R10 | Scope grows (Wi-Fi, PWM, multiple nodes) before the core is tested | M | H | Core system first (guide 6.3), extensions only after tests T1–T18 pass | open |
| R11 | Demo-day hardware failure | L | H | Spare LED/resistor/jumpers; dashboard Demo mode as fallback (clearly labelled as simulated) | mitigated |
