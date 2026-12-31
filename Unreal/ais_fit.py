"""Measure relative AIS intensity of the two fitted approaches against U3.4.
Pass the extracted World Bank / IMF global GeoTIFF as the first argument.
"""
import csv, sys
from pathlib import Path
import rasterio
import numpy as np
with rasterio.open(sys.argv[1]) as src:
    crop=src.read(1,window=src.window(-84,8,-72,20),masked=True).filled(0)
assert crop.shape==(2400,2400)
old={'Yucatan':[(-83.5,18.65),(-79.52,16.75),(-79.94,11.2)],
     'Windward':[(-74.9,18.8),(-76.28,16.1),(-78.4,12.55)]}
def intensity(points):
    # Compare the same latitudes. Smooth over 11 cells across the lane.
    x,y=np.array(points).T
    lat=np.arange(11.,18.6,.01)
    lon=np.interp(lat,y[::-1],x[::-1])
    return crop[((20-lat)*200).astype(int)[:,None],((lon+84)*200).astype(int)[:,None]+np.arange(-5,6)].mean()
rows=list(csv.reader((Path(__file__).parent/'Content/Traffic34.csv').open()))
for name in old:
    samples=[]
    for row in rows:
        if name not in row[3]:continue
        pts=np.array(row[9:],float).reshape(-1,2)
        inbound=row[3].startswith(name)
        if not inbound:pts=pts[::-1]
        before=np.array(old[name]+[(-79.94,10.28)])+[-.05 if inbound else .05,0]
        samples.append((intensity(before),intensity(pts[:4])))
    a,b=np.mean(samples,axis=0)
    print(name,len(samples),round(a),round(b),round(b/a,2))
    assert b>a
