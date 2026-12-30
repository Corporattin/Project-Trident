"""Build a seekable numeric relief pack, or sample it with stdlib Python.
Run python world/heights.py build ../TridentWorldData
or  python world/heights.py sample ../TridentWorldData 9.08 -79.64
"""
import argparse, array, hashlib, json, math, sys, zlib
from functools import lru_cache
from pathlib import Path

INDEX = 'relief-v1.json'
PACK = 'relief-v1.bin'

def build(folder):
    import numpy as np
    from PIL import Image
    Image.MAX_IMAGE_PIXELS=240_000_000
    source=json.loads(Path(__file__).with_name('sources.json').read_text())
    index=dict(horizontal='WGS84',vertical='EGM2008',units='m',encoding='int16-le absolute first sample then linear differences modulo 65536, zlib, rows north to south',
               registration='cell centre',inputs=source['files'],tiles={})
    with (folder/(PACK+'.part')).open('wb') as target:
        for arcsec,span,west,north,east,south in [(60,5,-180,90,180,-90),(15,1,-85,13,-75,5)]:
            name=next(k for k in source['files'] if f'_{arcsec}s_' in k)
            with (folder/name).open('rb') as f:
                assert hashlib.file_digest(f,'sha256').hexdigest()==source['files'][name][1]
            im=Image.open(folder/name)
            x0,y0=im.tag_v2[33922][3:5]
            samples=3600//arcsec
            size=span*samples
            for lat in range(north,south,-span):
                for lon in range(west,east,span):
                    x,y=int((lon-x0)*samples),int((y0-lat)*samples)
                    values=np.array(im.crop((x,y,x+size,y+size)))
                    if not np.isfinite(values).all() or values.min()<-12000 or values.max()>10000:
                        raise ValueError('Unexpected data or gap')
                    cells=np.rint(values).astype('<i2').ravel()
                    differences=np.diff(cells,prepend=np.int16(0)).astype('<i2')
                    blob=zlib.compress(differences.tobytes(),5)
                    index['tiles'][f'{arcsec}/{lon}/{lat}']=[target.tell(),len(blob)]
                    target.write(blob)
            im.close()
    (folder/(PACK+'.part')).replace(folder/PACK)
    (folder/INDEX).write_text(json.dumps(index,separators=(',',':')))
    print(len(index['tiles']),'tiles, bytes',(folder/PACK).stat().st_size)

class Relief:
    def __init__(self,folder):
        self.folder=folder
        self.tiles=json.loads((folder/INDEX).read_text())['tiles']
        self.load=lru_cache(maxsize=12)(self._load)

    def _load(self,key):
        offset,length=self.tiles[key]
        with (self.folder/PACK).open('rb') as f:
            f.seek(offset)
            values=array.array('h',zlib.decompress(f.read(length)))
        if sys.byteorder!='little':
            values.byteswap()
        total=0
        for i,delta in enumerate(values):
            total+=delta
            values[i]=total
        return values

    def sample(self,lat,lon):
        if not (-90<=lat<=90 and math.isfinite(lon)):
            raise ValueError('Invalid coordinates')
        lon=(lon+180)%360-180
        for arc,span in [(15,1),(60,5)]:
            west=math.floor(lon/span)*span
            north=max(-90+span,90-math.floor((90-lat)/span)*span)
            key=f'{arc}/{west}/{north}'
            if key not in self.tiles:
                continue
            density=3600//arc
            n=density*span
            col=min(n-1,int((lon-west)*density))
            row=min(n-1,int((north-lat)*density))
            return self.load(key)[row*n+col],arc
        raise LookupError('Missing terrain')

def verify(folder):
    r=Relief(folder)
    assert len(r.tiles)==2672
    assert r.sample(-21,-68)==(3833,60)
    assert r.sample(0,-120)==(-4168,60)
    assert r.sample(15,-75)==(-4157,60)
    assert r.sample(9,-80)[1]==15
    assert r.sample(8.6,-80.5)[1]==15
    assert r.sample(13,-85)[1]==15
    assert r.sample(5,-85)[1]==60
    assert r.sample(7,-75)[1]==60
    assert r.sample(45,-180)==r.sample(45,180)==r.sample(45,540)
    for lat in [-90,90]:
        assert r.sample(lat,-180)[1]==60
    for bad in [91,-91,float('nan')]:
        try:
            r.sample(bad,10)
        except ValueError:
            continue
        raise AssertionError('Invalid latitude accepted')
    for key in r.tiles:
        assert len(r.load(key))==(240 if key.startswith('15/') else 300)**2
    print('All blocks decoded. Reference cells, resolution edges, poles and longitude wrap passed.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('command',choices=('build','sample','verify'))
    p.add_argument('folder',type=Path)
    p.add_argument('coordinates',type=float,nargs='*')
    a=p.parse_args()
    if a.command=='build':
        build(a.folder)
        verify(a.folder)
    elif a.command=='verify':
        verify(a.folder)
    else:
        if len(a.coordinates)!=2:
            p.error('Provide latitude then longitude in degrees')
        m,s=Relief(a.folder).sample(*a.coordinates)
        print(m,'m EGM2008,',s,'arcsec sample')
