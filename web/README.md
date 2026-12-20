# Web application

## Milestone 7 interactive application

The static frontend has seven separately addressable pages:

- `index.html` — home
- `estimator.html` — estimator
- `monthly-analysis.html` — monthly analysis
- `optimization.html` — optimization
- `weather-locations.html` — weather and locations
- `reports.html` — reports and datasets
- `about.html` — methodology and team

Serve the directory from the repository root:

```bash
python3 -m http.server 8000 --directory web
```

Open http://localhost:8000/ (Windows: replace python3 with py). Everything in
the frontend uses relative paths, so it can be hosted under a project subpath.
No application backend or build step is required. Serve via HTTP: file:// may
block local CSV fetches and resets in-memory state on separate page loads.

`css/themes.css` defines semantic colors for the light and dark palettes.
`css/main.css` defines the base typography, grid, spacing and focus behavior;
`css/components.css` defines the navigation, cards, controls, table styles,
mobile layouts and notifications. `js/state.js` keeps appearance state solely in
memory. `js/app.js` builds the common header/footer and loads real HTML page
content on same-origin navigation while retaining state; History API supports
Back/Forward. With JS disabled, regular navigation remains available.

The local monthly CSV is a byte-identical copy of the canonical
`../data/weather_monthly.csv`. It can be downloaded from Weather and Reports.
The original 2025 monthly Standard source remains available as the default.
Select the hourly ERA5 source or Advanced to load a complete verified archive
for the selected city. Both models use the same hourly-derived monthly GHI,
configuration and calendar period in a paired comparison.

- `js/model.js` unifies configuration validation, result formatting, Standard
  equations and dispatch to Advanced.
- `js/advanced.js` computes local-hour NOAA solar geometry, irradiance checks,
  isotropic POA, monthly sums, and per-direction optimum integer tilt.
- `js/weather-api.js` verifies local SHA-256 checksums and tries the fixed-period
  Open-Meteo ERA5 archive API on refresh; it also validates separate current
  weather responses. The local verified archive is the alternate if a refresh
  fails. Current weather is not substituted with old data.
- `js/session.js` caches a single validated trace per city in memory, retaining
  the configuration, current weather and temporary report details during
  in-page navigation; no refetch on panel edits.
- `js/pages.js` initializes active pages, renders both models, provides Chart.js
  charts and an accessible HTML exact-value fallback. If Chart.js is absent,
  the HTML bars remain functional.
- `assets/vendor/chart.umd.min.js` is the pinned Chart.js 4.4.9 MIT library;
  accompanying license included. No CDN requests are needed by users.
- `data/hourly/manifest.json` contains exact acquisition requests, returned
  grid locations, retrieval times, source/units, SHA-256 hashes and quality
  diagnostics. JSON is the verbatim API response; CSV in the separate canonical
  repository data/hourly folder has the 8,760 selected 2025 local-time
  intervals for the independent C++ application.

Serve from localhost or HTTPS (Web Crypto SHA-256 verification requires a
secure context). Failed live archive requests fall back to bundled validated
hourly data; if both hourly sources fail, Standard can use the original
monthly CSV, but Advanced is unavailable and no comparison is shown.
Current API access succeeded via direct retrieval but unmocked test-browser
network fetches failed; deterministic browser tests verified both success
and failure response paths. GitHub Pages live access must be checked later.

Reports supports offline PDF downloads, three calculated CSV exports and temporary imports of the complete eight-city monthly CSV template. Every chart has a PNG download. The PDF writer uses built-in Helvetica and vector graphics, without external dependencies; non-ASCII characters are replaced with question marks.

The generated rooftop photo in `assets/images/solar-rooftop.webp` was made with
OpenAI image generation for this project and optimized to WebP. It is
illustrative, not a photograph of any identified real site. No external image
or icon library is required.

The project includes no cookies, browser storage, authentication, or backend.
See ../tests/README.md for automated checks and real-browser QA and remaining deployment checks.
