"use strict";
const assert=require("node:assert/strict"),fs=require("node:fs"),path=require("node:path"),crypto=require("node:crypto"),cp=require("node:child_process");
const M=require("../../web/js/model.js"),A=require("../../web/js/advanced.js");
const root=path.resolve(__dirname,"../.."),folder=path.join(root,"web/data/hourly"),manifest=JSON.parse(fs.readFileSync(path.join(folder,"manifest.json")));
const csvFolder=path.join(root,"data/hourly");
assert.deepEqual(fs.readFileSync(path.join(csvFolder,"manifest.json")),fs.readFileSync(path.join(folder,"manifest.json")));
const legacy=M.parseMonthly(fs.readFileSync(path.join(root,"data/weather_monthly.csv"),"utf8"));
const near=(actual,expected,tol=1e-8)=>assert.ok(Math.abs(actual-expected)<=Math.max(1e-8,tol*Math.abs(expected)),`${actual} != ${expected}`);
const hash=b=>crypto.createHash("sha256").update(b).digest("hex");
assert.equal(manifest.cities.length,8);
const profiles={};let intervals=0;
for(const meta of manifest.cities){
  const raw=fs.readFileSync(path.join(folder,meta.slug+".json")),csv=fs.readFileSync(path.join(csvFolder,meta.slug+".csv"));
  assert.equal(hash(raw),meta.rawSHA256);assert.equal(hash(csv),meta.csvSHA256);
  const p=A.parsePayload(JSON.parse(raw),legacy[meta.city],2025,meta);
  assert.equal(p.trace.length,8760);assert.equal(p.quality.reconciled,0);assert.equal(p.quality.lowLightCorrections,0);
  assert.equal(p.gridLatitude,meta.gridLatitude);assert.equal(p.gridLongitude,meta.gridLongitude);
  for(const dir of M.directions){
    const h=A.monthPOA(p,0,dir);
    for(let m=0;m<12;m++)near(h[m],p.rows[m].ghi);
  }
  const opt=A.optimalGeometries(p);
  assert.equal(opt.length,8);assert.ok(opt.every(x=>x.tilt>=0&&x.tilt<=90&&Number.isInteger(x.tilt)));
  const c={...M.defaults,city:p.city,model:"advanced"};
  const r=M.calculate(c,p),d=M.calculate({...c,pr:0},p);
  near(d.annual,0);near(M.calculate({...c,count:20},p).annual,2*r.annual);
  near(r.annual,r.monthData.reduce((s,x)=>s+x.energy,0));
  profiles[p.city]=p;intervals+=p.trace.length;
  console.log(p.city,":",p.trace.length,"hours; optimum",opt[0].tilt,opt[0].direction,"; max effective DNI",p.quality.maxEffectiveDNI.toFixed(1));
}
assert.equal(intervals,70080);
for(const [tilt,direction,expected] of [[0,"North",800],[0,"South",800],[30,"South",941.15],[30,"East",713.59],[30,"North",486.02]])
  near(A.constantPositionPOA(800,150,35,180,tilt,direction),expected,1e-5);
near(A.constantPositionPOA(200,200,35,180,60,"South"),160);
assert.equal(A.dayCounts(2024)[1],29);assert.equal(A.dayCounts(2100)[1],28);
const raw=JSON.parse(fs.readFileSync(path.join(folder,"islamabad.json"))),ref=legacy.Islamabad;
for(const change of [
  d=>d.hourly.time[1]=d.hourly.time[0], d=>d.hourly.diffuse_radiation[1]=null,
  d=>d.hourly.direct_radiation[1]=10, d=>d.hourly.time.pop(), d=>d.hourly_units.shortwave_radiation="kWh",
  d=>d.timezone="UTC",d=>d.latitude=70,
  d=>{d.hourly.shortwave_radiation[1]=20;d.hourly.direct_radiation[1]=20;d.hourly.diffuse_radiation[1]=0;}
]){
  const d=JSON.parse(JSON.stringify(raw));change(d);assert.throws(()=>A.parsePayload(d,ref));
}
const binary=process.argv[2];
if(binary){
  const os=require("node:os"),tmp=fs.mkdtempSync(path.join(os.tmpdir(),"solar-invalid-"));
  try{
    const original=fs.readFileSync(path.join(csvFolder,"islamabad.csv"),"utf8");
    const lines=original.trim().split("\n");
    const bad=[lines.slice(0,-2).join("\n"),original.replace("2025-01-01T01:00","2025-01-01T00:00"),
      original.replace(/^2025-01-01T01:00,.*$/m,"2025-01-01T01:00,20,0,20,0"),
      original.replace(/^2025-01-01T01:00,.*$/m,"2025-01-01T01:00,0,0,20,0")];
    bad.forEach((text,i)=>{const f=path.join(tmp,i+".csv");fs.writeFileSync(f,text+"\n");assert.notEqual(cp.spawnSync(binary,[f]).status,0);});
  }finally{fs.rmSync(tmp,{recursive:true,force:true});}
}
if(binary){
  const paths=manifest.cities.map(m=>path.join(csvFolder,m.slug+".csv"));
  const output=cp.execFileSync(binary,paths,{encoding:"utf8",maxBuffer:5*1024*1024}).trim().split("\n");
  assert.equal(output.length,328);
  for(const line of output){
    if(line.startsWith("OPT,")){
      const [,city,tilt,direction,poa]=line.split(","),best=A.optimalGeometries(profiles[city])[0];
      assert.equal(+tilt,best.tilt);assert.equal(direction,best.direction);near(+poa,best.poa,1e-6);continue;
    }
    const [city,tilt,direction,...values]=line.split(","),p=profiles[city];
    const c={...M.defaults,city,tilt:Number(tilt),direction};
    const standard=M.calculate(c,p),advanced=M.calculate({...c,model:"advanced"},p);
    const expected=[standard.annual,advanced.annual,advanced.annualSavings,advanced.annualCO2];
    for(let m=0;m<12;m++)expected.push(standard.monthData[m].energy,advanced.monthData[m].energy);
    expected.forEach((x,i)=>near(Number(values[i]),x,1e-6));
  }
  console.log("C++/JS parity: 320 configurations, 640 annual estimates, 7,680 monthly estimates plus value/CO2 and eight optimum checks.");
}
const chart=require("../../web/assets/vendor/chart.umd.min.js");
assert.equal(chart.Chart.version,"4.4.9");
console.log("All 70,080 intervals, checksums, flat identity, synthetic benchmarks, invalid responses and Chart.js version verified.");
