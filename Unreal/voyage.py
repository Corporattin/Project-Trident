"""Bake the U1 fixed route and ship. Requires geographiclib 2.1."""
import sys, struct, json, math
from pathlib import Path
from geographiclib.geodesic import Geodesic
here=Path(__file__).parent.resolve()
sys.path.insert(0,str(here.parent/'world'))
from heights import Relief
r=Relief(Path(sys.argv[1]))
def route(stops):
    distance=0
    rows=[]
    highest=-12000
    for leg,(a,b) in enumerate(zip(stops,stops[1:]),1):
        line=Geodesic.WGS84.InverseLine(*a,*b)
        count=math.ceil(line.s13/200)
        for i in range(count+int(leg==len(stops)-1)):
            d=i*line.s13/count
            p=line.Position(d)
            x,y=p['lon2'],p['lat2']
            z=r.sample(y,x)[0]
            if z>=-30: raise ValueError('Land or shallow cell')
            highest=max(highest,z)
            rows.append(f"{distance+d:.4f},{x:.9f},{y:.9f},{p['azi2']%360:.5f},{leg}")
        distance+=line.s13
    print(len(rows),'points',distance/1852,'NM, highest cell',highest)
    return rows
try: route([(17.78,-76.85),(18.3,-76.85)])
except ValueError: print('Rejected Jamaica crossing')
else: raise AssertionError()
out=here/'Content'
rows=route([(17.78,-76.85),(16,-76.9),(13,-77.6),(10.3,-79.9),(9.55,-79.9)])
(out/'Passage.csv').write_text('\n'.join(rows))
raw=(here.parent/'world/container.glb').read_bytes()
n=struct.unpack_from('<I',raw,12)[0]
doc=json.loads(raw[20:20+n])
def read(i):
    a=doc['accessors'][i]
    v=doc['bufferViews'][a['bufferView']]
    fmt={5126:'fff',5123:'H',5125:'I'}[a['componentType']]
    return list(struct.iter_unpack('<'+fmt,raw[28+n+v['byteOffset']:28+n+v['byteOffset']+v['byteLength']]))
with (out/'Merchant.dat').open('wb') as f:
    parts=doc['meshes'][0]['primitives']
    f.write(struct.pack('<i',len(parts)))
    for p in parts:
        a=p['attributes']
        xyz,norm,idx=read(a['POSITION']),read(a['NORMAL']),read(p['indices'])
        rgb=doc['materials'][p['material']]['pbrMetallicRoughness']['baseColorFactor']
        f.write(struct.pack('<ii3f',len(xyz),len(idx),*rgb[:3]))
        for (x,y,z),(u,v,w) in zip(xyz,norm):
            f.write(struct.pack('<6f',x*100,z*100,y*100,u,w,v))
        for i, in idx:f.write(struct.pack('<i',i))
