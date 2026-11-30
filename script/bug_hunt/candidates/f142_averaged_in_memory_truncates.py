"""F142: with an averaging factor, the default Read_into_memory of
IgcMapProjected truncates the averages of an integer image.

Run: py.sh python candidates/f142_averaged_in_memory_truncates.py

The integer case of f130. With avg_factor > 1 (the default -1 picks it from
the resolutions, so any map coarser than the image), IgcMapProjected makes an
AveragedImageGroundConnection with In_memory = Read_into_memory
(igc_map_projected.cc:79), which copies the RasterAveraged into a
MemoryRasterImage (raster_averaged.cc:262). The copy goes through the int read
of CalcRaster (calc_raster.cc:36, static_cast<int>, truncation), so every
average loses its fraction, always downwards: about -0.5 DN on average, and
-1 DN for a mean of 10.75. IgcSimulated with avg_fact > 1 does the same with
its map image (igc_simulated.cc:32). Read_into_memory is documented as a
speed choice; it changes the values. Printed: the mean of the map projected
image with Read_into_memory False and True, and the mean difference; then
AveragedImageGroundConnection(igc, 2, 2).image read with In_memory True and
False against the mean of each 2 x 2 block computed here.
"""

import os
import sys

import geocal
import numpy as np

sys.path.insert(0, os.environ["BH_REPO"] + "/script/bug_hunt")
import resample_truth as rt

igc = rt.make_igc()
lat, lon = rt.raw_latlon(igc)
raw = np.rint(rt.SC.value(lat, lon)).astype(np.int32)
igc.image = rt.image_of(raw)
mi = igc.cover(geocal.cib01_mapinfo(2.0))
res = {}
for mem in (False, True):
    mp = geocal.IgcMapProjected(mi, igc, 1, -1, mem)
    res[mem] = mp.read_double(0, 0, mp.number_line, mp.number_sample)
    print(f"IgcMapProjected avg_factor {mp.avg_factor}, Read_into_memory {mem}:")
good = (res[False] != 0) & (res[True] != 0)
d = (res[True] - res[False])[good]
print(
    f"  mean over {good.sum()} map pixels: {res[False][good].mean():.3f} (False),"
    f" {res[True][good].mean():.3f} (True); difference True - False: mean"
    f" {d.mean():+.3f}, min {d.min():+.3f}, max {d.max():+.3f} DN"
    + ("   WRONG" if abs(d.mean()) > 0.1 else "")
)
t2 = raw[: raw.shape[0] // 2 * 2, : raw.shape[1] // 2 * 2]
t2 = t2.reshape(raw.shape[0] // 2, 2, raw.shape[1] // 2, 2).mean((1, 3))
for mem in (False, True):
    a = geocal.AveragedImageGroundConnection(igc, 2, 2, mem).image
    r = a.read_double(0, 0, a.number_line, a.number_sample)
    e = r - t2
    print(
        f"AveragedImageGroundConnection In_memory {mem!s:5s}: read_double minus the"
        f" 2 x 2 mean: mean {e.mean():+.3f}, min {e.min():+.3f}, max {e.max():+.3f}"
        + ("   WRONG" if abs(e).max() > 1e-9 else "")
    )
