"""Candidate K10: CalcRasterMultiBand.read_double tests its cache before the
range.

Run: py.sh python candidates/k10_calc_raster_multi_band_cache.py

read_double keeps the last area read and returns it for the same request
(calc_raster_multi_band.cc:93), before the test that the area is in the
image (:96). The cache starts as "line -1, sample -1, 0 x 0". Printed: what
out of range requests give on a new object and after a good read, and that
a repeated good read is right. A 2 band, 6 x 8 image scaled by 2.
"""

import geocal
import numpy as np

NL, NS = 6, 8
bands = []
for b in range(2):
    img = geocal.MemoryRasterImage(NL, NS)
    img.write(0, 0, (np.arange(NL * NS, dtype=np.int32).reshape(NL, NS) + 100 * b))
    bands.append(img)
mb = geocal.ScaleImageMultiBand(geocal.RasterImageMultiBandVariable(bands), 2.0)


def rd(*a):
    try:
        r = mb.read_double(*a)
        return f"array of shape {r.shape}"
    except RuntimeError as e:
        return "raises: " + str(e).split("\n")[0][:60]


print("new object:")
for a in (
    (-1, -1, 0, 0),
    (-1, -1, 1, 1),
    (-2, -2, 0, 0),
    (NL, NS, 0, 0),
    (NL + 5, 0, 0, 0),
):
    print(f"  read_double{a}: {rd(*a)}")
r1 = mb.read_double(1, 2, 3, 4)
r2 = mb.read_double(1, 2, 3, 4)
expect = 2.0 * (np.arange(NL * NS).reshape(NL, NS)[1:4, 2:6])
print(
    "good read (1, 2, 3, 4): band 0 right:",
    np.array_equal(r1[0], expect),
    " band 1 right:",
    np.array_equal(r1[1], expect + 200),
    " repeat equal:",
    np.array_equal(r1, r2),
)
print("after the good read:")
for a in ((-1, -1, 0, 0), (-1, -1, 3, 4), (1, 2, 3, 40), (1, 2, 30, 4), (1, 2, 3, 4)):
    print(f"  read_double{a}: {rd(*a)}")
