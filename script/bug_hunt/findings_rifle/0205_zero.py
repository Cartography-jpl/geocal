"""Finding 205: does the degree 3 fit MSP refuses have a denominator zero
crossing (geocal's own check), and how large are its coefficients?"""
import numpy as np
from geocal import (GdalRasterImage, RpcImageGroundConnection, SimpleDem,
                    RsmRationalPolynomial, GeodeticRadianConverter)
fn = "/bigdata/smyth/OlderStuff/20090929-Dallas/POI/DallasLove/rpc_row1350_cam03.ntf"
img = GdalRasterImage(fn); rpc = img.rpc
igc = RpcImageGroundConnection(rpc, SimpleDem(), img)
hmin, hmax = rpc.height_offset - rpc.height_scale, rpc.height_offset + rpc.height_scale
for deg in (2, 3):
    r = RsmRationalPolynomial(deg, deg, deg, deg, deg, deg, deg, deg)
    r.fit(igc, GeodeticRadianConverter(), hmin, hmax, 0, igc.number_line, 0, igc.number_sample)
    for nm in ("line_denominator", "sample_denominator", "line_numerator"):
        c = np.asarray(getattr(r, nm).coefficient)
        print(f"deg {deg} {nm}: max |coef| {np.abs(c).max():.3g}, sum |coef except const| {np.abs(c).sum() - abs(c.flat[0]):.3g}")
    print(f"deg {deg}: geocal check_zero_crossing {r.check_zero_crossing()}")
