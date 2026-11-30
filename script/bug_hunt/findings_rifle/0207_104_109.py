"""Findings 104 and 109 on rifle, with MSP. Uses rsm_grid.ntf and iso_geodetic_deg2.ntf
written by rsm_fit_msp_compare.py / 0205_isolate.py (run those first, same scratch dir).
104: geocal's single-section RsmGrid read back from its TRE fails everywhere; does MSP?
109: points exactly at the bottom and top of the fitted height range."""
import pynitf, geocal  # noqa: F401
from geocal import IgcMsp, ImageCoordinate, Geodetic
for fn in ("rsm_grid.ntf", "iso_geodetic_deg2.ntf"):
    rsm = pynitf.NitfFile(fn).image_segment[0].rsm
    msp = IgcMsp(fn)
    hmin, hmax = -145.0, 355.0
    print("==", fn, type(rsm.rsm_base).__name__)
    for h in (hmin, hmax):
        ok_g = ok_m = 0
        for ln in (0, 1000, 2000, 3743):
            for smp in (0, 2000, 4000, 5615):
                ic = ImageCoordinate(ln, smp)
                gp = None
                try:
                    gp = msp.ground_coordinate_approx_height(ic, h); ok_m += 1
                except Exception:  # noqa: BLE001
                    pass
                try:
                    if gp is not None:
                        r = rsm.image_coordinate(gp)
                        r = r[0] if isinstance(r, tuple) else r
                        if r.line == r.line:
                            ok_g += 1
                except Exception:  # noqa: BLE001
                    pass
        print(f"  h={h}: MSP forward ok {ok_m}/16, geocal (read back) inverse ok {ok_g}/16")
