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
- `web/foundation_static.py`: structural checks, internal paths, original data
  integrity, JS syntax, selected WCAG AA text contrast pairs and state tests.
- `web/state_test.js`: validation and in-memory appearance state for each initial theme.
- `web/foundation_browser.py`: optional automated Chromium direct and in-page
  navigation, back/forward, failure handling, viewport, font size, theme,
  download, focus, and no-JS navigation checks.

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


## Web foundation

Run from the repository root with Python 3 and Node.js:

```bash
python3 tests/web/foundation_static.py
```

For real-browser verification, install Playwright and its Chromium browser in
a test environment:

```bash
python3 -m pip install playwright
python3 -m playwright install chromium
python3 tests/web/foundation_browser.py
```

Alternatively set `CHROMIUM_PATH` to a working Chromium executable.
These are test-only tools; website visitors need no dependencies. The browser
suite was prepared but could not run in the Milestone 5 development environment
because Chromium's executable is missing. Run it and inspect layouts manually
before declaring responsive/accessibility verification complete.


## Milestone 6 interaction and calculation tests

From the repository root:

```bash
node tests/web/model_test.js
node tests/web/session_test.js
python3 tests/web/foundation_static.py
```

The first test checks the five shared console vectors, all 64 city/direction
combinations, zero cases, leap-year day counts, exact Standard optimization,
comparison consistency and bad input/data rejection. The second checks
deduplicated fetch, source-relative paths, retained in-memory state,
validation failure, failed refresh/recovery and temporary report details.

With a working Playwright Chromium installation (see above), run:

```bash
python3 tests/web/foundation_browser.py
python3 tests/web/interactive_browser.py
```

The latter checks live user input, invalid-result hiding, synchronized compass,
slider and presets, cross-page selections, real chart values, optimization and
custom cases, reload/error handling, report input escaping and state reset.
Neither Chromium suite could be executed here because the actual Chromium
binary was missing. These scripts are syntax-checked but not claimed as
passing browser tests. Manual browser review remains necessary.


## Milestone 7 verification

From repo root:

```bash
./cpp/build.sh
g++ -std=c++17 -O2 -Wall -Wextra -pedantic -Icpp/include tests/cpp/advanced_parity.cpp cpp/src/advanced_engine.cpp cpp/src/solar_engine.cpp cpp/src/weather_data.cpp cpp/src/input.cpp -o cpp/bin/advanced_parity
node tests/web/advanced_test.js "$PWD/cpp/bin/advanced_parity"
node tests/web/benchmark_test.js
node tests/web/model_test.js
node tests/web/session_test.js
python3 tests/web/foundation_static.py
```

The advanced parity driver checks actual pinned 2025 data, 320 configurations
and both models, 7,680 monthly results, illustrative value/CO2, flat identity,
synthetic benchmarks, all eight city optima, invalid trace rejection and
zero PR. The Python browser tests now ran with a test-only Chromium 131
executable (not distributed with this project). Run:

```bash
python3 tests/web/foundation_browser.py
python3 tests/web/interactive_browser.py
python3 tests/web/advanced_browser.py
```

Use CHROMIUM_PATH if your installed Chromium is not the Playwright default.
Foundation tests check seven direct pages, history, downloads, 320–1440px,
text enlargement and both themes. Interactive tests verify real local
monthly data and UI interactions. Advanced browser tests use actual
checksum-verified bundled hourly data and Chart.js, and mock external
responses for deterministic API success/failure and fallback handling.
Direct non-browser Open-Meteo downloads succeeded; unmocked browser fetch
failed in this development network. The mock is test-only; production
never invents current or historical weather.
