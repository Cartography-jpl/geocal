"""MSP's effective y (latitude) interpolation weights for an order 2 RSMGGA grid (rsm_order2.ntf from 0216).
MSP's image line is linear in the node values along y; with x and z on nodes, solve for the weights over the nodes
i-2..i+3 from several (x, z) combinations (each has other node values), for fractions f of cell i."""
import math, numpy as np, pynitf
from geocal import IgcMsp, Geodetic
rsm = pynitf.NitfFile("rsm_order2.ntf").image_segment[0].rsm
g = rsm.rsm_base; L = np.array(g.line_grid); msp = IgcMsp("rsm_order2.ntf")
x0, dx, y0, dy, z0, dz = g.x_start, g.x_delta, g.y_start, g.y_delta, g.z_start, g.z_delta
def lagw(nodes, t):
    w = []
    for i in nodes:
        v = 1.0
        for j in nodes:
            if j != i: v *= (t - j) / (i - j)
        w.append(v)
    return w
np.set_printoptions(precision=5, suppress=True, linewidth=170)
S = np.array(g.sample_grid)
def run(axis, cell, f, grid, attr):
    nodes = list(range(cell - 2, cell + 4)); A = []; b = []
    n = {"x": L.shape[0], "y": L.shape[1], "z": L.shape[2]}[axis]
    for i1 in range(2, 7):
        for i2 in range(0, 5):
            if axis == "y":
                gp = Geodetic(math.degrees(y0 + (cell + f) * dy), math.degrees(x0 + i1 * dx), z0 + i2 * dz); A.append([grid[i1, k, i2] for k in nodes])
            elif axis == "x":
                gp = Geodetic(math.degrees(y0 + i1 * dy), math.degrees(x0 + (cell + f) * dx), z0 + i2 * dz); A.append([grid[k, i1, i2] for k in nodes])
            else:
                gp = Geodetic(math.degrees(y0 + i1 * dy), math.degrees(x0 + i2 * dx), z0 + (cell + f) * dz); A.append([grid[i2, i1, k] for k in nodes])
            ic = msp.image_coordinate(gp); b.append(getattr(ic, attr))
    A = np.array(A); b = np.array(b); w = np.linalg.lstsq(A, b, rcond=None)[0]
    return nodes, w, float(np.abs(A @ w - b).max())
for axis, cell in (("y", 4), ("x", 4), ("z", 2)):
    for attr, grid in (("line", L), ("sample", S)):
        for f in (0.05, 0.2, 0.35, 0.45, 0.55, 0.7, 0.95):
            if axis == "z" and cell + 3 >= 5: nodes_hi = True
            try:
                nodes, w, r = run(axis, cell, f, grid, attr)
            except IndexError:
                continue
            print(axis, attr, "cell", cell, "f", f, "weights on nodes", nodes, w, "resid %.1e" % r)
