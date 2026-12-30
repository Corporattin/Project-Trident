"""Build Trident's local 3D Tiles 1.1 test corridor from relief-v1."""
import json, math, struct, sys, zlib
from pathlib import Path
import numpy as np

source=Path(sys.argv[1])
dest=Path(__file__).parent/'Content'/'Corridor'
dest.mkdir(exist_ok=True)
index=json.loads((source/'relief-v1.json').read_text())
assert 'differences' in index['encoding']
def grid(west,north):
    # 5 degree cells share an edge sampled from the adjacent block.
    with (source/'relief-v1.bin').open('rb') as f:
        def read(x,y):
            offset,length=index['tiles'][f'60/{x}/{y}']
            f.seek(offset)
            delta=np.frombuffer(zlib.decompress(f.read(length)),dtype='<i2')
            return delta.cumsum(dtype=np.int32).reshape(300,300)
        return np.block([[read(west,north),read(west+5,north)[:,:1]],
                         [read(west,north-5)[:1],read(west+5,north-5)[:1,:1]]])

def glb(name,vertices,rgba,indices):
    arrays=[vertices.astype('<f4'),rgba.astype('u1'),indices.astype('<u4')]
    doc={'asset':{'version':'2.0'},'scene':0,'scenes':[{'nodes':[0]}],'nodes':[{'mesh':0}],
         'meshes':[{'primitives':[{'attributes':{'POSITION':0,'COLOR_0':1},'indices':2,'material':0}]}],
         'materials':[{'doubleSided':True,'extensions':{'KHR_materials_unlit':{}}}],
         'extensionsUsed':['KHR_materials_unlit'],'bufferViews':[],'accessors':[]}
    data=bytearray()
    for i,a in enumerate(arrays):
        doc['bufferViews'].append(dict(buffer=0,byteOffset=len(data),byteLength=a.nbytes))
        doc['accessors'].append(dict(bufferView=i,componentType=[5126,5121,5125][i],
                                     count=len(a),type=['VEC3','VEC4','SCALAR'][i]))
        data.extend(a.tobytes())
    doc['accessors'][0].update(min=arrays[0].min(0).tolist(),max=arrays[0].max(0).tolist())
    doc['accessors'][1]['normalized']=True
    doc['buffers']=[{'byteLength':len(data)}]
    header=json.dumps(doc,separators=(',',':')).encode()
    header+=b' '*(-len(header)%4)
    raw=struct.pack('<4sIIII',b'glTF',2,28+len(data)+len(header),len(header),0x4E4F534A)
    (dest/name).write_bytes(raw+header+struct.pack('<I4s',len(data),b'BIN\0')+data)

# Ship camera only. Native 15 arcsecond NOAA ETOPO, shared edges.
from PIL import Image
with (dest.parent/'Coasts.dat').open('wb') as coast:
    for west,north in [(-78,18.75),(-76.75,18.75),(-81.25,10),(-80,10)]:
        tile=30 if north>15 else 15
        with Image.open(source/f'ETOPO_2022_v1_15s_N{tile}W090_surface.tif') as im:
            x,y=round((west+90)*240),round((tile-north)*240)
            data=np.array(im.crop((x,y,x+301,y+301)))
            assert data.min()<0<data.max() and np.isfinite(data).all()
            coast.write(struct.pack('<ii',round(west*240),round(north*240)))
            coast.write(np.rint(data).astype('<i2').tobytes())

tiles=[]
for north in [20,15,10]:
    for west in [-90,-85,-80,-75,-70]:
        elevation=grid(west,north)
        y,x=np.indices(elevation.shape)
        lon=np.radians(west+(x+.5)/60)
        lat=np.radians(north-(y+.5)/60)
        # WGS84 reference ellipsoid. Approximate zero geoid separation for this preview.
        h=np.maximum(0,elevation)
        n=6378137/np.sqrt(1-.00669437999014*np.sin(lat)**2)
        xyz=np.stack([(n+h)*np.cos(lat)*np.cos(lon),(n+h)*np.cos(lat)*np.sin(lon),
                      (n*(1-.00669437999014)+h)*np.sin(lat)],-1).reshape(-1,3)
        center=xyz.mean(0)
        # glTF Y-up is rotated to Z-up by the 3D Tiles loader.
        pts=(xyz-center)[:,[0,2,1]]
        pts[:,2]*=-1
        levels=[-8000,-4500,-2500,-800,-80,-1,0,100,500,1200,2300,4000]
        colors=np.array([[3,17,33],[6,33,55],[10,55,79],[10,94,117],[32,148,149],[109,201,184],
                         [207,195,145],[131,158,93],[63,118,81],[95,117,76],[164,142,100],[232,223,198]])
        rgb=np.stack([np.interp(elevation,levels,c) for c in colors.T],-1)
        dy,dx=np.gradient(elevation.astype(float))
        shade=np.clip(1+(dx+dy)*np.where(elevation>=0,.0017,.00045),.6,1.25)
        rgb=np.clip(rgb*shade[:,:,None],0,255)/255
        rgba=np.column_stack([(rgb.reshape(-1,3)**2.2*255).round(),np.full(len(pts),255)])
        # Interpolated colors in linear space. Use at least 1 for dark blue.
        rgba[:,2]=np.maximum(rgba[:,2],2)
        i=np.arange(len(pts)).reshape(elevation.shape)[:-1,:-1].ravel()
        indices=np.stack([i,i+301,i+1,i+1,i+301,i+302],1).ravel()
        name=f'N{north}W{-west}.glb'
        glb(name,pts,rgba,indices)
        transform=np.eye(4)
        transform[:3,3]=center
        radius=float(np.linalg.norm(pts,axis=1).max()+10)
        tiles.append({'boundingVolume':{'sphere':[0,0,0,radius]},'geometricError':0,
                      'transform':transform.T.ravel().tolist(),'content':{'uri':name}})
region=[math.radians(v) for v in (-90,4.98,-64.98,20)]+[-100,7000]
root={'boundingVolume':{'region':region},'geometricError':1e6,'refine':'ADD','children':tiles}
(dest/'tileset.json').write_text(json.dumps({'asset':{'version':'1.1'},'geometricError':1e6,'root':root},indent=2))
print(len(tiles),'corridor tiles')
