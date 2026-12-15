# Testing Report — Solar Panel Efficiency Estimator

**Project:** Solar Panel Efficiency Estimator (console v1.0)  
**Course:** Fundamentals of Computer Programming — Semester Project  
**Section:** BSAI-3A · **Submitted to:** Sahar Arshad  
**Team:** Hamail Ahmad (585160), Manahil Fatima (593296), Zaib Fatima (612199)  
**Tested:** 12–16 December 2026

**Test environment:**

- Fedora Linux 44 Workstation
- GCC 16.2.0 from the Flatpak SDK 26.08
- Compiled with `-std=c++17 -Wall -Wextra -pedantic`
- Tested through the project's `build.sh` and `run.sh` scripts

---

## 1. Build verification

```bash
./build.sh
```

**Result:** build successful with **zero warnings**.

```text
==============================================
 Building Solar Panel Efficiency Estimator
==============================================
Compiler : Flatpak SDK (host fallback)
----------------------------------------------
Build successful: .../solar_estimator
Run it with:      ./run.sh
```

The compiled binary runs correctly from the project folder and from a different working
directory.

---

## 2. Calculation engine self-test

Command:

```bash
./run.sh --test
```

| Test | Configuration | Daily expected | Daily actual | Annual expected | Annual actual | Result |
|---|---|---:|---:|---:|---:|---|
| 1 | 550 W × 10, 34°, South | 21.69 kWh | 21.69 kWh | 7,926.30 kWh | 7,926.30 kWh | **PASS** |
| 2 | 550 W × 10, 0°, South | 18.05 kWh | 18.05 kWh | 6,595.61 kWh | 6,595.61 kWh | **PASS** |
| 3 | 550 W × 10, 34°, East | 17.35 kWh | 17.35 kWh | 6,341.04 kWh | 6,341.04 kWh | **PASS** |

**Result:** 3 of 3 tests passed. Exit code `0`.

These are the same values recorded in `docs/FORMULAS.md`. The future web app must reproduce
them within ±1%.

---

## 3. Functional tests

### Test 1 — Startup and main menu

**Action:** Run `./run.sh`, choose `0`.

**Expected:** Banner, data summary, nine menu options, clean exit.

**Actual:** Banner showed v1.0; data summary showed 8 cities, 8 orientations, 5 weather
presets, and 10 configuration slots. All menu items appeared. Option `0` printed
`Goodbye!` and exited cleanly.

**Result:** PASS

### Test 2 — Quick estimate, Islamabad 34° South

**Input:** City 3 (Islamabad), 550 W, 10 panels, 34° tilt, South.

**Expected:** 5.50 kW; daily 21.69 kWh; yearly 7,926.30 kWh; performance 85.00%.

**Actual:**

```text
 City             : Islamabad
 Sun hours        : 4.64 h/day
 System size      : 5.50 kW
 Tilt             : 34.0 degrees (factor 1.00)
 Orientation      : South (factor 1.00)
 Performance      : 85.00 %
 Daily output     : 21.69 kWh/day
 Monthly average  : 660.52 kWh/month
 Yearly output    : 7926.30 kWh/year
```

**Result:** PASS

### Test 3 — Quick estimate, flat tilt

**Input:** Same system, tilt 0°.

**Expected:** Daily 18.05 kWh; yearly 6,595.61 kWh; performance 70.73%.

**Actual:**

```text
 Tilt             : 0.0 degrees (factor 0.83)
 Performance      : 70.73 %
 Daily output     : 18.05 kWh/day
 Yearly output    : 6595.61 kWh/year
```

**Result:** PASS

### Test 4 — Invalid quick-estimate input

**Action:** Enter city `9`, wattage `2000`, then valid values.

**Expected:** Both invalid values rejected; valid values accepted.

**Actual:**

```text
 Please enter a number between 1 and 8.
 Please enter a value between 50 and 1000.
```

The program re-prompted and then produced the correct result.

**Result:** PASS

### Test 5 — Configuration comparison

**Input:** Islamabad, five configurations:

1. Large 700W × 6, 34°, South
2. Standard 550W × 4, 34°, South
3. Flat 550W × 4, 0°, South
4. East 550W × 4, 34°, East
5. Budget 550W × 2, 34°, South

**Expected:** Ranked from highest yearly output; best is Large 700W × 6.

**Actual:**

| Rank | Configuration | kW | Tilt | Direction | Daily kWh | Yearly kWh | Perf |
|---:|---|---:|---:|---|---:|---:|---:|
| 1 | Large 700W × 6 | 4.20 | 34° | South | 16.56 | 6,052.81 | 85.0% |
| 2 | Standard 550W × 4 | 2.20 | 34° | South | 8.68 | 3,170.52 | 85.0% |
| 3 | Flat 550W × 4 | 2.20 | 0° | South | 7.22 | 2,638.24 | 70.7% |
| 4 | East 550W × 4 | 2.20 | 34° | East | 6.94 | 2,536.41 | 68.0% |
| 5 | Budget 550W × 2 | 1.10 | 34° | South | 4.34 | 1,585.26 | 85.0% |

