"""Candidate K80: copying a MapReprojectedImage of a real valued image
truncates its values to integers.

Run: py.sh python candidates/k80_map_reprojected_copy_truncates.py

GeoCal::copy (raster_image.cc:283) reads through an int buffer unless
the source's copy_needs_double() is true. MapReprojectedImage
(map_reprojected_image.h) doesn't override it (default false,
raster_image.h:322), though its values are real (unchecked_read_double
interpolates). This is separate from finding 53 (its read_double of an
area is the int read): the copy uses read_ptr, so it truncates even with
53 fixed. Sibling of 152 (fix plan 2, section 2.3 item 1).

Shown: a Float32 GeoTIFF of 1.75 + 0.01 * (i + j) on a map, reprojected to
the same map (no averaging), copied with copy_raster into a
MemoryRasterImageFloat. Control: the MapReprojectedImage's own
unchecked_read_double.
"""

import os
import tempfile

import geocal
import numpy as np

n = 6
mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 11.0, 10.06, 10.94, n, n)
with tempfile.TemporaryDirectory() as d:
    fn = os.path.join(d, "f.tif")
    g = geocal.GdalRasterImage(fn, "GTiff", mi, 1, geocal.GdalRasterImage.Float32)
    ii, jj = np.meshgrid(np.arange(n), np.arange(n), indexing="ij")
    g.write(0, 0, 1.75 + 0.01 * (ii + jj))
    g.close()
    src = geocal.GdalRasterImage(fn)
    r = geocal.MapReprojectedImage(src, mi)
    print("copy_needs_double:", r.copy_needs_double)
    out = geocal.MemoryRasterImageFloat(n, n)
    geocal.copy_raster(r, out)
    print(
        "unchecked_read_double (2, 1..4):",
        [round(r.unchecked_read_double(2, j), 4) for j in range(1, 5)],
    )
    print(
        "copy_raster result   (2, 1..4):",
        [round(out.unchecked_read_double(2, j), 4) for j in range(1, 5)],
    )
print("Right answer: the two rows equal")
