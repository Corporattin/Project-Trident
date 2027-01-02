"""Independent geometric checks. Run with GeographicLib installed from Unreal/."""
from geographiclib.geodesic import Geodesic
import math, csv, pathlib
g=Geodesic.WGS84
def xyz(lat,lon):
    p,l=map(math.radians,(lat,lon))
    e2=g.f*(2-g.f)
    n=g.a/math.sqrt(1-e2*math.sin(p)**2)
    return n*math.cos(l)*math.cos(p),n*math.sin(l)*math.cos(p),n*(1-e2)*math.sin(p)
for a,b,c,d in [(0,179.9,0,-179.9),(75,179.9,75,-179.9),(32,154,32.000001,154.000001),(30,170,30,-170)]:
    ref=g.Inverse(a,b,c,d)
    track=g.InverseLine(a,b,c,d)
    points=[track.Position(track.s13*k/2000) for k in range(2001)]
    chord=[xyz(p['lat2'],p['lon2']) for p in points]
    distance=sum(map(math.dist,chord,chord[1:]))
    assert abs(distance-ref['s12'])<.01
    assert abs(g.Inverse(c,d,a,b)['s12']-distance)<.01
    print(a,b,c,d,ref['s12'],ref['azi1'],distance)
rows=[list(map(float,x)) for x in csv.reader((pathlib.Path(__file__).parent/'Content/Campaigns/Seam.csv').open())]
assert len(rows)==2001
for (m,x,y,deg,z),p in zip(rows,points):
    assert abs(m-p['s12'])<.001 and z < -100
    assert abs(y-p['lat2'])<1e-8 and abs((x-p['lon2']+180)%360-180)<1e-8
    assert abs(deg-p['azi2'])<1e-6
print('Checked',len(rows),'samples')
