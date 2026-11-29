"""Candidate K2: DemMapInfo.slope_and_aspect between grid points.

Run: py.sh python candidates/k02_slope_and_aspect.py

slope_and_aspect is documented as a bilinear interpolation of the slope and
aspect at the four grid points round the point (dem_map_info.cc:190). Shown:
(a) at ordinary points it is the bilinear value of gradient() at the corners;
(b) at index -0.3 (inside the first pixel) it truncates to 0 and extrapolates
where height_reference_surface (which floors) refuses the point;
(c) the aspect is interpolated the long way round when the corners are on
both sides of north and none is above 300 degrees.
"""

import math

import geocal
import numpy as np

NX, NY = 12, 10
mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 20.0, 10.012, 19.99, NX, NY)


def dem_of(z):
    d = geocal.MemoryDem(geocal.SimpleDatum(), mi, True)
    d.elevation_data = z
    return d


def corner(d, yi, xi):
    dx, dy = d.gradient(yi, xi)
    s = math.degrees(math.atan(math.hypot(dx, dy)))
    return s, (90 - math.degrees(math.atan2(dy, -dx))) % 360


def bilinear(d, x, y, k):
    xi, yi = math.floor(x), math.floor(y)
    c = [corner(d, yi + a, xi + b)[k] for a in (0, 1) for b in (0, 1)]
    t5 = c[0] + (c[1] - c[0]) * (x - xi)
    t6 = c[2] + (c[3] - c[2]) * (x - xi)
    return t5 + (t6 - t5) * (y - yi)


yy, xx = np.mgrid[0:NY, 0:NX].astype(float)
d = dem_of(3.0 * xx * xx + 50.0 * yy + 2.0 * xx * yy)
print("(a) slope_and_aspect against the bilinear value of the four corners")
for x, y in [(4.0, 4.0), (4.3, 4.0), (4.3, 5.7), (2.9, 6.1)]:
    s, a = d.slope_and_aspect(mi.ground_coordinate(x, y))
    print(
        f"  x={x} y={y}: slope {s:.6f} expect {bilinear(d, x, y, 0):.6f};"
        f" aspect {a:.6f} expect {bilinear(d, x, y, 1):.6f}"
    )

print("(b) index x=-0.3, y=4.0 (inside pixel 0, before its centre)")
gc = mi.ground_coordinate(-0.3, 4.0)
try:
    print("  height_reference_surface:", d.height_reference_surface(gc))
except RuntimeError as e:
    print("  height_reference_surface raises:", str(e).split("\n")[0][:70])
try:
    s, a = d.slope_and_aspect(gc)
    print(f"  slope_and_aspect returns slope {s:.6f}, aspect {a:.6f}")
    print(
        f"  corner slopes at x=0: {corner(d, 4, 0)[0]:.6f}, x=1: {corner(d, 4, 1)[0]:.6f}"
        " (so the value is extrapolated, weight -0.3)"
    )
except RuntimeError as e:
    print("  slope_and_aspect raises:", str(e).split("\n")[0][:70])

print("(c) a ridge running north-south that falls to the north; crest at x=5.5")
d2 = dem_of(-100.0 * np.abs(xx - 5.5) + 9.0 * yy)
print(
    f"  aspect at grid points (5, 5): {d2.aspect(5, 5):.3f}, (5, 6): {d2.aspect(5, 6):.3f}"
)
s, a = d2.slope_and_aspect(mi.ground_coordinate(5.5, 5.0))
print(f"  slope_and_aspect half way, x=5.5: aspect {a:.3f}")
print("  the short way round from one to the other is through north: 0.000 expected")
