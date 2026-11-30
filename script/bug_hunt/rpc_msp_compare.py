#!/usr/bin/env python
"""Phase 10 F12 item 1 (rifle): real NITF RPCs, geocal against MSP.

For each file: geocal's Rpc (GdalRasterImage(fn).rpc) and MSP (IgcMsp(fn)), on a
grid that includes the corners and the last line and sample, at the bottom,
middle and top of the RPC's height range (height_offset -/+ height_scale).
Forward: ground_coordinate_approx_height (m); inverse: image_coordinate of
MSP's ground point (pixel). Prints the maxima per file.

Usage: py.sh python rpc_msp_compare.py FILE.ntf ...
"""
import sys, math
import numpy as np
from geocal import GdalRasterImage, IgcMsp, ImageCoordinate, distance, SimpleDem

def run(fn):
    img = GdalRasterImage(fn)
    rpc = img.rpc
    nl, ns = img.number_line, img.number_sample
    msp = IgcMsp(fn)
    hs = (rpc.height_offset - rpc.height_scale, rpc.height_offset,
          rpc.height_offset + rpc.height_scale)
    lines = sorted(set([0, nl - 1, *np.linspace(0, nl - 1, 6)]))
    smps = sorted(set([0, ns - 1, *np.linspace(0, ns - 1, 6)]))
    fwd = inv = 0.0; worst = None; fail = 0
    for h in hs:
        for ln in lines:
            for smp in smps:
                ic = ImageCoordinate(ln, smp)
                try:
                    gm = msp.ground_coordinate_approx_height(ic, h)
                    gg = rpc.ground_coordinate(ic, h)
                    d = distance(gm, gg)
                    icg = rpc.image_coordinate(gm)
                    icm = msp.image_coordinate(gm)
                    p = math.hypot(icg.line - icm.line, icg.sample - icm.sample)
                except Exception as e:  # noqa: BLE001
                    fail += 1
                    continue
                if d > fwd:
                    fwd, worst = d, (ln, smp, h)
                inv = max(inv, p)
    print(f"{fn}: {nl}x{ns}, h {hs[0]:.0f}..{hs[2]:.0f}: max fwd {fwd:.3g} m at {worst}, "
          f"max inv {inv:.3g} px, failures {fail}")

for fn in sys.argv[1:]:
    try:
        run(fn)
    except Exception as e:  # noqa: BLE001
        print(f"{fn}: {type(e).__name__}: {str(e)[:200]}")
