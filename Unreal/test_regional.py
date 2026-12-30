"""Compare actual Unreal save and resume captures, plus the six recorded shots."""
from pathlib import Path
import sys
from PIL import Image
import numpy as np

root=Path(__file__).parent/'Saved'
def read(name):
    with Image.open(root/(name+'.png')) as image:
        assert image.size==(1280,800)
        return np.asarray(image.convert('RGB'),dtype=np.int16)
def scene(name):
    # Keep the navigation panel (x < 413, y < 464) out of scene contrast.
    return read(name)[330:720,420:,:]

replay=np.abs(scene('Field4')-scene('RegionalResume')).mean()
fog,clear=scene('Field5'),scene('Field6')
print('Restart mean channel delta',replay,'fog and clear contrast',fog.std(),clear.std())
assert replay<2 and fog.std()<clear.std()*.7
for i in (1,2,3):
    assert np.abs(read(f'Field{i}')[250:650,430:880]-read(f'Field{i-1}')[250:650,430:880]).mean()>.2
if '--clip' in sys.argv:
    for start in range(1,721,120):
        prev=read(f'Regional{start:03d}')
        deltas=[]
        for i in range(start+1,start+120):
            frame=read(f'Regional{i:03d}')
            deltas.append(np.abs(frame[255:705,:895]-prev[255:705,:895]).mean())
            prev=frame
        print(start,'adjacent pixel change min, median, max',min(deltas),np.median(deltas),max(deltas))
        assert min(deltas)>0 and max(deltas)<6*np.median(deltas)
