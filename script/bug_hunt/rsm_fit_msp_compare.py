#!/usr/bin/env python
"""Phase 10 F12 item 1 (rifle): RSMs fitted and written by geocal, read by MSP.

From a real NITF RPC: fit each RSM kind with geocal (as python/tests/fixtures/
rsm_fixture.py does), write it to a NITF, read it with IgcMsp, and compare MSP
and geocal on a grid with the corners, the last line and sample, and the
bottom and top of the fitted height range. Also geocal's RSM against the RPC.
Usage: BH_PAM=YES py.sh python rsm_fit_msp_compare.py FILE.ntf
"""
import sys, math
import numpy as np
import pynitf
from geocal import (GdalRasterImage, RpcImageGroundConnection, SimpleDem, IgcMsp,
                    ImageCoordinate, distance, Rsm, RsmRationalPolynomial, RsmGrid,
                    RsmMultiSection, RsmRpPlusGrid, GeodeticRadianConverter)

fn = sys.argv[1]
img = GdalRasterImage(fn)
rpc = img.rpc
igc = RpcImageGroundConnection(rpc, SimpleDem(), img)
nl, ns = igc.number_line, igc.number_sample
hmin = rpc.height_offset - rpc.height_scale
hmax = rpc.height_offset + rpc.height_scale
args = (igc, GeodeticRadianConverter(), hmin, hmax, 0, nl, 0, ns)

def kinds():
    """Each kind is fitted on its own: a fit the pole check (D5) refuses is
    reported and the kind goes on with degree 2 (the degree 3 fit of this
    real image has a pole, finding 205)."""
    def rp(d):
        return RsmRationalPolynomial(d, d, d, d, d, d, d, d)
    for d in (3, 2):
        try:
            r = rp(d); r.fit(*args); yield f"rp{d}", r
        except RuntimeError as e:
            print(f"rp{d}: geocal refuses the fit: {str(e)[:110]}")
    g = RsmGrid(35, 35, 4); g.total_number_row_digit = 8; g.total_number_col_digit = 8
    g.fit(*args); yield "grid", g
    for d in (3, 2):
        try:
            m = RsmMultiSection(nl, ns, 3, 2, rp(d)); m.fit(*args)
            yield f"ms_rp{d}", m
        except RuntimeError as e:
            print(f"ms_rp{d}: geocal refuses the fit: {str(e)[:110]}")
    p = RsmRpPlusGrid(RsmRationalPolynomial(2, 2, 2, 1, 1, 1), RsmGrid(10, 10, 3)); p.fit(*args)
    yield "rp_grid", p

for name, base in kinds():
    rsm = Rsm(base, GeodeticRadianConverter())
    rsm.fill_in_ground_domain_vertex(igc, hmin, hmax)
    if name == "grid":
        for a in ("min_line", "max_line", "min_sample", "max_sample"):
            setattr(rsm.rsm_id, a, getattr(base, a))
    f = pynitf.NitfFile()
    im = pynitf.NitfImageWriteNumpy(9, 10, np.uint8)
    im.subheader.idlvl = 1
    im.subheader.iid1 = "Test data"
    f.image_segment.append(pynitf.NitfImageSegment(im))
    f.image_segment[0].rsm = rsm
    out = f"rsm_{name}.ntf"
    f.write(out)
    try:
        msp = IgcMsp(out)
    except Exception as e:  # noqa: BLE001
        print(f"{name}: MSP refuses it: {str(e).strip()[:150]}")
        continue
    fwd = inv = rpcd = 0.0; worst = None; fail = gfail = 0
    for h in (hmin, (hmin + hmax) / 2, hmax):
        for ln in sorted(set([0, nl - 1, *np.linspace(0, nl - 1, 6)])):
            for smp in sorted(set([0, ns - 1, *np.linspace(0, ns - 1, 6)])):
                ic = ImageCoordinate(ln, smp)
                try:
                    gm = msp.ground_coordinate_approx_height(ic, h)
                except Exception:  # noqa: BLE001
                    fail += 1; continue
                try:
                    gg = rsm.ground_coordinate_approx_height(ic, h)
                    icg = rsm.image_coordinate(gm)
                    icg = icg[0] if isinstance(icg, tuple) else icg
                except Exception:  # noqa: BLE001
                    gfail += 1; continue
                icm = msp.image_coordinate(gm)
                d = distance(gm, gg)
                if d > fwd:
                    fwd, worst = d, (int(ln), int(smp), round(h))
                inv = max(inv, math.hypot(icg.line - icm.line, icg.sample - icm.sample))
                rpcd = max(rpcd, distance(gg, rpc.ground_coordinate(ic, h)))
    print(f"{name}: max geocal-MSP fwd {fwd:.3g} m at {worst}, inv {inv:.3g} px; "
          f"geocal-RPC {rpcd:.3g} m; MSP failures {fail}, geocal failures {gfail}")
