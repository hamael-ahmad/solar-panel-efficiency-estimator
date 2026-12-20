/* Seven actual HTML pages; same-origin navigation retains only in-memory state.
   All calculation features are intentionally deferred until their milestones. */
(function () {
  "use strict";

  const routes = [
    { file: "index.html", label: "Home" },
    { file: "estimator.html", label: "Estimator" },
    { file: "monthly-analysis.html", label: "Monthly analysis" },
    { file: "optimization.html", label: "Optimization" },
    { file: "weather-locations.html", label: "Weather" },
    { file: "reports.html", label: "Reports" },
    { file: "about.html", label: "About" }
  ];
  const base = new URL(".", window.location.href);
  let pending = null;
  let requestNumber = 0;
  const findMain = () => document.querySelector("main[data-page]");
  const routeFor = url => routes.find(route => {
    const expected = new URL(route.file, base);
    return expected.origin === url.origin &&
      (expected.pathname === url.pathname ||
        (route.file === "index.html" && base.pathname === url.pathname));
  });

  function link(route) {
    return `<a href="${route.file}" data-nav>${route.label}</a>`;
  }

  function setupShell() {
    document.querySelector("[data-site-header]").innerHTML = `
      <div class="container nav-wrap">
        <a href="index.html" class="brand" data-nav aria-label="Solar Estimator home">
          <span class="brand-mark" aria-hidden="true"></span><span>Solar Estimator</span>
        </a>
        <nav id="primary-nav" class="primary-nav" aria-label="Main navigation" data-open="false">
          ${routes.map(link).join("")}
        </nav>
        <div class="nav-actions">
          <button type="button" class="icon-button" id="theme-toggle">
            <span class="theme-icon" aria-hidden="true"></span>
          </button>
          <label class="sr-only" for="font-scale">Text size</label>
          <select class="font-control" id="font-scale" title="Text size">
            <option value="1">100%</option>
            <option value="1.125">112%</option>
            <option value="1.25">125%</option>
          </select>
          <button type="button" class="menu-button" id="menu-toggle" aria-expanded="false"
                  aria-controls="primary-nav">Menu <span aria-hidden="true">☰</span></button>
        </div>
      </div>`;
    document.querySelector("[data-site-footer]").innerHTML = `
      <div class="container footer-wrap">
        <div>
          <a class="brand brand-compact" href="index.html" data-nav>
            <span class="brand-mark" aria-hidden="true"></span>Solar Panel Efficiency Estimator
          </a>
          <p>NUST · SEECS · Educational energy estimation</p>
        </div>
        <nav class="footer-links" aria-label="Footer navigation">
          <a href="estimator.html" data-nav>Estimator</a>
          <a href="weather-locations.html" data-nav>Data sources</a>
          <a href="about.html" data-nav>Methodology &amp; team</a>
        </nav>
      </div>`;

    const theme = document.getElementById("theme-toggle");
    const size = document.getElementById("font-scale");
    const menu = document.getElementById("menu-toggle");
    theme.addEventListener("click", () => {
      SolarState.setTheme(SolarState.get().theme === "dark" ? "light" : "dark");
    });
    size.addEventListener("change", () => SolarState.setFontScale(size.value));
    menu.addEventListener("click", () => setMenu(menu.getAttribute("aria-expanded") !== "true"));
    document.addEventListener("keydown", event => {
      if (event.key === "Escape" && menu.getAttribute("aria-expanded") === "true") {
        setMenu(false);
        menu.focus();
      }
    });
    document.addEventListener("click", event => {
      if (menu.getAttribute("aria-expanded") === "true" &&
          !event.target.closest("[data-site-header]")) setMenu(false);
    });
    const narrow = window.matchMedia("(max-width: 80rem)");
    narrow.addEventListener("change", () => setMenu(false));
    applyAppearance(SolarState.get());
    SolarState.subscribe(applyAppearance);
  }

  function setMenu(open) {
    const menu = document.getElementById("menu-toggle");
    document.getElementById("primary-nav").dataset.open = String(open);
    menu.setAttribute("aria-expanded", String(open));
  }

  function applyAppearance(state) {
    document.documentElement.dataset.theme = state.theme;
    document.documentElement.style.setProperty("--font-scale", state.fontScale);
    const themeButton = document.getElementById("theme-toggle");
    const dark = state.theme === "dark";
    const text = dark ? "Switch to light theme" : "Switch to dark theme";
    themeButton.setAttribute("aria-label", text);
    themeButton.setAttribute("title", text);
    themeButton.querySelector(".theme-icon").textContent = dark ? "☀" : "☾";
    document.getElementById("font-scale").value = state.fontScale;
  }

  function markCurrent() {
    const page = findMain().dataset.page;
    document.querySelectorAll("nav a[data-nav]").forEach(anchor => {
      const route = routeFor(new URL(anchor.href));
      if (route && route.file === page) anchor.setAttribute("aria-current", "page");
      else anchor.removeAttribute("aria-current");
    });
  }

  function feedback(message, error = false, directUrl = null) {
    const status = document.getElementById("navigation-feedback");
    const container = status.querySelector(".container");
    container.textContent = message;
    status.classList.toggle("error", error);
    status.hidden = !message;
    if (directUrl) {
      const a = document.createElement("a");
      a.href = directUrl;
      a.textContent = " Open the page directly";
      container.append(a);
    }
  }

  async function navigate(url, updateHistory) {
    const route = routeFor(url);
    if (!route) return;
    if (pending) pending.abort();
    const request = ++requestNumber;
    pending = new AbortController();
    const current = findMain();
    current.setAttribute("aria-busy", "true");
    setMenu(false);
    feedback(`Opening ${route.label.toLowerCase()}…`);
    try {
      const response = await fetch(url.href, { signal: pending.signal, credentials: "same-origin" });
      if (!response.ok) throw new Error("Page request failed");
      const incoming = new DOMParser().parseFromString(await response.text(), "text/html");
      const next = incoming.querySelector("main[data-page]");
      if (!next || next.dataset.page !== route.file || !incoming.title) {
        throw new Error("Unexpected page content");
      }
      if (request !== requestNumber) return;
      const imported = document.importNode(next, true);
      current.replaceWith(imported);
      document.title = incoming.title;
      if (updateHistory) history.pushState(null, "", url.href);
      markCurrent();
      feedback("");
      imported.focus({ preventScroll: true });
      window.scrollTo({ top: 0, behavior: "instant" });
      if (url.hash) {
        let fragment = url.hash.slice(1);
        try { fragment = decodeURIComponent(fragment); } catch { /* Keep literal fragment. */ }
        const target = document.getElementById(fragment);
        if (target) target.scrollIntoView();
      }
      document.dispatchEvent(new CustomEvent("solar:pagechange", { detail: { page: route.file } }));
    } catch (error) {
      if (request !== requestNumber || error.name === "AbortError") return;
      if (!updateHistory) {
        // The URL has already changed on Back/Forward; restore a matching page.
        window.location.reload();
        return;
      }
      feedback("Could not load this page. Your current page and settings were kept.", true, url.href);
    } finally {
      if (request === requestNumber) {
        findMain().removeAttribute("aria-busy");
        pending = null;
      }
    }
  }

  document.addEventListener("click", event => {
    if (event.defaultPrevented || event.button !== 0 || event.ctrlKey || event.metaKey ||
        event.shiftKey || event.altKey) return;
    const anchor = event.target.closest("a[data-nav]");
    if (!anchor || anchor.target || anchor.hasAttribute("download")) return;
    const url = new URL(anchor.href);
    const route = routeFor(url);
    if (!route || window.location.protocol === "file:") return;
    if (route.file === findMain().dataset.page && !pending) {
      if (!url.hash) {
        event.preventDefault();
        const wasOpen = document.getElementById("menu-toggle").getAttribute("aria-expanded") === "true";
        setMenu(false);
        if (wasOpen) findMain().focus({ preventScroll: true });
        window.scrollTo(0, 0);
      }
      return;
    }
    event.preventDefault();
    navigate(url, true);
  });

  window.addEventListener("popstate", () => {
    const url = new URL(window.location.href);
    const route = routeFor(url);
    if (route && (route.file !== findMain().dataset.page || pending)) navigate(url, false);
  });

  setupShell();
  markCurrent();
})();
