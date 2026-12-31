"""Standalone fictional volcanic arc on the local 60 arcsecond ETOPO base."""
import sys,zlib
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.ndimage import map_coordinates,gaussian_filter,distance_transform_edt
sys.path.insert(0,'../world')
from heights import Relief
r=Relief(Path('../../TridentWorldData'))
dest=Path('Content/Campaigns')
rng=np.random.default_rng(1707)
h,w=1200,1440
y,x=np.mgrid[:h,:w].astype('f')
base=np.array([[r.sample(33.25-(j+.5)/60,152.5+(i+.5)/60)[0] for i in range(180)] for j in range(150)])
print('base range',base.min(),base.max())
assert base.max()<0
deep=map_coordinates(base,[(y+.5)/8-.5,(x+.5)/8-.5],order=1,mode='nearest').astype('f')
def noise(d):
    a=rng.normal(size=(int(h/d)+4,int(w/d)+4)).astype('f')
    return map_coordinates(a,[y/d+1,x/d+1],order=3)
def rough():
    return sum(noise(d)*k for d,k in [(90,1),(37,.65),(14,.35),(6,.18),(2,.084)])
u=x+rough()*26
v=y+rough()*21
# Coordinates in map cells. The northern and southern ridges meet at a narrow saddle.
ridge=np.full_like(x,-10000)
for cx,cy,rx,ry,deg in [(827,335,105,147,19),(758,467,156,172,43),(696,578,101,132,27),
 (623,715,132,179,25),(586,818,90,102,-44),(484,752,81,38,-15),(525,929,47,75,27),
 (990,188,41,66,28),(1053,275,27,32,0),(1000,716,48,93,-17),(1050,848,26,49,30),
 (355,485,49,53,0),(300,548,20,26,0),(805,986,30,21,0)]:
    a=np.deg2rad(deg)
    dx,dy=u-cx,v-cy
    d=np.hypot((dx*np.cos(a)+dy*np.sin(a))/rx,(dy*np.cos(a)-dx*np.sin(a))/ry)
    ridge=np.maximum(ridge,(1-d)*min(rx,ry))
ridge+=rough()*6
hill=rough()
land=np.maximum(0,ridge)
z=land**1.295*(2.45+np.clip(hill,-1.6,1.9)) + np.minimum(0,ridge)*3.5
# Fringing shelves and a taper into the real basin with no step at a pack edge.
t=np.clip((-ridge-22)/147,0,1)
t=np.maximum(t,1-np.clip(np.minimum.reduce([x,y,w-1-x,h-1-y])/80,0,1))
t=t*t*(3-2*t)
z=z*(1-t)+deep*t
z=np.rint(z).astype('<i2')
(dest/'Orra.z').write_bytes(zlib.compress(z.tobytes(),9))
print('overlay range',z.min(),z.max(),'land fraction',(z>=0).mean())
# Hypsometric relief, shelf tint, shaded slopes and submarine isobaths.
palette=[(-7000,4,19,39),(-4800,8,39,64),(-2000,10,54,76),(-350,10,77,99),(-90,16,106,121),(-15,37,146,146),(-1,106,190,170),(0,230,219,164),(10,178,177,110),(60,102,140,80),(200,48,110,69),(600,51,90,63),(1150,124,121,91),(1800,190,178,150),(2400,217,215,202)]
p=np.array(palette)
rgb=np.stack([np.interp(z,p[:,0],p[:,k]) for k in (1,2,3)],-1)
gy,gx=np.gradient(gaussian_filter(z.astype('f'),1))
s=np.where(z>=0,1+.62*np.tanh((gx+gy)/15)+.066*noise(1.2)+.09*noise(11),1+.15*np.tanh((gx+gy)/14))
rgb*=s[:,:,None]
for depth in (-100,-500,-1500,-3000,-5000):
    rgb[(z<depth)&(gaussian_filter((z>=depth).astype('f'),1.35)>.22)]+=[7,17,20]
rgb[(distance_transform_edt(z<0)<2)&(z<0)]=[162,213,189]
img=Image.fromarray(np.clip(rgb,0,255).astype('uint8'))
img.save(dest/'Orra.png')
img.resize((720,600)).save('Saved/overview.png')
