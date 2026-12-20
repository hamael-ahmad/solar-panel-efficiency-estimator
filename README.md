# Solar Panel Efficiency Estimator

**NUST — School of Electrical Engineering and Computer Science (SEECS)**

Team: Hamail Ahmad, Manahil Fatima and Zaib Fatima.

The project contains two independent educational applications: a C++ console estimator
and a static browser application that use the same approved mathematical models.

## Status

Milestone 7 — approved hourly Advanced model, verified ERA5 archive,
paired Standard comparison and Chart.js integration. Both independent
applications can calculate on actual bundled 2025 data (70,080 validated
hourly intervals for eight cities). Original monthly Standard data and
legacy console flows remain available. The web frontend connects Open-Meteo
current and historical APIs with explicit fallback/error states. Actual API
downloads succeeded, but unmocked fetch from the test browser was blocked
by the development environment; browser response handling is tested and
offline historical calculations work. PDF reports, validated monthly CSV imports, calculated CSV exports and PNG downloads are implemented. GitHub Pages workflow is prepared; public deployment is pending. See docs/FINAL_STATUS.md.

## Run the interactive browser app

From the repository root (Python 3):

```bash
python3 -m http.server 8000 --directory web
```

On Windows, use `py -m http.server 8000 --directory web`. Open
`http://localhost:8000/` in a browser. No JavaScript package installation or
C++ executable is needed. Select Advanced or the 2025 hourly source to compare
both models on the same verified ERA5 data. A current-weather request is
separate; offline energy results remain available. See [web/README.md](web/README.md) for details.

## Run the console

### Linux/macOS (Bash and a C++17 compiler)

From the repository root:

```bash
./cpp/build.sh
./cpp/run.sh
./cpp/run.sh --test
```

The existing build script uses `g++` with C++17 and warning flags, and retains its
original Flatpak fallback. If executable bits are missing after ZIP extraction,
run `chmod +x cpp/build.sh cpp/run.sh`.

### Windows (PowerShell and MinGW-w64 g++)

From the repository root with `g++` on PATH:

```powershell
New-Item -ItemType Directory -Force cpp/bin, cpp/runtime
g++ -std=c++17 -Wall -Wextra -pedantic -Icpp/include cpp/src/main.cpp cpp/src/solar_engine.cpp cpp/src/advanced_engine.cpp cpp/src/engine_self_test.cpp cpp/src/weather_data.cpp cpp/src/input.cpp cpp/src/console_ui.cpp cpp/src/reports.cpp -o cpp/bin/solar_estimator.exe
if (!(Test-Path cpp/runtime/weather_monthly.csv)) {
    Copy-Item data/weather_monthly.csv cpp/runtime/weather_monthly.csv
}
Push-Location cpp/runtime
& ../bin/solar_estimator.exe --test
& ../bin/solar_estimator.exe
Pop-Location
```

Alternatively compile all eight `.cpp` files under `cpp/src/` in a C++17
console project in an IDE, add `cpp/include/` to the compiler include path,
and set the program working directory to `cpp/runtime/` containing a copy of
`data/weather_monthly.csv`. Windows instructions are provided for convenience;
Milestone 3 was tested on Linux.

## Working files

The console reads and writes `weather_monthly.csv` and generates text reports
in `cpp/runtime/`. The launcher creates the runtime dataset on first run from
`data/weather_monthly.csv`. To import a different dataset, replace only the
runtime CSV, or choose menu 7 option 3 to import a file by path. The export
option writes a new `weather_export.csv` (numbered suffix on collisions), never
overwriting the working import or original dataset.

The compiled executable is in `cpp/bin/`. Both `cpp/bin/` and `cpp/runtime/`
are ignored by Git. The web fallback copy in `web/data/` matches the canonical
dataset.

## Existing console features

1. Quick estimate
2. Compare configurations (2–10)
3. Twelve-month simulation
4. Tilt-angle optimizer
5. Weather and orientation comparison
6. Save a timestamped text report
7. Weather CSV import/export
8. Formulas and help
9. Viva demonstration mode
10. Performance ratio setting (0–1, default 0.85; recalculates latest analysis)
11. Paired Standard/Advanced estimate and integer-grid Advanced optimum
12. Illustrative tariff setting (0–10000 PKR/kWh; default 50)
0. Exit

Eight offline city profiles: Karachi, Lahore, Islamabad, Quetta, Peshawar,
Bagh (AJK), Multan and Faisalabad. Manual weather factors are reference only
in v1.0. The console uses the verified bundled ERA5 CSV files in menu 11 without
calling any API. Both applications include the approved illustrative tariff
and CO₂ factor. Menu 11 reports a separate paired analysis, leaving the
legacy menu-1 latest-analysis/report workflow unchanged; no mixed-source
comparison is made. To run the binary from a nonstandard working directory,
set SOLAR_HOURLY_DIR to the absolute path of data/hourly.

## Repository structure

```text
cpp/      C++ source, build/run scripts, reserved header directory
data/     Canonical historical weather dataset and provenance notes
web/      Seven HTML pages, shared CSS/JS and fallback data
tests/    Shared reference cases, console regressions and frontend checks
docs/     Recovered guides, formulas, original report and screenshots
```

The C++ source is separated into main/menu routing, energy calculations,
weather data and CSV, console interface, input helpers, reports and self-tests.
Headers in `cpp/include/` define the interfaces and data structures.

## Documentation and testing

- [Formula reference (original)](docs/FORMULAS.md)
- [Complete explanation (original)](docs/EXPLANATION.md)
- [Viva demo script (original)](docs/DEMO_SCRIPT.md)
- [Original 25% submission notes](docs/SUBMISSION_25.md)
- [Original test report](docs/TESTING.md)
- [Recorded demonstration session](docs/sample_run.txt)
- [Data and provenance](data/README.md)
- [Current test instructions](tests/README.md)
- [Migration report](docs/MILESTONE_2.md)
- [Current Standard model](docs/STANDARD_MODEL_V1_1.md)
- [Console improvements and test report](docs/MILESTONE_3.md)
- [Approved mathematical specification](docs/MILESTONE_4_APPROVED.md)
- [Frontend foundation](docs/MILESTONE_5.md)
- [Interactive pages and verification](docs/MILESTONE_6.md)
- [Hourly model, data sources and verification](docs/MILESTONE_7.md)

Historical documentation and screenshots have been kept unchanged; some
commands and file paths in those documents refer to the old v1.0 structure.
Use the commands in this README for the current structure.

## Baseline and version control

The original `v1.0-console` tag and `main` branch remain intact. Migration is
performed on the `development` branch. GitHub Pages workflow is included; no remote is configured. See docs/FINAL_STATUS.md for publishing steps.

## Modeling note

This is an educational estimator, not a professional site survey. Historical
solar data is labelled Open-Meteo (2025); its exact retrieval parameters still
need verification. The original simplified tilt/direction factors remain intentionally unchanged,
while daily averages now use calendar day weighting. Imported CSV timestamps
and sources are labels, not independent verification of data provenance. The
Advanced model uses the approved hourly isotropic POA method, verified ERA5 reanalysis, and a fixed albedo of 0.20. It is educational, not measured PV or a professional yield study.
