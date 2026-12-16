# 10. Debugging log

One entry per problem: symptom, cause, fix, how it was verified. Add new entries at the top.

| Date | Symptom | Cause | Fix | Verified |
|---|---|---|---|---|
| 2026-12-10 | LED turned on from darkness alone during the first minute | PIR warm-up fallback treated "no PIR data yet" as motion | Warm-up now ignores the PIR and keeps the LED **off**; rule is strictly DARK AND MOTION | logic simulated; **TODO**: T9 on the board |
| 2026-12-10 | Dashboard: "Failed to open serial port"; upload: "PermissionError … Access is denied" on COM3 | Arduino Serial Monitor (or a second browser tab) already held the port | Close the Serial Monitor / other tab; unplug and replug if stuck | worked after closing (confirm) |
| 2026-12-10 | ESP8266 upload: "Timed out waiting for packet header" | Board is a **Keyestudio PLUS without an ESP8266** (photo showed no module and no DIP switch; the slide switch is the 5 V/3.3 V selector) | Dropped the ESP8266 sketch; communication over USB UART to a local web dashboard | board identified from photo |
| 2026-12-10 | LDR reading did not match the code | Grey LDR wire appeared to be in **A1**; firmware reads A0 | Move the wire to A0 (or set `LDR_ADC_CHANNEL 1`) | **TODO**: confirm with T1 |
| 2026-12-10 | Arduino IDE: "No connection established … ECONNREFUSED 127.0.0.1:14732" | IDE 2's background service (arduino-cli) not running | Restart the IDE / end leftover processes, reinstall board package if needed | **TODO**: note which step fixed it |
| 2026-12-10 | ESP8266 boards missing in the Arduino IDE | Board package URL not added | Added the ESP8266 boards URL (later not needed, see above) | – |
