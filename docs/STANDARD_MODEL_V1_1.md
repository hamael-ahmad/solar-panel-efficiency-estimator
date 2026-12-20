# Current Standard model (v1.1)

The underlying simplified tilt and direction factors are unchanged from
console v1.0. The correction in Milestone 3 concerns the averaging method,
calendar day counts, and configurable performance ratio, not a new
irradiance model.

For installed capacity P = panel watts × quantity / 1000 (kW), monthly
peak sun hours H[m] (h/day), tilt factor f = clamp(cos((tilt - abs(latitude))
× pi / 180), 0, 1), direction factor d, performance ratio PR, and month day
count D[m]:

- Monthly energy (kWh) = P × H[m] × f × d × PR × D[m].
- Annual energy = sum of the 12 monthly values.
- Annual-average daily energy = annual energy / sum(D[m]).
- Mean monthly energy = annual energy / 12.
- Weighted annual mean PSH = sum(H[m] × D[m]) / sum(D[m]).
- Relative yield coefficient (%) = f × d × PR × 100; distinct from PR and
  neither is the physical module efficiency.

The built-in 2025 calendar has 365 days. Imported datasets with a supplied
calendar year (1900–2100) use the appropriate Gregorian leap-year day count.
If period is unspecified the program explicitly reports a representative
365-day year. PR is adjustable from 0 to 1, default 0.85, and applies uniformly
to all configurations. PR 0 represents no usable production, not a valid
site-design recommendation.

## Reference example

Islamabad, 550 W × 10, 34°, South, PR 0.85:

- 5.5 kW installed capacity.
- 7,926.30 kWh estimated annual production (unchanged).
- 21.72 kWh/day annual-average output (formerly 21.69).
- 660.52 kWh average monthly output.

See `tests/shared/calculation_cases.csv` for additional reproducible vectors.

## Limits

The heat, shading, azimuth and angle of incidence of actual installations
are not physically simulated by this Standard model. In particular,
direction still affects a zero-tilt panel in the simplified formula and
South is always the best direction under the assumed factors. Correcting
these limitations requires the separate Advanced model approval process.
The exact fixed-tilt optimum **within the Standard model** is the absolute
latitude, not a claim about the physically optimal installation.

No live weather correction is applied to historical PSH. Imported PSH is
assumed to include weather effects; optional radiation and metadata fields
are checked when supplied, not independently sourced. No financial tariff
or CO₂ factor has been adopted in this milestone.
