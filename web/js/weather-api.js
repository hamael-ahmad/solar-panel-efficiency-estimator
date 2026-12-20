/* Open-Meteo current conditions and fixed 2025 ERA5 archive.  No current
   conditions are used by either energy model. No persistent cache. */
(function(root){
  "use strict";
  const A=root.SolarAdvanced;
  const base=new URL("data/hourly/",root.location.href);
  let manifestPromise=null;
  async function fetchText(url,options={}){
    const controller=new AbortController(), timeout=setTimeout(()=>controller.abort(),15000);
    try{
      const response=await fetch(url,{...options,signal:controller.signal});
      if(!response.ok)throw Error("HTTP "+response.status);
      return await response.text();
    } finally {clearTimeout(timeout);}
  }
  async function manifest(){
    if(!manifestPromise)manifestPromise=fetchText(new URL("manifest.json",base)).then(text=>{
      const m=JSON.parse(text);if(m.schema!=="solar-hourly-era5-v1"||m.model!=="era5"||!Array.isArray(m.cities))throw Error("Invalid offline manifest.");return m;
    }).catch(error=>{manifestPromise=null;throw error;});
    return manifestPromise;
  }
  async function sha(text){
    if(!root.crypto?.subtle)throw Error("Secure-context SHA-256 verification unavailable. Use localhost or HTTPS.");
    const digest=await root.crypto.subtle.digest("SHA-256",new TextEncoder().encode(text));
    return Array.from(new Uint8Array(digest),b=>b.toString(16).padStart(2,"0")).join("");
  }
  async function local(profile){
    const m=await manifest(),meta=m.cities.find(x=>x.city===profile.city);
    if(!meta||meta.slug!==A.slug(profile.city)||meta.request.latitude!==profile.latitude||meta.request.longitude!==profile.longitude||
      meta.request.year!==2025||meta.request.model!=="era5"||meta.request.timezone!=="Asia/Karachi"||meta.intervals!==8760)throw Error("Missing matching offline archive metadata.");
    const text=await fetchText(new URL(meta.slug+".json",base));
    if(await sha(text)!==meta.rawSHA256)throw Error("Bundled hourly archive checksum failed.");
    const parsed=A.parsePayload(JSON.parse(text),profile,2025,{source:"Open-Meteo ERA5 (bundled verified archive)",retrievedAt:meta.retrievedAt,requestURL:meta.request.url,hash:meta.rawSHA256,kind:"bundled"});
    if(parsed.gridLatitude!==meta.gridLatitude||parsed.gridLongitude!==meta.gridLongitude)throw Error("Bundled grid metadata mismatch.");
    return parsed;
  }
  async function live(profile){
    const url=A.archiveURL(profile),text=await fetchText(url,{cache:"no-store"});
    return A.parsePayload(JSON.parse(text),profile,2025,{source:"Open-Meteo ERA5 (live archive retrieval)",retrievedAt:new Date().toISOString(),requestURL:url,hash:await sha(text),kind:"live"});
  }
  async function hourly(profile,refresh=false){
    // Prefer our verified static reproducible 2025 snapshot, except explicit
    // refresh (API first). If first source fails, validate the other source.
    const first=refresh?live:local, second=refresh?local:live;
    try{return {profile:await first(profile),warning:""};}
    catch(err){
      const failed=refresh?"Live archive":"Bundled archive";
      try{return {profile:await second(profile),warning:failed+" failed ("+err.message+"); using the validated alternate source."};}
      catch(other){throw Error(failed+" failed ("+err.message+"); alternate source failed ("+other.message+").");}
    }
  }
  async function current(profile){
    const params=new URLSearchParams({latitude:String(profile.latitude),longitude:String(profile.longitude),current:"temperature_2m,relative_humidity_2m,cloud_cover,wind_speed_10m",timezone:"Asia/Karachi",temperature_unit:"celsius",wind_speed_unit:"kmh"});
    const url="https://api.open-meteo.com/v1/forecast?"+params;
    const data=JSON.parse(await fetchText(url,{cache:"no-store"})),c=data.current,u=data.current_units;
    if(data.error||data.utc_offset_seconds!==18000||data.timezone!=="Asia/Karachi"||!c||!u||
       u.time!=="iso8601"||u.temperature_2m!=="°C"||u.relative_humidity_2m!=="%"||u.cloud_cover!=="%"||u.wind_speed_10m!=="km/h"||
       !/^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}$/.test(c.time)||!Number.isFinite(Date.parse(c.time+"+05:00")))throw Error("Invalid current-weather response metadata.");
    if(Math.abs(Date.now()-Date.parse(c.time+"+05:00"))>2*3600000)throw Error("Current weather timestamp is stale or unexpectedly far in the future.");
    for(const [key,min,max] of [["temperature_2m",-100,80],["relative_humidity_2m",0,100],["cloud_cover",0,100],["wind_speed_10m",0,400]])
      if(typeof c[key]!=="number"||!Number.isFinite(c[key])||c[key]<min||c[key]>max)throw Error("Invalid current-weather "+key+".");
    return {city:profile.city,time:c.time,temperature:c.temperature_2m,humidity:c.relative_humidity_2m,cloud:c.cloud_cover,wind:c.wind_speed_10m,retrievedAt:new Date().toISOString(),url};
  }
  root.SolarWeatherAPI={hourly,current};
})(window);
