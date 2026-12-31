"""Inspect Unreal captures after TrafficCheck.ps1 and optional -Clip."""
from pathlib import Path
import numpy as np
from PIL import Image
import sys

root=Path(__file__).parent/'Saved'
def scene(name):
    with Image.open(root/(name+'.png')) as im:
        assert im.size==(1280,800)
        return np.array(im.convert('RGB'),dtype=np.int16)
with_ship,without,again=[scene(f'Traffic{i}')[145:280,545:735] for i in (1,2,3)]
change=np.abs(with_ship-without).mean()
restored=np.abs(with_ship-again).mean()
print('Tanker unloading and restoration pixel errors', change,restored)
assert change>.25 and restored<change*.5
if '--fleet' in sys.argv:
    for first in range(1,961,96):
        changes=[]
        for n in range(first,first+96):
            shot=scene(f'Fleet{n:04d}')[115:635:3,80:1200:3]
            if n>first:
                changes.append(np.abs(shot-prev).mean())
            prev=shot
        print(first, 'frame change min median max', min(changes),np.median(changes),max(changes))
        assert min(changes)>0
    assert scene('Fleet0710')[:600].mean()<scene('Fleet0038')[:600].mean()*.65
if '--clip' in sys.argv:
    for first in range(1,721,180):
        deltas=[]
        for n in range(first,first+180):
            shot=scene(f'Civil{n:03d}')[110:640:3,70:1200:3]
            if n>first:
                deltas.append(np.abs(shot-prev).mean())
            prev=shot
        print(first,'min median max',min(deltas),np.median(deltas),max(deltas))
        assert min(deltas)>0
