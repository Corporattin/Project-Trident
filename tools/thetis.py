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
    for x in range(-14,14,2):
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
export('thetis.glb')
