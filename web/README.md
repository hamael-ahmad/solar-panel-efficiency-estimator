# Web application

Reserved for the independent seven-page static site. Milestone 2 establishes the
directory layout only; no HTML pages, calculation engine, interactive controls,
or API integration have been implemented. Planned stack: HTML, CSS, vanilla
JavaScript, Chart.js and browser-side PDF generation.

`data/weather_monthly.csv` is the offline fallback copy of the canonical dataset
in `../data/weather_monthly.csv`. Keep the files synchronized and verify the
copy with the migration test. No C++ executable is required by the future site.
