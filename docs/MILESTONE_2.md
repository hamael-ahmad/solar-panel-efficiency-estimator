# Milestone 2 — repository restructuring

## Scope

Approved migration only. Work was performed in a new copy of the supplied
archive. The original archive and extracted working tree were not modified.

- Restored six tracked omissions from the existing v1.0-console commit:
  build and run scripts, the explanation guide, viva demonstration script,
  submission notes and web placeholder.
- Created the development branch from the original main commit `359adbf`.
- Moved the existing, unmodified C++ source to `cpp/src/main.cpp`.
- Moved the historical dataset to `data/weather_monthly.csv`, retaining bytes.
- Copied the same dataset to `web/data/weather_monthly.csv` as a future fallback.
- Moved original testing report and recorded demonstration into `docs/`.
- Adapted launch scripts: `cpp/bin/` for compiled outputs and `cpp/runtime/`
  for working CSV and generated reports. First launch copies the canonical
  dataset; subsequent launches preserve the user's working CSV.
- Removed the untracked platform-specific executable from the development
  copy. Both generated directories are ignored.
- Added shared regression cases and a migration smoke test.
- Added web scaffolding, without implementing any HTML pages or frontend
  functionality.
- Updated current README; retained historical docs and screenshots unchanged.

## Verification

Linux, GCC 14.2.0, C++17, -Wall -Wextra -pedantic.

| Test | Result |
| --- | --- |
| Bash syntax, build and run scripts | PASS |
| Fresh build | PASS (no warnings) |
| Original console engine self-test | PASS (3/3 reference cases) |
| Shared cases against console outputs | PASS (3 cases) |
| Demo, monthly, tilt, direction, report, help and exit | PASS |
| Configuration comparison and sorting | PASS |
| Existing quick estimate range checks | PASS |
| No-analysis guard | PASS |
| CSV export and valid import round trip | PASS |
| Missing and malformed header/incomplete CSV handling | PASS |
| Dataset copy identity and 96-record structure | PASS |
| Launcher from outside project, first launch working copy, preservation of edited CSV | PASS |

The Python 3 standard-library smoke driver aggregates these checks into 10
unittest tests; all passed. Windows, macOS, and the Flatpak compiler fallback
were not executed in this environment.

## Baseline integrity

The source file and canonical dataset retain their original SHA-256 digests:

- C++ source: be34a25c02c2f30b7f2e79b686cc2b9b1ac70f6c66ef136ab2fc5ce767cc4cac
- Canonical CSV and web fallback: 994792160271565180da5f7e12ac35a7eb5d6df50c0abac38d0b6a299f6bd2f4

All three recovered documentation files, original formulas, historical testing
report, sample run and six screenshots remain byte-identical to the v1.0
Git baseline; historical path references remain intentionally unedited.
The active README supplies the current paths.

The existing calculation engine, model assumptions, interfaces and known
input-validation defects have not been altered. In particular, the original
daily/annual averaging discrepancy, malformed CSV acceptance, duplicate
record handling and EOF loop are deferred to approved improvement work.
CSV export still writes the console's working CSV; it no longer risks
overwriting the tracked historical data when launched using cpp/run.sh.

## Next milestone (not started)

C++ improvements: scope the code separation, improve input and CSV validation,
make average daily output consistent, improve reporting and usability, and
retain valid existing workflows. Any new mathematical model remains subject
to the subsequent explicit mathematical approval milestone.

No merge into main, no remote push, and no GitHub Pages deployment performed.
