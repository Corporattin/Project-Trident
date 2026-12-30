"""Bake visualization tiles. Inputs live outside the checkout. No network at runtime."""
import base64, gzip, hashlib, io, json, sys
from pathlib import Path
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent
SOURCE = Path(sys.argv[1]).resolve()
OUT = ROOT/'tiles'
OUT.mkdir(exist_ok=True)
Image.MAX_IMAGE_PIXELS = 240_000_000  # trusted NOAA world raster, 21600 x 10800
manifest = {}
colors = [
    (-11000,'041020'),(-6000,'081c32'),(-4000,'0d304c'),(-2600,'124763'),
    (-1000,'196080'),(-200,'218b9a'),(-40,'48acb0'),(-1,'74c7bf'),
    (0,'c6c49b'),(40,'98ac78'),(250,'719260'),(650,'567b5a'),
    (1100,'7b895e'),(1900,'a0966f'),(2900,'b99877'),(4100,'c2b09e'),
    (5100,'e3ded4'),(6300,'f8faf5')]
palette = np.array([list(bytes.fromhex(value)) for _,value in colors])
lut = np.stack([np.interp(np.arange(-12000,10001),[z for z,_ in colors],col)
                for col in palette.T],axis=1).astype('f')

def checked(name):
    path = SOURCE/name
    with path.open('rb') as f:
        manifest[name] = [path.stat().st_size,hashlib.file_digest(f,'sha256').hexdigest()]
    return path

def raster(name, size, origin):
    im=Image.open(checked(name))
    assert im.size==size and im.tag_v2[33922][3:5]==origin
    assert 'EGM2008' in im.tag_v2[34737]
    print(name, im.tag_v2[34737], flush=True)
    a=np.array(im,dtype='f')
    assert np.isfinite(a).all() and -12000<=a.min() and a.max()<=10000
    return a

def paint(a,step):
    dy,dx=np.gradient(a)
    # Deliberately exaggerated hillshade. It is not a depth or coastline mask.
    lum=np.clip(.99+(dx+dy)*(.004*step),.55,1.39)
    rgb=lut[np.rint(a).astype('i')+12000]*lum[:,:,None]
    return Image.fromarray(np.clip(rgb,0,255).astype('uint8'))

def encode(pic):
    stream=io.BytesIO()
    pic.save(stream,'WEBP',quality=84,method=4)
    return 'data:image/webp;base64,'+base64.b64encode(stream.getvalue()).decode()

def observations():
    with gzip.open(checked('42058h2024.txt.gz'),'rt') as f:
        records=[s.split() for s in f if s.startswith('2024 01 2') and s.split()[4]=='10']
    assert len(records)==240
    out=[]
    for i,r in enumerate(records):
        assert (int(r[2])-20)*24+int(r[3])==i
        wind,speed,height,period,direction=[float(r[j]) for j in (5,6,8,9,11)]
        assert max(wind,direction)<=360 and max(speed,height,period)<90 and period>0
        out.append([wind,speed,height,period,direction])
    return out

def build():
    obs=observations()
    panama=raster('ETOPO_2022_v1_15s_N15W090_surface.tif',(3600,3600),(-90,15))
    # 85W .. 75W and 5N .. 13N, in cell-edge coordinates.
    detail=encode(paint(panama[480:2400,1200:3600],2))
    a=raster('ETOPO_2022_v1_60s_N90W180_surface.tif',(21600,10800),(-180,90))
    base=Image.new('RGB',(4320,2160))
    for row in range(6):
        y=row*1800
        for col in range(12):
            x=col*1800
            # One neighbouring cell supplies the gradient across tile boundaries.
            crop=a[np.ix_(np.arange(y-1,y+1801).clip(0,10799),np.arange(x-1,x+1801)%21600)]
            pic=paint(crop,1).crop((1,1,1801,1801))
            base.paste(pic.resize((360,360),Image.Resampling.LANCZOS),(col*360,row*360))
            key=row*12+col
            (OUT/f'{key}.js').write_text(f'window.reliefTile({key},"{encode(pic)}")',encoding='ascii')
        print('Finished latitude band',row,flush=True)
    samples={}
    for name,x,y in [('Andes',-68,-21),('Pacific',-120,0),('Panama',-80.5,8.6),('Caribbean',-75,15)]:
        samples[name]=round(float(a[int((90-y)*60),int((180+x)*60)]))
    assert samples['Andes']>2000 and samples['Pacific']<-2000 and samples['Panama']>0 and samples['Caribbean']<-500
    (ROOT/'sources.json').write_text(json.dumps(dict(files=manifest,sample_m=samples),indent=2)+'\n')
    (SOURCE/'base.json').write_text(json.dumps(dict(earth=encode(base),detail=detail,weather=obs)))
    print(samples)

if __name__=='__main__':
    build()
