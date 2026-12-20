"use strict";
const assert = require("node:assert/strict");
const vm = require("node:vm");
const fs = require("node:fs");
const path = require("node:path");
const code = fs.readFileSync(path.join(__dirname, "../../web/js/state.js"), "utf8");
for (const dark of [false, true]) {
  const window = { matchMedia: () => ({ matches: dark }) };
  Object.defineProperties(window, {
    localStorage: { get() { throw Error("Persistent storage not allowed"); }},
    sessionStorage: { get() { throw Error("Session storage not allowed"); }}
  });
  vm.runInNewContext(code, {window});
  const s = window.SolarState;
  assert.equal(s.get().theme, dark ? "dark" : "light");
  assert.equal(s.get().fontScale, "1");
  const snapshots = [];
  const unsubscribe = s.subscribe(state => snapshots.push(state));
  s.setTheme(dark ? "light" : "dark");
  s.setFontScale("1.25");
  assert.equal(s.get().fontScale, "1.25");
  assert.equal(snapshots.length, 2);
  snapshots[1].fontScale = "bad";
  assert.equal(s.get().fontScale, "1.25");
  assert.throws(() => s.setTheme("unknown"));
  assert.throws(() => s.setFontScale("3"));
  unsubscribe();
  s.setFontScale("1");
  assert.equal(snapshots.length, 2);
}
console.log("State tests pass for both system theme preferences.");
