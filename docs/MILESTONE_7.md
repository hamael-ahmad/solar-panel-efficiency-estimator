# Milestone 7 — hourly Advanced model and source integration

## Implemented

- The approved Standard baseline is unchanged. The second, independent
  C++17 and JavaScript Advanced engine implements NOAA local-hour solar
  positions, 12 five-minute midpoint samples, sunlit incidence projection,
  isotropic sky diffuse, ground reflection with albedo 0.20, and one
  application of the user-selected performance ratio.
- Actual Open-Meteo ERA5 2025 archive retrieved and validated for all eight
  cities. Raw responses for the web app are in web/data/hourly. Independent CSV
  inputs for the C++ app are in data/hourly; both include a matching
  manifest with exact request URLs, retrieval times, grid coordinates,
  source labels and SHA-256 hashes. The API request includes January 1, 2026 so the
  interval ending at local midnight is included. Only the 8,760 intervals
  starting in 2025 contribute to each annual estimate (70,080 total).
- Browser supports explicit legacy monthly Standard, paired hourly Standard,
  and Advanced modes; selecting Advanced selects hourly. Both models use
  identical period, source, panel settings and PR for comparisons. The
  bundled snapshot is preferred initially to avoid repeated external
  requests; explicit refresh tries the real historical API first then
  a validated alternate. If both hourly sources fail, only the original
  monthly Standard fallback remains; Advanced reports unavailable.
- Separate current-weather endpoint retrieves temperature, humidity, cloud
  cover and wind speed, validates units/time and drops failed/stale data.
  It does not change historical energy estimates. Real direct API
  requests succeeded, but unmocked browser fetches in this executor
  returned "Failed to fetch" even with its configured proxy. A deterministic
  real-browser response test passed; production HTML contains no fake
  current conditions. Live fetching must be verified after hosting.
- Real Chart.js 4.4.9 bundled locally with its MIT license; no CDN needed.
  Accessible exact-value HTML charts remain as fallback. Chart theme colors
  are recreated on theme change, with no animation.
- C++ menu 11 calculates the same paired monthly/annual estimates and
  both optimum geometries; menu 12 adjusts illustrative tariff. Legacy
  Standard menu and latest-analysis/report storage remain separate.
- Verified monthly/annual indicative value (default 50 PKR/kWh), CO2
  (0.278 kg/kWh), source-dependent breakdown and model-aware optimization.

## Actual data provenance

The data are ERA5 reanalysis from the Open-Meteo Historical Weather API,
not direct site measurements. The approved coordinates from the supplied
monthly data are used for solar geometry; each returned grid coordinate
is separately recorded. See web/data/hourly/manifest.json for every exact
request and retrieval timestamp. The API specifies backward-hour means
for the solar variables (W/m²). Data attribution: Open-Meteo / ECMWF ERA5,
https://open-meteo.com/en/docs/historical-weather-api, terms
https://open-meteo.com/en/terms; data and model are educational estimates.
The original supplied monthly CSV is preserved byte-for-byte; its exact
original retrieval parameters remain unverified.

Validated timestamps, complete ordered intervals, UTC+5, units, grid
distance, finite nonnegative values and irradiance closure. The integer
rounding tolerance is 1.5 W/m² for GHI/DHI/BHI closure (three independent
rounded values); an isolated no-sun beam residual at most 1 W/m² can be
reconciled explicitly into diffuse. Effective and reported DNI above
1600 W/m² are rejected as a plausibility screen, not silently clipped.
No supplied hourly trace required any rounding reconciliation or low-light
correction. Max effective DNI across all eight cities: 1021.4 W/m².
No synthetic irradiance used for production.

The browser verifies raw JSON SHA-256 via Web Crypto on localhost/HTTPS.
The packaging tests verify raw and CSV file checksums. The C++ runtime
independently validates CSV structure, timestamps, irradiance/geometry
and selected city/year, but does not compute a cryptographic hash.
The two file representations are generated from the same raw payload.

## Example verified results

Islamabad, 550 W × 10, tilt 34°, South, PR 0.85, same 2025 ERA5 archive:

| Result | Standard | Advanced |
|---|---:|---:|
| Annual energy (kWh) | 8,507.56 | 9,705.92 |
| Average daily (kWh/day) | 23.31 | 26.59 |
| Average monthly (kWh/month) | 708.96 | 808.83 |
| Indicative value (PKR/year, tariff 50) | 425,377.87 | 485,295.99 |

Advanced is 14.09% higher on these identical inputs, not a promise of
more measured production. The original monthly-only Standard example
(7,926.30 kWh/year) uses a different solar source and must not be presented
as the reference for this paired comparison.

## Numerical benchmark

Downloaded actual Open-Meteo ERA5 global_tilted_irradiance for Islamabad 2025,
same returned grid, same GHI each hour and same fixed panel orientations.
Raw responses and SHA-256 hashes are in tests/shared/benchmarks, verified by
tests/web/benchmark_test.js. The Open-Meteo azimuth convention is south=0,
east=-90, north=±180; the project uses clockwise-from-north.

| Configuration | Open-Meteo GTI (kWh/m²/year) | Our POA (kWh/m²/year) | Difference |
|---|---:|---:|---:|
| Flat, North | 1819.826 | 1819.826 | 0.000% |
| 34° South | 2069.946 | 2076.133 | +0.299% |
| 34° East | 1666.752 | 1677.353 | +0.636% |

Small deviations are expected due to different solar geometry/
transposition implementation; this is a model-to-model numerical check,
not physical validation against measured PV energy.

## Tests

- All 70,080 actual intervals, raw/CSV hashes, order and quality checks
  pass. All eight directions at zero tilt reproduce horizontal radiation.
- 320 configurations, 640 annual model values and 7,680 monthly values
  agree across independent C++ and JS within 1e-6 relative tolerance.
  Value/CO2, zero PR and integer-grid optimum for all eight cities agree.
- Five original Standard vectors and 64 original city-direction cases,
  all 3 console self-tests and 19 existing regression tests pass.
- Synthetic POA examples, fully diffuse input, leap-year day counts,
  zero PR, invalid archive schema/units/time/geometry and closure tests pass.
- Real browser obtained via a test-only Chromium 131 package; three
  browser suites exercise actual app behavior. Foundation viewport tests
  covered all seven pages at 320–1440px, both themes, 100%/125% text,
  responsive menu, history, keyboard and source downloads. Fixed two issues:
  reduced-motion transitions on font size and min-content chart overflow.
  Browser interactions use actual bundled historical data; external API
  success/failure simulations are explicit test-only fixtures. Actual
  direct current/weather API retrieval succeeded, browser live fetch did
  not. Recheck live fetch on GitHub Pages. Screenshots under
  docs/screenshots/milestone-7 were captured in the test browser.

## Reproduce archive (optional)

No data download is required to run either application. To independently
retrieve the same fixed period, run Python 3 + curl (network required),
then Node.js 18+ for the validation/asset preparation. Example:

```bash
python3 tools/fetch_hourly.py hourly-download
node tools/prepare_hourly.js hourly-download
```

The preparer validates all eight traces before replacing assets. Compare
manifest values/hashes and rerun test suites if the API changes any values.
Do not substitute invented data if retrieval fails. The original supplied
monthly fallback is never edited.

## Boundary

Milestone 8: browser-generated PDF, validated general CSV imports, calculated
CSV exports and chart PNG downloads; report preview already uses the active
model. Milestone 9: further full testing, usability and accessibility review.
Milestone 10: authorized GitHub Pages deployment. No deployment performed.
