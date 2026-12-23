"""Original exercise aircraft. Run Blender -b -P tools/aircraft.py -- dolphin (or seahawk)."""
import sys, os, bpy as b
b.ops.wm.read_factory_settings(use_empty=True)
sys.path.insert(0,os.path.dirname(__file__))
from model_parts import *
dolphin=sys.argv[-1]=='dolphin'
paint=red if dolphin else mat('Airframe','97adbc')
cockpit=mat('Canopy','103243')
def oval(pos,r,m):
    b.ops.mesh.primitive_uv_sphere_add(segments=20,ring_count=12,location=pos)
    o=b.context.object
    o.scale=r
    o.data.materials.append(m)
    for f in o.data.polygons:f.use_smooth=True
def tube(a,d,r1,r2,m):
    v=Vector(d)-Vector(a)
    b.ops.mesh.primitive_cone_add(vertices=16,radius1=r1,radius2=r2,depth=v.length,location=Vector(a)+v*.5)
    o=b.context.object
    o.rotation_euler=v.to_track_quat('Z','Y').to_euler()
    o.data.materials.append(m)
def strip(points,w,m):
    for a,d in zip(points,points[1:]):beam(a,d,w,m)
# Streamlined cabin, reinforced nose, segmented wraparound canopy, belly sensor
oval((-.5,0,0),(3.77,1.17,1.10),paint)
oval((1.76,0,-.24),(2.21,1.125,.83),paint)
oval((2.08,0,.105),(1.72,1.133,1.008),cockpit)
strip([(3.81,0,-.09),(3.69,0,.48),(3.36,0,.8),(2.75,0,1.063),(2.1,0,1.12)],.055,paint)
oval((3.36,0,-.81),(.3,.31,.32),deck)
oval((3.59,0,-.85),(.1,.21,.19),black)
oval((-.25,0,-.87),(1.8,.87,.32),metal if not dolphin else black)
tube((-2.58,0,.22),(-9.5,0,1.30),.79,.20,paint)
for y in [-1,1]:
    oval((-.6,y*.59,1.064),(1.9,.463,.38),paint)
    oval((1.0,y*.59,1.125),(.4,.384,.265),black)
    tube((-1.7,y*.66,1.134),(-2.61,y*.69,1.15),.32,.24,deck)
    oval((-2.609,y*.69,1.15),(.044,.209,.209),black)
    for x in [-1.42,-.3,.83]:
        oval((x,y*1.09,.242),(.455,.13,.441),cockpit)
        cube(x,y*1.186,-.278,.26,.053,.045,black)
    strip([(1.39,1.07*y,-.49),(1.39,y*1.106,.59),(1.18,y*.84,.94)],.058,paint)
    strip([(2.84,y*1.036,-.24),(2.59,y*1.075,.53),(2.1,y*.77,.96)],.052,paint)
    beam((-2,y*1.01,-.61),(1.3,y*1.045,-.61),.046,white)
    beam((-1.82,y*1.251,-.86),(1.3,y*1.251,-.86),.047,black)
    for x in [-1.7,1.12]:beam((x,y*.76,-.61),(x,y*1.25,-.86),.04,deck)
    if not dolphin:
        beam((.61,y*.67,-.51),(.87,y*1.63,-1.26),.103,metal)
        tube((.87,y*1.49,-1.28),(.87,y*1.74,-1.28),.321,.321,black)
        tube((.87,y*1.74,-1.28),(.87,y*1.76,-1.28),.176,.176,metal)
        cube(-1,y*1.64,-.24,1.3,1.66,.12,paint,.86)
        oval((-1,y*2.13,-.46),(1.51,.31,.31),metal)
    else:
        oval((-1.37,y*1.01,-.58),(1.55,.36,.385),red)
        oval((-1.69,y*1.13,-.95),(.29,.13,.29),black)
        beam((-1.62,y*1.1,-.75),(-1.69,y*1.13,-.95),.065,metal)
        cube(-1.35,y*1.36,-.55,.22,.07,.58,white)
        cube(-1.35,y*1.36,-.36,.62,.07,.2,white)
    oval((-6.7,y*1.93,1.15),(.18,.084,.084),red if y>0 else mat('Green','44fbab'))
x=2.25 if dolphin else -5.88
beam((x,0,-.48 if dolphin else .66),(x+.07,0,-1.05 if dolphin else -1.28),.075,metal)
tube((x+.07,-.13,-1.05 if dolphin else -1.28),(x+.07,.13,-1.05 if dolphin else -1.28),.23,.23,black)
cube(-6.7,0,1.04,.8,3.92,.12,paint,.86)
beam((0,0,.6),(0,0,2.03),.151,metal)
oval((0,0,1.975),(.42,.42,.13),deck)
if dolphin:
    b.ops.mesh.primitive_torus_add(major_radius=.89,minor_radius=.21,major_segments=28,minor_segments=8,location=(-9.6,0,1.22),rotation=(math.pi*.5,0,0))
    b.context.object.data.materials.append(red)
    for i in range(6):
        a=i*math.pi/6
        dx,dz=.78*math.cos(a),.78*math.sin(a)
        beam((-9.6+dx,0,1.22+dz),(-9.6-dx,0,1.22-dz),.047,deck)
    cube(-9.78,0,2.1,.91,.2,1.31,paint,.52)
    cube(-9.78,0,2.89,.73,.22,.22,white)
    for x in [-5.8,-6.22]:
        z=.22+(-x-2.58)*.156
        r=.81-(-x-2.58)*.085
        tube((x,0,z),(x-.23,0,z+.036),r,r-.016,white)
else:
    tube((-9.3,0,1.26),(-10.7,0,3.42),.47,.24,paint)
    for i in [-1,1]:
        beam((-10.7+1.14*i,.27,2.26),(-10.7-1.14*i,.27,4.54),.105,deck)
        beam((-10.7+1.14*i,.27,2.26),(-10.7+1.035*i,.27,2.37),.115,gold)
export("dolphin.glb" if dolphin else "seahawk.glb")
