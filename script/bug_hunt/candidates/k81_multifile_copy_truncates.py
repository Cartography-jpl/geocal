"""Candidate K81: copying a RasterMultifile of real valued tiles truncates
its values to integers.

Run: py.sh python candidates/k81_multifile_copy_truncates.py

RasterMultifile (raster_multifile.h) doesn't override copy_needs_double()
(default false, raster_image.h:322), so GeoCal::copy (raster_image.cc:283)
goes through an int buffer. Separate from finding 136 (its read_double of
an area is the int read): the copy uses read_ptr, so it would still
truncate with 136 fixed. Sibling of 136 and 152 (fix plan 2, section 2.3
item 2). SubRasterImage forwards copy_needs_double (sub_raster_image.h:53),
so a subset says what the multifile says.

Shown: a Float32 Copernicus tile (as in candidate f169) holding 123.75;
a 4 x 4 SubRasterImage of CopernicusDemData copied with copy_raster into a
MemoryRasterImageFloat. Control: the multifile's own
unchecked_read_double.
"""

import os
import tempfile

import geocal
import numpy as np

with tempfile.TemporaryDirectory() as d:
    mi = geocal.MapInfo(geocal.GeodeticConverter(), 100, 1, 101, 0, 3600, 3600).subset(
        0, 0, 20, 20
    )
    fname = os.path.join(d, "n0e100_cop_v1_L2.tif")
    f = geocal.GdalRasterImage(fname, "GTiff", mi, 1, geocal.GdalRasterImage.Float32)
    f.write(0, 0, np.full((20, 20), 123.75))
    f.close()
    data = geocal.CopernicusDemData(d)
    ic = data.coordinate(geocal.Geodetic(0.999, 100.001))
    ln, smp = round(ic.line), round(ic.sample)
    sub = geocal.SubRasterImage(data, ln, smp, 4, 4)
    print("copy_needs_double:", data.copy_needs_double, sub.copy_needs_double)
    out = geocal.MemoryRasterImageFloat(4, 4)
    geocal.copy_raster(sub, out)
    print("multifile unchecked_read_double:", data.unchecked_read_double(ln, smp))
    print("copy_raster result row 0:", out.read_double(0, 0, 1, 4)[0].tolist())
print("Right answer: 123.75 everywhere")
