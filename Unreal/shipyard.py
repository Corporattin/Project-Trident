"""U3.4b original mid-distance hulls. Run in Blender in background mode."""
from pathlib import Path
import sys, random, math
import bpy
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root.parent/'world'))
import merchants as m
b,p=m.block,m.pipe
m.OUT=root/'Saved'
m.OUT.mkdir(exist_ok=True)
def dome(x,z,r,h,paint):
    m.loft([[(x+r*math.cos(a)*math.cos(t),r*math.cos(a)*math.sin(t),z+h*math.sin(a))
             for t in [i*math.tau/32 for i in range(32)]] for a in [i*.12 for i in range(13)]],paint)
def rails(x1,x2,y,z):
    for sign in (-1,1):
        for k in (.5,1.05):
            b((x1+x2)/2,sign*y,z+k,x2-x1,.105,.115,'ivory')
        for i in range(int((x2-x1)/4)+1):
            b(x1+i*4,sign*y,z,.12,.12,1.15,'steel')
def cabin(x,z,l,w,decks):
    for i in range(decks):
        h=z+2.7*i
        b(x,0,h,l,w,2.7,'ivory')
        for s in (-1,1):
            b(x,s*w*.501,h+1,l*.94,.11,1.2,'glass')
            for j in range(-int(l/5),int(l/5)+1):
                b(x+2.3*j,s*w*.51,h+1,.15,.21,1.3,'cream')
        b(x,0,h+2.56,l+.4,w+.4,.2,'steel')
    z+=decks*2.7
    b(x+l*.29,0,z,l*.36,w*1.08,1.8,'glass',1.06)
    b(x+l*.29,0,z+1.8,l*.39,w*1.17,.31,'ivory')
    p((x,0,z),(x,0,z+5),.13,'steel')
    b(x,0,z+4,.35,3.4,.19,'cream')
def build(key,L,B,D,F,paint):
    m.vertices,m.faces,m.colors=[],[],[]
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete()
    m.hull(L,B,D,F,paint,L<45)
    if key in ('lpg','lng','feeder'):
        m.house(-.355*L,F+.1,B,False)
        rails(-.32*L,.32*L,.49*B,F+.1)
    if key in ('lpg','lng'):
        lng=key=='lng'
        for j in range(4):
            x=L*(-.19+.152*j)
            if lng:
                dome(x,F+.11,19.4,18.8,'ivory')
                p((x,0,F+18.6),(x,0,F+20),2.6,'steel',16)
            else:
                b(x,0,F+.12,31,27,2.4,'sky',.92)
                p((x,0,F+2),(x,0,F+4),4,'cream',24)
                for s in (-1,1):
                    b(x,10*s,F+2.55,29,.58,.7,'ochre')
            for s in (-1,1):
                y=s*(20.5 if lng else 12.5)
                p((x,y,F),(x,y,F+9),.25,'cream')
                p((x,y,F+8.9),(x+1,y,F+9.3),.23,'carbon')
        for s in (-1,1):
            y=s*(21 if lng else 14)
            for i in range(4):
                p((-.27*L,y+s*i*.52,F+2),(.34*L,y+s*i*.52,F+2),.22,'steel' if i%2 else 'ochre')
            b(0,y,F+1,10,4,2,'slate')
            p((3,y,F+2),(3,y,F+11),.55,'ochre')
            p((3,y,F+10),(12,y,F+13),.36,'ochre')
        if not lng:
            b(6,0,F+4.3,L*.61,2,.24,'green')
            rails(-55,75,.95,F+4.6)
    elif key=='feeder':
        rng=random.Random(32)
        for i in range(7):
            x=-39+i*13.1
            n=9 if i<6 else 7
            for j in range(n):
                y=(j-(n-1)/2)*2.44
                for k in range(rng.randint(2,4) if i!=6 else 2):
                    z=F+.15+2.61*k
                    c=rng.choice(['rust','blue','teal','red','sky','ivory','ochre'])
                    b(x,y,z,12.18,2.38,2.54,c)
                    if j in (0,n-1):
                        for rib in range(-10,11):
                            b(x+.56*rib,y+math.copysign(1.2,y),z+.06,.095,.09,2.38,c)
        for x in (-26,13):
            p((x,11,F),(x,11,F+14),.85,'cream')
            b(x,11,F+14,4,2.4,3,'ochre')
            p((x,11,F+16),(x+23,11,F+13),.57,'cream')
            p((x,11,F+19),(x+23,11,F+13),.075,'carbon')
    elif key=='roro':
        b(-4,0,F+.09,183,31.8,22,'ivory',.98)
        for s in (-1,1):
            for i in range(8):
                b(-75+i*21,s*15.95,F+.2,1.1,.45,20,'steel')
                b(-73+i*21,s*15.82,F+17,6,.45,1,'slate')
            b(-4,s*15.82,F+2,182,.45,2.4,'blue')
        b(-96,4,F,2,17,18,'slate')
        for i in range(8): b(-97.1,-3+i*2,F,.33,.36,18,'ochre')
        cabin(64,F+22.1,26,27,1)
        b(-65,0,F+22,10,7,7,'red',.82)
        b(-65,0,F+29,8.2,5.74,2,'carbon')
        for x in range(-78,45,15): b(x,10,F+22,4,3,2,'steel')
    elif key=='passenger':
        for j in range(4):
            cabin(-5+j*2,F+.1+j*5.4,179-j*14,29-j*1.5,2)
        for s in (-1,1):
            for i in range(9): b(-70+i*16,s*15,F+4,12.8,3,3.1,'ochre',.8)
        b(-42,0,F+22,13,9,10,'blue',.77)
        b(-42,0,F+32,10,7,2,'carbon')
        for x in (20,37): dome(x,F+24,3,4,'cream')
        b(-10,0,F+22,21,9,.55,'sky')
    elif key=='fishing':
        cabin(4,F+.1,6,5,1)
        for s in (-1,1):
            p((-9,3*s,F),(-7,3*s,F+8),.21,'ochre')
            p((-7,3*s,F+8),(3,2*s,F+6),.06,'carbon')
        b(-7,0,F+8,.48,6.6,.45,'ochre')
        p((-4,-2,F+1.2),(-4,2,F+1.2),1.12,'teal',16)
    else:
        cabin(-23,F+.11,11,11,2)
        for i in range(3):
            b(-8+13*i,0,F+.1,12,11,1.4,'rust')
        rails(-23,23,6.6,F+.1)
    mesh=bpy.data.meshes.new(key)
    mesh.from_pydata(m.vertices,[],m.faces)
    for mat in m.materials.values(): mesh.materials.append(mat)
    for face,col in zip(mesh.polygons,m.colors):face.material_index=list(m.materials).index(col)
    assert not mesh.validate()
    bpy.context.collection.objects.link(bpy.data.objects.new(key,mesh))
    bpy.ops.export_scene.gltf(filepath=str(m.OUT/(key+'.glb')),export_format='GLB',export_cameras=False)
    print(key,len(m.vertices),len(m.faces))
for design in [('lng',288,46,11.6,12,'blue'),('lpg',230,36,11,9,'red'),('feeder',166,25,9,7,'teal'),
               ('roro',200,32,9,6,'blue'),('passenger',218,33,8,8,'ivory'),('fishing',25,8,3,2,'sky'),('coaster',75,14,5,4,'green')]:
    build(*design)
