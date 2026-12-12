# Formula Reference — Solar Panel Efficiency Estimator

> **Quick-reference card for the calculation engine.**  
> Full teaching explanations: [EXPLANATION.md](EXPLANATION.md)  
> Project overview: [README.md](../README.md)

**Last updated:** 12 December 2026 — after Step 3  
**Course:** Fundamentals of Computer Programming · **Section:** BSAI-3A  
**Team:** Hamail Ahmad (585160), Manahil Fatima (593296), Zaib Fatima (612199)

---

## 1. Symbols and units

| Symbol | Meaning | Unit |
|---|---|---|
| `P_panel` | rated power of one panel | W |
| `N` | number of panels | count |
| `P_system` | total system size | kW |
| `H` | peak sun hours | h/day |
| `θ` | panel tilt angle | degrees |
| `φ` | site latitude | degrees |
| `f_tilt` | tilt correction factor | 0–1 |
| `f_dir` | orientation correction factor | 0–1 |
| `f_weather` | weather correction factor | 0–1 |
| `PR` | performance ratio (system efficiency) | 0–1 |
| `E_day` | energy in one day | kWh |
| `E_month` | energy in one month | kWh |
| `E_year` | energy in one year | kWh |

Useful conversions:

```text
1 kW        = 1,000 W
1 kWh       = 1 kW × 1 hour
1 kWh       = 3.6 MJ
1 PSH       = 1 kWh/m²/day
radians     = degrees × π / 180
```

---

## 2. Default constants

| Constant | Value | Meaning |
|---|---:|---|
| `PR_DEFAULT` | 0.85 | 85% performance ratio |
| `CO2_FACTOR` | 0.42 kg/kWh | grid CO₂ estimate |
| `TREE_ABSORPTION` | 21 kg/year | CO₂ absorbed by one mature tree |
| `DEFAULT_TARIFF` | 50 PKR/kWh | electricity price |
| `DEFAULT_COST_PER_WATT` | 150 PKR/W | installed system cost |

Days in each month:

```text
Jan 31, Feb 28, Mar 31, Apr 30, May 31, Jun 30,
Jul 31, Aug 31, Sep 30, Oct 31, Nov 30, Dec 31
```

---

## 3. Core energy formulas

### 3.1 System size

```text
P_system = P_panel × N / 1000
```

Example: `550 W × 10 / 1000 = 5.5 kW`

### 3.2 Peak sun hours

```text
H = solar radiation [MJ/m²/day] / 3.6
```

`H` is the number of equivalent hours at the standard irradiance of **1,000 W/m²**.
It already includes the effect of day length and clouds.

### 3.3 Tilt factor

```text
optimal_tilt = |φ|
difference   = |θ − optimal_tilt|
f_tilt       = cos(difference)
f_tilt       = clamp(f_tilt, 0, 1)
```

Clamp means:

```text
if f_tilt < 0 → 0
if f_tilt > 1 → 1
```

Seasonal rule of thumb:

```text
summer tilt   ≈ |φ| − 15°
year-round    ≈ |φ|
winter tilt   ≈ |φ| + 15°
```

Example: Islamabad latitude = 33.68°, so the year-round tilt is about **34°**.

### 3.4 Orientation factor

| Direction | `f_dir` |
|---|---:|
| South | 1.00 |
| Southeast | 0.95 |
| Southwest | 0.95 |
| East | 0.80 |
| West | 0.80 |
| Northeast | 0.60 |
| Northwest | 0.60 |
| North | 0.45 |

### 3.5 Weather factor

**Apply only in manual sunlight mode.** City profiles already include real weather in their
sun-hour data.

| Weather | `f_weather` |
|---|---:|
| Clear / Sunny | 1.00 |
| Partly cloudy | 0.80 |
| Cloudy | 0.55 |
| Hazy / Smoggy | 0.60 |
| Rainy | 0.25 |

In city-profile mode use:

```text
f_weather = 1.00
```

### 3.6 Performance ratio

```text
PR = inverter efficiency × (1 − system losses)
```

Example: `0.96 × (1 − 0.12) = 0.96 × 0.88 = 0.8448`

If detailed values are not available:

```text
PR = 0.85
```

### 3.7 Daily energy

```text
E_day = P_system × H × f_tilt × f_dir × f_weather × PR
```

