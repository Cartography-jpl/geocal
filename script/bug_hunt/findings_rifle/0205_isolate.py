"""Finding 205: which geocal RP RSM does MSP accept? Dallas RPC, varying the
polynomial degree and the ground coordinate system."""
import numpy as np, pynitf
from geocal import (GdalRasterImage, RpcImageGroundConnection, SimpleDem, IgcMsp,
                    ImageCoordinate, distance, Rsm, RsmRationalPolynomial,
                    GeodeticRadianConverter, LocalRcConverter, LocalRcParameter)
fn = "/bigdata/smyth/OlderStuff/20090929-Dallas/POI/DallasLove/rpc_row1350_cam03.ntf"
img = GdalRasterImage(fn); rpc = img.rpc
igc = RpcImageGroundConnection(rpc, SimpleDem(), img)
nl, ns = igc.number_line, igc.number_sample
hmin, hmax = rpc.height_offset - rpc.height_scale, rpc.height_offset + rpc.height_scale
for name, deg, mk in (("geodetic deg1", 1, GeodeticRadianConverter),
                      ("geodetic deg2", 2, GeodeticRadianConverter),
                      ("geodetic deg3", 3, GeodeticRadianConverter),
                      ("localrc deg1", 1, lambda: LocalRcConverter(LocalRcParameter(igc))),
                      ("localrc deg3", 3, lambda: LocalRcConverter(LocalRcParameter(igc)))):
    cc = mk()
    r = RsmRationalPolynomial(deg, deg, deg, deg, deg, deg, deg, deg)
    r.fit(igc, cc, hmin, hmax, 0, nl, 0, ns)
    rsm = Rsm(r, cc); rsm.fill_in_ground_domain_vertex(igc, hmin, hmax)
    f = pynitf.NitfFile()
    im = pynitf.NitfImageWriteNumpy(9, 10, np.uint8); im.subheader.idlvl = 1; im.subheader.iid1 = "Test data"
    f.image_segment.append(pynitf.NitfImageSegment(im)); f.image_segment[0].rsm = rsm
    out = "iso_" + name.replace(" ", "_") + ".ntf"; f.write(out)
    try:
        m = IgcMsp(out)
        ic = ImageCoordinate(1000, 1000)
        d = distance(m.ground_coordinate_approx_height(ic, 105), rsm.ground_coordinate_approx_height(ic, 105))
        print(f"{name}: MSP accepts; geocal-MSP {d:.3g} m")
    except Exception as e:  # noqa: BLE001
        print(f"{name}: MSP refuses: {str(e).strip().splitlines()[0][:100]}")
