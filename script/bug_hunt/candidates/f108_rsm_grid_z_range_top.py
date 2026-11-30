"""F108 (candidate K28): the x and y extent of an RsmGrid with a z range.

Run: py.sh python candidates/f108_rsm_grid_z_range_top.py

With set_z_range(z0, z1) (what RsmMultiSection gives each section for a
LocalRcConverter) RsmGrid::fit finds the x and y extent of the grid from
the image corners at two z values, rsm_grid.cc:349:
    z = (k == 0 ? z_start_ : z_start_ + number_z() * z_delta_)
The top plane of the grid is z_start + (number_z - 1) * z_delta = z1
(max_z()), so the second value is one z step above the grid. And the
surface used is LocalZDem(lc_cconv, z) (:355), whose constructor takes
"int Z" (local_rectangular_coordinate.h:164), so both z are truncated to
whole metres.

Printed: the grid's x and y extent with the two steps of padding taken
off, against the extent of the image corners at (z0, z1) (the documented
range), at (z0, z1 + z step) and at (int(z0), int(z1 + z step)), computed
here from the connection. The one it matches is what fit used.
"""

import geocal
import numpy as np

NL, NS = 300, 256
t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
cam = geocal.QuaternionCamera(
    geocal.Quaternion_double(1, 0, 0, 0),
    1,
    NS,
    2e-3,
    2e-3,
    2.85e3,
    geocal.FrameCoordinate(0, NS / 2),
)
tt = geocal.ConstantSpacingTimeTable(t, t + 7.5e-5 * (NL - 1), 7.5e-5)
ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
igc = geocal.IpiImageGroundConnection(
    ipi, geocal.SimpleDem(), geocal.MemoryRasterImage(NL, NS)
)
conv = geocal.LocalRcConverter(geocal.LocalRcParameter(igc))
Z0, Z1 = -2000.6, 2000.6
NX = NY = 10
NZ = 3
g = geocal.RsmGrid(NX, NY, NZ)
g.set_z_range(Z0, Z1)
g.fit(igc, conv, 0.0, 100.0, 0, NL - 1, 0, NS - 1)
print(f"grid z {g.min_z} to {g.max_z}, z step {g.z_delta}")


def unpad(start, delta, n):
    # fit: delta0 = e / (n - 1); extent padded by 2 delta0 each side
    total = delta * (n - 1)
    e = total / (1 + 4 / (n - 1))
    lo = start + 2 * e / (n - 1)
    return lo, lo + e


gx = unpad(g.x_start, g.x_delta, NX)
gy = unpad(g.y_start, g.y_delta, NY)
print(
    f"grid extent without the padding: x {gx[0]:.3f} to {gx[1]:.3f}, y {gy[0]:.3f} to {gy[1]:.3f}"
)


def extent(za, zb):
    p = []
    for ln in (0, NL - 1):
        for smp in (0, NS - 1):
            ic = geocal.ImageCoordinate(ln, smp)
            p0 = np.array(
                conv.convert_to_coordinate(igc.ground_coordinate_approx_height(ic, 0.0))
            )
            p1 = np.array(
                conv.convert_to_coordinate(
                    igc.ground_coordinate_approx_height(ic, 1000.0)
                )
            )
            for z in (za, zb):
                p.append(p0 + (p1 - p0) * (z - p0[2]) / (p1[2] - p0[2]))
    p = np.array(p)
    return p[:, 0].min(), p[:, 0].max(), p[:, 1].min(), p[:, 1].max()


zt = Z1 + g.z_delta
for name, za, zb in (
    ("corners at z0, z1 (the grid's range)", Z0, Z1),
    ("corners at z0, z1 + z step", Z0, zt),
    ("corners at int(z0), int(z1 + z step)", int(Z0), int(zt)),
):
    e = extent(za, zb)
    d = max(abs(e[0] - gx[0]), abs(e[1] - gx[1]), abs(e[2] - gy[0]), abs(e[3] - gy[1]))
    print(
        f"{name:38s} x {e[0]:.3f} to {e[1]:.3f}, y {e[2]:.3f} to {e[3]:.3f};"
        f" largest difference from the grid's {d:.4f} m"
    )
