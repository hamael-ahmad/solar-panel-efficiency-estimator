# Viva Demo Script — Solar Panel Efficiency Estimator

**Length:** about 3–4 minutes  
**Preparation:** run `./build.sh` once before the demo.

---

## Before the demo (30 seconds)

```bash
./build.sh
./run.sh --test
```

Say:

> “This is the automated engine check. It runs three hand-calculated cases. All three pass,
> and the program exits with code 0.”

Then start the interactive program:

```bash
./run.sh
```

---

## Step 1 — Show the menu (15 seconds)

Point out the nine options and the startup summary:

```text
Data loaded: 8 cities, 8 orientations, 5 weather presets, 10 configuration slots.
```

Say:

> “The program loads all the reference data at startup. Every option is a separate screen.”

---

## Step 2 — Run the demo (45 seconds)

Choose:

```text
9
```

Say:

> “This is the one-key demo. It calculates five Islamabad configurations, sorts them by yearly
> output, and identifies the best one.”

Point at the table and chart:

- Large 700W × 6: **6,052.81 kWh/year**
- Standard 550W × 4: **3,170.52 kWh/year**
- Flat and east-facing systems lose output.

Say:

> “The demo also saves the result in memory, so the next menus can analyse it immediately.”

Press Enter.

---

## Step 3 — Monthly simulation (40 seconds)

Choose:

```text
3
```

Point out:

- May is the best month: **881.1 kWh**
- December is the weakest: **372.5 kWh**
- Annual total: **7,926.30 kWh**

Say:

> “We do not multiply one day by 365. Each month uses its own sun hours and its own number of
> days.”

Press Enter.

---

## Step 4 — Tilt optimizer (35 seconds)

Choose:

```text
4
```

Point out:

- Best fixed tilt: **34°** for Islamabad
- Seasonal advice: summer **19°**, year-round **34°**, winter **49°**
- The search uses 1° steps; the table shows every 5°.

Say:

> “The best tilt is close to the city's latitude. Summer wants a flatter panel; winter wants a
> steeper one.”

Press Enter.

---

## Step 5 — Orientation and weather (35 seconds)

Choose:

```text
5
```

Point out:

- South: **7,926.3 kWh** (best)
- East/West: **6,341.0 kWh**
- North: **3,566.8 kWh**
- Weather factor table below.

Say:

> “City sun hours already include real weather from Open-Meteo, so we do not apply the weather
> factor again. These factors are for manual weather mode.”

Press Enter.

---

## Step 6 — Save a report (25 seconds)

Choose:

```text
6
```

Say:

> “Menu 6 writes a timestamped text report with the location, configuration, monthly table, and
> comparison. The filename includes the date and time so reports never overwrite each other.”

Mention the filename shown on screen. Press Enter.

---

## Step 7 — Weather CSV (optional, 30 seconds)

Choose:

```text
7
```

Show the sub-menu:

```text
1. Import a city from weather_monthly.csv
2. Export all 8 cities to weather_monthly.csv
0. Back to main menu
```

Say:

> “weather_monthly.csv stores all eight cities for all twelve months — 96 rows with sun hours,
> temperature, sunshine hours, and cloud cover. Export writes all eight cities. Import lists them
> and adds the selected city as a ninth option in the city menus. The same file format will be
> used by the web version.”

Choose `0` to return.

---

## Step 8 — Exit (5 seconds)

Choose:

```text
0
```

---

## Likely questions

**“Why is the performance ratio 0.85?”**  
It represents inverter, wiring, heat, dust, and mismatch losses. The ideal output is multiplied by
0.85.

**“Why not multiply by panel efficiency?”**  
The rated wattage already includes the panel efficiency at Standard Test Conditions. Multiplying
again would double count it.

**“Why not apply weather to city data?”**  
The city sun hours come from real radiation measurements that already include clouds. Applying the
weather factor again would count the same loss twice.

**“Why is south best?”**  
Pakistan is in the Northern Hemisphere, so the sun spends most of the day in the southern sky.

**“What is the best configuration?”**  
The one with the highest yearly output in the comparison table. It is not necessarily the best
value because cost is not included in console v1.0.

**“What comes next?”**  
The web application will use the same formulas and the same CSV format, with sliders and charts.
