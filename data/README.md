# Shared historical weather data

`weather_monthly.csv` is the canonical copy of the original 2025 monthly dataset.
It contains 96 city-month records and 11 columns, covering eight cities.

- City coordinates: decimal degrees.
- Peak sun hours: equivalent hours/day, numerically equal to kWh/m²/day at 1 kW/m².
- Radiation: MJ/m²/day.
- Average temperature: °C.
- Average sunshine: hours/day, not equivalent peak sun hours.
- Average cloud cover: percent.
- Period and source: original dataset labels.

The original dataset attributes the values to the Open-Meteo Historical Weather API.
Its structure and conversion consistency were checked during Milestone 1; original
API responses and exact retrieval parameters are not available. Preserve this
dataset until its provenance can be reproduced at the API milestone.

The browser fallback copy is `../web/data/weather_monthly.csv`; it must match
this file byte-for-byte. The runtime console CSV is copied into `cpp/runtime/`
on the first launch. Menu 7 can read that working file or another file by path;
exports go to a unique separate `weather_export*.csv` file. Runtime copies need
not match if a user imports a different file. The eight console built-ins are
compiled reference values retained for offline use; tests verify their exports
match the canonical dataset byte-for-byte.
