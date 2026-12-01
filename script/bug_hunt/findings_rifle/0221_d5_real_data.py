"""D5 on real data: (a) the pole check (Rsm.check_zero_crossing) on the RSMs of NGA's samples and on MSP's own
RSM fit (IgcMsp.generate_rsm of the Dallas RPC); (b) geocal fits (Rpc.generate_rpc with the 1 px default,
RsmRationalPolynomial/Grid/MultiSection fit with the default Max_error) to real image ground connections
(the Dallas RPC; NGA sample RSMs as igc). A refusal is a finding. Usage: BH_PAM=YES py.sh python 0221_d5_real_data.py RPC.ntf"""
import sys, os, traceback, numpy as np, pynitf
from geocal import (GdalRasterImage, RpcImageGroundConnection, SimpleDem, IgcMsp, Rpc, Rsm, RsmRationalPolynomial,
                    RsmGrid, RsmMultiSection, MemoryRasterImage, GeodeticRadianConverter, RsmImageGroundConnection)
SRC = "/bigdata/smyth/SampleRsm"
print("== (a) pole check on real RSMs")
for c in "abcdefg":
    fn = f"{SRC}/i_6130{c}.ntf"
    try:
        rsm = pynitf.NitfFile(fn).image_segment[0].rsm
        print(c, type(rsm.rsm_base).__name__, "check_zero_crossing (True = pole):", rsm.check_zero_crossing())
    except Exception as e:  # noqa: BLE001
        print(c, "ERROR", str(e)[:120])
img = GdalRasterImage(sys.argv[1]); rpc = img.rpc
igc = RpcImageGroundConnection(rpc, SimpleDem(), img)
hmin = rpc.height_offset - rpc.height_scale; hmax = rpc.height_offset + rpc.height_scale
try:
    m = IgcMsp(sys.argv[1])
    rsm = m.generate_rsm()
    print("MSP generate_rsm of Dallas RPC ->", type(rsm.rsm_base).__name__, "pole:", rsm.check_zero_crossing())
except Exception as e:  # noqa: BLE001
    print("MSP generate_rsm ERROR", str(e)[:200])
print("== (b) geocal fits, defaults")
def tryit(name, f):
    try:
        r = f(); print(name, "OK", r if r is not None else ""); return r
    except Exception as e:  # noqa: BLE001
        print(name, "REFUSED/ERROR:", str(e).strip().replace("\n", " ")[:250])
nl, ns = igc.number_line, igc.number_sample
tryit("Rpc.generate_rpc(Dallas RPC igc)", lambda: Rpc.generate_rpc(igc, hmin, hmax).error_bias)
# NGA sample RSMs as the igc to fit: height range from the ground domain vertices (z of RSM's converter)
for c in "abcefg":
    try:
        r = pynitf.NitfFile(f"{SRC}/i_6130{c}.ntf").image_segment[0].rsm
        rid = r.rsm_id
        gi = RsmImageGroundConnection(r, SimpleDem(0.0), MemoryRasterImage(rid.max_line + 1, rid.max_sample + 1))
        hs = [g.height_reference_surface for g in rid.ground_domain_vertex]
        print(c, "ground domain z range", min(hs), max(hs), "image", rid.min_line, rid.max_line, rid.min_sample, rid.max_sample)
        z0, z1 = float(min(hs)), float(max(hs))
        nl_, ns_ = rid.max_line + 1, rid.max_sample + 1
        args = (gi, GeodeticRadianConverter(), z0, z1, rid.min_line, nl_, rid.min_sample, ns_)
        tryit(f"{c}: Rpc.generate_rpc", lambda: Rpc.generate_rpc(gi, z0, z1).error_bias)
        rp = RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3); tryit(f"{c}: RsmRationalPolynomial deg3 fit", lambda: rp.fit(*args))
        rp = RsmRationalPolynomial(2, 2, 2, 2, 2, 2, 2, 2); tryit(f"{c}: RsmRationalPolynomial deg2 fit", lambda: rp.fit(*args))
        g = RsmGrid(15, 15, 4); tryit(f"{c}: RsmGrid fit", lambda: g.fit(*args))
    except Exception as e:  # noqa: BLE001
        print(c, "ERROR", str(e).strip().replace("\n", " ")[:200])