Unit check:

```text
kW × hours = kWh
```

All correction factors are dimensionless, so the answer stays in kWh.

### 3.8 Monthly and yearly energy

For each month `m` from 0 to 11:

```text
E_month[m] = P_system × H[m] × f_tilt × f_dir × f_weather × PR × days[m]
E_year     = Σ E_month[m]
E_avg_day  = E_year / 365
```

### 3.9 Performance ratio check

```text
PR_actual = E_day / (P_system × H)
```

As a percentage:

```text
PR_percent = PR_actual × 100
```

In a correct calculation this should match the chosen `PR` (for example 85%).

---

## 4. Comparison logic

For each configuration:

```text
E_year = calculateAnnual(configuration)
```

Find the best:

```text
bestValue = -1
bestIndex = 0

for i = 0 to count - 1:
    if results[i].E_year > bestValue:
        bestValue = results[i].E_year
        bestIndex = i
```

For display, sort all results from highest to lowest `E_year`. The first row is the best option.

---

## 5. Optional finance and environment formulas

```text
system cost     = P_system × 1000 × cost per watt
annual savings  = E_year × tariff
payback years   = system cost / annual savings
CO₂ avoided     = E_year × 0.42
trees equivalent = CO₂ avoided / 21
```

These are estimates. They assume a constant tariff and ignore maintenance, financing, and panel
ageing.

---

## 6. Optional battery and inverter formulas

```text
battery Ah = E_day × autonomy days × 1000
             / (battery voltage × depth of discharge × 0.9)

inverter kW = peak load [W] × 1.25 / 1000
```

- `autonomy days` = number of cloudy days the battery must cover.
- `depth of discharge` = usable fraction of the battery (for example 0.8).
- `0.9` is an efficiency allowance.
- `1.25` is a safety margin for appliance start-up surges.

---

## 7. Reference data — eight Pakistani cities

### 7.1 Latitude and annual average

| City | Latitude | Annual average `H` (h/day) |
|---|---:|---:|
| Karachi | 24.8607 | 5.38 |
| Lahore | 31.5204 | 4.61 |
| Islamabad | 33.6844 | 4.64 |
| Quetta | 30.1798 | 6.04 |
| Peshawar | 34.0151 | 4.56 |
| Bagh (AJK) | 33.9811 | 4.65 |
| Multan | 30.1968 | 4.93 |
| Faisalabad | 31.4155 | 4.73 |

### 7.2 Monthly peak sun hours (h/day)

```text
City         Jan   Feb   Mar   Apr   May   Jun   Jul   Aug   Sep   Oct   Nov   Dec
Karachi      4.51  5.04  6.36  7.10  6.99  5.96  5.06  4.83  4.65  5.35  4.70  4.04
Lahore       3.13  3.92  5.39  6.30  5.81  5.59  4.96  4.66  4.99  4.29  3.48  2.77
Islamabad    3.01  3.59  4.94  6.05  6.08  6.15  5.23  5.26  5.10  4.28  3.45  2.57
Quetta       3.93  4.25  6.11  7.42  7.98  7.97  7.18  7.19  6.54  5.71  4.65  3.51
Peshawar     2.84  3.50  4.85  6.09  6.10  6.12  5.10  5.20  5.02  4.14  3.35  2.41
Bagh (AJK)   2.99  3.65  4.88  5.97  5.84  6.17  5.12  5.12  5.17  4.47  3.68  2.66
Multan       3.48  4.02  5.53  6.59  6.34  5.85  5.50  5.45  5.12  4.52  3.71  3.02
Faisalabad   3.20  3.97  5.34  6.36  6.08  5.78  5.22  4.99  5.02  4.37  3.56  2.85
```

Bagh is in Azad Jammu & Kashmir (AJK).

