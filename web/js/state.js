/* Session-local UI state. No cookies, localStorage, sessionStorage or database. */
(function (root) {
  "use strict";
  const prefersDark = root.matchMedia &&
    root.matchMedia("(prefers-color-scheme: dark)").matches;
  const state = {
    theme: prefersDark ? "dark" : "light",
    fontScale: "1"
  };
  const listeners = new Set();
  root.SolarState = {
    get() { return { ...state }; },
    setTheme(theme) {
      if (!["light", "dark"].includes(theme)) throw new Error("Unknown theme");
      state.theme = theme;
      listeners.forEach(listener => listener({ ...state }));
    },
    setFontScale(scale) {
      if (!["1", "1.125", "1.25"].includes(scale)) throw new Error("Unknown font scale");
      state.fontScale = scale;
      listeners.forEach(listener => listener({ ...state }));
    },
    subscribe(listener) {
      listeners.add(listener);
      return () => listeners.delete(listener);
    }
  };
})(window);
