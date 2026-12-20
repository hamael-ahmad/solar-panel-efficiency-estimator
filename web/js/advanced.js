/* Approved hourly isotropic POA model. No third-party calculation dependency.
   Times are local standard time UTC+5 represented using UTC calendar helpers. */
(function(root,factory){
  const api=factory();
  if(typeof module==="object"&&module.exports)module.exports=api; else root.SolarAdvanced=api;
})(typeof window==="undefined"?globalThis:window,function(){
  "use strict";
  const PI=Math.PI, RAD=PI/180, HOUR=3600000, ALBEDO=.20, OFFSET=5, CLOSURE=1.5, MAX_DNI=1600;
  const variables=["shortwave_radiation","diffuse_radiation","direct_radiation","direct_normal_irradiance"];
  const directions=["North","Northeast","East","Southeast","South","Southwest","West","Northwest"];
  const cache=new WeakMap(), bestCache=new WeakMap();
  const dayCounts=year=>[31,year%4===0&&(year%100!==0||year%400===0)?29:28,31,30,31,30,31,31,30,31,30,31];
  const sum=values=>values.reduce((a,b)=>a+b,0);
  const iso=t=>new Date(t).toISOString().slice(0,16);
  function sunVector(localMillis,lat,lon,offset=OFFSET){
    const d=new Date(localMillis), year=d.getUTCFullYear(), start=Date.UTC(year,0,1);
    const day=Math.floor((localMillis-start)/86400000)+1;
    const hour=d.getUTCHours()+d.getUTCMinutes()/60+d.getUTCSeconds()/3600+d.getUTCMilliseconds()/3600000;
    const g=2*PI/sum(dayCounts(year))*(day-1+(hour-12)/24);
    const eq=229.18*(.000075+.001868*Math.cos(g)-.032077*Math.sin(g)-.014615*Math.cos(2*g)-.040849*Math.sin(2*g));
    const delta=.006918-.399912*Math.cos(g)+.070257*Math.sin(g)-.006758*Math.cos(2*g)+.000907*Math.sin(2*g)-.002697*Math.cos(3*g)+.00148*Math.sin(3*g);
    const raw=(hour*60+eq+4*lon-60*offset)/4-180;
    const omega=(((raw+180)%360+360)%360-180)*RAD, phi=lat*RAD;
    return [-Math.cos(delta)*Math.sin(omega),
      Math.cos(phi)*Math.sin(delta)-Math.sin(phi)*Math.cos(delta)*Math.cos(omega),
      Math.sin(phi)*Math.sin(delta)+Math.cos(phi)*Math.cos(delta)*Math.cos(omega)];
  }
  function normal(tilt,direction){
    if(!directions.includes(direction)||!Number.isFinite(tilt)||tilt<0||tilt>90)throw Error("Invalid panel geometry.");
    const b=tilt*RAD,a=directions.indexOf(direction)*45*RAD;
    return [Math.sin(b)*Math.sin(a),Math.sin(b)*Math.cos(a),Math.cos(b)];
  }
  function intervalVectors(start,lat,lon){
    const vectors=[];
    for(let j=0;j<12;j++){
      const s=sunVector(start+(j+.5)*HOUR/12,lat,lon);
      if(s[2]>0)vectors.push(...s);
    }
    return vectors;
  }
  function zenithMean(v){
    let z=0;for(let j=2;j<v.length;j+=3)z+=v[j];return z/12;
  }
  function poaProjection(ghi,dhi,bhi,v,n,cz){
    let ci=0;
    for(let j=0;j<v.length;j+=3)ci+=Math.max(0,v[j]*n[0]+v[j+1]*n[1]+v[j+2]*n[2]);
    if(bhi>0&&!(cz>0))throw Error("Positive beam without sunlit geometry.");
    return (bhi>0?bhi*(ci/12)/cz:0)+dhi*(1+n[2])/2+ghi*ALBEDO*(1-n[2])/2;
  }
  function constantPositionPOA(ghi,dhi,zenith,azimuth,tilt,direction){
    const z=zenith*RAD,a=azimuth*RAD,s=[Math.sin(z)*Math.sin(a),Math.sin(z)*Math.cos(a),Math.cos(z)];
    const v=s[2]>0?Array.from({length:12},()=>s).flat():[];
    return poaProjection(ghi,dhi,ghi-dhi,v,normal(tilt,direction),zenithMean(v));
  }
  function strictNumber(x,label,min,max){
    if(typeof x!=="number"||!Number.isFinite(x)||x<min||x>max)throw Error("Invalid "+label+".");
    return x;
  }
  function parsePayload(data,requested,year=2025,metadata={}){
    const latitude=strictNumber(requested.latitude,"requested latitude",-90,90);
    const longitude=strictNumber(requested.longitude,"requested longitude",-180,180);
    if(!Number.isInteger(year)||year<1900||year>2100)throw Error("Invalid archive year.");
    if(data?.error||data?.timezone!=="Asia/Karachi"||data.utc_offset_seconds!==18000)throw Error("Unexpected archive timezone or response.");
    const gridLatitude=strictNumber(data.latitude,"grid latitude",-90,90);
    const gridLongitude=strictNumber(data.longitude,"grid longitude",-180,180);
    if(Math.abs(gridLatitude-latitude)>.75||Math.abs(gridLongitude-longitude)>.75)throw Error("Returned grid is too far from requested city.");
    if(data.hourly_units?.time!=="iso8601"||variables.some(v=>data.hourly_units?.[v]!=="W/m²"))throw Error("Unexpected irradiance units.");
    const days=dayCounts(year), totalDays=sum(days), count=totalDays*24, start=Date.UTC(year,0,1);
    const hourly=data.hourly, total=count+24;
    if(!hourly||!Array.isArray(hourly.time)||hourly.time.length!==total||variables.some(v=>!Array.isArray(hourly[v])||hourly[v].length!==total))throw Error("Incomplete archive coverage (including extra boundary day).");
    for(let i=0;i<total;i++)if(hourly.time[i]!==iso(start+i*HOUR))throw Error("Unexpected or duplicate archive timestamp at index "+i+".");
    const rows=[], monthly=Array.from({length:12},()=>({ghi:0,dhi:0,beam:0}));
    let reconciled=0, lowLightCorrections=0,maxEffectiveDNI=0,maxReportedDNI=0;
    const rejected=[];
    for(let i=1;i<=count;i++){
      const t=start+(i-1)*HOUR, month=new Date(t).getUTCMonth(), stamp=hourly.time[i];
      const ghi=strictNumber(hourly.shortwave_radiation[i],"GHI at "+stamp,0,1600);
      let dhi=strictNumber(hourly.diffuse_radiation[i],"DHI at "+stamp,0,1600);
      const beam=strictNumber(hourly.direct_radiation[i],"direct horizontal at "+stamp,0,1600);
      const dni=strictNumber(hourly.direct_normal_irradiance[i],"DNI at "+stamp,0,MAX_DNI);
      if(dhi-ghi>CLOSURE||Math.abs(ghi-dhi-beam)>CLOSURE)throw Error("Irradiance closure failed at "+stamp+".");
      if(dhi>ghi){dhi=ghi;reconciled++;}
      let bhi=ghi-dhi;
      if(Math.abs(bhi-beam)>1e-9)reconciled++;
      const vectors=bhi>0?intervalVectors(t,latitude,longitude):[];
      const cz=zenithMean(vectors);
      // Integer-W/m² rounding only: reconcile at most 1 W/m² of isolated
      // beam residual if the entire interval has no calculated sunlight.
      if(bhi>0&&cz<=1e-10){
        if(bhi<=1&&beam<=1){dhi=ghi;bhi=0;lowLightCorrections++;}
        else rejected.push(stamp+": positive beam "+bhi+" W/m² without sunlit geometry");
      }
      const effective=bhi>0&&cz>1e-10?bhi/cz:0;
      if(effective>MAX_DNI)rejected.push(stamp+": effective DNI "+effective.toFixed(2)+" W/m²");
      maxEffectiveDNI=Math.max(maxEffectiveDNI,effective);maxReportedDNI=Math.max(maxReportedDNI,dni);
      rows.push({start:t,month,ghi,dhi,bhi,dni,beam,vectors,cz});
      monthly[month].ghi+=ghi/1000;monthly[month].dhi+=dhi/1000;monthly[month].beam+=bhi/1000;
    }
    if(rejected.length)throw Error("Hourly geometry rejected "+rejected.length+" interval(s): "+rejected.slice(0,4).join("; ")+". No arbitrary clamping.");
    const profile={city:requested.city,latitude,longitude,year,source:metadata.source||"Open-Meteo ERA5 hourly archive",
      hourly:true,gridLatitude,gridLongitude,metadata:{...metadata}, quality:{reconciled,lowLightCorrections,maxEffectiveDNI,maxReportedDNI},
      rows:monthly.map((m,i)=>({psh:m.ghi/days[i],radiation:m.ghi/days[i]*3.6,ghi:m.ghi,dhi:m.dhi,bhi:m.beam})),
      trace:rows};
    return profile;
  }
  function monthPOA(profile,tilt,direction){
    if(!profile?.hourly)throw Error("Advanced requires a complete validated hourly trace.");
    const key=tilt+"|"+direction;
    let results=cache.get(profile);if(!results){results=new Map();cache.set(profile,results);}
    if(results.has(key))return results.get(key);
    const n=normal(tilt,direction), monthly=Array(12).fill(0);
    for(const r of profile.trace){
      if(r.ghi===0)continue;
      monthly[r.month]+=poaProjection(r.ghi,r.dhi,r.bhi,r.vectors,n,r.cz)/1000;
    }
    if(results.size>=1024)results.clear();
    const value=Object.freeze(monthly);results.set(key,value);return value;
  }
  function optimalGeometries(profile){
    if(bestCache.has(profile))return bestCache.get(profile);
    const best=directions.map(direction=>{
      let winner={tilt:0,direction,poa:-1};
      for(let tilt=0;tilt<=90;tilt++){
        const poa=sum(monthPOA(profile,tilt,direction));
        if(poa>winner.poa+1e-10)winner={tilt,direction,poa};
      }
      return winner;
    }).sort((a,b)=>b.poa-a.poa);
    bestCache.set(profile,best);return best;
  }
  function archiveURL(profile,year=2025){
    const p=new URLSearchParams({latitude:String(profile.latitude),longitude:String(profile.longitude),start_date:year+"-01-01",end_date:(year+1)+"-01-01",
      hourly:variables.join(","),timezone:"Asia/Karachi",models:"era5"});
    return "https://archive-api.open-meteo.com/v1/archive?"+p;
  }
  function slug(city){return city.toLowerCase().replace(" (ajk)","").replaceAll(" ","-");}
  return Object.freeze({ALBEDO,CLOSURE,MAX_DNI,variables,directions,dayCounts,sunVector,intervalVectors,constantPositionPOA,parsePayload,monthPOA,optimalGeometries,archiveURL,slug});
});
