"""Compare the actual Unreal ocean outside the HUD."""
from pathlib import Path
import numpy as np
from PIL import Image

def view(name):
    with Image.open(Path(__file__).parent/'Saved'/('Weather'+name+'.png')) as im:
        assert im.size==(1280,800)
        return np.array(im.convert('RGB'),dtype=np.int16)[420:700]

error=np.abs(view('Save')-view('Resume')).mean()
change=np.abs(view('Peak')-view('Lag')).mean()
print('Weather reload difference',error,'peak to lag',change)
assert error<2 and change>5
