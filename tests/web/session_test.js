"use strict";
const assert=require("node:assert/strict");
const fs=require("node:fs");
const vm=require("node:vm");
const path=require("node:path");
const model=require("../../web/js/model.js");
const text=fs.readFileSync(path.join(__dirname,"../../web/data/weather_monthly.csv"),"utf8");
const script=fs.readFileSync(path.join(__dirname,"../../web/js/session.js"),"utf8");
(async()=>{
  let requests=0, fail=false;
  const w={SolarModel:model,location:{href:"https://example.test/project/estimator.html"}};
  Object.defineProperties(w,{
    localStorage:{get(){throw Error("Persistent storage accessed");}},
    sessionStorage:{get(){throw Error("Persistent storage accessed");}}
  });
  const sandbox={window:w,URL,fetch:async(url,options)=>{
    requests++; assert.equal(url.href,"https://example.test/project/data/weather_monthly.csv");
    return {ok:!fail,status:fail?503:200,text:async()=>text};
  }};
  vm.runInNewContext(script,sandbox);
  const s=w.SolarSession;
  assert.throws(()=>s.result());
  await Promise.all([s.load(),s.load(),s.load()]);
  assert.equal(requests,1);
  assert.ok(s.data().loadedAt); assert.ok(s.result().annual>0);
  await s.load(); assert.equal(requests,1);
  const baseline=s.result().annual;
  s.setConfig({count:20}); assert.equal(s.result().annual,baseline*2);
  s.setConfig({count:""}); assert.throws(()=>s.result());
  s.resetConfig(); assert.equal(s.result().annual,baseline);
  const snapshot=s.config(); snapshot.count=99; assert.equal(s.config().count,10);
  let cases=s.cases(); cases[0].tilt=55; assert.notEqual(s.cases()[0].tilt,55);
  s.setCases(cases); assert.equal(s.cases()[0].tilt,55); cases[0].tilt=90; assert.equal(s.cases()[0].tilt,55);
  s.setReport({name:"Demo"}); const rep=s.report(); rep.name="No"; assert.equal(s.report().name,"Demo");
  fail=true; await s.load(true); assert.equal(s.data().profiles,null); assert.match(s.data().error,/503/);
  assert.throws(()=>s.result()); fail=false; await s.load(true); assert.ok(s.result().annual>0);
  assert.equal(requests,3);
  console.log("Shared session: fetch deduplication, retained inputs, detached state, refresh failure, recovery and ephemeral report details passed.");
})().catch(error=>{console.error(error); process.exitCode=1;});
