"""Build offline game charts and navigation cells from the included clipped data.
Requires Python 3 and NumPy. Run from the root. No network or editor required.
"""
from pathlib import Path
from math import cos, radians
import json, numpy as np, struct, zlib
base = Path('living/maps')
def load(n):
    return json.loads((base/(n+'.json')).read_text('utf-8-sig'))
def save_png(name, rgb):
    h,w,_ = rgb.shape
    def chunk(key,data):
        return struct.pack('>I',len(data))+key+data+struct.pack('>I',zlib.crc32(key+data))
    raw = b''.join(bytes(1)+row.tobytes() for row in rgb.astype('uint8'))
    (base/(name+'.png')).write_bytes(bytes.fromhex('89504e470d0a1a0a')+
        chunk(b'IHDR',struct.pack('>2I5B',w,h,8,2,0,0,0))+
        chunk(b'IDAT',zlib.compress(raw,8))+chunk(b'IEND',b''))

# Draw polygon exteriors and holes on the same scanline using parity.
def raster(rings,w,h,extent):
    west,south,east,north = extent
    edges = [[] for _ in range(h)]
    for ring in rings:
        a = [(w*(lon-west)/(east-west),h*(north-lat)/(north-south)) for lon,lat in ring]
        for (x,y),(u,v) in zip(a,a[1:]+a[:1]):
            if v<y: x,y,u,v = u,v,x,y
            for j in range(max(0,round(y)),min(h,round(v))):
                edges[j].append(round(x+(u-x)*(j+.5-y)/(v-y)))
    out = np.zeros((h,w),np.uint8)
    for j,row in enumerate(edges):
        row.sort()
        for start,end in zip(row[::2],row[1::2]):
            out[j,max(0,start):max(0,end)] = 1
    return out

def spread(a,d):
    pad = np.pad(a,d,mode='edge')
    h,w = a.shape
    return np.maximum.reduce([pad[y:y+h,x:x+w] for y in [0,d,2*d] for x in [0,d,2*d]])

def paint(name,data,w,h,extent):
    land = raster(data['land'],w,h,extent)
    bed = np.zeros_like(land)
    for b,rings in enumerate(data['bands']):
        bed[raster(rings,w,h,extent)>0]=b+1
    bed[land>0]=4
    if name!='area':
        # Coarser cells include any land and a small clearance margin.
        cells = bed.reshape(h//3,3,w//3,3).max(axis=(1,3))
        cells[(spread(cells,1)==4)&(cells!=4)] = 5
        # Conservative distance to forbidden cells in Chebyshev steps for fast ray checks.
        blocked = (cells>=4).astype('uint8')
        dist = np.zeros_like(cells)
        for _ in range(112):
            dist += 1-blocked
            blocked = spread(blocked,1)
        (base/(name+'.bin')).write_bytes(cells.tobytes()+dist.tobytes())
    palette = np.array([[24,77,99],[18,57,84],[14,43,73],[10,30,57],[43,87,87]],np.float32)
    colors = palette[bed]
    near = spread(bed,1)
    colors[(near>bed)&(near!=4)] += [6,18,20]
    for d,light in [(12,5),(6,8),(3,12),(1,32)]:
        colors[(spread(land,d)>0)&(land==0)] += [light*.5,light,light*.85]
    # Decorative contour marks, not measured elevations.
    inside = np.zeros_like(land)
    for d in [2,5,11,23,47]:
        inside += (spread(1-land,d)==0)
    colors -= (inside[:,:,None]*np.array([2,4,3],np.float32))
    colors[(land==1)&(inside==0)] = [121,189,162]
    y,x = np.mgrid[0:h,0:w]
    shade = 2*np.sin(x*.037+y*.015)+np.sin(y*.13+x*.08)
    relief = 5*np.sin(y*.08+x*.035+np.sin(x*.05)*2)+3*np.sin(x*.154+y*.185)
    shade += land*relief
    colors += shade[:,:,None]*np.array([.4,.83,1.])
    save_png(name,colors.clip(0,255))
    print(name,'pixel counts by depth, then land',np.bincount(bed.flatten()))

sectors = load('regions')
for entry in sectors:
    x,y = entry['origin']
    half_width = .6/cos(radians(y))
    paint(entry['key'],load('sector'),1728,1152,[x-half_width,y-.4,x+half_width,y+.4])
area = load('area')
paint('area',area,1840,1200,area['box'])


