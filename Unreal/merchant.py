"""Run in Blender before voyage.py. Detail only the Unreal close-up model."""
import sys, random
from pathlib import Path
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'world'))
import merchants as m
m.OUT=here/'Saved'
m.OUT.mkdir(exist_ok=True)
box=m.block
def detail():
    # Reproduce the seeded stowage plan to detail exposed container faces.
    rng=random.Random(323)
    for i in range(14):
        x=-75+i*12.82
        rows=13 if i<12 else 11-i%2*2
        for j in range(rows):
            tiers=max(1,(3 if i in (0,12,13) else 5)-rng.randrange(2))
            y=(j-(rows-1)/2)*2.44
            for k in range(tiers):
                paint=rng.choice(['teal','rust','red','ivory','blue','sky','ochre'])
                z=10.14+k*2.61
                if j in (0,rows-1):
                    side=y+(1.19 if j else -1.19)
                    for a in range(-12,13):
                        box(x+a*.47,side,z+.1,.11,.085,2.3,paint)
                    box(x,side,z+.04,12.16,.08,.1,'slate')
                if i in (0,13):
                    for a in (-.85,-.25,.25,.85):
                        box(x+(6.1 if i else -6.1),y+a,z+.08,.07,.056,2.32,'steel')
    for s in (-1,1):
        # Deck rails and stanchions, bridge wings, rescue craft and draft marks.
        for x1,x2,y,z in [(-132,-85,14,10.2),(-85,85,16,10.2),(97,114,14.3,10.2),(-109,-97,15.6,25.75)]:
            for h in (.48,1.03):
                box((x1+x2)/2,s*y,z+h,x2-x1,.065,.065,'steel')
            for x in range(x1,x2+1,3):
                box(x,s*y,z,.08,.08,1.1,'steel')
        for x in (-106,-101):
            box(x,12.6*s,14,.22,.25,5,'cream')
            box(x,13.4*s,18.8,.22,2,.22,'cream')
        box(-103,13*s,15.8,6.8,2.3,1.3,'red',.78)
        box(-103,13*s,17.1,3.6,1.7,.68,'ivory',.77)
        for x in (-79,77):
            for j in range(12):
                box(x,s*16.11,.6+j*.32,.32 if j%3 else .7,.055,.084,'ivory')
        box(0,16.11*s,1.2,158,.04,.19,'rust')
        for i in range(6):
            box(-103,10.7*s,12.9+3*i,15.8,.13,.09,'carbon')
        for x in (-120,-115,-110):
            m.pipe((x,s*2,25),(x,s*2,28),.43,'carbon')
        m.pipe((-99,6*s,29),(-99,6*s,35),.075,'steel')
        for x in (118,128):
            m.pipe((x,s*5,12),(x,s*5,13.4),.78,'slate',12)
    # Mooring winches and the aft safety rail follow the narrower transom.
    for s in (-1,1):
        for x in (-139,-130):
            for y in (4,9):
                m.pipe((x,y*s-1,11.1),(x,y*s+1,11.1),.85,'slate',12)
                for off in (-1,1):
                    m.pipe((x,y*s+off,11.1),(x,y*s+off+.13,11.1),1.02,'rust',16)
        for x in range(-144,-130,2):
            box(x,11*s,10.12,.09,.09,1.05,'steel')
        box(-138,11*s,11.13,13,.09,.09,'steel')
        for x in range(-141,-124,4):
            box(x,s*11,10.1,.7,.72,.88,'carbon')
        box(-127,s*7,10.1,4,3,2.5,'ivory')
        for j in range(5):
            box(-127,s*8.52,10.6+j*.3,3,.09,.12,'slate')
    for y in range(-11,12,2):
        box(-144.6,y,10.12,.09,.09,1.05,'steel')
    for z in (10.65,11.1):
        box(-144.6,0,z,.09,22,.08,'steel')
    for x in (-116,-114):
        m.pipe((x,0,25),(x,0,28),.93,'carbon',16)
    box(-103,0,36,.65,9,.35,'steel')
    box(-103,0,39,.16,.16,3,'steel')
m.build('container',290,32.2,11.5,10,'blue',detail)
