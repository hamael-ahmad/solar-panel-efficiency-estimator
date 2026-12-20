"use strict";
const assert=require("node:assert/strict"),fs=require("node:fs"),path=require("node:path"),crypto=require("node:crypto");
const A=require("../../web/js/advanced.js"),root=path.resolve(__dirname,"../..");
const base=path.join(root,"tests/shared/benchmarks");
const manifest=JSON.parse(fs.readFileSync(path.join(base,"manifest.json")));
const actual=JSON.parse(fs.readFileSync(path.join(root,"web/data/hourly/islamabad.json")));
const profile=A.parsePayload(actual,{city:"Islamabad",latitude:33.6844,longitude:73.04329});
for(const item of manifest.benchmarks){
  const bytes=fs.readFileSync(path.join(base,item.file));
  assert.equal(crypto.createHash("sha256").update(bytes).digest("hex"),item.sha256);
  const d=JSON.parse(bytes),h=d.hourly;
  assert.equal(d.timezone,"Asia/Karachi");assert.equal(d.utc_offset_seconds,18000);
  assert.equal(d.latitude,profile.gridLatitude);assert.equal(d.longitude,profile.gridLongitude);
  assert.equal(d.hourly_units.global_tilted_irradiance,"W/m²");
  assert.equal(h.time.length,8784);
  for(let i=1;i<=8760;i++){
    assert.equal(h.time[i],actual.hourly.time[i]);assert.equal(h.shortwave_radiation[i],actual.hourly.shortwave_radiation[i]);
    assert.ok(Number.isFinite(h.global_tilted_irradiance[i])&&h.global_tilted_irradiance[i]>=0);
  }
  const reference=h.global_tilted_irradiance.slice(1,8761).reduce((a,b)=>a+b,0)/1000;
  const ours=A.monthPOA(profile,item.tilt,item.direction).reduce((a,b)=>a+b,0);
  const delta=100*(ours/reference-1);
  assert.ok(Math.abs(delta)<(item.tilt===0?1e-8:1),`Unexpected numerical benchmark deviation: ${delta}%`);
  console.log(item.direction,item.tilt,"°: reference",reference.toFixed(3),"model",ours.toFixed(3),"difference",delta.toFixed(3)+"%");
}
