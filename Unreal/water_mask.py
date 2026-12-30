"""Bake the U3 Caribbean open-water mask from the pinned ETOPO 2022 grid."""
from pathlib import Path
import hashlib,json,sys
from PIL import Image
import numpy as np
root=Path(__file__).resolve().parent
path=Path(sys.argv[1])/'ETOPO_2022_v1_60s_N90W180_surface.tif'
with path.open('rb') as f:
    assert hashlib.file_digest(f,'sha256').hexdigest()==json.loads((root.parent/'world/sources.json').read_text())['files'][path.name][1]
Image.MAX_IMAGE_PIXELS=240000000
im=Image.open(path)
# 84 W to 72 W, 20 N to 8 N, rows north to south
grid=np.array(im.crop((96*60,70*60,108*60,82*60)))
assert grid.shape==(720,720) and np.isfinite(grid).all()
data=np.packbits(grid<0).tobytes()
(root/'Content/Caribbean.mask').write_bytes(data)
print(len(data),hashlib.sha1(data).hexdigest())
for line in (root/'Content/Passage.csv').read_text().splitlines():
    _,x,y,*_=line.split(',')
    assert grid[int((20-float(y))*60),int((float(x)+84)*60)]<0
