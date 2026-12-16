# Team agreement

Group 15: Jakob Balloch, Jesse Koivulaakso, Sadman Showmik. The course plans for four
students and at least 80 hours in total; the group of three recorded 84 hours.

## Members and responsibilities

| Member | Main subsystem | Also owns testing of |
|---|---|---|
| Jakob Balloch | Sensing: LDR and PIR, calibration, noise test | T1–T5 |
| Jesse Koivulaakso | Firmware: registers, Timer1, interrupts, state machine | T6–T10, T17, T18 |
| Sadman Showmik | Communication and dashboard: protocol, checksum, Web Serial | T12–T15 |
| Sadman Showmik | Processing, energy and integration: filter analysis, current measurement, report | T11, T16 |

Everyone must be able to explain the whole system, including every register line.

## Meetings and decisions

- Meet **TODO** (day/time/place) every week.
- Decisions are recorded in GitHub issues (label `decision`) or in the meeting notes in `docs/meetings/`.

## Code review

- No direct commits to `main` for firmware changes: open a pull request and let one other member review it.
- The reviewer checks that register lines are commented and match the datasheet.

## When someone falls behind

- Say so early, in the weekly meeting or the group chat.
- The team re-plans the tasks; critical tasks are done in pairs.
- If it continues, the team informs the instructor.

## Disagreements

1. Discuss with data (measurements, datasheet) where possible.
2. If still unresolved, majority vote; the decision and the reasoning go in an issue.
3. If that fails, ask the instructor.