```text
 Best configuration: Large 700W x 6 (6052.81 kWh/year)
```

The relative bar chart scaled correctly to the best result.

**Result:** PASS

### Test 6 — Comparison validation and default names

**Action:** Try one configuration (minimum is two), then run two configurations with blank names.

**Expected:** Count below 2 rejected; blank names become `Config 1` and `Config 2`.

**Actual:**

```text
 Please enter a number between 2 and 10.
1    Config 1              5.50   34.0  South          21.69    7926.30   85.0%
2    Config 2              4.20   34.0  South          16.56    6052.81   85.0%
```

**Result:** PASS

### Test 7 — 12-month simulation

**Input:** Latest analysis: Islamabad, 5.5 kW, 34°, South.

**Expected:** Twelve rows with sun hours, days, monthly kWh, bars, annual total, best and
weakest months.

**Actual:**

```text
 January       3.01    31         436.2
 February      3.59    28         469.9
 March         4.94    31         715.9
 April         6.05    30         848.5
 May           6.08    31         881.1
 June          6.15    30         862.5
 July          5.23    31         757.9
 August        5.26    31         762.3
 September     5.10    30         715.3
 October       4.28    31         620.3
 November      3.45    30         483.9
 December      2.57    31         372.5

 Annual total  : 7926.30 kWh
 Average day   : 21.72 kWh/day
 Best month    : May (881.1 kWh)
 Weakest month : December (372.5 kWh)
```

**Result:** PASS

### Test 8 — Tilt-angle optimizer

**Input:** Latest analysis: Islamabad, 550 W × 10 (5.5 kW), 34°, South.

**Expected:** 0°–90° table, best fixed tilt, gain, seasonal advice.

**Actual:**

```text
 Best fixed tilt : 34 deg (7926.30 kWh/year)
 Current tilt    : 34.0 deg (7926.30 kWh/year)
 Gain if changed : 0.00 %

 Summer (Apr-Sep) : 19 deg
 Year-round       : 34 deg
 Winter (Oct-Mar) : 49 deg
```

The table showed every 5°; the 1° search found 34°.

**Result:** PASS

### Test 9 — Orientation comparison

**Input:** Latest analysis: Islamabad, 5.5 kW, 34°.

**Expected:** South best; east/west lower; north lowest.

**Actual:**

```text
 South        1.00   7926.3 kWh   <-- best
 Southeast    0.95   7530.0 kWh
 Southwest    0.95   7530.0 kWh
 East         0.80   6341.0 kWh
 West         0.80   6341.0 kWh
 Northeast    0.60   4755.8 kWh
 Northwest    0.60   4755.8 kWh
 North        0.45   3566.8 kWh
```

**Result:** PASS

### Test 10 — Save report

**Action:** Run the demo, then menu 6.

**Expected:** Timestamped text file with location, configuration, results, monthly table,
comparison, and notes.

**Actual:** Created `solar_report_20261212_224642.txt`. The file contained all expected
sections, including the 12-month table and the five-configuration comparison. Report files
are excluded from Git by `.gitignore`.

A single-configuration report was also checked: it correctly omitted the comparison section
while keeping the monthly breakdown.

**Result:** PASS

### Test 11 — Weather CSV export (all cities)

**Action:** Choose menu 7 → option 2 before any calculation.

**Expected:** `weather_monthly.csv` containing all 8 cities × 12 months = 96 data rows and
the 11-column header.

**Actual:**

```text
 WEATHER DATA EXPORTED
==============================================================================
 File   : weather_monthly.csv
 Cities : 8
 Rows   : 96 (cities x months)
 Data   : peak sun hours, radiation, temperature, sunshine, cloud cover
```

The first rows of the file:

```text
city,latitude,longitude,month,peak_sun_hours,radiation_mj_m2_day,avg_temp_c,avg_sunshine_hours,avg_cloud_cover,period,source
Karachi,24.8607,67.01040,1,4.51,16.24,19.7,10.18,7.5,2025,Open-Meteo Historical Weather API
Karachi,24.8607,67.01040,2,5.04,18.14,23.1,10.05,33.5,2025,Open-Meteo Historical Weather API
Karachi,24.8607,67.01040,3,6.36,22.90,26.3,11.06,12.8,2025,Open-Meteo Historical Weather API
```

File check: 97 lines (1 header + 96 rows), all 8 cities, 12 months each.

**Result:** PASS

### Test 12 — Weather CSV import round-trip

**Action:** Menu 7 → option 1. The program listed 8 cities. Choose city 3 (Islamabad).
Then run a quick estimate using city 9.

**Expected:** Import succeeds; city 9 appears as `Islamabad (imported)`; calculation matches
the built-in city.

**Actual:**

