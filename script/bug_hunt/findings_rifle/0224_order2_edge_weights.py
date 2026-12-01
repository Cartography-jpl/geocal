"""MSP's effective interpolation weights at the grid edges for an order 2 grid (rsm_order2.ntf from 0216): per axis,
cells 0, 1, n-3, n-2 (n nodes) and fractions 0.25 / 0.75. Weights over all nodes of the axis, least squares."""
import math, numpy as np, pynitf
from geocal import IgcMsp, Geodetic
g = pynitf.NitfFile("rsm_order2.ntf").image_segment[0].rsm.rsm_base; L = np.array(g.line_grid); msp = IgcMsp("rsm_order2.ntf")
x0, dx, y0, dy, z0, dz = g.x_start, g.x_delta, g.y_start, g.y_delta, g.z_start, g.z_delta
np.set_printoptions(precision=3, suppress=True, linewidth=170)
def w(axis, p):
    n = L.shape["xyz".index(axis)]; A = []; b = []
    for i1 in range(2, 7):
        for i2 in range(0, 5 if axis != "z" else 7):
            if axis == "x": gp = (p, i1, i2 % 5); A.append([L[k, i1, i2 % 5] for k in range(n)])
            elif axis == "y": gp = (i1, p, i2 % 5); A.append([L[i1, k, i2 % 5] for k in range(n)])
            else: gp = (i1, i2 + 1, p); A.append([L[i1, i2 + 1, k] for k in range(n)])
            b.append(msp.image_coordinate(Geodetic(math.degrees(y0 + gp[1] * dy), math.degrees(x0 + gp[0] * dx), z0 + gp[2] * dz)).line)
    A = np.array(A); b = np.array(b); s = np.linalg.lstsq(A, b, rcond=None)[0]
    return s, float(np.abs(A @ s - b).max())
for axis in "xyz":
    n = L.shape["xyz".index(axis)]
    for cell in sorted({0, 1, n - 3, n - 2}):
        for f in (0.25, 0.75):
            s, r = w(axis, cell + f)
            print(axis, "n", n, "cell", cell, "f", f, "weights over nodes 0..%d:" % (n - 1), s, "resid %.0e" % r)
