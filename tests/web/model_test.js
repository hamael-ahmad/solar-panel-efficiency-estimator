"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const M = require("../../web/js/model.js");
const dataText = fs.readFileSync(path.join(__dirname,"../../web/data/weather_monthly.csv"),"utf8");
const profiles = M.parseMonthly(dataText);
function close(actual, expected, relative = 1e-10) {
  assert.ok(Math.abs(actual - expected) <= Math.max(1e-9, Math.abs(expected)*relative), `${actual} != ${expected}`);
}
assert.equal(Object.keys(profiles).length,8);
let checks=0;
const rows = fs.readFileSync(path.join(__dirname,"../shared/calculation_cases.csv"),"utf8").trim().split(/\r?\n/).slice(1);
for (const row of rows) {
  const [name,city,watts,count,tilt,direction,pr,daily,annual,tolerance]=row.split(",");
  const r=M.calculate({...M.defaults,city,watts,count,tilt,direction,pr},profiles[city]);
  close(r.annual,+annual,+tolerance); close(r.daily,+daily,+tolerance);
  checks++;
}
for (const city of M.cities) {
  const p=profiles[city];
  const optimal=M.optimize({...M.defaults,city},p)[0];
  assert.equal(optimal.config.direction,"South");
  close(optimal.config.tilt,Math.abs(p.latitude));
  for (const direction of M.directions) {
    const config={...M.defaults,city,direction,tilt:25};
    const r=M.calculate(config,p);
    const result=p.rows.reduce((sum,row,i)=>sum+5.5*row.psh*Math.cos((25-Math.abs(p.latitude))*Math.PI/180)*M.factors[direction]*.85*M.dayCounts(p.year)[i],0);
    close(r.annual,result);
    close(r.annual,r.monthData.reduce((sum,row)=>sum+row.energy,0));
    close(r.monthly*12,r.annual); close(r.daily*r.days,r.annual);
    close(r.annualSavings,50*r.annual); close(r.annualCO2,.278*r.annual);
    assert.ok(optimal.annual>=r.annual-1e-9);
    checks++;
  }
}
assert.deepEqual(M.dayCounts(2024).slice(0,2),[31,29]);
assert.equal(M.dayCounts(2100)[1],28);
assert.equal(M.calculate({...M.defaults,pr:0},profiles.Islamabad).annual,0);
assert.equal(M.calculate({...M.defaults,tariff:0},profiles.Islamabad).annualSavings,0);
for(const patch of [{watts:""},{watts:1001},{watts:"0x64"},{count:1.5},{count:0},{tilt:91},{direction:"invalid"},{pr:1.001},{tariff:-1},{model:"advanced"},{city:"no city"}]) {
  assert.throws(()=>M.calculate({...M.defaults,...patch},profiles.Islamabad));
}
assert.throws(()=>M.calculate(M.defaults,profiles.Karachi));
const comparisons = M.compare(M.defaults,profiles.Islamabad,[{tilt:0,direction:"South"},{tilt:34,direction:"East"}]);
assert.equal(comparisons.length,2); close(comparisons[0].annual,6595.61,.001); close(comparisons[1].annual,6341.04,.001);
assert.throws(()=>M.compare(M.defaults,profiles.Islamabad,[{tilt:30,direction:"South"}]));
assert.throws(()=>M.compare(M.defaults,profiles.Islamabad,[{tilt:100,direction:"South"},{tilt:0,direction:"South"}]));
assert.throws(()=>M.parseMonthly(dataText.split(/\r?\n/).slice(0,15).join("\n")));
assert.throws(()=>M.parseMonthly(dataText+"\n"+dataText.split(/\r?\n/)[1]));
assert.throws(()=>M.parseMonthly(dataText.replace("4.51,16.24","-4.51,16.24")));
assert.throws(()=>M.parseMonthly(dataText.replace("4.51,16.24","0x12,16.24")));
assert.throws(()=>M.parseMonthly(dataText.replace("peak_sun_hours","unexpected")));
console.log(`${checks} golden/reference and city-direction numerical cases passed, plus leap-year, zeros, consistency and rejection tests.`);
