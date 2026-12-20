# Test layout

- `shared/calculation_cases.csv`: the three original console-v1.0 reference cases,
  transcribed unchanged from the built-in self-test. These are baseline
  regression cases, not independent physical model validation. Update them only
  with an approved mathematical change.
- `cpp/migration_smoke.py`: optional Python 3 standard-library test driver that
  checks the original console workflows, the migrated paths, and dataset
  preservation. It compiles no new calculation code; build the console first.
- `web/`: reserved for web tests once the application is implemented.

From the repository root on Linux/macOS:

```bash
./cpp/build.sh
./cpp/run.sh --test
python3 tests/cpp/migration_smoke.py
```

Known defects from the audit (strict CSV parsing, duplicate records, EOF handling
and daily/annual averaging) are deliberately left unchanged during migration.
