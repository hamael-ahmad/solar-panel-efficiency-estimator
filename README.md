# Solar Panel Efficiency Estimator

**NUST — School of Electrical Engineering and Computer Science (SEECS)**

Team: Hamail Ahmad, Manahil Fatima and Zaib Fatima.

Two independent educational applications are planned: a C++ console estimator
and a static browser application that use the same approved mathematical models.

## Status

Milestone 2 — repository restructuring. The console v1.0 source and formulas are
unchanged from the baseline. Missing tracked files have been restored from Git.
The web directory is a scaffold only; website implementation is a later milestone.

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
g++ -std=c++17 -Wall -Wextra -pedantic cpp/src/main.cpp -o cpp/bin/solar_estimator.exe
if (!(Test-Path cpp/runtime/weather_monthly.csv)) {
    Copy-Item data/weather_monthly.csv cpp/runtime/weather_monthly.csv
}
Push-Location cpp/runtime
& ../bin/solar_estimator.exe --test
& ../bin/solar_estimator.exe
Pop-Location
```

Alternatively compile `cpp/src/main.cpp` in a C++17 console project in an IDE,
and set the program working directory to `cpp/runtime/` containing a copy of
`data/weather_monthly.csv`. Windows instructions are provided for convenience;
Milestone 2 was tested on Linux.

## Working files

The console reads and writes `weather_monthly.csv` and generates text reports
in `cpp/runtime/`. The launcher creates the runtime dataset on first run from
`data/weather_monthly.csv`. To import a different dataset, replace only the
runtime CSV. Menu 7 exports to this working CSV, not the canonical dataset.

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
0. Exit

Eight offline city profiles: Karachi, Lahore, Islamabad, Quetta, Peshawar,
Bagh (AJK), Multan and Faisalabad. Manual weather factors are reference only
in v1.0. Live API access, adjustable performance ratio, financial and CO₂
estimates, and an Advanced model are not yet implemented.

## Repository structure

```text
cpp/      C++ source, build/run scripts, reserved header directory
data/     Canonical historical weather dataset and provenance notes
web/      Reserved frontend directories and fallback data
tests/    Shared baseline vectors and console migration smoke tests
docs/     Recovered guides, formulas, original report and screenshots
```

The single original C++ file is located at `cpp/src/main.cpp`; splitting it
into modules is deferred to the C++ improvement milestone.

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

Historical documentation and screenshots have been kept unchanged; some
commands and file paths in those documents refer to the old v1.0 structure.
Use the commands in this README for the current structure.

## Baseline and version control

The original `v1.0-console` tag and `main` branch remain intact. Migration is
performed on the `development` branch; no merge to main or deployment is
authorized at this stage. GitHub remote and Pages configuration are deferred.

## Modeling note

This is an educational estimator, not a professional site survey. Historical
solar data is labelled Open-Meteo (2025); its exact retrieval parameters still
need verification. The original simplified tilt/direction formulas and existing
validation limitations will be addressed in subsequent approved milestones.
