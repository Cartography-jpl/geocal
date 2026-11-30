"""Candidates K66 and K67: DemGenerate.height_all with a pool doesn't ask
for the same points as without one.

Run: py.sh python candidates/k66_dem_generate_pool_points.py

height_all (dem_generate.py:280) builds one argument list for the serial
path and, with a pool, splits the work in chunks. K66: with a
SurfaceImageToImageMatch the serial path matches over the AOI grown by
buffer_size pixels on each side (:300), the pool path over subsets of the
AOI itself (:327): the buffer is dropped. K67: with IgcImageToImageMatch
each chunk is DemMatch::surface_point(ls, ss, le, se, stride, stride),
which steps from the chunk's own start (dem_match.cc:34), so when the
chunk size isn't a multiple of the stride the pool's points aren't the
serial grid. (Also: it chooses the split direction with
"lstart > sstart" rather than the larger extent, :330.)

The matching itself isn't wanted here, only which points are asked for:
DemGenerate is made with object.__new__ and a stand in DemMatch that
records the image points (the loop of dem_match.cc:34) or the MapInfo
corners it is given; the pool is a stand in whose map is the builtin map;
cpu_count is 4. Right answer: the same set of points with and without a
pool.
"""

import multiprocessing
from types import SimpleNamespace

import geocal
import geocal.dem_generate as dg
import numpy as np


class FakeSurfaceMatch:
    pass


class FakeDemMatch:
    number_point = number_match = number_success = 0
    all_distance_stat = good_distance_stat = ""
    diagnostic = [0] * 13

    def surface_point(self, *a):
        if len(a) == 7:
            ls, ss, le, se, lst, sst, _ = a
            return np.array(
                [[i, j] for i in range(ls, le, lst) for j in range(ss, se, sst)],
                dtype=float,
            ).reshape(-1, 2)
        mi, _ = a
        # every pixel centre of mi as (x, y) in the AOI's coordinates
        pts = []
        for i in range(mi.number_x_pixel):
            for j in range(mi.number_y_pixel):
                x, y = mi.index_to_coordinate(i, j)
                pts.append([round(x, 6), round(y, 6)])
        return np.array(pts).reshape(-1, 2)


multiprocessing.cpu_count = lambda: 4
pool = SimpleNamespace(map=lambda f, a: list(map(f, a)))

# K66: the surface path
dg.SurfaceImageToImageMatch = FakeSurfaceMatch
g = object.__new__(dg.DemGenerate)
g.all_image = False
g.itoim = FakeSurfaceMatch()
g.aoi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 11.0, 10.1, 10.9, 10, 10)
g.dem_match = FakeDemMatch()
g.stride = 1
s = {tuple(p) for p in g.height_all(buffer_size=5)}
p = {tuple(p) for p in g.height_all(pool, buffer_size=5)}
print(
    f"K66 surface path, AOI 10 x 10, buffer_size 5: serial {len(s)} points, "
    f"pool {len(p)} points; pool lacks {len(s - p)}, has extra {len(p - s)}"
)

# K67: the image path
dg.SurfaceImageToImageMatch = type("Other", (), {})
g.itoim = object()
g.stride = 3
g.range_image1 = lambda: [100, 0, 130, 10]
s = {tuple(p) for p in g.height_all(buffer_size=0)}
p = {tuple(p) for p in g.height_all(pool, buffer_size=0)}
print(
    f"K67 image path, lines 100..129, samples 0..9, stride 3: serial "
    f"{len(s)} points, pool {len(p)}; pool lacks {len(s - p)}, extra "
    f"{len(p - s)}"
)
print("  serial lines:", sorted({int(a) for a, _ in s}))
print("  pool lines:  ", sorted({int(a) for a, _ in p}))
print("Right answer: the same points with and without the pool")
