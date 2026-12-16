# 13. GitHub setup

The guide (section 4.6) requires: source, documentation, diagrams, **issues**, **commits
from every member** and a README. GitHub renders the Mermaid diagrams in these files
automatically.

## 13.1 Create the repository (one person, 5 min)

1. github.com → **New repository** → name `smart-street-light`, private, no README.
2. Settings → Collaborators → invite every team member and the instructor.
3. On the PC:
   ```bash
   cd smart-street-light        # this folder
   git init
   git add .
   git commit -m "Initial import: firmware, dashboard, analysis, docs"
   git branch -M main
   git remote add origin https://github.com/<user>/smart-street-light.git
   git push -u origin main
   ```

## 13.2 Every member commits their own work

Each member clones the repository and commits **the parts they own** (see `TEAM.md`),
for example: the sensing member fills in T1–T5 and commits `data/noise.csv`; the
firmware member commits register comments and test results T6–T10; and so on.
Small, frequent commits with clear messages count more than one large upload.

```bash
git clone https://github.com/<user>/smart-street-light.git
git checkout -b sensing-tests
# edit, add data
git add . && git commit -m "T1/T2: LDR levels and noise test results"
git push -u origin sensing-tests     # then open a pull request on GitHub
```

## 13.3 Labels

`firmware`, `sensing`, `communication`, `energy`, `docs`, `test`, `bug`, `decision`

## 13.4 Issues to create (copy the titles)

| # | Title | Label | Owner |
|---|---|---|---|
| 1 | Wire PIR to D2 and confirm LDR on A0 | sensing | |
| 2 | T1/T2: LDR levels and 300-sample noise test | sensing, test | |
| 3 | T3–T11: state machine tests on hardware | firmware, test | |
| 4 | T11: check LED does not light the LDR (closed loop) | firmware, test | |
| 5 | T12/T13: 10-minute communication test and latency | communication, test | |
| 6 | T14: run without PC (USB charger) | communication, test | |
| 7 | T16: measure supply current M1–M4 | energy, test | |
| 8 | T17: Timer1 accuracy from 10-minute recording | firmware, test | |
| 9 | Run analyze.py and copy results into docs | docs | |
| 10 | Fill in TEAM.md, HOURS.md, CONTRIBUTIONS.md | docs | |
| 11 | Wiring photo and demo video | docs | |
| 12 | Update presentation with measured results | docs | |
| 13 | Final report | docs | |
| 14 | Decision: UART + local dashboard instead of Wi-Fi (no ESP8266 on board) | decision | |
| 15 | Future work: external Wi-Fi module, PWM dimming, EEPROM totals | – | |

Close each issue with a comment that links the commit or file with the evidence.
