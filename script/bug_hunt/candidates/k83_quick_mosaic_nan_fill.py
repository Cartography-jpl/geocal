"""Candidate K83: QuickMosaic with a NaN fill value copies no image.

Run: py.sh python candidates/k83_quick_mosaic_nan_fill.py

QuickMosaic::calc (quick_mosaic.cc:57) sets Res to fill_value_ and copies
image k into a pixel while Res(i, j) == fill_value_ (:75). For a NaN fill
the test is never true, so nothing is copied and the mosaic is all NaN.
Sibling of finding 125 (fix plan 2, section 2.3 item 4).

Shown: one 10 x 10 real valued image (1.5 everywhere) on a map, and a
QuickMosaic over the same map with fill -9999 and with NaN. Right answer:
1.5 in both.
"""

import geocal
import numpy as np

n = 10
mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 11.0, 10.1, 10.9, n, n)
img = geocal.MemoryRasterImageFloat(mi)
img.write(0, 0, np.full((n, n), 1.5))
for fill in (-9999.0, float("nan")):
    q = geocal.QuickMosaic(mi, [img], -1, -1, fill)
    v = q.read_double(0, 0, n, n)
    print(
        f"fill {fill}: mosaic (5, 5) = {v[5, 5]}, pixels equal to 1.5: "
        f"{int((v == 1.5).sum())} of {n * n}, NaN: {int(np.isnan(v).sum())}"
    )
print("Right answer: 1.5 at every pixel for both fill values")
