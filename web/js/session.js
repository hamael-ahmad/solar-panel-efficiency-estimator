/* Shared, ephemeral estimator inputs, dataset and report fields.
   Deliberately no localStorage, sessionStorage, cookies or backend. */
(function (root) {
  "use strict";
  const model = root.SolarModel;
  const config = { ...model.defaults };
  let cases = [{ tilt: 0, direction: "South" }, { tilt: 34, direction: "South" }, { tilt: 34, direction: "East" }];
  const report = { name: "", title: "Solar energy estimation" };
  let profiles = null, loadedAt = null, error = "", pending = null;
  const url = new URL("data/weather_monthly.csv", root.location.href);
  const hourlyCache = new Map(), currentCache = new Map();
  const entry=(map,city)=>map.get(city)||{loading:false,profile:null,weather:null,error:"",warning:""};
  async function getHourly(force=false){
    const city=config.city, previous=entry(hourlyCache,city);
    if(previous.loading)return previous.promise;
    if(previous.profile&&!force)return previous.profile;
    if(previous.error&&!force)return null;
    const ref=profiles?.[city];if(!ref)return null;
    const record={loading:true,profile:null,error:"",warning:""};
    hourlyCache.set(city,record);
    record.promise=(async()=>{
      try{const found=await root.SolarWeatherAPI.hourly(ref,force);record.profile=found.profile;record.warning=found.warning;return record.profile;}
      catch(err){record.error=err.message;return null;}
      finally{record.loading=false;}
    })();
    return record.promise;
  }
  async function getCurrent(force=false){
    const city=config.city, previous=entry(currentCache,city);
    if(previous.loading)return previous.promise;
    if(!force&&previous.weather&&Date.now()-Date.parse(previous.weather.retrievedAt)<600000)return previous.weather;
    if(previous.error&&!force)return null;
    const ref=profiles?.[city];if(!ref)return null;
    const record={loading:true,weather:null,error:"",warning:""};
    currentCache.set(city,record);
    record.promise=(async()=>{
      try{record.weather=await root.SolarWeatherAPI.current(ref);return record.weather;}
      catch(err){record.error=err.message;return null;}
      finally{record.loading=false;}
    })();
    return record.promise;
  }
  root.SolarSession = {
    config: () => ({ ...config }),
    setConfig(patch) {
      for (const key of Object.keys(patch)) {
        if (!Object.hasOwn(config, key)) throw Error("Unknown configuration input.");
      }
      Object.assign(config, patch);
      if(patch.model==="advanced")config.dataSource="hourly";
      if(patch.dataSource==="monthly")config.model="standard";
    },
    resetConfig() { Object.assign(config, model.defaults); },
    cases: () => cases.map(c => ({ ...c })),
    setCases(next) { cases = next.map(c => ({ ...c })); },
    report: () => ({ ...report }),
    setReport(patch) { Object.assign(report, patch); },
    data: () => ({ profiles, loadedAt, error, loading: Boolean(pending) }),
    async load(force = false) {
      if (pending) return pending;
      if (profiles && !force) return profiles;
      if(force){hourlyCache.clear();currentCache.clear();}
      profiles = null; loadedAt = null; error = "";
      pending = (async () => {
        try {
          const response = await fetch(url, { cache: force ? "no-store" : "default" });
          if (!response.ok) throw Error("HTTP " + response.status);
          profiles = model.parseMonthly(await response.text());
          loadedAt = new Date();
          return profiles;
        } catch (err) {
          error = "Could not load the bundled weather dataset: " + err.message +
            ". Serve the web folder over HTTP, then retry.";
          profiles = null;
          return null;
        } finally { pending = null; }
      })();
      return pending;
    },
    importProfiles(next) { profiles=next; loadedAt=new Date(); error=""; hourlyCache.clear(); currentCache.clear(); this.setConfig({dataSource:"monthly"}); },
    hourly:()=>({...entry(hourlyCache,config.city)}),
    current:()=>({...entry(currentCache,config.city)}),
    getHourly, getCurrent,
    selectedProfile(){
      if(!profiles)throw Error(error||"Loading historical weather data…");
      if(config.dataSource==="hourly"){
        const record=entry(hourlyCache,config.city);
        if(record.loading||(!record.profile&&!record.error))throw Error("Loading validated hourly ERA5 data…");
        if(record.profile)return record.profile;
        if(config.model==="advanced")throw Error("Advanced unavailable: "+record.error+" Select the monthly Standard source or retry the archive.");
      }
      return profiles[config.city];
    },
    result() {
      if (!profiles) throw Error(error || "Loading historical weather data…");
      return model.calculate(config, this.selectedProfile());
    }
  };
})(window);
