"""Candidate K20: DemMapInfo at the last row and column.

Run: py.sh python candidates/k20_dem_last_row_column.py

The tests "X_index + 1 >= number_x_pixel()" (dem_map_info.cc:74, :94, :256).
Shown on a 12 x 10 plane z = 10 x + 7 y (index units):
(a) gradient() at the last column or row is refused (or 0), where column 0
and row 0 are answered ("we handle the grid edges by just using the
elevation at Y_index, X_index");
(b) gradient() one in from the last column drops the last column's (valid)
elevation, so the plane's slope comes out half the true one there, as at
column 0 (where there is no neighbour to use);
(c) the height at the centre of a last column pixel is refused or answered
depending on rounding (x index 11 exactly is refused), and beyond the centre
it is refused: with Outside_dem_is_error false that is silently height 0.
"""

import geocal
import numpy as np

NX, NY = 12, 10
mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 20.0, 10.012, 19.99, NX, NY)
yy, xx = np.mgrid[0:NY, 0:NX].astype(float)


def dem_of(z, err):
    d = geocal.MemoryDem(geocal.SimpleDatum(), mi, err)
    d.elevation_data = z
    return d


def call(f, *a):
    try:
        return f(*a)
    except RuntimeError as e:
        return "raises: " + str(e).split("\n")[0][:60]


d = dem_of(10.0 * xx + 7.0 * yy, True)
d0 = dem_of(10.0 * xx + 7.0 * yy, False)
gx, gy = d.gradient(5, 5)
print(f"interior gradient(5, 5): dz_dx={gx:.6f} dz_dy={gy:.6f}  (the plane's)")
print(
    "(a), (b) gradient in units of the plane's, by column (row 5), then by row (column 5)"
)
for xi in (0, 1, NX - 3, NX - 2, NX - 1):
    r = call(d.gradient, 5, xi)
    r0 = d0.gradient(5, xi)
    txt = r if isinstance(r, str) else f"dz_dx ratio {r[0] / gx:.3f}"
    print(f"  column {xi:2d}: {txt}; not-an-error DEM ratio {r0[0] / gx:.3f}")
for yi in (0, 1, NY - 3, NY - 2, NY - 1):
    r = call(d.gradient, yi, 5)
    r0 = d0.gradient(yi, 5)
    txt = r if isinstance(r, str) else f"dz_dy ratio {r[1] / gy:.3f}"
    print(f"  row {yi:2d}: {txt}; not-an-error DEM ratio {r0[1] / gy:.3f}")
print("(c) height along row 5; true plane value is 10 x + 35")
for x in (-0.5, 0.0, 0.5, NX - 1.5, NX - 1.0001, NX - 1.0, NX - 0.6):
    gc = mi.ground_coordinate(x, 5.0)
    print(
        f"  x={x:8.4f}: true {10 * x + 35:8.3f}  error DEM: "
        f"{call(d.height_reference_surface, gc)}  not-an-error DEM: "
        f"{d0.height_reference_surface(gc):.3f}"
    )
print("  elevation(5, 11), the last grid value itself:", d.elevation(5, NX - 1))
n = 0
for y in range(NY - 1):
    r = call(d.height_reference_surface, mi.ground_coordinate(NX - 1, y))
    n += isinstance(r, str)
print(f"  centres of the last column (rows 0 to {NY - 2}) refused: {n} of {NY - 1}")
