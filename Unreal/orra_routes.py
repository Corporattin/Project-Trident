"""Author the offshore service graph on the 720 x 600 planning chart."""
import numpy as np, zlib, hashlib
from pathlib import Path
p=Path('Content/Campaigns')
z=np.frombuffer(zlib.decompress((p/'Orra.z').read_bytes()),'<i2').reshape(1200,1440)
# destination label, hull, speed through water, draft, initial hour, interval, service hours, track
lanes=[
 ('Lydon Roads','Ferry',19,6,2,4,1.5,[(448,420),(410,411),(395,398),(389,368),(396,339),(420,318),(442,314)]),
 ('East Haven','Ro-ro',16,7,1,6,2,[(442,314),(417,321),(399,341),(394,371),(401,395),(414,405),(448,420)]),
 ('South Passage','Container',20,13,0,4,0,[(8,488),(126,523),(250,553),(389,552),(550,536),(712,517)]),
 ('West Passage','Bulk',13,14,1,7,0,[(712,500),(551,524),(390,538),(250,542),(120,512),(8,475)]),
 ('North Channel','Tanker',14,15,0,8,0,[(86,592),(120,440),(111,303),(91,210),(93,8)]),
 ('Cape Sora','Product tanker',13,10,3,12,5,[(8,154),(104,155),(176,150),(234,160),(267,181)]),
 ('Veyra Sound','Feeder',15,8,2,8,3,[(712,187),(596,195),(539,202),(497,219)]),
 ('East Haven','Coaster',12,5,1,7,1,[(587,592),(537,498),(481,446),(448,420)]),
 ('Lydon Roads','Feeder',15,8,4,9,2,[(712,351),(611,296),(553,283),(492,299),(442,314)]),
 ('Pacific north','Container',21,12,2,4,0,[(683,592),(665,407),(656,221),(625,8)]),
 ('Pacific south','LNG',17,11,0,9,0,[(637,8),(668,224),(678,407),(696,592)]),
 ('Narrows','Fishing',9,4,2,5,1,[(262,230),(228,272),(218,306),(229,342)]),
 ('South Passage','Car carrier',18,9,1,8,0,[(448,420),(450,465),(481,505),(570,543),(712,558)])]
lines=[]
for label,kind,kn,draft,start,every,dwell,pts in lanes:
    for a,b in zip(pts,pts[1:]):
        for x,y in np.linspace(a,b,1001):
            if z[int(y*2)-5:int(y*2)+6,int(x*2)-5:int(x*2)+6].max()>-draft-8:
                print('shallow',label,kind,a,b,x,y);break
    lines.append(','.join(map(str,[label,kind,kn,draft,start,every,dwell]+[f'{c:.6f}' for x,y in pts for c in (152.5+x/240,33.25-y/240)])))
(p/'Orra.csv').write_bytes(('\n'.join(lines)+'\n').encode())
files=['Orra.z','Orra.png','Pacific.f32','Orra.csv']
manifest='orra.1,2017-10-06T00:00:00Z,120,152.5,30.75,155.5,33.25\n'
for name in files:
    b=(p/name).read_bytes()
    manifest+=f'{name},{len(b)},{hashlib.sha1(b).hexdigest()}\n'
(p/'Orra.pack').write_bytes(manifest.encode())
