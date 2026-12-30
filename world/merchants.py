"""Blender 5.3 --background --factory-startup --python world/merchants.py
Metres. Local X points forward, Z up, origin on the nominal waterplane.
Generate one joined, flat shaded mesh per ship, grouped by material in glTF.
"""
from pathlib import Path
import bpy
from mathutils import Vector
from math import sin, cos, tau
import random

OUT = Path(__file__).resolve().parent
palette = {
    'bottom':'94392c','red':'d64b2b','blue':'173e5c','green':'147770','slate':'33485a',
    'deck':'637579','cream':'fff4de','glass':'113445','ochre':'eda54b','steel':'abbfc2',
    'carbon':'202830','rust':'ab4836','teal':'148588','ivory':'e1dccd','sky':'4185ac',
}
materials = {}
for key, color in palette.items():
    m = bpy.data.materials.new(key)
    m.diffuse_color = (*[(c/255)**2.2 for c in bytes.fromhex(color)],1)
    m.use_nodes = True
    surface=m.node_tree.nodes.get('Principled BSDF')
    surface.inputs['Base Color'].default_value=m.diffuse_color
    surface.inputs['Roughness'].default_value=.72
    materials[key] = m

def loft(rings, color):
    # Counterclockwise rings, seen from the positive end of the axis.
    n = len(rings[0])
    base = len(vertices)
    for ring in rings:
        vertices.extend(ring)
    def face(f):
        faces.append([base+i for i in f])
        colors.append(color)
    face(reversed(range(n)))
    for j in range(len(rings)-1):
        for i in range(n):
            a = j*n+i
            b = j*n+(i+1)%n
            face([a,b,b+n,a+n])
    face(range((len(rings)-1)*n,len(rings)*n))

def block(x,y,z,l,w,h,c='cream',scale=1):
    loft([[(x+a*l*s/2,y+b*w*s/2,z+k) for a,b in ((-1,-1),(1,-1),(1,1),(-1,1))]
          for k,s in ((0,1),(h,scale))],c)

def pipe(a,b,r,c='steel',n=8):
    v = (Vector(b)-Vector(a)).normalized()
    u = v.orthogonal().normalized()
    w = v.cross(u)
    loft([[Vector(p)+r*(u*cos(tau*i/n)+w*sin(tau*i/n)) for i in range(n)] for p in (a,b)],c)

def hull(L,B,D,F,c,tug):
    profile = [(-.5,.71),(-.472,.90),(-.40,.995),(-.32,1),(.29,1),(.38,.94),(.44,.73),(.482,.38),(.5,.035)]
    def ring(z,s,q,flare=0):
        return [(x*L*q,y*b*B*s/2,z+max(0,(x-.38)/.12)*flare)
                for y,side in [(-1,profile),(1,profile[::-1])] for x,b in side]
    loft([ring(-D,.68,.87),ring(-.7*D,.96,.96),ring(.12,1,1)],'bottom')
    loft([ring(.12,1,1),ring(.86*F,1,1),ring(F,1,1,F*.27)],c)
    loft([ring(F,1,1,F*.27),ring(F+.09,1,1,F*.27)],'deck')
    if tug:
        loft([ring(F-.7,1.07,1.015,.4),ring(F-.18,1.07,1.015,.4)],'carbon')
    else:
        for s in [-1,1]:
            block(-L*.02,s*B*.5,F*.82,L*.65,.09,.31,'ochre')
            for x in [-.42,-.36,.33,.39]:
                block(x*L,s*B*.407,F+.1,2,.95,1.1,'carbon')
        block(.411*L,0,F+.1,.061*L,.58*B,2,c,.88)
        pipe((L*.425,0,F+2),(L*.425,0,F+10),.18,'cream')
        block(.425*L,0,F+8,.35,5,.27)

