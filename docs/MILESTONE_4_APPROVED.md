# Milestone 4 — Approved mathematical model specification

Project: Solar Panel Efficiency Estimator, NUST SEECS.
Development baseline: console v1.1, development branch d75f058.
Status: Mathematical model and assumptions approved by the user on 20 December 2026. API retrieval and mathematical implementation remain pending their designated milestone.

## Standard model (retain)

For P = rated panel W × quantity / 1000 kW, H_m = average daily horizontal
peak sun hours of month m (h/day), tilt beta, latitude phi, direction factor
d_A, and performance ratio PR:

- f_tilt = clamp(cos((beta - abs(phi)) × pi / 180), 0, 1)
- E_m = P × H_m × f_tilt × d_A × PR × days_m
- E_year = sum(E_m); E_daily_avg = E_year / days_year
- E_monthly_avg = E_year / 12

Factors (S, SE, SW, E, W, NE, NW, N): 1, .95, .95, .8, .8, .6, .6, .45.
Default PR .85; use same user-selected PR in both models. Existing calendar
handling, panel limits, monthly values and heritage dataset remain available.
No weather multiplier on all-sky solar radiation. The named "efficiency
estimator" predicts electrical energy, not module conversion efficiency.

The Standard model artificially makes South optimum and applies azimuth
penalties even to a flat panel. It has no time-dependent solar geometry or
direct/diffuse/reflected irradiance. Retain it intentionally as the simple
educational baseline.

## Proposed Advanced model — hourly isotropic plane-of-array transposition

No additional consumer inputs. Latitude, longitude, timezone, calendar,
hourly irradiance, and a fixed ground albedo 0.20 are obtained by location
or configured internally. Use identical panel power, count, tilt, azimuth
and PR as Standard. Do not add temperature correction while PR includes
aggregate thermal losses; avoid double counting. This is a simplified
physics-informed model, not PVWatts or a validated commercial simulator.

### Irradiance inputs

GHI = global horizontal irradiance (W/m²)
DHI = diffuse horizontal irradiance (W/m²)
BHI = beam horizontal irradiance (W/m²) = GHI - DHI
DNI = direct normal irradiance (W/m²), optional diagnostic.
Read Open-Meteo historical hourly shortwave_radiation, diffuse_radiation,
direct_radiation, with direct_normal_irradiance optional for checks.
Use requested city coordinates consistently for solar geometry. Record
actual returned grid location and source model. All are backward-hour means,
not instantaneous values.

### Geometry

All trigonometric functions use radians. Azimuth A clockwise from north:
N=0, NE=45, E=90, SE=135, S=180, SW=225, W=270, NW=315 degrees.
Tilt beta measured from horizontal. At each timestamp, compute solar
declination delta and hour angle omega with NOAA fractional-year equations:
gamma = 2*pi/N_days × (day_of_year - 1 + (local_decimal_hour - 12)/24)
eqtime = 229.18 × (.000075 + .001868 cos(gamma) - .032077 sin(gamma)
                   - .014615 cos(2 gamma) - .040849 sin(2 gamma))
delta = .006918 - .399912 cos(gamma) + .070257 sin(gamma)
         - .006758 cos(2 gamma) + .000907 sin(2 gamma)
         - .002697 cos(3 gamma) + .00148 sin(3 gamma)
time_offset = eqtime + 4*longitude_deg_east - 60*UTC_offset_hours
omega_deg = (local_minutes_since_midnight + time_offset)/4 - 180,
wrapped to [-180, 180].
Use Asia/Karachi local standard time UTC+5 for the 2025 city dataset.

In east/north/up axes, a unit sun vector is:
s_E = -cos(delta) sin(omega)
s_N = cos(phi) sin(delta) - sin(phi) cos(delta) cos(omega)
s_U = sin(phi) sin(delta) + cos(phi) cos(delta) cos(omega).

The front-surface unit normal is:
n_E = sin(beta) sin(A)
n_N = sin(beta) cos(A)
n_U = cos(beta).

The cosine of the angle of incidence is dot(s,n). Solar zenith cosine is s_U.
The vector formulation avoids an undefined azimuth near the zenith.

### Hourly transposition

Because observations are backward-hour averages, use 12 equally spaced
five-minute midpoint solar positions over each preceding hour (e.g.
13:00 means samples 12:02:30 through 12:57:30). For those samples define

c_z_bar = mean(max(0, s_U))
c_i_bar = mean(max(0, dot(s,n)) when s_U > 0, otherwise 0).

Assuming direct normal irradiance is approximately constant over the sunlit
part of an hour, the beam transposition ratio is c_i_bar / c_z_bar. This is an
interval-averaged adaptation of the usual cosine-projection ratio, not a
claim that the irradiance was constant or that this is a published full
solar model.

