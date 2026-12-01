"""Finding 208 (run in the directory of 0216's rsm_order2.ntf, BH_PAM=YES py.sh python): is MSP's order 2 interpolation continuous across a cell's midpoint? Scan y (latitude) and x
(longitude) through f = 0.5 of a cell of rsm_order2.ntf (from 0216), at a node in the other two axes, and print
MSP's and geocal's image line. A Lagrange scheme that switches windows at the midpoint is continuous there only if
both windows agree at that point; a jump is a property of the scheme, a large one in one axis alone is suspect."""
import math, pynitf
from geocal import IgcMsp, Geodetic
rsm = pynitf.NitfFile("rsm_order2.ntf").image_segment[0].rsm
g = rsm.rsm_base
msp = IgcMsp("rsm_order2.ntf")
x0, dx, y0, dy, z0, dz = g.x_start, g.x_delta, g.y_start, g.y_delta, g.z_start, g.z_delta
cell = 4
for axis in ("y", "x"):
    print(f"axis {axis}, cell {cell}")
    for f in (0.3, 0.45, 0.49, 0.499, 0.4999, 0.5001, 0.501, 0.51, 0.55, 0.7, 0.99, 1.0, 1.01):
        if axis == "y":
            gp = Geodetic(math.degrees(y0 + (cell + f) * dy), math.degrees(x0 + 4 * dx), z0 + 2 * dz)
        else:
            gp = Geodetic(math.degrees(y0 + 4 * dy), math.degrees(x0 + (cell + f) * dx), z0 + 2 * dz)
        m = msp.image_coordinate(gp)
        r = rsm.image_coordinate(gp)[0]
        print(f"  f {f:7.4f}  MSP line {m.line:12.5f} sample {m.sample:12.5f}   geocal line {r.line:12.5f} "
              f"sample {r.sample:12.5f}   diff line {m.line - r.line:9.5f} sample {m.sample - r.sample:9.5f}")
