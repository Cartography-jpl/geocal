"""Which nodes does MSP use for an order 2 RSMGGA grid? Evaluate the geocal-written grid (order 2,
coarse) in numpy with each candidate window ('left' = nodes i-1,i,i+1 around cell index i; 'near' = 3 nodes
centred on the nearest node), clamped inside the grid, and compare with MSP image_coordinate at ground
points. Run after 0216_order2_window.py (needs rsm_order2.ntf). BH_PAM=YES py.sh python 0217_order2_window_py.py RPC.ntf"""
import sys, math, numpy as np, pynitf
from geocal import IgcMsp, Geodetic, GdalRasterImage, RpcImageGroundConnection, SimpleDem
rsm = pynitf.NitfFile("rsm_order2.ntf").image_segment[0].rsm
g = rsm.rsm_base if hasattr(rsm, "rsm_base") else rsm
L, S = np.array(g.line_grid), np.array(g.sample_grid)
nx, ny, nz = L.shape if L.ndim == 3 else (None,) * 3
print("grid shape", L.shape, "x", g.x_start, g.x_delta, "y", g.y_start, g.y_delta, "z", g.z_start, g.z_delta)
def lag(vals, t):  # vals at 0,1,2 ; t position
    r = 0
    for i in range(len(vals)):
        w = 1.0
        for j in range(len(vals)):
            if j != i: w *= (t - j) / (i - j)
        r = r + vals[i] * w
    return r
def start(i, d, n, mode):
    s = (i - 1) if mode == "l" else i if mode == "r" else ((i + 1 if d >= 0.5 else i) - 1)
    return min(max(s, 0), n - 3)
def ev(A, x, y, z, mode):
    px, py, pz = [(v - s0) / dl for v, s0, dl in ((x, g.x_start, g.x_delta), (y, g.y_start, g.y_delta), (z, g.z_start, g.z_delta))]
    ix, iy, iz = [min(max(int(np.floor(p)), 0), n - 2) for p, n in zip((px, py, pz), A.shape)]
    sx, sy, sz = (start(ix, px - ix, A.shape[0], mode[0]), start(iy, py - iy, A.shape[1], mode[1]), start(iz, pz - iz, A.shape[2], mode[2]))
    # do it cleanly: x, then y, then z
    out_z = []
    for k in range(3):
        out_y = []
        for j in range(3):
            out_y.append(lag([A[sx + i, sy + j, sz + k] for i in range(3)], px - sx))
        out_z.append(lag(out_y, py - sy))
    return lag(out_z, pz - sz)
img = GdalRasterImage(sys.argv[1]); rpc = img.rpc
igc = RpcImageGroundConnection(rpc, SimpleDem(), img)
msp = IgcMsp("rsm_order2.ntf")
rng = np.random.default_rng(2)
import itertools
pos = []
errs = {"".join(c): [] for c in itertools.product("lnr", repeat=3)}  # per axis x,y,z: l = nodes i-1,i,i+1; n = centred on nearest node; r = nodes i,i+1,i+2
hmin = rpc.height_offset - rpc.height_scale; hmax = rpc.height_offset + rpc.height_scale
from geocal import ImageCoordinate
nl, ns = igc.number_line, igc.number_sample
for _ in range(200):
    gp = rpc.ground_coordinate(ImageCoordinate(rng.uniform(0.2 * nl, 0.8 * nl), rng.uniform(0.2 * ns, 0.8 * ns)), rng.uniform(hmin, hmax))
    ic = msp.image_coordinate(gp)
    x, y, z = math.radians(gp.longitude), math.radians(gp.latitude), gp.height_reference_surface
    for m in errs:
        errs[m].append(math.hypot(ev(L, x, y, z, m) - ic.line, ev(S, x, y, z, m) - ic.sample))
    px, py_, pz = [(v - s0) / dl for v, s0, dl in ((x, g.x_start, g.x_delta), (y, g.y_start, g.y_delta), (z, g.z_start, g.z_delta))]
    pos.append((px, py_, pz))
for m, e in errs.items():
    print(m, "max |MSP - numpy| px", max(e), "median", float(np.median(e)))
e = np.array(errs["nln"]); bad = np.argsort(e)[-8:]
for i in bad:
    print("nln err %.3g at node coords x %.2f y %.2f z %.2f ; lll err %.3g" % (e[i], *pos[i], errs["lll"][i]))
print("best combo per point (error < 1e-4 px), by fractional positions fx fy fz:")
keys = list(errs)
for i in range(len(pos)):
    good = [k for k in keys if errs[k][i] < 1e-4]
    fr = tuple(round(p % 1, 2) for p in pos[i])
    print(fr, good if good else "NONE (best %s %.3g)" % min(((k, errs[k][i]) for k in keys), key=lambda t: t[1]))
