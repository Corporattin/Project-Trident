"""Check the 3D Tiles metadata, mesh bounds and shared edges without Unreal."""
import json
import struct
from pathlib import Path

import numpy as np

def read(folder):
    root=json.loads((folder/'tileset.json').read_text())['root']
    tiles={}
    for child in root['children']:
        name=child['content']['uri']
        raw=(folder/name).read_bytes()
        magic,version,size,length,kind=struct.unpack_from('<4sIIII',raw)
        assert (magic,version,size,kind)==(b'glTF',2,len(raw),0x4e4f534a)
        gltf=json.loads(raw[20:20+length])
        offset=28+length
        assert offset+gltf['buffers'][0]['byteLength']==size
        assert gltf['accessors'][0]['count']==301**2
        values=np.frombuffer(raw,dtype='<f4',offset=offset,count=301**2*3).reshape(301,301,3)
        assert np.isfinite(values).all()
        assert np.linalg.norm(values,axis=-1).max() < child['boundingVolume']['sphere'][3]
        tr=np.array(child['transform']).reshape(4,4).T
        np.testing.assert_equal(tr[:3,:3],np.eye(3))
        point=values[:,:,[0,2,1]]*[1,-1,1]+tr[:3,3]
        assert np.all((np.linalg.norm(point,axis=-1)>6.35e6)&(np.linalg.norm(point,axis=-1)<6.39e6))
        north,west=map(int,Path(name).stem[1:].split('W'))
        lon=np.degrees(np.arctan2(point[0,0,1],point[0,0,0]))
        assert abs(lon+west-1/120)<1e-6
        tiles[north,west]=point
    assert set(tiles)=={(y,x) for y in (10,15,20) for x in (70,75,80,85,90)}
    return tiles

def check(tiles):
    gaps=[]
    for (north,west),points in tiles.items():
        if west>70:
            gaps.append(np.linalg.norm(points[:,-1]-tiles[north,west-5][:,0],axis=1).max())
        if north>10:
            gaps.append(np.linalg.norm(points[-1]-tiles[north-5,west][0],axis=1).max())
    assert len(gaps)==22 and max(gaps)<.1
    return max(gaps)

if __name__=='__main__':
    tiles=read(Path(__file__).parent/'Content'/'Corridor')
    print(f'Fifteen tiles, 22 boundaries. Largest seam {check(tiles):.4f} metres.')
    tiles[20,85][0,-1,0]+=10
    try:
        check(tiles)
    except AssertionError:
        print('Deliberately displaced edge rejected.')
    else:
        raise AssertionError('Displaced edge accepted')
