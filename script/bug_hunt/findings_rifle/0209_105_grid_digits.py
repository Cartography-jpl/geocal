"""Finding 105 on real data with MSP: RsmGrid fitted to the Dallas RPC
(3744 x 5616) and written with 2 (default) and 7 fractional digits. 7 digits
overflows the int in tre_string for nodes > 214 lines from the reference row.
Compare MSP's and geocal's (in memory, before writing) ground points."""
import numpy as np, pynitf
from geocal import (GdalRasterImage, RpcImageGroundConnection, SimpleDem, IgcMsp,
                    ImageCoordinate, distance, Rsm, RsmGrid, GeodeticRadianConverter)
fn = "/bigdata/smyth/OlderStuff/20090929-Dallas/POI/DallasLove/rpc_row1350_cam03.ntf"
img = GdalRasterImage(fn); rpc = img.rpc
igc = RpcImageGroundConnection(rpc, SimpleDem(), img)
nl, ns = igc.number_line, igc.number_sample
hmin, hmax = rpc.height_offset - rpc.height_scale, rpc.height_offset + rpc.height_scale
for nfrac in (2, 7):
    g = RsmGrid(15, 15, 4)
    g.total_number_row_digit = 11; g.total_number_col_digit = 11
    g.number_fractional_row_digit = nfrac; g.number_fractional_col_digit = nfrac
    g.fit(igc, GeodeticRadianConverter(), hmin, hmax, 0, nl, 0, ns)
    rsm = Rsm(g, GeodeticRadianConverter()); rsm.fill_in_ground_domain_vertex(igc, hmin, hmax)
    for a in ("min_line", "max_line", "min_sample", "max_sample"):
        setattr(rsm.rsm_id, a, getattr(g, a))
    f = pynitf.NitfFile()
    im = pynitf.NitfImageWriteNumpy(9, 10, np.uint8); im.subheader.idlvl = 1; im.subheader.iid1 = "Test data"
    f.image_segment.append(pynitf.NitfImageSegment(im)); f.image_segment[0].rsm = rsm
    out = f"grid_frac{nfrac}.ntf"; f.write(out)
    try:
        m = IgcMsp(out)
    except Exception as e:  # noqa: BLE001
        print(f"{nfrac} digits: MSP refuses: {str(e).strip().splitlines()[0][:100]}"); continue
    dmax = 0
    for ln in np.linspace(100, nl - 100, 7):
        for smp in np.linspace(100, ns - 100, 7):
            ic = ImageCoordinate(ln, smp)
            try:
                dmax = max(dmax, distance(m.ground_coordinate_approx_height(ic, 105),
                                          rsm.ground_coordinate_approx_height(ic, 105)))
            except Exception:  # noqa: BLE001
                dmax = float("inf")
    print(f"{nfrac} digits: MSP reads it; max MSP (written TRE) - geocal (in memory) {dmax:.3g} m")
