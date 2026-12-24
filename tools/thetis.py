"""Original stylized Famous-class exercise model, 82.3 m overall. Run with Blender -b -P."""
import bpy as b, math, os
from mathutils import Vector
b.ops.wm.read_factory_settings(use_empty=True)
import sys
sys.path.insert(0,os.path.dirname(__file__))
from model_parts import *
sections=[(-41.15,4.7,3.55),(-34,5.5,3.55),(-27,5.85,3.55),(-16,5.85,3.55),(0,5.85,3.55),(14,5.85,3.55),(25,5.85,4.2),(32,4.5,4.8),(38,2,5.5),(41.15,.03,5.9)]
for (x,r,z),(x1,r1,z1) in zip(sections,sections[1:]):
    mesh('Weather deck',[(x,-r,z),(x1,-r1,z1),(x1,r1,z1),(x,r,z)],[(0,1,2,3)],deck)
    for s in (-1,1):
        for bottom,top,t,u,m in [(-2,.34,.75,.89,black),(.34,1,.89,1,white)]:
            za,zb=(z,z1) if top==1 else (top,top)
            mesh('Hull',[(x,r*s*t,bottom),(x1,r1*s*t,bottom),(x1,r1*s*u,zb),(x,r*s*u,za)],[(0,1,2,3) if s==-1 else (3,2,1,0)],m)
        if x< -22 or x>=14:
            for k in [0,.5]:
                a=x+(x1-x)*k;y=(r+(r1-r)*k)*s;v=z+(z1-z)*k
                beam((a,y,v),(a,y,v+.76),.035,metal)
            beam((x,r*s,z+.76),(x1,r1*s,z1+.76),.036)
for s in [-1,1]:
    for offset,width,m in [(16.9,.65,blue),(18,3.3,red)]:
        verts=[(offset+dx+rise*1.7,s*(5.87-.64*(1-rise)),.36+rise*(3.18+(offset+dx-14)*.054)) for dx,rise in [(0,0),(width,0),(width,1),(0,1)]]
        mesh('Service stripe',verts,[(0,1,2,3) if s==-1 else (3,2,1,0)],m)
    cube(-30,4.54*s,3.57,19,.11,.03)
    for x in [-15,-14,13,14]:
        cube(x,5.848*s,2.56,.45,.05,.3,glaze)
    for x in range(7,16):
        cube(x,4.621*s,10.4,.81,.11,1.02,glaze)
    for x in [-12,-8]:
        cube(x,s*4.56,5,.84,.21,1.7,metal)
    for x in [-4,3]:
        beam((x,s*3,4),(x,s*4.8,8),.11,metal)
    cube(-.3,s*4.85,5.1,6,1.31,.52,red,.89)
    cube(-.3,s*4.85,5.62,5.4,1,.4,deck,.81)
    for i in range(8):
        cube(16.51,s*(i*.54+.23),10.38,.11,.45,1.0,glaze)
    beam((7,s*2,12),(8,s*.2,22),.085,white)
    beam((8,s*3,19),(8,s*3,23),.05,metal)
for j in range(48):
    a=j*math.tau/48;c=(j+1)*math.tau/48
    beam((-30+4*math.cos(a),4*math.sin(a),3.61),(-30+4*math.cos(c),4*math.sin(c),3.61),.065)
for y in [-1,1]:cube(-30,y,3.58,3,.23,.05)
cube(-30,0,3.58,.22,2,.05)
cube(-14,0,3.55,13,9,5.2)
cube(-20.53,0,3.57,.12,7,4.3,metal)
for k in range(10):cube(-20.6,0,3.67+.4*k,.08,6.8,.034,deck)
cube(-.5,0,3.55,14,6,3.5)
cube(-1,0,6.8,5.3,5.2,6.5,white,.82)
cube(-1,0,13.28,4.4,4.3,1.42,black)
cube(11,0,3.5,12,9,6.45)
cube(11,0,9.85,11,9.2,2.05)
cube(11,0,11.9,11.7,9.9,.28,deck)
cube(8,0,12,2.6,2,10,metal,.22)
for z,w in [(16,7),(19,6),(22,3.6)]:cube(8,0,z,1,w,.25)
beam((8,0,22),(8,0,27),.084)
for y in [-3,3]:
    globe(8,y,16.8,.67,white)
    beam((-11,y,8.7),(-11,y,10),.33,metal)
    globe(-11,y,10,.91,white)
cube(26,0,4.3,3,3,1.15,metal)
globe(26,0,5.47,1.65,white)
beam((26,0,5.8),(31,0,6.4),.12,deck)
beam((38,0,5.5),(38,0,7.6),.06,metal)
# Project original lettering onto the flared hull, clear of the service stripe.
def stencil(text,x,z,width,height,side):
    b.ops.object.text_add()
    ob=b.context.object
    ob.data.body=text
    ob.data.align_x='CENTER'
    ob.data.align_y='CENTER'
    ob.data.offset=.009
    ob.data.space_character=1.11
    ob.data.materials.append(black)
    b.ops.object.convert(target='MESH')
    ob=b.context.object
    sx,sy=ob.dimensions.x,ob.dimensions.y
    for vert in ob.data.vertices:
        xx=x-side*vert.co.x*width/sx
        zz=z+vert.co.y*height/sy
        t=max(0.,(xx-25)/7)
        radius=5.85-1.35*t
        top=4.2+.6*t if xx>=25 else 3.55
        yy=radius*(.89+.11*(zz-.34)/(top-.34))+.10
        vert.co=(xx,side*yy,zz)
    ob.data.update()

for side in [-1,1]:
    stencil("910",28.6,2.91,4.35,1.46,side)
    stencil("U.S. COAST GUARD",1,2.28,19,1.02,side)
    for x in [-19,-16,-13,-10]:
        cube(x,side*4.53,6.5,1.5,.09,1.27,metal)
        for i in range(5):cube(x,side*4.6,6.65+i*.23,1.2,.09,.07,deck)
    for x in [6.1,9,12,15.9]:
        beam((x,4.84*side,9.86),(x,4.84*side,10.77),.048)
        beam((x,4.47*side,8.6),(x,4.89*side,9.86),.07,metal)
    cube(11,side*4.78,9.76,10.4,.65,.16,metal)
    for z in [10.31,10.77]:
        beam((6.1,side*4.84,z),(15.9,side*4.84,z),.035)
    for z in [16,19]:
        beam((8,0,z-1.87),(8,side*2.9,z),.095,black)
        beam((8,2.52*side,z),(8,side*2.52,z+1.62),.05,black)
    for x in [-36,-24,20,33]:
        for delta in [-.24,.24]:
            bottom=3.55 if x<0 else (3.92 if x==20 else 4.94)
            beam((x+delta,side*3,bottom),(x+delta,side*3,bottom+.51),.145,black)
    beam((-17,side*3.7,8.7),(-17,side*3.7,16),.052,black)
    beam((-5,side*2.5,6.9),(-5,side*2.5,17),.05,black)
    for x in [-2,0]:beam((x,side*1.1,14.6),(x,side*1.1,15.1),.59,deck)
cube(12,0,12.2,3,1.7,.27,metal)
globe(12,0,13.26,.96,white)
for z in [16.7,20,22.5]:cube(8,0,z,1,3.2,.26,black)
export('thetis.glb')
