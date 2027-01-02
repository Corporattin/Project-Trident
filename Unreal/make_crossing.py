"""Build a strategic-only corridor from local NOAA ETOPO 2022. No network or downloads."""
from pathlib import Path
import hashlib, json, math, sys
import numpy as np
from PIL import Image
from geographiclib.geodesic import Geodesic

root=Path(__file__).resolve().parent
sources=json.loads((root.parent/'world/sources.json').read_text())['files']
name=next(k for k in sources if '_60s_' in k)
path=Path(sys.argv[1])/name
with path.open('rb') as f:
    assert hashlib.file_digest(f,'sha256').hexdigest()==sources[name][1]
Image.MAX_IMAGE_PIXELS=240000000
im=Image.open(path)
assert im.size==(21600,10800)
assert im.tag_v2[33922][3:5]==(-180.,90.)
# Sample either side of the date line without unwrapping the storage coordinates.
grid=np.asarray(im.crop((0,3450,21600,3690)),dtype=np.int16)
geo=Geodesic.WGS84
line=geo.InverseLine(30,170,30,-170)
out=[]
for k in range(2001):
    d=line.s13*k/2000
    pos=line.Position(d,Geodesic.STANDARD|Geodesic.LONG_UNROLL)
    lat,lon=pos['lat2'],pos['lon2']
    r=int((90-lat)*60)-3450
    c=int((lon+180)*60)%21600
    assert 3<=r<len(grid)-3
    band=grid[r-3:r+4][:,(np.arange(c-3,c+4)%21600)]
    assert band.max() < -100 and band.min()>-12000,(k,lon,lat,band.max())
    out.append(f"{d:.3f},{lon:.9f},{lat:.9f},{pos['azi2']:.7f},{band.max()}")
data=('\n'.join(out)+'\n').encode()
(root/'Content/Campaigns/Seam.csv').write_bytes(data)
print(len(data),hashlib.sha1(data).hexdigest(),out[0],out[1000],out[-1],max(int(row.split(',')[-1]) for row in out))
