"""Run after TripCheck.ps1. Optional --clip checks the 720-frame Unreal capture."""
from pathlib import Path
import sys
import numpy as np
from PIL import Image

root=Path(__file__).parent/'Saved'
def shot(name):
    with Image.open(root/(name+'.png')) as im:
        assert im.size==(1280,800)
        return np.asarray(im)[225:700,:,:3].astype(np.int16)

def foam(name):
    stern=shot(name)[225:355,20:340]
    return (stern.min(2)>175).mean()

fast,slow=foam('Storm'),foam('Slow')
assert fast>slow+.1,(fast,slow)
assert np.abs(shot('Storm')-shot('Calm')).mean()>10
error=np.abs(shot('Transit')-shot('Resume')).mean()
print('Stern white fraction at 18 and 4 kn ordered',fast,slow,'replay mean channel error',error)
assert error<2
if '--clip' in sys.argv:
    for start in (1,121,241,361,481,601):
        last=shot(f'Spectrum{start:03d}')
        changes=[]
        for i in range(start+1,start+120):
            frame=shot(f'Spectrum{i:03d}')
            changes.append(np.abs(frame-last).mean())
            last=frame
        print(start,'Adjacent mean channel change',min(changes),np.median(changes),max(changes))
        assert min(changes)>0 and max(changes)<3*np.median(changes)
