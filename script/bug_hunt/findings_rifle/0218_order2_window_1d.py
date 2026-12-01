"""One axis at a time: ground points with y,z exactly on nodes (and also x,z on nodes), the other coordinate
sweeping a cell. Compare MSP image_coordinate with the order 2 grid of rsm_order2.ntf (from 0216) evaluated with
window l (nodes i-1,i,i+1) / n (centred on nearest node) / r (i,i+1,i+2), for several cells incl. the edges.
Note MSP's line/sample at a node is the node value; the grid x is longitude, y is latitude (radians), z height."""
import math, numpy as np, pynitf
from geocal import IgcMsp, Geodetic
rsm = pynitf.NitfFile("rsm_order2.ntf").image_segment[0].rsm
g = rsm.rsm_base if hasattr(rsm, "rsm_base") else rsm
L = np.array(g.line_grid); msp = IgcMsp("rsm_order2.ntf")
x0, dx, y0, dy, z0, dz = g.x_start, g.x_delta, g.y_start, g.y_delta, g.z_start, g.z_delta
def lag(v, t):
    r = 0.0
    for i in range(len(v)):
        w = 1.0
        for j in range(len(v)):
            if j != i: w *= (t - j) / (i - j)
        r += v[i] * w
    return r
def win(i, d, n, m):
    if isinstance(m, int): return min(max(i + m, 0), n - 3)
    s = {"l": i - 1, "r": i, "n": (i + 1 if d >= 0.5 else i) - 1, "m": (i - 1 if d >= 0.5 else i - 2)}[m]
    return min(max(s, 0), n - 3)
def ev(axis, idx, p, m):
    n = L.shape[axis]; i = min(max(int(np.floor(p)), 0), n - 2); s = win(i, p - i, n, m)
    v = [L[(s + c, *idx) if axis == 0 else (idx[0], s + c, idx[1]) if axis == 1 else (idx[0], idx[1], s + c)] for c in range(3)]
    return lag(v, p - s)
def point(px, py, pz):
    return Geodetic(math.degrees(y0 + py * dy), math.degrees(x0 + px * dx), z0 + pz * dz)
S = np.array(g.sample_grid)
import collections
for axis, name in ((0, "x(lon)"), (1, "y(lat)"), (2, "z(h)")):
    n = L.shape[axis]
    tally = collections.Counter(); undecided = 0
    for cell in range(n - 1):
        for f in (0.1, 0.3, 0.45, 0.55, 0.7, 0.9):
            for oth in ((2, 2), (4, 3), (6, 1)):
                p = cell + f
                idx = {0: (oth[0], oth[1] % 5), 1: (oth[0], oth[1] % 5), 2: (oth[0], oth[1])}[axis]
                coords = {0: (p, idx[0], idx[1]), 1: (idx[0], p, idx[1]), 2: (idx[0], idx[1], p)}[axis]
                try:
                    ic = msp.image_coordinate(point(*coords))
                except Exception:  # noqa: BLE001
                    continue
                if not (0 <= ic.line < 3744 and 0 <= ic.sample < 5616):
                    continue
                def evA(A, m):
                    i = min(max(int(np.floor(p)), 0), n - 2); s0 = win(i, p - i, n, m)
                    v = [A[tuple(c for c in {0: (s0 + k, idx[0], idx[1]), 1: (idx[0], s0 + k, idx[1]), 2: (idx[0], idx[1], s0 + k)}[axis])] for k in range(3)]
                    return lag(v, p - s0)
                e = {m: math.hypot(evA(L, m) - ic.line, evA(S, m) - ic.sample) for m in "lnrm"}
                if max(e.values()) - min(e.values()) < 1e-3:
                    undecided += 1; continue
                if False: print("   y cell", cell, f, oth, {m: round(x, 5) for m, x in e.items()})
                tally["".join(m for m in "lnrm" if e[m] < 2e-4) or "none"] += 1
    print(axis, name, "nodes", n, "points where windows differ >1e-3 px:", dict(tally), "undecided (windows agree):", undecided)

print("explicit start offsets (start = i + off, i = floor cell): per axis, fraction < 0.5 and >= 0.5, which offsets match (<2e-4 px) ")
for axis, name in ((0, "x"), (1, "y"), (2, "z")):
    n = L.shape[axis]
    for half, fs in (("f<0.5", (0.1, 0.3, 0.45)), ("f>=0.5", (0.55, 0.7, 0.9))):
        cnt = collections.Counter(); tot = 0
        for cell in range(2, n - 3):          # interior cells only (no clamping)
            for f in fs:
                for oth in ((2, 2), (4, 3), (6, 1)):
                    p = cell + f
                    idx = {0: (oth[0], oth[1] % 5), 1: (oth[0], oth[1] % 5), 2: (oth[0], oth[1])}[axis]
                    coords = {0: (p, idx[0], idx[1]), 1: (idx[0], p, idx[1]), 2: (idx[0], idx[1], p)}[axis]
                    ic = msp.image_coordinate(point(*coords)); tot += 1
                    for off in (-2, -1, 0):
                        def evA(A):
                            s0 = cell + off
                            v = [A[{0: (s0 + k, idx[0], idx[1]), 1: (idx[0], s0 + k, idx[1]), 2: (idx[0], idx[1], s0 + k)}[axis]] for k in range(3)]
                            return lag(v, p - s0)
                        if math.hypot(evA(L) - ic.line, evA(S) - ic.sample) < 2e-4: cnt[off] += 1
        print(name, half, "points", tot, "matches per offset", dict(cnt))
