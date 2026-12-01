"""Which window does MSP use for an order 2 RSMGGA grid? geocal uses nodes i-1,i,i+1
(shifted inside the grid). Fit a COARSE grid (so interpolation error is big) to the Dallas RPC with
Interpolation_order 1, 2, 3, write each to NITF, and compare MSP with geocal at points between
nodes, split by the fractional position in the cell (<0.5 and >0.5, where windows 'i-1,i,i+1'
and 'centred on nearest node' differ). Usage: BH_PAM=YES py.sh python 0216_order2_window.py RPC.ntf"""
import sys, math
import numpy as np, pynitf
from geocal import (GdalRasterImage, RpcImageGroundConnection, SimpleDem, IgcMsp, ImageCoordinate,
                    distance, Rsm, RsmGrid, GeodeticRadianConverter)
img = GdalRasterImage(sys.argv[1]); rpc = img.rpc
igc = RpcImageGroundConnection(rpc, SimpleDem(), img)
nl, ns = igc.number_line, igc.number_sample
hmin = rpc.height_offset - rpc.height_scale; hmax = rpc.height_offset + rpc.height_scale
res = {}
for order in (1, 2, 3):
    g = RsmGrid(9, 9, 5, False, 8, 8, 2, 2, 1, 1, "", "fake-1", order)
    g.fit(igc, GeodeticRadianConverter(), hmin, hmax, 0, nl, 0, ns, 1e6)
    rsm = Rsm(g, GeodeticRadianConverter()); rsm.fill_in_ground_domain_vertex(igc, hmin, hmax)
    for a in ("min_line", "max_line", "min_sample", "max_sample"):
        setattr(rsm.rsm_id, a, getattr(g, a))
    f = pynitf.NitfFile(); im = pynitf.NitfImageWriteNumpy(9, 10, np.uint8)
    im.subheader.idlvl = 1; im.subheader.iid1 = "t"
    f.image_segment.append(pynitf.NitfImageSegment(im)); f.image_segment[0].rsm = rsm
    fn = f"rsm_order{order}.ntf"; f.write(fn)
    msp = IgcMsp(fn)
    dl = nl / 8.0; ds = ns / 8.0
    worst = {"lo": 0, "hi": 0}; worst_vs_igc = 0
    rng = np.random.default_rng(1)
    for _ in range(300):
        ln = rng.uniform(0.3 * dl, nl - 1.3 * dl); smp = rng.uniform(0.3 * ds, ns - 1.3 * ds)
        h = rng.uniform(hmin, hmax); ic = ImageCoordinate(ln, smp)
        gm = msp.ground_coordinate_approx_height(ic, h); gg = rsm.ground_coordinate_approx_height(ic, h)
        d = distance(gm, gg)
        fr = ((ln / dl) % 1.0)
        worst["lo" if fr < 0.5 else "hi"] = max(worst["lo" if fr < 0.5 else "hi"], d)
        worst_vs_igc = max(worst_vs_igc, distance(gg, rpc.ground_coordinate(ic, h)))
    print(f"order {order}: MSP-geocal max, line frac<0.5: {worst['lo']:.3g} m, >=0.5: {worst['hi']:.3g} m;"
          f" geocal-RPC (interpolation error scale) {worst_vs_igc:.3g} m")
