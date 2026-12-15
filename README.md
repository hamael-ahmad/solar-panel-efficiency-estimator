# Solar Panel Efficiency Estimator

**Fundamentals of Computer Programming — Semester Project**  
**Section:** BSAI-3A · **Submitted to:** Sahar Arshad

**Team:**
- Hamail Ahmad (585160)
- Manahil Fatima (593296)
- Zaib Fatima (612199)

**New to the project? Start with [`docs/EXPLANATION.md`](docs/EXPLANATION.md).** It explains every
step, every formula, and every part of the code in beginner-friendly language. For a shorter
reference, see [`docs/FORMULAS.md`](docs/FORMULAS.md).

---

## Status

**Steps 1–10 complete — console v1.0 is tested and packaged for the 25% checkpoint.**

The program loads **8 city profiles, 8 orientations, and 5 weather presets**, and the
calculation engine is verified with `./run.sh --test`. It can calculate one setup,
compare up to ten setups, simulate all twelve months, optimize the tilt angle, compare
all eight panel directions, save a report, import/export weather data, show the full
help screen, and run a one-key viva demo. `TESTING.md` records the full test results.

---

## What the project does

Solar Panel Efficiency Estimator calculates how much electricity a solar panel
system can produce under different tilt angles, orientations, sunlight hours, and
weather conditions. It compares configurations and identifies the setup with the
highest estimated energy output.

The project has two planned parts:

1. **C++ console application** — the calculation engine and menu-driven interface.
2. **Web application** — an interactive visual version that uses the same formulas.

### Built-in city profiles

The console and web versions will offer eight Pakistani cities:

**Karachi, Lahore, Islamabad, Quetta, Peshawar, Bagh (AJK), Multan, and Faisalabad.**

Monthly peak sun hours come from the Open-Meteo Historical Weather API (2025).

---

## Planned console features

| Menu | Feature |
|---:|---|
| 1 | Quick estimate for one panel system |
| 2 | Compare multiple configurations and find the best |
| 3 | 12-month energy simulation |
| 4 | Tilt-angle optimizer |
| 5 | Weather and orientation comparison |
| 6 | Save a timestamped report |
| 7 | Import / export monthly weather data |
| 8 | Formulas, assumptions, and help |
| 9 | Demo mode for the viva |
| 0 | Exit |

All menu options **1–9** are fully working.

---

## Project structure

```text
FoCP-Solar-Panel-Efficiency-Estimator/
├── solar_estimator.cpp      Console application (single file)
├── solar_estimator          Compiled binary (ignored by Git)
├── build.sh                 Compile with one command
├── run.sh                   Run with one command
├── weather_monthly.csv      Full 8-city monthly weather dataset (96 rows)
├── README.md
├── TESTING.md               Full test report with actual results
├── sample_run.txt           Complete scripted demo session
├── docs/
│   ├── EXPLANATION.md       Beginner-friendly guide to every step and formula
│   ├── FORMULAS.md          Concise formula quick-reference card
│   ├── DEMO_SCRIPT.md       3-minute viva demonstration script
│   ├── SUBMISSION_25.md     25% checkpoint package notes
│   └── screenshots/         Six terminal screenshots
├── web/                     Added in Phase 4
└── .gitignore
```

---

## Build and run

From the project folder:

```bash
./build.sh
./run.sh
```

`build.sh` compiles `solar_estimator.cpp` with:

```text
-std=c++17 -Wall -Wextra -pedantic
```

It uses a normal `g++` when one is installed. Inside the Flatpak VS Code sandbox,
it automatically falls back to the C++ compiler in the Flatpak SDK. `run.sh`
checks that the binary exists and then launches it.

If the scripts are copied and lose their executable permission:

```bash
chmod +x build.sh run.sh
```

On Windows, these Bash scripts are not needed. Create a **Console Application** in
Code::Blocks or Visual Studio, add `solar_estimator.cpp`, and press **Build & Run**.

### Test the calculation engine

```bash
./run.sh --test
```

This runs three hand-calculated cases and prints `PASS` or `FAIL` for each. The program
returns exit code `0` only when all three pass.

### Reports and weather data

- **Menu 6** saves a timestamped report, for example `solar_report_20261212_222908.txt`.
- **Menu 7** imports a chosen city from `weather_monthly.csv` and exports all 8 built-in cities.
- `weather_monthly.csv` contains **96 rows** (8 cities × 12 months) for 2025 with peak sun
  hours, radiation, temperature, sunshine hours, and cloud cover.
- Imported weather appears as a ninth city in the city-selection menus.

### Weather dataset (`weather_monthly.csv`)

```text
city, latitude, longitude, month, peak_sun_hours, radiation_mj_m2_day,
avg_temp_c, avg_sunshine_hours, avg_cloud_cover, period, source
```

Example row:

```text
Islamabad,33.6844,73.04329,1,3.01,10.84,12.8,8.54,32.6,2025,Open-Meteo Historical Weather API
```

- One row per city per month.
- Cities: Karachi, Lahore, Islamabad, Quetta, Peshawar, Bagh (AJK), Multan, Faisalabad.
- Source: Open-Meteo Historical Weather API (2025).

### Viva demo

```text
./run.sh
9        run the preset demo
3        show the 12-month table
4        show the tilt optimizer
5        show the orientation comparison
6        save a report
0        exit
```

---

## 25% checkpoint

The console application is the 25% deliverable. The package notes, checklist, and file
inventory are in [`docs/SUBMISSION_25.md`](docs/SUBMISSION_25.md). It includes the source,
build scripts, tests, explanation guide, formula sheet, demo script, screenshots, sample
run, and weather CSV.

**Prepared ZIP:** `FoCP-Solar-Panel-Efficiency-Estimator_25percent_20261216.zip`

---

## Calculation model

```text
system kW      = panel watts × panel count / 1000
tilt factor    = cos(tilt − |latitude|), clamped to 0..1
daily kWh      = system kW × sun hours × tilt factor
                 × orientation factor × performance ratio
monthly kWh    = Σ daily kWh × days in month
annual kWh     = Σ monthly kWh
```

- Panel wattage already includes panel efficiency, so efficiency is not applied twice.
- City sunlight profiles already include real cloud effects.
- The weather factor is applied only in manual sunlight mode.
- Default performance ratio: **0.85** (inverter, wiring, heat, and soiling losses).

---

## Data source

City sunlight profiles are derived from the **Open-Meteo Historical Weather API (2025)**.
Weather data by [Open-Meteo](https://open-meteo.com/), licensed under
[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

---

## Note

This is an educational estimator, not a professional site survey.
