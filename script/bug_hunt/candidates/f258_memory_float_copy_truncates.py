"""Candidate F258: copying a MemoryRasterImageFloat truncates its values to
integers: copy_raster, GdalRasterImage.save to a Float32 file, and the
MEM copy of save(Require_copy=True).

Run: py.sh python candidates/f258_memory_float_copy_truncates.py
(also py128.sh FILE)

GeoCal::copy (raster_image.cc:283) reads through an int buffer unless the
source says copy_needs_double(). The default is false (raster_image.h:322);
CalcRaster, GdalRasterImage, VicarRasterImage and VicarLiteRasterImage of a
real type say true, MemoryRasterImageFloat (memory_raster_image_float.h)
doesn't override it, though it holds doubles (its read_double and
unchecked_read_double are real). GdalRasterImage::save and save_to_erdas
copy with GeoCal::copy (gdal_raster_image.cc:869, :889, :811).
MemoryRasterImageRef<float>/<double> (the bands of read_all_bands, finding
52) don't override it either.

The control is the source's own read_double.
"""

import os
import tempfile

import geocal
import numpy as np

src = geocal.MemoryRasterImageFloat(3, 4)
vals = np.array([[1.75, -2.5, 0.25, 3.0]] * 3)
src.write(0, 0, vals)
print("source read_double row 0:", src.read_double(0, 0, 1, 4)[0].tolist())
print("source copy_needs_double:", src.copy_needs_double)

out = geocal.MemoryRasterImageFloat(3, 4)
geocal.copy_raster(src, out)
print(
    "copy_raster into a MemoryRasterImageFloat:",
    out.read_double(0, 0, 1, 4)[0].tolist(),
)

d = tempfile.mkdtemp()
fn = os.path.join(d, "f.tif")
geocal.GdalRasterImage.save(fn, "GTiff", src, geocal.GdalRasterImage.Float32)
g = geocal.GdalRasterImage(fn)
print("GdalRasterImage.save Float32, read back:", g.read_double(0, 0, 1, 4)[0].tolist())
print("expected: [1.75, -2.5, 0.25, 3.0] each time")
