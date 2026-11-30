"""F130: the default Read_into_memory of IgcMapProjected and IgcSimulated, and
In_memory of AveragedImageGroundConnection, with a floating point image.

Run: py.sh python candidates/f130_read_into_memory_float.py

The three classes copy the image into a MemoryRasterImage when asked to keep
it in memory (the default for the first two: igc_map_projected.cc:86,
igc_simulated.cc:32, raster_averaged.cc:262). MemoryRasterImage holds int, so a
Float32 image is truncated. The image here is the scene of resample_truth.py
scaled to 0.2 .. 0.8 (a reflectance). Printed: the result with the copy and
without it, against the scene itself.
"""

import os
import sys

import geocal
import numpy as np

sys.path.insert(0, os.environ["BH_REPO"] + "/script/bug_hunt")
import resample_truth as rt


def scaled(v):
    return 0.5 + (v - 15000) / 40000.0


def float_image(name, v, mi=None):
    if mi is None:
        f = geocal.GdalRasterImage(
            name, "GTiff", v.shape[0], v.shape[1], 1, geocal.GdalRasterImage.Float32
        )
    else:
        f = geocal.GdalRasterImage(name, "GTiff", mi, 1, geocal.GdalRasterImage.Float32)
    f.write(0, 0, v.astype(np.float64))
    f.close()
    return geocal.GdalRasterImage(name)


def stat(label, r, truth, good):
    d = (r - truth)[good]
    print(
        f"{label:46s} result {r[good].min():8.4f} .. {r[good].max():8.4f}"
        f"   truth {truth[good].min():.4f} .. {truth[good].max():.4f}"
        f"   rms difference {np.sqrt((d**2).mean()):.4f}"
    )


igc = rt.make_igc()
lat, lon = rt.raw_latlon(igc)
raw = scaled(rt.SC.value(lat, lon))
igc.image = float_image("f130_raw.tif", raw)
print("raw image read_double(100, 100):", igc.image.read_double(100, 100, 1, 1)[0, 0])

mi = igc.cover(geocal.cib01_mapinfo(0.5))
mlat, mlon = rt.map_latlon(mi)
truth = scaled(rt.SC.value(mlat, mlon))
print("\nIgcMapProjected (0.5 m map, averaging factor 1):")
keep = None
for mem in (False, True):
    mp = geocal.IgcMapProjected(mi, igc, 1, 1, mem)
    r = mp.read_double(0, 0, mp.number_line, mp.number_sample)
    if keep is None:
        keep = r != 0
    stat(f"  Read_into_memory={mem}", r, truth, keep)
mp = geocal.IgcMapProjected(mi, igc)
r = mp.read_double(0, 0, mp.number_line, mp.number_sample)
stat("  all defaults", r, truth, keep)

print("\nAveragedImageGroundConnection(igc, 2, 2).image, against the mean of 2 x 2:")
t2 = raw[: raw.shape[0] // 2 * 2, :].reshape(raw.shape[0] // 2, 2, -1, 2).mean((1, 3))
for mem in (False, True):
    a = geocal.AveragedImageGroundConnection(igc, 2, 2, mem)
    r = a.image.read_double(0, 0, a.image.number_line, a.image.number_sample)
    stat(f"  In_memory={mem}", r, t2, np.ones(r.shape, bool))

print("\nIgcSimulated (a float map image, averaging factor 1):")
mimg = float_image("f130_map.tif", truth, mi)
keep = None
for mem in (False, True):
    s = geocal.IgcSimulated(igc, mimg, 1, mem)
    r = s.read_double(0, 0, s.number_line, s.number_sample)
    if keep is None:
        keep = r != 0
    stat(f"  Read_into_memory={mem}", r, raw, keep)
s = geocal.IgcSimulated(igc, mimg)
r = s.read_double(0, 0, s.number_line, s.number_sample)
stat("  all defaults", r, raw, keep)
