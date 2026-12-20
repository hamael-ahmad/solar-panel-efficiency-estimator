/* Shared, ephemeral estimator inputs, dataset and report fields.
   Deliberately no localStorage, sessionStorage, cookies or backend. */
(function (root) {
  "use strict";
  const model = root.SolarModel;
  const config = { ...model.defaults };
  let cases = [{ tilt: 0, direction: "South" }, { tilt: 34, direction: "South" }, { tilt: 34, direction: "East" }];
  const report = { name: "", title: "Solar energy estimation" };
  let profiles = null, loadedAt = null, error = "", pending = null;
  const url = new URL("data/weather_monthly.csv", root.location.href);
  root.SolarSession = {
    config: () => ({ ...config }),
    setConfig(patch) {
      for (const key of Object.keys(patch)) {
        if (!Object.hasOwn(config, key)) throw Error("Unknown configuration input.");
      }
      Object.assign(config, patch);
    },
    resetConfig() { Object.assign(config, model.defaults); },
    cases: () => cases.map(c => ({ ...c })),
    setCases(next) { cases = next.map(c => ({ ...c })); },
    report: () => ({ ...report }),
    setReport(patch) { Object.assign(report, patch); },
    data: () => ({ profiles, loadedAt, error, loading: Boolean(pending) }),
    async load(force = false) {
      if (pending) return pending;
      if (profiles && !force) return profiles;
      profiles = null; loadedAt = null; error = "";
      pending = (async () => {
        try {
          const response = await fetch(url, { cache: force ? "no-store" : "default" });
          if (!response.ok) throw Error("HTTP " + response.status);
          profiles = model.parseMonthly(await response.text());
          loadedAt = new Date();
          return profiles;
        } catch (err) {
          error = "Could not load the bundled weather dataset: " + err.message +
            ". Serve the web folder over HTTP, then retry.";
          profiles = null;
          return null;
        } finally { pending = null; }
      })();
      return pending;
    },
    result() {
      if (!profiles) throw Error(error || "Loading historical weather data…");
      return model.calculate(config, profiles[config.city]);
    }
  };
})(window);
