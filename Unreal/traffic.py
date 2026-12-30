"""Build deterministic U3.4 offshore sailing orders and original Trident meshes."""
from pathlib import Path
import math, random, json, struct, itertools
import numpy as np
here=Path(__file__).resolve().parent
world=here.parent/'world'
out=here/'Content'
data=json.loads((world/'traffic.json').read_text())
assert [sum(data[k].values()) for k in ('annual','panamax','neopanamax')]==[13404,2204,827]
mask=(out/'Caribbean.mask').read_bytes()
sea=np.unpackbits(np.frombuffer(mask,dtype=np.uint8))
def validate(pts):
    for a,b in itertools.pairwise(pts):
        n=math.ceil(math.dist(a,b)*600)
        assert n
        x,y=np.linspace(a,b,n+1).T
        assert (x>=-84).all() and (x<-72).all() and (y>8).all() and (y<=20).all()
        idx=((20-y)*60).astype(int)*720+((x+84)*60).astype(int)
        assert sea[idx].all(),(a,b,x[sea[idx]==0][0],y[sea[idx]==0][0])
rows=[]
def add(code,serial,kind,route,start,speed,points,stop=-1,wait=0,parent=0,hull=None):
    pts=[tuple(round(v,6) for v in p) for p in points]
    validate(pts)
    voyage=code*100000+serial
    rows.append([voyage,hull or voyage+5000000,kind,route,round(start),round(speed,2),stop,round(wait),parent,*itertools.chain(*pts)])
# Separate streams prevent a change to one port reshuffling another.
def slots(code,rate):
    rng=random.Random(78192+code*103)
    for i in range(math.ceil(rate*34)):
        t=((i+rng.uniform(.12,.88))/rate-4)*86400
        if t<30*86400:yield i,t,rng
# One authored Kingston approach already underway at the opening of the watch.
add(4,0,'Product tanker','Kingston inbound',-85,12,[(-76.844,17.773),(-76.844,17.805),(-76.812,17.848)])
def lane(r,pts):
    return [(x+r.uniform(-.009,.009),y+r.uniform(-.006,.006)) for x,y in pts]
for i,t,r in slots(1,13404/365):
    kind=r.choices(list(data['annual']),list(data['annual'].values()))[0]
    speed={'Container':18,'Vehicle / RoRo':17,'Refrigerated':17,'Passenger':19,'Dry bulk':12.7,'Tankers':13.2}.get(kind,14)
    inbound=i%2==0
    dx=-.05 if inbound else .05
    name,outer=r.choices([
        ('Yucatan',[(-83.5,18.65),(-79.52,16.75),(-79.94,11.2)]),
        ('Windward',[(-74.9,18.8),(-76.28,16.1),(-78.4,12.55)]),
        ('Eastern Caribbean',[(-72.3,14.4),(-76.2,13.5),(-78.7,11.8)]),
        ('Jamaica',[(-76.71,17.76),(-76.73,16.),(-77.8,13.)])], [37,33,25,5])[0]
    anchor=(-80.09+.014*((i//2)%12),9.70)
    pts=[(x+dx,y) for x,y in outer]+[(-79.94+dx,10.28)]
    pts=lane(r,pts)+[anchor if inbound else (-79.82+r.uniform(-.01,.01),9.69),(-79.925+dx*.6+r.uniform(-.008,.008),9.53)]
    if not inbound:pts.reverse()
    wait=r.triangular(.75,12,3)*3600 if inbound else 0
    add(1,i,kind,(name+' to Colon') if inbound else ('Colon to '+name),t,speed+r.uniform(-1,1),pts,4 if inbound else -1,wait)
for i,t,r in slots(2,2594/365):
    kind=r.choices(['Feeder','Container','Product tanker','Dry bulk','General cargo'],[42,28,13,7,10])[0]
    east=i%3!=0
    start=[(-72.4,16.4),(-75.35,17.1)] if east else [(-81.7,16.4),(-76.77,16.36)]
    gate=(-76.822+.016*(i%5),17.79)
    port=(-76.825+.012*((4+(i//3*2+i%3-1)%6) if east else (i//3)%4),17.862)
    points=lane(r,start)+[gate,port,(-76.744+.012*(i%3),17.79)]+lane(r,[(x+.05,y+(.085 if east else .04)) for x,y in reversed(start)])
    wait=r.uniform(5,16)*3600
    add(2,i,kind,'Kingston call',t,15+r.uniform(-2,2),points,3,wait)
    if i%3==0:
        add(5,i,'Tug','Kingston assist',t,8,[(-76.795,17.843),(-76.817,17.837),(-76.798,17.834)],1,480,200000+i,900000+i%4)
for i,t,r in slots(3,10):
    points=lane(r,[(-83.5,18.1),(-79.8,17.1),(-76.85,15.4),(-72.4,15.65)])
    if i%2:points=[(x,y+.095) for x,y in reversed(points)]
    add(3,i,r.choice(['Container','Dry bulk','Product tanker','LPG','Feeder']), 'Westbound' if i%2 else 'Eastbound',t,r.uniform(12,18),points)
ids={row[0] for row in rows}
assert len(ids)==len(rows)==1913
assert all(row[8] in ids and row[8]//100000==2 for row in rows if row[2]=='Tug')
assert all(row[2]!='Tug' or row[3]=='Kingston assist' for row in rows)
(out/'Traffic34.csv').write_text('\n'.join(','.join(map(str,row)) for row in rows))
print(len(rows),'validated voyages')
for model in ['bulk','tanker','container','tug']:
    raw=(world/(model+'.glb')).read_bytes()
    n=struct.unpack_from('<I',raw,12)[0]
    doc=json.loads(raw[20:20+n])
    def read(i):
        a=doc['accessors'][i]
        v=doc['bufferViews'][a['bufferView']]
        fmt={5126:'fff',5123:'H',5125:'I'}[a['componentType']]
        return list(struct.iter_unpack('<'+fmt,raw[28+n+v['byteOffset']:28+n+v['byteOffset']+v['byteLength']]))
    with (out/('Fleet_'+model+'.dat')).open('wb') as f:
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
