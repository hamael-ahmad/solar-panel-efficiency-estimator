# Milestone 3 — C++ console improvements

## Completed work

- Modularized the console into seven C++ files: main, console UI, input
  helpers, Standard calculation engine, engine self-test, weather data/CSV,
  and text reports; interfaces are defined in five headers.
- Preserved ordinary menu workflows and the original eight-city datasets.
- Added a session-only performance ratio setting (menu 10); default 0.85,
  accepted range 0–1. Changing PR recalculates the latest analysis and uses
  the same PR for all comparisons and subsequent calculations.
- Corrected annual-average daily energy and annual PSH to use calendar days.
  When an import provides a year, Gregorian leap years are handled; without
  a period the representative 365-day assumption is explicitly displayed.
- Distinguished relative yield coefficient from performance ratio and
  labelled Standard calculation model and dataset attribution.
- Mathematically exact fractional optimum within the existing cosine model
  (absolute latitude). Fixed the tiny negative-gain artifact and clarified
  no unique energy optimum when all candidates produce zero.
- Line-based strict finite numerical parsing and graceful EOF exit.
- New weather importer validates required fields, optional fields when
  provided, complete 12-month profiles, duplicated headers/city-month rows,
  coordinate/source/period consistency, units and plausible ranges.
  Single-line quoted CSV and BOM/CRLF supported; multiline quoted records
  are outside this simple monthly dataset format. Invalid files are rejected
  as a whole; previous imported profile remains available.
- Missing optional columns reported explicitly. Source and calendar year
  retained; optional climate fields checked when supplied but not used in
  Standard energy calculations. The importer does not authenticate provenance.
- Non-destructive weather CSV exports and timestamped report names with
  collision suffixes. Import by default filename or user-provided CSV path.
- Updated build scripts and current documentation, and added regression cases
  for the corrected Standard result and adjustable PR.

## Results

GCC 14.2.0, C++17, -Wall -Wextra -pedantic: fresh build passed with zero warnings.

| Check | Result |
| --- | --- |
| Original three reference configurations, updated daily average | 3/3 pass |
| Existing migration/functional regression suite | 10/10 pass |
| New validation regression suite | 9/9 pass |
| Shared Standard test cases from CSV | 5/5 pass (within 10-test suite) |
| Direct synthetic hand calculations and PR edge cases | Pass |
| Gregorian leap-year/month day count | Pass |
| Internal consistency checks for all eight cities × eight directions | 64/64 pass |
| Normal import/export and new non-overwriting exports | Pass |
| Malformed, duplicate, incomplete and inconsistent CSV rejection | Pass |
| EOF and full-token validation | Pass |
| Report filename uniqueness | Pass |
| Original dataset and website fallback byte identity | Pass |

## Baseline comparison

5.5 kW, Islamabad, PR 0.85:

| Configuration | Original daily kWh | Corrected daily kWh | Unchanged annual kWh |
| --- | ---: | ---: | ---: |
| 34°, South | 21.69 | 21.72 | 7926.30 |
| 0°, South | 18.05 | 18.07 | 6595.61 |
| 34°, East | 17.35 | 17.37 | 6341.04 |

## Limitations and milestone boundary

This milestone improves program reliability, not validated physical accuracy.
The fixed orientation coefficients, including the flat-panel azimuth
limitation, remain part of the original simplified Standard model. Built-in
console climate tables are retained for offline operation and regression
tested against the unchanged canonical CSV. Historical API provenance has
not been independently reproduced. Windows/macOS and Flatpak builds were
not run here; Linux commands and actual packaged archive were tested.

The Advanced calculation model, financial and environmental estimates
(including selection of a credible emission factor), online API integration
and all website pages are not implemented yet. They require the subsequent
approved mathematical and frontend milestones. Main, the original release
tag, and original supplied archive remain unchanged.