```text
 Cities found in weather_monthly.csv:
  1. Karachi        lat 24.86   avg 5.38 h/day
  2. Lahore         lat 31.52   avg 4.61 h/day
  3. Islamabad      lat 33.68   avg 4.64 h/day
  4. Quetta         lat 30.18   avg 6.04 h/day
  5. Peshawar       lat 34.02   avg 4.56 h/day
  6. Bagh (AJK)     lat 33.98   avg 4.64 h/day
  7. Multan         lat 30.20   avg 4.93 h/day
  8. Faisalabad     lat 31.42   avg 4.73 h/day
 Select city to import: 3

 Imported successfully.
 Name      : Islamabad (imported)
 Latitude  : 33.6844 degrees
 Longitude : 73.04329 degrees
 Average   : 4.64 h/day
 Monthly   : 3.01 3.59 4.94 6.05 6.08 6.15 5.23 5.26 5.10 4.28 3.45 2.57
```

Quick estimate using city 9:

```text
 City             : Islamabad (imported)
 Yearly output    : 7926.30 kWh/year
```

**Result:** PASS

### Test 13 — Invalid weather CSV

**Action:** Import a file with latitude `999` and only two months for the same city.
Also test a file whose header lacks the required columns.

**Expected:** Rejected with a clear validation message.

**Actual:**

```text
 No complete city was found in weather_monthly.csv.
 Each city needs a latitude and all 12 months.
```

Missing-column header test:

```text
 The CSV header is missing required columns.
 Required: city, latitude, month, peak_sun_hours.
```

The good `weather_monthly.csv` was restored afterwards.

**Result:** PASS

### Test 14 — Weather export without prior analysis

**Action:** Choose menu 7 → option 2 before any calculation.

**Expected:** Export works because it writes the built-in 8-city dataset and does not need
a saved analysis.

**Actual:** Export completed successfully with 8 cities and 96 rows. No “NO ANALYSIS”
message appeared.

**Result:** PASS

### Test 15 — Help screen

**Action:** Menu 8.

**Expected:** Formulas, defaults, rules, CSV format, data source, limitations.

**Actual:** All sections displayed correctly. No scrolling or truncation issues.

**Result:** PASS

### Test 16 — Demo mode

**Action:** Menu 9.

**Expected:** Five preset configurations calculated, sorted, charted, and saved for later
menus.

**Actual:** Five configurations ran automatically; `Large 700W x 6` ranked first with
6,052.81 kWh/year. Best month May; weakest month December. Menus 3–5 worked immediately
afterwards.

**Result:** PASS

### Test 17 — No analysis handling

**Action:** Choose menus 3, 4, 5, or 6 before any calculation.

**Expected:** Friendly message; no crash.

**Actual:** `NO ANALYSIS AVAILABLE` with instructions to run menu 1 or 2. Pressing Enter
returned to the main menu.

**Result:** PASS

---

## 4. Test summary

| # | Test | Result |
|---:|---|---|
| 1 | Build with zero warnings | PASS |
| 2 | Engine self-test (3 vectors) | PASS |
| 3 | Startup and menu | PASS |
| 4 | Quick estimate | PASS |
| 5 | Flat-tilt parity | PASS |
| 6 | Invalid quick-estimate input | PASS |
| 7 | Five-configuration comparison | PASS |
| 8 | Comparison validation and default names | PASS |
| 9 | 12-month simulation | PASS |
| 10 | Tilt optimizer | PASS |
| 11 | Orientation comparison | PASS |
| 12 | Save report | PASS |
| 13 | Weather CSV export (8 cities, 96 rows) | PASS |
| 14 | Weather CSV import round-trip | PASS |
| 15 | Invalid CSV rejection | PASS |
| 16 | Weather export without prior analysis | PASS |
| 17 | Help screen | PASS |
| 18 | Demo mode | PASS |
| 19 | No-analysis handling | PASS |

**Overall:** 19 of 19 checks passed.

---

## 5. Screenshots

Actual terminal captures are stored in `docs/screenshots/`:

| File | Screen |
|---|---|
| `01_menu.png` | Startup banner and main menu |
| `02_quick_estimate.png` | Quick estimate result |
| `03_comparison.png` | Ranked comparison table and chart |
| `04_monthly.png` | 12-month simulation |
| `05_tilt.png` | Tilt-angle optimizer |
| `06_orientation.png` | Orientation comparison and weather reference |

A complete scripted session is stored in `sample_run.txt`.

---

## 6. Known limitations

- The tilt and orientation factors are simplified rules of thumb.
- Shading, dust, soiling, roof geometry, and panel ageing are not modelled in detail.
- Weather data is historical average data, not a forecast.
- The console does not use live internet weather; city profiles are offline.
- Financial results are not included in the console v1.0.
- This is an educational estimator, not a professional site survey.

---

## 7. Submission package

The 25% checkpoint package is a ZIP file containing:

- the C++ source and build/run scripts,
- `README.md`, `TESTING.md`, and `sample_run.txt`,
- the full explanation guide and formula reference,
- the six screenshots,
- `weather_monthly.csv` — the full 8-city monthly weather dataset (96 rows × 11 columns).

The compiled binary, `.git` folder, and generated report files are not included in the ZIP.
