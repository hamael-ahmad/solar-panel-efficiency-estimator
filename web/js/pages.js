/* Page controllers: all results derive from the single shared session/model.
   Native HTML bar charts are an accessible interim visualization for M6.
   Chart.js and downloadable charts are scheduled with the full integration. */
(function () {
  "use strict";
  const M = SolarModel, S = SolarSession;
  const $ = id => document.getElementById(id);
  const number = (value, digits = 2) => Number(value).toLocaleString("en-PK", { minimumFractionDigits: digits, maximumFractionDigits: digits });
  const escape = value => String(value).replace(/[&<>"']/g, ch => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" })[ch]);
  const summary = c => `${escape(c.city)} · ${escape(c.watts)} W × ${escape(c.count)} · ${escape(c.tilt)}° ${escape(c.direction)} · PR ${escape(c.pr)} · Standard`;
  const provenance = r => `${escape(r.profile.source)} (supplied monthly CSV), Jan–Dec ${r.profile.year}. Original retrieval parameters are not independently verified.`;
  const money = n => `PKR ${number(n, 0)}`;
  const configInputs = () => document.querySelectorAll("[data-config]");
  function metric(label, value, unit = "", description = "") {
    return `<article class="metric card"><p class="metric-label">${label}</p><div class="metric-value">${value} <span>${unit}</span></div>${description ? `<p class="metric-note">${description}</p>` : ""}</article>`;
  }
  function metrics(r) {
    return `<div class="metric-grid">${metric("Average daily energy", number(r.daily), "kWh/day")}
      ${metric("Average monthly energy", number(r.monthly), "kWh/month")}
      ${metric("Annual energy", number(r.annual), "kWh/year")}
      ${metric("Indicative monthly value", money(r.monthlySavings), "", "At the selected example tariff")}
      ${metric("Indicative annual value", money(r.annualSavings), "", "Not guaranteed bill savings")}
      ${metric("Estimated annual CO₂ avoided", number(r.annualCO2, 1), "kg/year")}</div>`;
  }
  function chart(title, rows, units, color = "green") {
    const maximum = Math.max(0, ...rows.map(x => x.value));
    const bars = rows.map((r, i) => {
      const percent = maximum ? 100 * r.value / maximum : 0;
      const label = `${r.label}: ${number(r.value)} ${units}`;
      return `<button type="button" class="chart-bar" data-chart-label="${escape(label)}" aria-label="${escape(label)}" aria-pressed="false">
        <span class="bar-label">${escape(r.label)}</span><span class="bar-track"><span class="bar-fill ${color}" style="--bar-width:${percent.toFixed(5)}%"></span></span><span class="bar-value">${number(r.value)}</span></button>`;
    }).join("");
    return `<div class="chart-block" role="group" aria-label="${escape(title)}"><div class="chart-heading"><h3>${escape(title)}</h3><span class="muted">${escape(units)}</span></div><div class="bars">${bars}</div><p class="chart-detail muted" aria-live="polite">Select a bar for its exact value.</p></div>`;
  }
  function table(headers, rows, caption) {
    return `<div class="table-scroll" tabindex="0" role="region" aria-label="${escape(caption)}"><table><caption class="sr-only">${escape(caption)}</caption><thead><tr>${headers.map(h => `<th scope="col">${escape(h)}</th>`).join("")}</tr></thead><tbody>${rows.map(row => `<tr>${row.map((cell,i) => i === 0 ? `<th scope="row">${cell}</th>` : `<td>${cell}</td>`).join("")}</tr>`).join("")}</tbody></table></div>`;
  }
  function monthlyTable(r) {
    return table(["Month", "Days", "PSH (h/day)", "Energy (kWh)"],
      r.monthData.map(x => [x.month, x.days, number(x.psh), number(x.energy)]), "Monthly energy production");
  }
  function breakdown(r) {
    return `<section class="card"><h2>Calculation breakdown</h2><dl class="detail-grid">
      <div><dt>Installed capacity</dt><dd>${number(r.capacity)} kW</dd></div>
      <div><dt>Weighted daily peak sun hours</dt><dd>${number(r.weightedPSH)} h/day</dd></div>
      <div><dt>Tilt factor</dt><dd>${number(r.tiltFactor, 4)}</dd></div>
      <div><dt>Direction factor</dt><dd>${number(r.directionFactor, 2)}</dd></div>
      <div><dt>Performance ratio</dt><dd>${number(r.config.pr, 3)}</dd></div>
      <div><dt>Relative yield coefficient</dt><dd>${number(r.relativeYield, 1)}%</dd></div>
      </dl><div class="formula-block">Monthly energy = capacity × monthly PSH × tilt factor × direction factor × PR × days</div>
      <p class="muted">Relative yield is a model coefficient, not physical panel efficiency. No extra cloud correction is applied.</p></section>`;
  }
  function assumptions(r) {
    return `<section class="card"><h2>Assumptions &amp; data source</h2><p>${provenance(r)}</p>
      <p>Indicative value assumes each estimated kWh is worth ${money(r.config.tariff)}. Actual savings depend on self-consumption, export credit, provider rates, taxes and other charges. Avoided CO₂ uses the fixed 0.278 kg CO₂/kWh FY2024–25 national generation estimate from IGCEP 2025–35 R2 §6.10, p. 79. This is not a verified site-specific outcome.</p></section>`;
  }
  function showStatus(message, isError = false) {
    const node = $("page-status");
    if (!node) return;
    node.textContent = message;
    node.classList.toggle("error", isError);
    node.classList.toggle("data-ready", !isError && Boolean(S.data().profiles));
  }
  function syncConfig() {
    const c = S.config();
    configInputs().forEach(el => {
      el.value = c[el.dataset.config];
    });
    syncExtras();
  }
  function syncExtras() {
    const c = S.config();
    if ($("watt-preset")) $("watt-preset").value = [350, 450, 550, 650].includes(Number(c.watts)) ? String(Number(c.watts)) : "custom";
    if ($("tilt-slider") && c.tilt !== "" && Number.isFinite(Number(c.tilt)) && Number(c.tilt) >= 0 && Number(c.tilt) <= 90) $("tilt-slider").value = c.tilt;
    if ($("compass-needle")) $("compass-needle").style.transform = `rotate(${M.directions.indexOf(c.direction)*45}deg)`;
    document.querySelectorAll("[data-direction]").forEach(el => el.setAttribute("aria-pressed", String(el.dataset.direction === c.direction)));
    if ($("capacity")) {
      const watt = Number(c.watts), count = Number(c.count);
      $("capacity").textContent = c.watts !== "" && watt >= 50 && watt <= 1000 && count >= 1 && count <= 100 && Number.isInteger(count) ? number(watt * count / 1000) + " kW" : "—";
    }
    configInputs().forEach(el => {
      if (el.tagName === "INPUT") {
        if (el.validity.valid) el.removeAttribute("aria-invalid");
        else el.setAttribute("aria-invalid", "true");
      }
    });
    if ($("optimal-tilt")) $("optimal-tilt").disabled = !S.data().profiles;
  }
  function renderEstimator(r) {
    const optimized = M.optimize(r.config, r.profile)[0];
    const savings = Math.max(0, optimized.annual - r.annual);
    const recommended = r.config.pr === 0 ? "PR is zero; all configurations produce zero under this model."
      : `The Standard-model optimum is ${number(optimized.config.tilt)}° South. ${savings > .005 ? `This represents up to ${number(savings)} kWh/year more under the same assumptions.` : "Your current setup is at or near the Standard-model optimum."}`;
    $("estimator-results").innerHTML = `<section><h2>Estimated generation</h2>${metrics(r)}</section>
      <section class="card"><div class="section-head"><h2>Monthly production</h2><a href="monthly-analysis.html" data-nav>View full analysis</a></div>
      ${chart("Monthly energy", r.monthData.map(x => ({ label: x.month.slice(0, 3), value: x.energy })), "kWh")}</section>
      ${breakdown(r)}<section class="card"><h2>Recommendations</h2><p>${recommended}</p>
      <a class="button secondary" href="optimization.html" data-nav>Compare configurations</a></section>
      <section class="card"><h2>Standard vs Advanced</h2><p>Standard is available for the local monthly data. Advanced and the side-by-side calculation require the verified hourly inputs from Milestone 7.</p>
      <dl class="detail-grid"><div><dt>Standard annual estimate</dt><dd>${number(r.annual)} kWh</dd></div><div><dt>Advanced annual estimate</dt><dd>Not available</dd></div></dl></section>${assumptions(r)}`;
  }
  function renderMonthly(r) {
    $("monthly-config").textContent = summaryPlain(r.config);
    const allSame = r.monthData.every(x => Math.abs(x.energy - r.best.energy) < 1e-9);
    $("monthly-results").innerHTML = `<div class="metric-grid">
      ${metric("Annual production", number(r.annual), "kWh")}
      ${metric("Highest month", allSame ? "All tied" : r.best.month, "", number(r.best.energy) + " kWh")}
      ${metric("Lowest month", allSame ? "All tied" : r.worst.month, "", number(r.worst.energy) + " kWh")}</div>
      <section class="card"><h2>Production by month</h2>${chart("Estimated monthly energy", r.monthData.map(x => ({label: x.month.slice(0,3), value:x.energy})), "kWh")}
      ${monthlyTable(r)}</section><section class="card"><h2>Source and period</h2><p>${provenance(r)}</p><p>All rows use the current Standard configuration and the same calendar year.</p></section>`;
  }
  function summaryPlain(c) {
    return `${c.city} · ${c.watts} W × ${c.count} · ${c.tilt}° ${c.direction} · PR ${c.pr} · Standard`;
  }
  function comparisonTable(rows, bestEnergy) {
    return table(["Configuration", "Tilt", "Direction", "Annual (kWh)", "Below best (kWh)", "Below best (%)"],
      rows.map((r,i) => { const gap = Math.max(0, bestEnergy-r.annual);
        return [`${r.id ? "Config. " + r.id : escape(r.config.direction)}${gap < 1e-9 ? ' <span class="best-label">Best</span>' : ''}`,
          number(r.config.tilt), escape(r.config.direction), number(r.annual), number(gap),
          bestEnergy > 0 ? number(100*gap/bestEnergy,1) + "%" : "N/A"]; }), "Configuration comparison");
  }
  function renderOptimization(r) {
    $("optimization-config").textContent = summaryPlain(r.config);
    const rows = M.optimize(r.config,r.profile), best = rows[0];
    $("optimum-content").innerHTML = `<div class="metric-grid">${metric("Optimal tilt", number(best.config.tilt), "°")}
      ${metric("Recommended direction", r.config.pr === 0 || best.annual === 0 ? "All tied" : best.config.direction)}
      ${metric("Highest annual estimate", number(best.annual), "kWh")}</div>
      <p class="muted">The simplified cosine is maximized at absolute latitude. South has the largest assumed direction factor; this is not a physical site survey. ${r.annual === 0 ? "Zero output may create tied results." : ""}</p>
      ${chart("Direction comparison at optimal tilt", rows.map(x => ({label:x.config.direction,value:x.annual})), "kWh/year")}
      ${comparisonTable(rows,best.annual)}`;
    $("apply-optimum").disabled = best.annual === 0;
    $("apply-optimum").onclick = () => {
      S.setConfig({ tilt: best.config.tilt, direction: best.config.direction });
      syncConfig(); render();
      showStatus("Optimal Standard configuration applied to this session. Monthly and annual estimates have been updated.");
    };
    renderComparison(r);
  }
  function renderCases() {
    const list = $("comparison-inputs");
    if (!list) return;
    const cases = S.cases();
    list.innerHTML = cases.map((c,i) => `<div class="comparison-row" data-case="${i}">
      <strong>Configuration ${i+1}</strong><div class="field"><label for="case-tilt-${i}">Tilt (°)</label><input id="case-tilt-${i}" data-case-key="tilt" type="number" min="0" max="90" step="any" required value="${escape(c.tilt)}"></div>
      <div class="field"><label for="case-dir-${i}">Direction</label><select id="case-dir-${i}" data-case-key="direction">${M.directions.map(d => `<option${d===c.direction?" selected":""}>${d}</option>`).join("")}</select></div>
      <button type="button" class="button secondary small" data-remove-case="${i}"${cases.length<=2?" disabled":""}>Remove<span class="sr-only"> configuration ${i+1}</span></button></div>`).join("");
    $("add-case").disabled = cases.length >= 10;
  }
  function renderComparison(r) {
    try {
      const compared = M.compare(r.config,r.profile,S.cases());
      const best = Math.max(...compared.map(x => x.annual));
      $("comparison-error").hidden = true;
      $("comparison-content").innerHTML = `${chart("Custom configuration comparison", compared.map(x => ({label:"Config. "+x.id,value:x.annual})), "kWh/year", "blue")}${comparisonTable(compared,best)}`;
    } catch (error) {
      $("comparison-content").replaceChildren();
      $("comparison-error").textContent = error.message;
      $("comparison-error").hidden = false;
    }
  }
  function renderWeather(profile) {
    const days = M.dayCounts(profile.year), total = days.reduce((a,b)=>a+b,0);
    const average = key => profile.rows.reduce((sum,x,i) => sum+x[key]*days[i],0)/total;
    const best = profile.rows.reduce((i,x,j) => x.psh > profile.rows[i].psh ? j : i,0);
    $("weather-location").textContent = `${number(profile.latitude,4)}° latitude · ${number(profile.longitude,4)}° longitude`;
    $("weather-results").innerHTML = `<div class="metric-grid">
      ${metric("Mean peak sun hours", number(average("psh")), "h/day")}
      ${metric("Mean temperature", number(average("temp"), 1), "°C", "Historical")}
      ${metric("Mean cloud cover", number(average("cloud"), 1), "%", "Historical")}</div>
      <section class="card"><h2>Historical solar radiation</h2><p>Highest monthly average peak sun hours: ${M.months[best]} (${number(profile.rows[best].psh)} h/day).</p>
      ${chart("Mean daily solar radiation",profile.rows.map((x,i)=>({label:M.months[i].slice(0,3),value:x.radiation})),"MJ/m²/day","blue")}
      ${table(["Month","PSH (h/day)","Radiation (MJ/m²/day)","Temp. (°C)","Sunshine (h/day)","Cloud (%)"],profile.rows.map((x,i)=>[M.months[i],number(x.psh),number(x.radiation),number(x.temp,1),number(x.sunshine),number(x.cloud,1)]),"Historical monthly weather data")}</section>
      <section class="card"><h2>Data provenance</h2><p>${escape(profile.source)} (supplied file). Period: January–December ${profile.year}. Original retrieval parameters have not been independently verified.</p>
      <p>Loaded locally at ${escape(S.data().loadedAt.toLocaleString())}. This is the application's load time, not the observation or API-update time.</p><p>The local monthly data supplies Standard estimates only. Current live conditions and hourly Advanced-compatible records are not yet connected.</p></section>`;
  }
  function renderReport(r) {
    const report = S.report();
    $("report-preview").innerHTML = `<article class="card"><p class="muted">Report preview · Solar Panel Efficiency Estimator · NUST SEECS</p><h2>${escape(report.title.trim() || "Solar energy estimation")}</h2>${report.name.trim() ? `<p>Prepared for: ${escape(report.name.trim())}</p>` : ""}<p>${summary(r.config)}</p><p>${provenance(r)}</p></article>
      ${metrics(r)}<article class="card"><h2>Monthly energy</h2>${chart("Monthly production",r.monthData.map(x=>({label:x.month.slice(0,3),value:x.energy})),"kWh")}${monthlyTable(r)}</article>${breakdown(r)}${assumptions(r)}`;
  }
  const resultIds = {"estimator.html":"estimator-results","monthly-analysis.html":"monthly-results","optimization.html":"optimization-results","weather-locations.html":"weather-results","reports.html":"report-preview"};
  function render() {
    const page = document.querySelector("main[data-page]").dataset.page;
    const node = $(resultIds[page]);
    if (!node) return;
    syncExtras();
    const data = S.data();
    if ($("monthly-config")) $("monthly-config").textContent = summaryPlain(S.config());
    if ($("optimization-config")) $("optimization-config").textContent = summaryPlain(S.config());
    if ($("weather-location") && !data.profiles) $("weather-location").textContent = "Location data unavailable";
    if ($("refresh-weather")) $("refresh-weather").disabled = data.loading;
    if (!data.profiles) {
      node.hidden = true;
      if (page !== "optimization.html") node.replaceChildren();
      showStatus(data.error || "Loading historical monthly data…", Boolean(data.error));
      if (data.error) {
        const retry = document.createElement("button");
        retry.type = "button"; retry.id = "retry-data"; retry.className = "button secondary small";
        retry.textContent = "Retry historical data"; $("page-status").append(" ", retry);
      }
      return;
    }
    try {
      if (page === "weather-locations.html") {
        const profile = data.profiles[S.config().city];
        if (!profile) throw Error("Select a supported location.");
        renderWeather(profile);
        showStatus("Local historical dataset loaded. Live API not connected.");
      } else {
        const r = S.result();
        if (page === "estimator.html") renderEstimator(r);
        else if (page === "monthly-analysis.html") renderMonthly(r);
        else if (page === "optimization.html") renderOptimization(r);
        else if (page === "reports.html") renderReport(r);
        showStatus("Standard model · " + r.profile.source + " (supplied monthly CSV), Jan–Dec " + r.profile.year + ". Original retrieval parameters are not independently verified.");
        const announcement = document.createElement("span");
        announcement.className = "sr-only";
        announcement.textContent = " Annual estimate: " + number(r.annual) + " kilowatt-hours.";
        $("page-status").append(announcement);
      }
      node.hidden = false;
    } catch (error) {
      node.hidden = true;
      if (page !== "optimization.html") node.replaceChildren();
      showStatus(error.message + " Correct the inputs on the estimator page.", true);
      if (page !== "estimator.html" && page !== "weather-locations.html") {
        const link = document.createElement("a");
        link.href = "estimator.html"; link.dataset.nav = ""; link.textContent = " Edit inputs";
        $("page-status").append(link);
      }
    }
  }
  function init() {
    const main = document.querySelector("main[data-page]");
    const page = main.dataset.page;
    if (!resultIds[page]) return;
    syncConfig();
    if ($("report-title")) { $("report-title").value = S.report().title; $("report-name").value = S.report().name; }
    if ($("comparison-inputs")) renderCases();
    const loading = S.load();
    render();
    loading.then(() => { if (main.isConnected) render(); });
  }
  function setAndRender(patch, sync = false) {
    S.setConfig(patch); if (sync) syncConfig(); else syncExtras();
    render();
  }
  document.addEventListener("input", event => {
    const el = event.target;
    if (el.matches("input[data-config]")) setAndRender({ [el.dataset.config]:el.value });
    else if (el.id === "tilt-slider") setAndRender({ tilt:Math.round(Number(el.value)*10)/10 },true);
    else if (el.matches("[data-report]")) { S.setReport({[el.dataset.report]:el.value}); render(); }
    else if (el.matches("input[data-case-key]")) {
      const cases=S.cases(); cases[Number(el.closest("[data-case]").dataset.case)][el.dataset.caseKey]=el.value;
      if (el.validity.valid) el.removeAttribute("aria-invalid"); else el.setAttribute("aria-invalid","true");
      S.setCases(cases); render();
    }
  });
  document.addEventListener("change", event => {
    const el = event.target;
    if (el.matches("select[data-config]")) setAndRender({[el.dataset.config]:el.value});
    else if (el.id === "watt-preset") {
      if (el.value === "custom") { $("watts").focus(); $("watts").select(); }
      else setAndRender({ watts:Number(el.value) },true);
    } else if (el.matches("select[data-case-key]")) {
      const cases=S.cases(); cases[Number(el.closest("[data-case]").dataset.case)][el.dataset.caseKey]=el.value;
      if (el.validity.valid) el.removeAttribute("aria-invalid"); else el.setAttribute("aria-invalid","true");
      S.setCases(cases); render();
    }
  });
  document.addEventListener("click", event => {
    const button = event.target.closest("button");
    if (!button || button.disabled) return;
    if (button.dataset.direction) setAndRender({direction:button.dataset.direction},true);
    else if (button.dataset.tilt !== undefined) setAndRender({tilt:Number(button.dataset.tilt)},true);
    else if (button.id === "optimal-tilt" && S.data().profiles) {
      setAndRender({tilt:Math.min(90,Math.abs(S.data().profiles[S.config().city].latitude))},true);
    } else if (button.id === "optimal-direction") setAndRender({direction:"South"},true);
    else if (button.id === "reset-config") { S.resetConfig(); syncConfig(); render(); }
    else if (button.id === "add-case") {
      const cases=S.cases(); if(cases.length<10) { const c=S.config(); cases.push({tilt:c.tilt,direction:c.direction});
        S.setCases(cases); renderCases(); render(); $("case-tilt-"+(cases.length-1)).focus(); }
    } else if (button.dataset.removeCase !== undefined) {
      const cases=S.cases(); if(cases.length>2) {cases.splice(Number(button.dataset.removeCase),1);S.setCases(cases);renderCases();render();$("add-case").focus();}
    } else if ((button.id === "refresh-weather" || button.id === "retry-data")) {
      const main = document.querySelector("main[data-page]"); const loading = S.load(true); render();
      loading.then(()=>{if(main.isConnected)render();});
    } else if (button.dataset.chartLabel) {
      const group=button.closest(".chart-block");
      group.querySelectorAll("[data-chart-label]").forEach(b=>b.setAttribute("aria-pressed",String(b===button)));
      group.querySelector(".chart-detail").textContent=button.dataset.chartLabel;
    }
  });
  document.addEventListener("solar:pagechange", init);
  init();
})();
