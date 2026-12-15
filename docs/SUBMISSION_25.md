# 25% Checkpoint Submission — Solar Panel Efficiency Estimator

**Course:** Fundamentals of Computer Programming — Semester Project  
**Section:** BSAI-3A · **Submitted to:** Sahar Arshad  
**Team:** Hamail Ahmad (585160), Manahil Fatima (593296), Zaib Fatima (612199)  
**Submission date:** 16 December 2026  
**Checkpoint deadline:** 16 December 2026  
**Prepared ZIP:** `FoCP-Solar-Panel-Efficiency-Estimator_25percent_20261216.zip`

---

## What is complete

The **C++ console application is feature-complete at v1.0**.

| Menu | Feature | Status |
|---:|---|---|
| 1 | Quick estimate for one configuration | Working |
| 2 | Compare up to 10 configurations and find the best | Working |
| 3 | 12-month energy simulation | Working |
| 4 | Tilt-angle optimizer with seasonal advice | Working |
| 5 | Orientation comparison and weather reference | Working |
| 6 | Timestamped report file | Working |
| 7 | Weather CSV import/export | Working |
| 8 | Full formulas and help screen | Working |
| 9 | One-key demo mode for the viva | Working |
| 0 | Exit | Working |

The calculation engine is verified by an automated self-test with three hand-calculated
cases.

---

## How to build and run

### Linux / macOS

```bash
./build.sh
./run.sh
```

`build.sh` uses a normal `g++` when available. Inside the Flatpak VS Code sandbox, it
automatically uses the C++ compiler in the Flatpak SDK.

### Windows

Open `solar_estimator.cpp` in Code::Blocks or Visual Studio as a **Console Application**,
then press **Build & Run**.

### Automated test

```bash
./run.sh --test
```

Expected result: **3 of 3 tests passed**, exit code `0`.

### Fast demo

```text
./run.sh
9        run the preset demo
3        monthly simulation
4        tilt optimizer
5        orientation comparison
6        save a report
0        exit
```

---

## Package contents

```text
solar_estimator.cpp          complete console source
build.sh                     build script
run.sh                       run script
README.md                    project overview and instructions
TESTING.md                   full test report with actual results
sample_run.txt               complete scripted demo session
weather_monthly.csv          full 8-city monthly weather dataset (96 rows x 11 columns)
docs/
  EXPLANATION.md             beginner-friendly guide to every step and formula
  FORMULAS.md                concise formula reference
  DEMO_SCRIPT.md             3-minute viva script
  SUBMISSION_25.md           this file
  screenshots/               six real terminal screenshots
web/                         reserved for the web version
```

The compiled binary, `.git` folder, generated reports, and temporary files are not included.

---

## What the checker should see

1. A clean build with **zero warnings**.
2. The automated engine test passing **3 of 3**.
3. A working menu with nine features.
4. Hand-checked results:
   - Islamabad, 5.5 kW, 34°, South → **21.69 kWh/day**, **7,926.30 kWh/year**.
   - Flat tilt → **18.05 kWh/day**, **6,595.61 kWh/year**.
   - East-facing → **17.35 kWh/day**, **6,341.04 kWh/year**.
5. A saved report file after menu 6.
6. A working 96-row, 8-city weather CSV export and import round-trip.
7. The one-key demo ranking `Large 700W x 6` first.

---

## What comes after the 25% checkpoint

- Final polish and any feedback fixes.
- **Phase 4: web application** using the same formulas and test values.
- Final report, screenshots, and viva preparation.
- Final submission by 18 December 2026.

---

## Limitations (for honesty)

- The tilt and orientation factors are simplified rules of thumb.
- Shading, dust, soiling, roof geometry, and panel ageing are not modelled in detail.
- Weather is historical average data, not a live forecast.
- Financial results are not included in console v1.0.
- This is an educational estimator, not a professional site survey.
