# Final local delivery — milestones 8–10

Preserved both independent engines, seven HTML pages, original datasets, Git history and approved equations. Added browser-only PDF (two or more pages, vector chart), CSV exports (monthly, selected weather, custom comparisons), strict complete monthly dataset import and restore, PNG chart downloads and a GitHub Pages Actions workflow. No new runtime dependencies. PDF uses ASCII Helvetica because external library retrieval was blocked; Unicode names are not fully supported. Imports use the original 11-column template with 96 rows and check radiation/PSH consistency; imported provenance is not independently verified. Imported data is temporary, and the import selects Standard. Weather exports are selected-city summaries, not import templates.

## Tests in this delivery
- C++ build, self-tests, 10 migration and 9 validation regressions passed.
- JS Standard 69 reference/city cases, session tests, three GTI benchmarks passed.
- Advanced parity: 320 configurations, 640 annual and 7,680 monthly results; 70,080 hourly intervals and checksums passed.
- Six static foundation tests passed after updating expected script order.
- Export tests passed: CSV roundtrip and rejection, PDF values and xref; pdfinfo and pdftotext opened generated sample.
- Browser interaction suite attempted but Chromium blocked localhost navigation (ERR_BLOCKED_BY_ADMINISTRATOR). New download UI, responsive and accessibility behavior remain unverified in a real browser. Prior milestone browser results are historical, not new verification. Live API and public deployment unverified. No claim of complete acceptance.

## Run and publish
From root: `python -m http.server 8000 --directory web` then open http://localhost:8000. Console: `./cpp/build.sh` then `./cpp/run.sh`. See root README for Windows commands. Run `node tests/web/exports_test.js` and existing tests in tests/README.md.

Create an empty GitHub repository, configure its URL as origin, then merge the development branch into main locally (original main is retained in this archive), and push main. In repository Settings > Pages choose GitHub Actions. Run the Deploy static website workflow if necessary. Open the URL shown by the deployment job, test all seven pages, live weather, imports, PDF/CSV/PNG downloads and mobile layouts. No remote or authenticated GitHub access was supplied; nothing has been published.