- POA_beam = BHI × c_i_bar / c_z_bar if c_z_bar > 0.
- POA_sky = DHI × (1 + cos(beta))/2 (isotropic sky).
- POA_ground = GHI × 0.20 × (1 - cos(beta))/2 (uniform ground reflection).
- POA_total = POA_beam + POA_sky + POA_ground.

The diffuse and ground components are not subject to the direct-beam cosine.
Never use negative beam on the front surface. For beta=0, the formula
reduces to GHI for any azimuth, resolving the Standard model's flat-panel
problem. If BHI=0, beam is zero without division. If BHI is positive while
calculated daylight projection is effectively zero, flag the interval;
refine geometry/timestamp verification before accepting data. Treat any
small numerical rounding reconciliation as an explicit documented tolerance,
not fabricated irradiance. Reject unresolved invalid data or use a verified
complete fallback. Test near-horizon ratios and effective DNI for suspicious
spikes; do not hide them with arbitrary clamping.

### Electrical energy

At 1,000 W/m² reference irradiance:

E_hour(kWh) = P(kW) × POA_total(W/m²)/1000 × PR × 1 hour.

Sum into local-calendar months and year; derive average day and month in
the same way as Standard. POA can exceed horizontal GHI legitimately;
do not clamp its gain to one. PR is applied only once. Neither the original
tilt/direction factors nor today's cloud/weather presets are applied.

### Synthetic acceptance example (not real city/weather output)

One constant solar position for an illustrative one-hour interval: solar
zenith 35°, Sun azimuth 180°, GHI=800, DHI=150, BHI=650 W/m².
5.5 kW system, PR=0.85, albedo=.20:

| Tilt | Direction | POA W/m² | Energy kWh |
|---|---|---:|---:|
| 0° | North | 800.00 | 3.7400 |
| 0° | South | 800.00 | 3.7400 |
| 30° | South | 941.15 | 4.3999 |
| 30° | East | 713.59 | 3.3360 |
| 30° | North | 486.02 | 2.2721 |

Actual Advanced annual estimates cannot be produced yet using the submitted
monthly-only historical CSV. No invented real-world values are provided.

## Data availability and API strategy

Existing 2025 CSV: 96 monthly records, includes GHI-derived PSH but no hourly
timestamped direct/diffuse irradiance. It cannot uniquely determine POA for
arbitrary direction and tilt. Retain it unchanged as the Standard fallback.

Proposal: acquire independent, reproducible 2025 hourly traces for the
same eight cities, pinned to ERA5 (or consult again if actual response tests
show the documented variables unavailable). Include extra day 2026-01-01,
keeping exactly the intervals ending 2025-01-01T01:00 through
2026-01-01T00:00 for the local calendar. 8760 hourly rows/city = 70,080 rows.
For the local month, assign each observation to the start of its interval.
Document exact request URL, time/units, requested/returned coordinates,
source model, download timestamp and hashes. Fetch from browser on demand,
cache one trace per selected city in memory, do not refetch upon panel
edits. Forecast/current conditions retrieved separately for display.
Use in-app historical dataset cache for the session; no persistent storage.

Documented example request (unverified live response in current tool):
https://archive-api.open-meteo.com/v1/archive?latitude=33.6844&longitude=73.04329&start_date=2025-01-01&end_date=2026-01-01&hourly=shortwave_radiation,diffuse_radiation,direct_radiation,direct_normal_irradiance&timezone=Asia%2FKarachi&models=era5

Derive monthly average daily H from same hourly GHI (sum GHI × 1h/1000
divided by calendar days). For Standard vs Advanced comparison, both modes
must use this paired hourly-derived monthly GHI and the same period, input
values and PR. The original supplied dataset may produce different Standard
values if retrieved weather model values differ; label and preserve the
legacy Standard fallback, do not silently rescale the new data to fit it.

Bundle verified hourly fallbacks for all eight locations for both
applications. C++ reads local data; JavaScript fetches the static data files
or the live browser API. In the event no valid hourly trace is available,
show Advanced unavailable with reason; Standard continues on the supplied
monthly fallback. Imported monthly-only CSV is Standard-only. Never compare
models based on different data periods or different radiation sources.

API documentation confirms radiation variable availability and ERA5 solar
radiation support. A sample direct API query was not accessible through the
research tool, so actual JSON schema/value/coverage and browser CORS response
must still be verified before integration. Do not claim data was downloaded.

