/* Prepare validated offline assets from downloaded RAW Open-Meteo JSON and
   acquisition envelopes. Run with Node 18+: node tools/prepare_hourly.js DIR.
   The envelope is written by tools/fetch_hourly.py and includes the exact
   request URL, response SHA-256 and retrieval timestamp. */
"use strict";
const fs=require("node:fs"), path=require("node:path"), crypto=require("node:crypto");
const A=require("../web/js/advanced.js"), M=require("../web/js/model.js");
const root=path.resolve(__dirname,".."), input=path.resolve(process.argv[2]||"");
const output=path.join(root,"web/data/hourly"), consoleData=path.join(root,"data/hourly"), canonical=M.parseMonthly(fs.readFileSync(path.join(root,"data/weather_monthly.csv"),"utf8"));
const hash=x=>crypto.createHash("sha256").update(x).digest("hex");
const assets=[];
for(const city of M.cities){
  const slug=A.slug(city), raw=fs.readFileSync(path.join(input,slug+".json"));
  const env=JSON.parse(fs.readFileSync(path.join(input,slug+".envelope.json"),"utf8"));
  const request=env.request, ref=canonical[city];
  if(env.schema!=="solar-hourly-era5-v1"||request.city!==city||request.year!==2025||request.model!=="era5"||request.timezone!=="Asia/Karachi"||
    request.latitude!==ref.latitude||request.longitude!==ref.longitude||hash(raw)!==env.responseSHA256||!Number.isFinite(Date.parse(env.retrievedAt)))throw Error("Bad acquisition metadata for "+city);
  const payload=JSON.parse(raw);
  const p=A.parsePayload(payload,ref,2025);
  let csv="city,year,latitude,longitude,grid_latitude,grid_longitude,utc_offset_seconds,model,retrieved_at,response_sha256\n";
  csv += [city,2025,p.latitude,p.longitude,p.gridLatitude,p.gridLongitude,18000,"era5",env.retrievedAt,env.responseSHA256].join(",")+"\n";
  csv+="end_local,ghi_w_m2,dhi_w_m2,bhi_w_m2,dni_w_m2\n";
  // Store original raw values, not reconciled values. Each engine validates independently.
  for(let i=1;i<=8760;i++)csv+=[payload.hourly.time[i],payload.hourly.shortwave_radiation[i],payload.hourly.diffuse_radiation[i],payload.hourly.direct_radiation[i],payload.hourly.direct_normal_irradiance[i]].join(",")+"\n";
  assets.push({city,slug,request,retrievedAt:env.retrievedAt,rawSHA256:hash(raw),csvSHA256:hash(csv),gridLatitude:p.gridLatitude,gridLongitude:p.gridLongitude,intervals:p.trace.length,quality:p.quality,raw,csv});
}
// No partial replacement if any city fails validation.
fs.mkdirSync(output,{recursive:true});
fs.mkdirSync(consoleData,{recursive:true});
for(const a of assets){fs.writeFileSync(path.join(output,a.slug+".json"),a.raw);fs.writeFileSync(path.join(consoleData,a.slug+".csv"),a.csv);}
const manifest={schema:"solar-hourly-era5-v1",period:"2025-01-01 through 2025-12-31 local interval starts",timezone:"Asia/Karachi",model:"era5",
  source:"Open-Meteo Historical Weather API / ERA5",units:"W/m² backward-hour mean",sourceLicense:"https://open-meteo.com/en/terms",
  cities:assets.map(({raw,csv,...a})=>a)};
fs.writeFileSync(path.join(output,"manifest.json"),JSON.stringify(manifest,null,2)+"\n");
fs.writeFileSync(path.join(consoleData,"manifest.json"),JSON.stringify(manifest,null,2)+"\n");
console.log("Prepared "+assets.length+" verified traces with "+assets.reduce((s,a)=>s+a.intervals,0)+" intervals; raw JSON, C++ CSV and checksums.");
