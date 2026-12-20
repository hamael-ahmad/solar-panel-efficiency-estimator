# Milestone 6 — interactive website pages

The seven separately addressable pages retain the Milestone 5 navigation,
light/dark themes, text scaling, responsive foundations and in-memory state.
The console, baseline Git tag, original main branch, shared reference
vectors and supplied historical CSV remain unchanged.

## Implemented

| Page | Functional scope |
| --- | --- |
| Home | New original generated rooftop image, how it works, actionable links |
| Estimator | Eight cities; wattage presets/custom, quantity, capacity; tilt presets, slider, number, optimum; eight-way compass, direction select/optimum; PR and illustrative tariff; live Standard results, breakdown, recommendations, monthly chart, value and CO2 estimates |
| Monthly analysis | Shared city/configuration, 12-month chart and table, annual total, highest/lowest months, period/provenance |
| Optimization | Exact optimum for Standard at absolute latitude with South direction factor; all eight directions at common optimum tilt; 2–10 custom cases, matching inputs, ranked results and differences; apply optimum |
| Weather | Shared city, actual historical PSH, temperature, cloud cover and radiation values, monthly chart/table, dataset reload/error recovery, local-load timestamp, CSV download; live API explicitly not connected |
| Reports | Editable temporary title/name, actual current configuration and report preview, monthly table/chart, source CSV download |
| About | Project objectives, methodology, assumptions, tariff/CO2 factor and team |

To make the interactions meaningful rather than use fake numbers, the
already established Standard model has been ported into a small independent
JavaScript calculation module and applied to the unchanged historical file.
This is a Standard-only local-data preview. Full source/model integration and
new hourly Advanced calculation remain Milestone 7. The actual factor and
tariff are those approved at Milestone 4; the C++ addition of those estimates
remains a future integration task.

For Islamabad, 550 W x 10, 34 degrees South, PR 0.85, the result is
7,926.30 kWh/year, 21.72 kWh/day and 660.52 kWh/month. The Standard API
refuses invalid config values or unsupported Advanced models. All views
use the same model and per-session data, including the displayed bar values.
If a user enters invalid input or a dataset reload fails, affected results
are hidden, not silently reused.

## Architectural choices

- `model.js`: pure equations, strict bundled monthly CSV schema, validation,
  day counts, result and comparison helpers; CommonJS export for Node tests.
- `session.js`: shared input/config state, cases, report details, one
  deduplicated asynchronous local dataset loader; no persistence.
- `pages.js`: page controllers, native markup chart/table rendering, delegated
  real interactions, race-safe page initialization and error messages.
- `assets/images/solar-rooftop.webp`: original AI-generated illustrative image
  made for this project; optimized from 1672 x 941 PNG to WebP (184 KiB).
  No third-party photo attribution or real-location claim.

Native HTML/CSS charts provide clickable/keyboard-focusable bars and exact
values without a runtime package. Chart.js proper remains outstanding,
as do jsPDF and PNG exports. The Advanced option is explicitly unavailable
rather than generating a fabricated estimate. Browser testing has not
established WCAG conformance or fully verified responsive behavior.

## Verification

- All 6 foundation structural/syntax/state/contrast groups passed.
- All five shared reference vectors and all 64 city-direction numerical
  comparisons passed (69 cases), plus separate validation, zero, leap-year,
  optimization and comparison assertions.
- Shared session test passed: deduplication, input/state handling, source
  relative path, failed reload, recovery and report details.
- Browser workflow suite is included but not successfully executed; the
  environment's /usr/bin/chromium launcher references an absent executable.
  Real-browser interaction and viewport testing remain pending.
- The unchanged C++ console built successfully; all 3 engine self-tests and
  19 existing regression tests passed.

## Boundary

Milestone 7: Open-Meteo historical/current integration, verified historical
hourly source and fallback, Advanced model, paired-period comparison,
consistent models across C++ and JS, Chart.js integration.
Milestone 8: jsPDF, data import/export and PNG downloads.
Milestone 9: full graphical and numerical verification.
Milestone 10: user-approved GitHub Pages deployment.
