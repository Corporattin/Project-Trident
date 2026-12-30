"""Run after TripCheck.ps1. Optional --clip checks the 240-frame Unreal capture."""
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
print('Stern white fraction at 18 and 4 kn',fast,slow,'replay mean channel error',error)
assert error<2
if '--clip' in sys.argv:
    last=shot('Ocean001')
    changes=[]
    for i in range(2,241):
        frame=shot(f'Ocean{i:03d}')
        changes.append(np.abs(frame-last).mean())
        last=frame
    print('Adjacent mean channel change',min(changes),max(changes))
    assert min(changes)>0 and max(changes)<3*np.median(changes)