Part of the design is to precompute solar vectors/history once per dataset,
reuse month totals, and evaluate all eight directions and 0–90° integer
candidate tilts for automatic optimization. Cache same-model results and
chunk optimization or use a vanilla JS worker if profiling shows a need.
No cloud backend is required.

## Financial and environmental calculations

Proposed common defaults for both applications:
- Editable illustrative tariff: 50 PKR/kWh (original project document
  assumption, not a regulated current tariff).
- Fixed ground albedo: 0.20 (Advanced only).
- Carbon factor: 0.278 kg CO2/kWh, IGCEP 2025–35 R2 section 6.10, printed
  page 79, report estimate for FY2024–25 electricity generation.

Monthly or annual indicative value in PKR = energy (kWh) × tariff (PKR/kWh).
Avoided CO2 in kg = energy (kWh) × 0.278 kg CO2/kWh.
No equivalent trees. Assume all estimated energy displaces grid electricity
at the selected value; actual savings depend on self-consumption, export
credit, tariff structure, taxes and fees. The national generation average
is an illustrative emissions factor, not a marginal or lifecycle factor and
not guaranteed actual avoided emissions. No investment recommendation.

For the original Standard baseline (Islamabad, 5.5 kW, 34°, South, PR .85,
7,926.30 kWh/year), illustrative annual value = 396,315 PKR, average
monthly value = 33,026.25 PKR, estimated annual CO2 avoided = 2,203.51 kg.

## Acceptance test plan

- Existing five Standard vectors stay valid for their original dataset.
- Exact flat panel POA=GHI at all eight azimuths; nonnegative irradiance
  and energy; no beam on rear face, and zero at night for zero radiation.
- Fully diffuse input: direct beam zero; sky and ground view-factor checks.
- Synthetic fixtures above, zero PR/zero radiation, different panel
  capacities, linear PR scaling, leap year and month/year rollup.
- Exactly 8760 timestamps for 2025 local intervals, ordered, no duplicates,
  correct end-of-hour boundary, valid unit strings and no nulls.
- Reject material BHI/DHI/GHI closure error; log tiny rounding tolerances,
  invalid darkness/daylight pairs, implausible effective DNI and missing values.
- C++ and JS test fixture parity (full precision relative tolerance 1e-6
  plus a small absolute tolerance for zero; display rounding separately).
- Compare selected panel geometries against Open-Meteo GTI or pvlib
  isotropic transposition as a numerical benchmark, checking dataset,
  angle convention, time interval and albedo; no claim of physical accuracy
  without independent measured PV energy or irradiation validation.
- Verify offline fallback with API unavailable and import-only Standard mode.
- Ensure responsive slider and direction changes without repeated API calls.

## References

1. Sandia PV Performance Modeling Collaborative, Angle of Incidence:
   https://pvpmc.sandia.gov/modeling-guide/1-weather-design-inputs/plane-of-array-poa-irradiance/calculating-poa-irradiance/angle-of-incidence-clone-2/
2. Sandia PVPMC, POA Beam:
   https://pvpmc.sandia.gov/modeling-guide/1-weather-design-inputs/plane-of-array-poa-irradiance/calculating-poa-irradiance/poa-beam/
3. Sandia PVPMC, Isotropic Sky Diffuse Model:
   https://pvpmc.sandia.gov/modeling-guide/1-weather-design-inputs/plane-of-array-poa-irradiance/calculating-poa-irradiance/poa-sky-diffuse/isotropic-sky-diffuse-model/
4. Sandia PVPMC, POA Ground Reflected:
   https://pvpmc.sandia.gov/modeling-guide/1-weather-design-inputs/plane-of-array-poa-irradiance/calculating-poa-irradiance/poa-ground-reflected/
5. NOAA, General Solar Position Calculations:
   https://gml.noaa.gov/grad/solcalc/solareqns.PDF
6. Open-Meteo Historical Weather API:
   https://open-meteo.com/en/docs/historical-weather-api
7. NREL, PVWatts Version 5 Manual (nameplate reference, not adoption of
   full PVWatts physics): https://www.nrel.gov/docs/fy14osti/62641.pdf
8. IGCEP 2025–35 R2, section 6.10:
   https://www.nepra.org.pk/Admission%20Notices/2025/08%20Aug/IGCEP_2025-35_R2.pdf#page=128
9. Open-Meteo terms for non-commercial use and attribution:
   https://open-meteo.com/en/terms

## Approved decisions

The user approved hourly isotropic POA transposition, fixed albedo 0.20,
2025 paired data/fallback strategy, editable 50 PKR/kWh illustrative tariff,
and fixed 0.278 kg CO2/kWh generation factor. Equations are approved for
implementation in the appropriate development milestone. Actual API
feasibility must be established before production integration.
