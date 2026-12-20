/* Offline browser exports. Minimal PDF 1.4 writer uses built-in Helvetica and vector bars. */
(function(root){
'use strict';
const M=root.SolarModel;
const csv=rows=>rows.map(row=>row.map(v=>'"'+String(v??'').replace(/"/g,'""')+'"').join(',')).join('\r\n')+'\r\n';
function parse(text){
 const rows=[];let row=[],field='',quoted=false,closed=false;
 text=text.replace(/^\uFEFF/,'');
 for(let i=0;i<text.length;i++){const c=text[i];if(quoted){if(c==='"'){if(text[i+1]==='"'){field+='"';i++;}else{quoted=false;closed=true;}}else field+=c;continue;}
 if(c===','||c==='\n'||c==='\r'){row.push(field);field='';closed=false;if(c!==','){if(c==='\r'&&text[i+1]==='\n')i++;rows.push(row);row=[];}continue;}
 if(closed)throw Error('Unexpected character after quoted field.');if(c==='"'){if(field)throw Error('Unexpected quote.');quoted=true;}else field+=c;}
 if(quoted)throw Error('Unclosed CSV quote.');if(field||row.length||closed){row.push(field);rows.push(row);}return rows;
}
function imported(text){const rows=parse(text);if(rows.length!==97)throw Error('Expected header and 96 monthly rows (eight cities).');if(rows.some(r=>r.length!==11||r.some(v=>/[\r\n,]/.test(v))))throw Error('Expected 11 fields without embedded commas or newlines.');const profiles=M.parseMonthly(rows.map(r=>r.join(',')).join('\n'));for(const p of Object.values(profiles))for(const r of p.rows)if(Math.abs(r.psh-r.radiation/3.6)>.03)throw Error('Radiation and peak sun hours disagree; check units.');return Object.fromEntries(Object.entries(profiles).map(([city,p])=>[city,{...p,source:"User-imported CSV: "+p.source}]));}
function download(data,name,type){const url=URL.createObjectURL(new Blob([data],{type}));const a=document.createElement('a');a.href=url;a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);}
const fmt=n=>Number(n).toFixed(2);
function pdf(r,report,current){
 const clean=s=>String(s).normalize('NFKD').replace(/[^\x20-\x7e]/g,'?').replace(/[\\()]/g,'\\$&');
 const pages=[];let commands=[],y=760;
 function line(s,size=11){for(const part of String(s).match(/.{1,85}(?:\s|$)|.{1,85}/g)||['']){if(y<55)next();commands.push(`BT /F1 ${size} Tf 45 ${y} Td (${clean(part.trim())}) Tj ET`);y-=size+7;}}
 function next(){if(commands.length)pages.push(commands.join('\n'));commands=[];y=760;line('SOLAR PANEL EFFICIENCY ESTIMATOR | NUST SEECS',13);y-=12;}
 next();line(report.title||'Solar energy estimation',18);line('Generated: '+new Date().toISOString());line('Prepared for: '+(report.name||'Not specified'));const c=r.config;
 line(`${c.city} | ${c.watts} W x ${c.count} panels | ${fmt(r.capacity)} kW`);line(`Tilt ${c.tilt} deg | ${c.direction} | PR ${c.pr} | ${c.model}`);line(`Source: ${r.profile.source}; January-December ${r.profile.year}`);if(r.profile.metadata)line('Archive retrieved: '+r.profile.metadata.retrievedAt);
 line(`Daily ${fmt(r.daily)} kWh | Monthly ${fmt(r.monthly)} kWh | Annual ${fmt(r.annual)} kWh`);line(`Tariff ${c.tariff} PKR/kWh (illustrative)`);line(`Monthly value PKR ${fmt(r.monthlySavings)}; annual PKR ${fmt(r.annualSavings)}`);line(`Annual CO2 avoided ${fmt(r.annualCO2)} kg`);line('Current weather: '+(current.weather?`${current.weather.temperature} C; cloud ${current.weather.cloud}%; ${current.weather.time} PKT`:'Unavailable or not retrieved'));line('Current weather is not used to correct historical irradiance.');
 line('Calculation methodology',15);line(c.model==='advanced'?'Energy = capacity x monthly POA x PR; isotropic diffuse, beam and ground reflection (albedo 0.20).':`Energy = capacity x PSH x days x tilt factor ${fmt(r.tiltFactor)} x direction factor ${fmt(r.directionFactor)} x PR.`);line('CO2 = energy x 0.278 kg/kWh (IGCEP 2025-35 R2, section 6.10).');line('Estimates exclude site shading and detailed equipment losses; actual bills and generation vary.');line('References: open-meteo.com; NREL PVWatts v5; project approved methodology.');
 next();line('Monthly production | kWh',16);const max=Math.max(1,...r.monthData.map(x=>x.energy));for(const m of r.monthData){line(`${m.month}: ${fmt(m.energy)} kWh | ${m.days} days | PSH ${fmt(m.psh)}`);commands.push(`0.12 0.48 0.35 rg 45 ${y} ${400*m.energy/max} 9 re f 0 0 0 rg`);y-=18;}line('Annual total: '+fmt(r.annual)+' kWh');pages.push(commands.join('\n'));
 const objects=['<< /Type /Catalog /Pages 2 0 R >>','', '<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>'];const kids=[];for(const stream of pages){const id=objects.length+1;kids.push(id+' 0 R');objects.push(`<< /Type /Page /Parent 2 0 R /MediaBox [0 0 595 842] /Resources << /Font << /F1 3 0 R >> >> /Contents ${id+1} 0 R >>`,`<< /Length ${stream.length} >>\nstream\n${stream}\nendstream`);}objects[1]=`<< /Type /Pages /Kids [${kids.join(' ')}] /Count ${kids.length} >>`;let out='%PDF-1.4\n',offsets=[0];objects.forEach((o,i)=>{offsets.push(out.length);out+=`${i+1} 0 obj\n${o}\nendobj\n`;});const x=out.length;return out+`xref\n0 ${offsets.length}\n0000000000 65535 f \n`+offsets.slice(1).map(n=>String(n).padStart(10,'0')+' 00000 n \n').join('')+`trailer\n<< /Size ${offsets.length} /Root 1 0 R >>\nstartxref\n${x}\n%%EOF\n`;
}
root.SolarExports={csv,parse,imported,download,pdf};
})(typeof window==='undefined'?globalThis:window);
