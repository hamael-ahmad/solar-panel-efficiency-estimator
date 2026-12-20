/* Shared Standard and approved hourly Advanced model result formatting. */
(function (root, factory) {
  const api = factory(typeof module === "object" && module.exports ? require("./advanced.js") : root.SolarAdvanced);
  if (typeof module === "object" && module.exports) module.exports = api;
  else root.SolarModel = api;
})(typeof window !== "undefined" ? window : globalThis, function (A) {
  "use strict";
  const cities = Object.freeze(["Karachi", "Lahore", "Islamabad", "Quetta", "Peshawar", "Bagh (AJK)", "Multan", "Faisalabad"]);
  const directions = Object.freeze(["North", "Northeast", "East", "Southeast", "South", "Southwest", "West", "Northwest"]);
  const factors = Object.freeze({ North: .45, Northeast: .60, East: .80, Southeast: .95,
    South: 1, Southwest: .95, West: .80, Northwest: .60 });
  const months = Object.freeze(["January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"]);
  const defaults = Object.freeze({ city: "Islamabad", watts: 550, count: 10,
    tilt: 34, direction: "South", pr: .85, tariff: 50, model: "standard", dataSource: "monthly" });
  const CO2_FACTOR = .278;
  const header = "city,latitude,longitude,month,peak_sun_hours,radiation_mj_m2_day,avg_temp_c,avg_sunshine_hours,avg_cloud_cover,period,source";
  function numeric(value, label, min, max, integer = false) {
    if ((typeof value !== "number" && typeof value !== "string") || value === "" || !Number.isFinite(Number(value)) ||
       (typeof value === "string" && !/^[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?$/.test(value.trim()))) throw Error(label + " must be a number.");
    const n = Number(value);
    if (n < min || n > max || (integer && !Number.isInteger(n))) {
      throw Error(label + " must be " + (integer ? "a whole number " : "") + "between " + min + " and " + max + ".");
    }
    return n;
  }
  function parseMonthly(text) {
    // Strict reader for the known bundled schema; general CSV imports are M8.
    const lines = text.replace(/^\uFEFF/, "").trim().split(/\r?\n/);
    if (lines.shift() !== header) throw Error("Unexpected bundled weather data columns.");
    const result = Object.create(null);
    for (const line of lines) {
      const fields = line.split(",");
      if (fields.length !== 11) throw Error("Malformed monthly weather row.");
      const [city, lat, lon, mo, psh, radiation, temp, sun, cloud, period, source] = fields;
      if (!cities.includes(city) || !source.trim()) throw Error("Unrecognized city or source.");
      const latitude = numeric(lat, "Latitude", -90, 90);
      const longitude = numeric(lon, "Longitude", -180, 180);
      const year = numeric(period, "Period", 1900, 2100, true);
      const month = numeric(mo, "Month", 1, 12, true) - 1;
      const row = { psh: numeric(psh, "Peak sun hours", 0, 24),
        radiation: numeric(radiation, "Radiation", 0, 86.4),
        temp: numeric(temp, "Temperature", -100, 80),
        sunshine: numeric(sun, "Sunshine", 0, 24), cloud: numeric(cloud, "Cloud cover", 0, 100) };
      const profile = result[city] || (result[city] = { city, latitude, longitude, year, source, rows: Array(12).fill(null) });
      if (profile.latitude !== latitude || profile.longitude !== longitude || profile.year !== year ||
          profile.source !== source || profile.rows[month]) throw Error("Inconsistent or duplicate city data.");
      profile.rows[month] = Object.freeze(row);
    }
    for (const city of cities) {
      if (!result[city] || result[city].rows.some(r => !r)) throw Error("Incomplete dataset for " + city + ".");
      Object.freeze(result[city].rows); Object.freeze(result[city]);
    }
    return Object.freeze(result);
  }
  function validate(config) {
    if (!cities.includes(config.city)) throw Error("Select a supported city.");
    if (!directions.includes(config.direction)) throw Error("Select a compass direction.");
    if (!["standard", "advanced"].includes(config.model)) throw Error("Select a valid calculation model.");
    return { ...config, watts: numeric(config.watts, "Panel wattage (W)", 50, 1000),
      count: numeric(config.count, "Panel quantity", 1, 100, true),
      tilt: numeric(config.tilt, "Tilt (°)", 0, 90),
      pr: numeric(config.pr, "Performance ratio", 0, 1),
      tariff: numeric(config.tariff, "Illustrative tariff (PKR/kWh)", 0, 10000) };
  }
  function dayCounts(year) {
    const leap = year % 4 === 0 && (year % 100 !== 0 || year % 400 === 0);
    return [31, leap ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31];
  }
  function calculate(config, profile) {
    const c = validate(config);
    if (!profile || profile.city !== c.city || profile.rows.length !== 12) throw Error("No matching monthly city data.");
    const days = dayCounts(profile.year), totalDays = days.reduce((a, b) => a + b, 0);
    const capacity = c.watts * c.count / 1000;
    const tiltFactor = Math.min(1, Math.max(0, Math.cos((c.tilt - Math.abs(profile.latitude)) * Math.PI / 180)));
    const directionFactor = factors[c.direction];
    const advanced = c.model === "advanced";
    if (advanced && !profile.hourly) throw Error("Advanced requires a complete validated hourly trace.");
    const poa = advanced ? A.monthPOA(profile, c.tilt, c.direction) : null;
    const monthData = profile.rows.map((r, i) => ({ month: months[i], days: days[i], ...r,
      poa: poa ? poa[i] : null,
      energy: advanced ? capacity * poa[i] * c.pr : capacity * r.psh * tiltFactor * directionFactor * c.pr * days[i] }));
    const annual = monthData.reduce((sum, row) => sum + row.energy, 0);
    const weightedPSH = monthData.reduce((sum, row) => sum + row.psh * row.days, 0) / totalDays;
    const best = monthData.reduce((a, b) => b.energy > a.energy ? b : a);
    const worst = monthData.reduce((a, b) => b.energy < a.energy ? b : a);
    return { config: c, profile, capacity, tiltFactor, directionFactor, weightedPSH,
      relativeYield: advanced ? (weightedPSH > 0 ? poa.reduce((a,b)=>a+b,0)/(weightedPSH*totalDays)*c.pr*100 : 0) : tiltFactor * directionFactor * c.pr * 100,
      annualPOA: advanced ? poa.reduce((a,b)=>a+b,0) : null,
      days: totalDays, monthData, annual, daily: annual / totalDays, monthly: annual / 12,
      annualSavings: annual * c.tariff, monthlySavings: annual / 12 * c.tariff,
      annualCO2: annual * CO2_FACTOR, best, worst };
  }
  function optimize(config, profile) {
    validate(config);
    const tilt = Math.min(90, Math.abs(profile.latitude));
    const geometries = config.model === "advanced" ? A.optimalGeometries(profile) : directions.map(direction=>({direction,tilt}));
    const rows = geometries.map(g => calculate({ ...config, direction:g.direction, tilt:g.tilt }, profile));
    return rows.sort((a, b) => b.annual - a.annual);
  }
  function compare(config, profile, cases) {
    if (cases.length < 2 || cases.length > 10) throw Error("Compare 2 to 10 configurations.");
    return cases.map((c, i) => ({ id: i + 1,
      ...calculate({ ...config, tilt: c.tilt, direction: c.direction }, profile) }));
  }
  return Object.freeze({ cities, directions, factors, months, defaults, CO2_FACTOR,
    parseMonthly, validate, dayCounts, calculate, optimize, compare });
});
