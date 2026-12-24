"""Bake original periodic displacement and derivatives. Run with Python 3 + NumPy."""
from pathlib import Path
import struct
import zlib

import numpy as np

N, METRES, PERIOD, FRAMES = 96, 384, 24, 96
rng = np.random.default_rng(62123)
kx, kz = np.meshgrid(np.fft.fftfreq(N, METRES/N)*2*np.pi,
                     np.fft.fftfreq(N, METRES/N)*2*np.pi)
k = np.hypot(kx, kz)
safe = np.maximum(k, 1e-6)
# Phillips-style wind alignment, soft cutoff for waves shorter than the mesh supports.
direction = (.8*kx-.6*kz)/safe
energy = np.exp(-(.063/safe)**2-(k/.29)**4)*direction**2/safe**4
energy[direction < 0] *= .13
energy[k >= .39] = 0
seed = (rng.normal(size=k.shape)+1j*rng.normal(size=k.shape))*np.sqrt(energy)
cycles = np.rint(np.sqrt(9.81*k)*PERIOD/(2*np.pi))

def field(frame):
    state = seed*np.exp(-2j*np.pi*cycles*frame/FRAMES)
    # Taking the real component symmetrizes the conjugate bins.
    return np.stack([np.fft.ifft2(state*f).real for f in (1, 1j*kx, 1j*kz)], axis=-1)

assert np.allclose(field(0), field(FRAMES))
raw = np.stack([field(i) for i in range(FRAMES)])
raw *= .49/raw[..., 0].std()
scale = np.array([2.5, .24, .24])
assert np.max(np.abs(raw)/scale) < 1
tiles = np.rint(127.5*(1+raw/scale)).astype(np.uint8)
# Carry peak foam through the seam. Drift with the wind, diffuse, then decay.
source = np.clip((raw[..., 0]-.74)/.63, 0, 1)
source *= source*(3-2*source)
residue = np.zeros_like(source)
foam = np.zeros_like(source[0])
for loop in range(3):
    previous = residue.copy()
    for i, peak in enumerate(source):
        drift = .94*foam+.035*np.roll(foam, 1, axis=1)+.025*np.roll(foam, -1, axis=0)
        foam = np.maximum(peak, drift*np.exp(-PERIOD/FRAMES/2.1))
        residue[i] = foam
assert np.max(abs(residue-previous)) < 1/255
assert np.any((source == 0) & (residue > .3))
tiles = np.concatenate((tiles, np.rint(residue[..., None]*255).astype(np.uint8)), axis=-1)
tiles = np.pad(tiles, ((0,0),(1,1),(1,1),(0,0)), mode="wrap")
atlas = np.vstack([np.hstack(row) for row in np.split(tiles, 8)])

def chunk(tag, data):
    return struct.pack(">I",len(data))+tag+data+struct.pack(">I",zlib.crc32(tag+data))

header = struct.pack(">IIBBBBB",atlas.shape[1],atlas.shape[0],8,6,0,0,0)
pixels = b"".join(bytes([0])+row.tobytes() for row in atlas)
png = bytes.fromhex("89504e470d0a1a0a")+chunk(b"IHDR",header)+chunk(b"IDAT",zlib.compress(pixels,9))+chunk(b"IEND",b"")
(Path(__file__).resolve().parents[1]/"living"/"spectrum.png").write_bytes(png)
print("Peak magnitudes",np.max(np.abs(raw),axis=(0,1,2)), "bytes",len(png))
