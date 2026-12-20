# Web application

## Milestone 6 interactive pages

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
The Standard preview is functional using the bundled 2025 monthly CSV:
`js/model.js` contains the unified validation, formula, comparison and
optimization logic; `js/session.js` maintains configuration, loaded data and
temporary report details in memory; `js/pages.js` initializes active pages on
`solar:pagechange`, renders calculations, controls, tables and accessible native
bar charts. Invalid inputs and data retrieval failures hide affected results.

The visualizations are native HTML/CSS interactive bar charts for this
checkpoint. Chart.js integration remains outstanding. Current weather, hourly
data, Advanced calculations, PDF/CSV/PNG exports and general CSV imports are
not implemented at this milestone; no dummy results are shown.

The generated rooftop photo in `assets/images/solar-rooftop.webp` was made with
OpenAI image generation for this project and optimized to WebP. It is
illustrative, not a photograph of any identified real site. No external image
or icon library is required.

The project includes no cookies, browser storage, authentication, or backend.
See ../tests/README.md for automated checks and outstanding real-browser QA.