Source: **Open-Meteo Historical Weather API (2025)**.  
Daily `shortwave_radiation_sum` in MJ/m²/day was divided by 3.6 to obtain peak sun hours.  
Data by [Open-Meteo](https://open-meteo.com/), licensed under
[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

---

## 8. Worked example

**Inputs**

| Item | Value |
|---|---:|
| Panels | 550 W × 10 |
| System size | 5.5 kW |
| City | Islamabad |
| Annual average sun hours | 4.64 h/day |
| Tilt | 34° |
| Orientation | South |
| Weather factor | 1.00 (already included in city data) |
| Performance ratio | 0.85 |

**Step 1 — system size**

```text
5.5 kW
```

**Step 2 — factors**

```text
tilt factor        = cos(34° − 33.68°) ≈ 1.00
orientation factor = 1.00
performance ratio  = 0.85
```

**Step 3 — daily energy**

```text
E_day = 5.5 × 4.64 × 1.00 × 1.00 × 0.85
      = 21.69 kWh/day
```

**Step 4 — monthly examples**

```text
January:  5.5 × 3.01 × 1.00 × 1.00 × 0.85 × 31 = 436.2 kWh
May:      5.5 × 6.08 × 1.00 × 1.00 × 0.85 × 31 = 881.1 kWh
December: 5.5 × 2.57 × 1.00 × 1.00 × 0.85 × 31 = 372.5 kWh
```

**Step 5 — yearly total**

```text
E_year     = 7,926.3 kWh/year
E_avg_day  = 7,926.3 / 365 = 21.72 kWh/day
PR check   = 21.69 / (5.5 × 4.64) = 0.85 = 85%
```

**Optional finance**

```text
system cost    = 5.5 × 1000 × 150 = 825,000 PKR
annual savings = 7,926.3 × 50     = 396,315 PKR/year
payback        = 825,000 / 396,315 = 2.08 years
CO₂ avoided    = 7,926.3 × 0.42    = 3,329 kg/year
trees          = 3,329 / 21        ≈ 158.5 trees
```

---

## 9. Parity test vectors — C++ and web must match

Use these cases to check both interfaces. A tolerance of **±1%** is allowed for display rounding.

| Test | Panels | Tilt | Direction | Sun hours | Tilt factor | Daily kWh | Annual kWh |
|---|---|---:|---|---:|---:|---:|---:|
| 1 | 550 W × 10 | 34° | South | 4.64 | 1.00 | 21.69 | 7,926.30 |
| 2 | 550 W × 10 | 0° | South | 4.64 | 0.8321 | 18.05 | 6,595.61 |
| 3 | 550 W × 10 | 34° | East | 4.64 | 1.00 | 17.35 | 6,341.04 |

All three tests use:

```text
city       = Islamabad
latitude   = 33.6844
PR         = 0.85
weather    = already included (factor 1.00)
```

---

## 10. Modelling rules — do not double count

1. **Panel wattage already includes panel efficiency.** Do not multiply by panel efficiency again.
2. **City sun hours already include clouds.** Do not apply the weather factor in city mode.
3. **Apply the performance ratio once.** It already contains inverter, wiring, heat, dust, and
   mismatch losses.
4. **Use each month's own sun hours and day count.** Do not multiply one daily value by 365.
5. **Clamp all correction factors to 0–1.** An output above the ideal value is a bug.
6. **Use `double` for all energy calculations.** Integer division would silently lose decimals.
7. **Use the absolute latitude for the tilt formula.** Islamabad is in the Northern Hemisphere;
   `fabs(latitude)` keeps the formula correct if a southern location is added later.
8. **Keep city data and manual mode separate.** They use different weather assumptions.

---

## 11. Implementation checklist for Step 4 onward

- [ ] Define the `CityProfile` struct with name, latitude, 12 monthly sun hours, and annual average.
- [ ] Define the `PanelConfig` struct with panel watts, count, tilt, and orientation index.
- [ ] Define the `Result` struct with daily, monthly[12], annual, and performance values.
- [ ] Store orientation and weather factors in `const` arrays.
- [ ] Store month days in `const int MONTH_DAYS[12]`.
- [ ] Write a `tiltFactor(tilt, latitude)` function with clamping.
- [ ] Write `calculateDaily(...)` and `calculateAnnual(...)`.
- [ ] Test the three parity vectors before building the menu screens.
- [ ] Reuse the same three vectors in the web app.

---

## 12. Limitations

- The tilt and orientation factors are simplified rules of thumb.
- Shading, dust, soiling, roof geometry, and panel ageing are not modelled in detail.
- Weather data is historical average, not a forecast.
- Financial results use constant prices and ignore maintenance and financing.
- This is an educational estimator, not a professional site survey.
