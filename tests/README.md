# Test layout

- `shared/calculation_cases.csv`: five shared Standard reference cases,
  including corrected daily averages, the original annual energies, and
  custom/zero performance ratio inputs. Relative display tolerance 0.1%.
- `cpp/migration_smoke.py`: ten regression tests covering normal workflows,
  migration paths, source/fallback identity, and the five shared cases.
- `cpp/validation_regression.py`: nine edge-case tests, including malformed CSV,
  input parsing, EOF, leap year, PR changes and non-destructive exports.
- `cpp/standard_engine_tests.cpp`: direct numerical checks with synthetic
  hand-calculated values and all 64 built-in city-direction combinations.
- `web/`: reserved for later browser tests.

From the repository root on Linux/macOS:

```bash
./cpp/build.sh
./cpp/run.sh --test
python3 tests/cpp/migration_smoke.py
python3 tests/cpp/validation_regression.py
g++ -std=c++17 -Wall -Wextra -pedantic -Icpp/include tests/cpp/standard_engine_tests.cpp cpp/src/solar_engine.cpp cpp/src/weather_data.cpp cpp/src/input.cpp -o cpp/bin/standard_engine_tests
./cpp/bin/standard_engine_tests
```

Python is optional and required only for the regression test drivers.
The fixtures are educational-model tests, not independent field-measurement
validation of actual solar energy production.
