# 12. Final report outline

The course's own report template (guide sections 11–13) takes priority. If it differs,
follow it, and use this mapping to find the material.

| Report section | Material in this repository |
|---|---|
| 1 Introduction: problem, goal, physical process | `01_requirements.md` 1.1, `02_architecture.md` 2.1 |
| 2 Requirements | `01_requirements.md` |
| 3 Architecture: block diagram, interface table, closed loop | `02_architecture.md` |
| 4 Hardware: parts, wiring, photos | README, wiring photo, `02_architecture.md` 2.6 |
| 5 Firmware: structure, register table, ISRs, sleep | `03_firmware_registers.md`, `04_state_machine.md` 4.5 |
| 6 Control logic: state machine | `04_state_machine.md` |
| 7 Edge processing: equations, noise data, plots, effect, cost | `05_filtering.md` + `results/` |
| 8 Communication: choice, message format, sequence diagram, measurements | `06_communication.md` |
| 9 Energy: strategies, measurements, calculation | `07_energy.md` + `results/` |
| 10 User interface: dashboard screenshot and functions | `dashboard/`, screenshot |
| 11 Testing and validation | `08_test_plan.md`, `10_debug_log.md` |
| 12 Project management: plan, risks, GitHub, hours | `09_risks.md`, `TEAM.md`, `HOURS.md`, GitHub insights |
| 13 Evaluation: limitations, future work | `01_requirements.md` 1.5, `07_energy.md` 7.2, `06_communication.md` 6.6 |
| Appendix: contribution statement | `CONTRIBUTIONS.md` |

## Limitations to state honestly

- One LED models a street lamp; energy is scaled by a configured lamp power.
- No calibrated lux measurement; thresholds are in ADC counts for this room.
- The development board's USB chip and regulator draw current that the firmware cannot
  switch off, so idle sleep saves only the microcontroller's share.
- USB link only; Wi-Fi is future work.
- Counters reset at power loss or when the port is opened (no EEPROM storage yet).
