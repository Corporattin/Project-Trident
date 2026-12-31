"""Build the dated, offline Orra forcing. See Pacific.md for sources."""
import datetime, json, subprocess
from pathlib import Path
import numpy as np
out=Path('Content/Campaigns')
weather=['wind_speed_10m','wind_direction_10m','pressure_msl','precipitation','cloud_cover']
marine=['wave_height','wave_period','wave_direction']
def fetch(j, ocean):
    base,model,fields=('marine-api.open-meteo.com/v1/marine','era5_ocean',marine) if ocean else ('archive-api.open-meteo.com/v1/archive','era5',weather)
    lat=33.5-j/2
    url='https://'+base+'?latitude='+','.join([str(lat)]*7)+'&longitude='+','.join(str(152.5+i/2) for i in range(7))
    url+='&start_date=2017-10-06&end_date=2017-10-10&hourly='+','.join(fields)+'&models='+model
    if not ocean:url+='&wind_speed_unit=ms'
    f=Path(f'Saved/orra-{model}-{j}.json')
    if not f.exists():
        raw=subprocess.check_output(['curl.exe','-fsSL','--retry','3','--max-time','40',url])
        assert len(json.loads(raw))==7
        f.write_bytes(raw)
    data=json.loads(f.read_bytes())
    for i,r in enumerate(data):
        assert abs(r['latitude']-lat)<0.01 and abs(r['longitude']-152.5-i/2)<0.01
        assert r['hourly']['time']==[(datetime.datetime(2017,10,6)+datetime.timedelta(hours=h)).isoformat(timespec='minutes') for h in range(120)]
    return np.array([[r['hourly'][k] for k in fields] for r in data],float).transpose(2,0,1)
if __name__=='__main__':
    grid=np.stack([np.concatenate([fetch(j,False),fetch(j,True)],axis=2) for j in range(7)],axis=1)
    assert np.isfinite(grid).all()
    print(grid.shape,grid.min((0,1,2)),grid.max((0,1,2)))
    grid.astype('<f4').tofile(out/'Pacific.f32')
