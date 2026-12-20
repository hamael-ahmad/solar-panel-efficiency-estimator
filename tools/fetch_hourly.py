"""Download pinned 2025 ERA5 archives using curl; then run prepare_hourly.js.
Requires Python 3 and curl; actual response content is never synthesized.
"""
from concurrent.futures import ThreadPoolExecutor
from datetime import datetime, timezone
import csv,hashlib,json,pathlib,subprocess,urllib.parse,sys
root=pathlib.Path(__file__).resolve().parents[1]
out=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else root/'hourly-download')
out.mkdir(parents=True,exist_ok=True)
cities={}
for row in csv.DictReader((root/'data/weather_monthly.csv').open()): cities.setdefault(row['city'],(float(row['latitude']), float(row['longitude'])))
def slug(city): return city.lower().replace(' (ajk)','').replace(' ','-')
def get(city,coords):
    lat,lon=coords
    params={'latitude':lat,'longitude':lon,'start_date':'2025-01-01','end_date':'2026-01-01','hourly':'shortwave_radiation,diffuse_radiation,direct_radiation,direct_normal_irradiance','timezone':'Asia/Karachi','models':'era5'}
    url='https://archive-api.open-meteo.com/v1/archive?'+urllib.parse.urlencode(params)
    p=out/(slug(city)+'.json')
    try:
        subprocess.run(['curl','-fsSL','--retry','3','--retry-delay','2','--connect-timeout','10','--max-time','45',url,'-o',str(p)],check=True)
        raw=p.read_bytes();d=json.loads(raw)
        record={'schema':'solar-hourly-era5-v1','request':{'city':city,'latitude':lat,'longitude':lon,'year':2025,'model':'era5','timezone':'Asia/Karachi','url':url},'retrievedAt':datetime.now(timezone.utc).isoformat(),'responseSHA256':hashlib.sha256(raw).hexdigest(),'payload':d}
        (out/(slug(city)+'.envelope.json')).write_text(json.dumps(record,separators=(',',':'))+'\n')
        print(city,len(d['hourly']['time']),len(raw),d['latitude'],d['longitude'],flush=True)
        return True
    except Exception as e:
        print(city,'FAILED',str(e)[:400],flush=True)
        return False
with ThreadPoolExecutor(max_workers=3) as pool:
    successful=list(pool.map(lambda item:get(*item),cities.items()))
if not all(successful):
    raise SystemExit('At least one archive failed; do not replace verified assets with incomplete data.')