def house(x,z,B,tug):
    s = .44 if tug else 1
    floors = 2 if tug else 5
    for i in range(floors):
        h = z+i*3*s
        block(x,0,h,15*s,B*.62,3*s)
        block(x,0,h+2.77*s,16*s,B*.67,.24*s,'steel')
        for sign in (-1,1):
            for j in range(-2,3):
                block(x+j*2.5*s,sign*.311*B,h+1.12*s,1.3*s,.16*s,.9*s,'glass')
    h = z+floors*3*s
    block(x,0,h,14*s,B*.98,.65*s)
    block(x,0,h+.65*s,12*s,B*.64,1*s)
    block(x,0,h+1.65*s,12*s,B*.64,1.8*s,'glass',1.1)
    for j in range(-5,6):
        block(x+6.34*s,j*.06*B,h+1.6*s,.6*s,.17*s,1.9*s)
    block(x,0,h+3.45*s,14*s,B*.75,.45*s)
    for i in (0,1,2):
        block(x,0,h+(6+2*i)*s,.48*s,(10-i*2)*s,.32*s)
    pipe((x,0,h+3*s),(x,0,h+13*s),.34*s,'cream')
    for sign in (-1,1):
        block(x-2*s,B*.22*sign,h+3.9*s,1.6*s,1.6*s,2*s)
        block(x-4*s,B*.39*sign,z+5*s,6*s,2*s,2.4*s,'ochre',.73)
    for off,d,col in ((0,10,'slate'),(10,4,'ochre'),(14,2,'carbon')):
        block(x-12*s,0,z+off*s,6*s,B*.25,d*s,col)

def build(name,L,B,D,F,c,detail=None):
    global vertices, faces, colors
    vertices,faces,colors = [],[],[]
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete()
    tug = name=='tug'
    hull(L,B,D,F,c,tug)
    house(.12*L if tug else -.355*L,F+.1,B,tug)
    if name=='container':
        rng=random.Random(323)
        for i in range(14):
            x=-75+i*12.82
            rows=13 if i<12 else 11-i%2*2
            # A stack stands in for a column of 40-foot boxes at this LOD.
            for j in range(rows):
                y=(j-(rows-1)/2)*2.44
                tiers=max(1, (3 if i in (0,12,13) else 5)-rng.randrange(2))
                for k in range(tiers):
                    block(x,y,F+.14+k*2.61,12.18,2.36,2.54,rng.choice(['teal','rust','red','ivory','blue','sky','ochre']))
    elif name=='bulk':
        for j in range(7):
            x=-55+j*21.9
            block(x,0,F+.1,18.8,21.2,1.4,'slate')
            for s in (-1,1):
                block(x,5.3*s,F+1.5,19,10.51,.51,'rust')
                for i in range(-3,4):
                    block(x+2.6*i,5.3*s,F+2,.24,10.42,.21,'red')
    elif name=='tanker':
        for j in range(9):
            x=-56+j*17
            for s in (-1,1):
                pipe((x,9*s,F),(x,9*s,F+.89),1.52,'ivory',12)
                pipe((x,2*s,F+1.2),(x,8*s,F+1.2),.25,'steel')
                pipe((x,8*s,F+.12),(x,8*s,F+1.2),.25,'steel')
            block(x,0,F,.56,8,1.2,'slate')
        for j in range(-4,5):
            pipe((-70,j*.81,F+1.7),(85,j*.81,F+1.7),.32,'ochre' if j%3==0 else 'steel')
        block(5,0,F+2.1,156,1.7,.28,'green')
        for s in (-1,1):
            block(0,s*10,F+1,9,10,1,'slate')
            pipe((0,s*6,F),(0,s*6,F+9),.59,'ochre')
            pipe((0,s*6,F+8),(7,s*13,F+10),.4,'ochre')
            pipe((70,s*5,F),(70,s*5,F+7),.31,'cream')
    else:
        for x in (-10,9):
            pipe((x,0,F),(x,0,F+1.36),1.27,'ochre',12)
        for s in (-1,1):
            for x in range(-10,10,2):
                pipe((x,s*B*.47,F-.63),(x,s*B*.47,F+.05),.76,'carbon')
    if detail: detail()
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(vertices,[],faces)
    for m in materials.values():
        mesh.materials.append(m)
    for p,col in zip(mesh.polygons,colors):
        p.material_index=list(materials).index(col)
    assert not mesh.validate()
    obj=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    bpy.ops.export_scene.gltf(filepath=str(OUT/(name+'.glb')),export_format='GLB',export_cameras=False)
    print(name,len(vertices),len(faces))

if __name__=='__main__':
    build('container',290,32.2,11.5,10,'blue')
    build('tanker',228,32.2,11,7,'green')
    build('bulk',229,32.26,11.8,8,'rust')
    build('tug',27.6,12.9,4.4,2.5,'red')
