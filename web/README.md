# Web application

## Milestone 5 foundation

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
No application backend or build step is required. Using file:// directly
allows regular navigation but resets state on each separate page load.

`css/themes.css` defines semantic colors for the light and dark palettes.
`css/main.css` defines the base typography, grid, spacing and focus behavior;
`css/components.css` defines the navigation, cards, controls, table styles,
mobile layouts and notifications. `js/state.js` keeps appearance state solely in
memory. `js/app.js` builds the common header/footer and loads real HTML page
content on same-origin navigation while retaining state; History API supports
Back/Forward. With JS disabled, regular navigation remains available.

The local monthly CSV is a byte-identical copy of the canonical
`../data/weather_monthly.csv`. It can be downloaded from Weather and Reports.
Live weather, hourly data, calculator controls, charts and PDF/report
generation are not implemented at this milestone. No dummy results are shown.
Chart.js, jsPDF and the licensed visual assets are planned for later milestones.

The project includes no cookies, browser storage, authentication, or backend.
See ../tests/README.md for automated checks and outstanding real-browser QA.
