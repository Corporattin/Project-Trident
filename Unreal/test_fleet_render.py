"""Compare the fixed 1080p fleet fixture with its full-resolution control."""
from pathlib import Path
import csv
import statistics
import numpy as np
from PIL import Image

saved = Path(__file__).parent / "Saved"
with (saved / "FleetTimes.csv").open(encoding="utf-8-sig") as stream:
    rows = list(csv.DictReader(stream))
assert rows and len(rows) % 2 == 0
for pair in sorted({r["Pair"] for r in rows}):
    views = []
    for mode in ("Raw", "Grouped"):
        with Image.open(saved / f"Fleet{mode}{pair}.png") as im:
            assert im.size == (1920, 1080)
            views.append(np.asarray(im.convert("RGB"), dtype=np.float32)[245:900, 430:1390])
    a, b = views
    # Look at lit pixels as well as the surrounding dark ocean. Averages over
    # the whole frame can hide disappearing hulls and incorrect paint gamma.
    mask = a[:, :, 0] > 70
    coverage = (b[:, :, 0] > 70).sum() / max(1, mask.sum())
    error = np.abs(a - b)[mask].mean()
    print(f"Pair {pair} bright area ratio {coverage:.3f}, mean channel delta {error:.2f}")
    assert mask.sum() > 15000 and .82 < coverage < 1.18 and error < 24
for name in ("Game95", "Game99", "Render95", "Render99", "MiB", "Wall"):
    raw, grouped = [statistics.median(float(r[name]) for r in rows if r["Mode"] == mode)
                    for mode in ("Raw", "Grouped")]
    print(f"{name} median {raw:.3f} to {grouped:.3f} ({(grouped/raw-1)*100:+.1f}%)")
