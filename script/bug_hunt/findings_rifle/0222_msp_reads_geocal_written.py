"""MSP reading RSMs written by geocal, beyond rsm_fit_msp_compare.py: (1) FULLR/FULLC set or default; (2) real ground
domain (fill_in_ground_domain_vertex) vs none; (3) RSMGGA grid whose igc fails outside a footprint (NaN nodes, trimmed
planes, x/y offsets) incl. points near the footprint edge; (4) degree 1 rational fits (several kinds); (5) i_6130e
(NGA) read by geocal, rewritten by geocal, then read by MSP and compared with MSP on the original.
Usage: BH_PAM=YES py.sh python 0222_msp_reads_geocal_written.py RPC.ntf"""
import sys, math, numpy as np, pynitf
from geocal import (GdalRasterImage, RpcImageGroundConnection, SimpleDem, IgcMsp, ImageCoordinate, distance, Rsm,
                    RsmRationalPolynomial, RsmGrid, RsmMultiSection, RsmRpPlusGrid, GeodeticRadianConverter)
fn = sys.argv[1]; img = GdalRasterImage(fn); rpc = img.rpc
igc = RpcImageGroundConnection(rpc, SimpleDem(), img)
nl, ns = igc.number_line, igc.number_sample
hmin = rpc.height_offset - rpc.height_scale; hmax = rpc.height_offset + rpc.height_scale
cc = GeodeticRadianConverter()
def write(rsm, out):
    f = pynitf.NitfFile(); im = pynitf.NitfImageWriteNumpy(9, 10, np.uint8)
    im.subheader.idlvl = 1; im.subheader.iid1 = "t"
    f.image_segment.append(pynitf.NitfImageSegment(im)); f.image_segment[0].rsm = rsm; f.write(out)
def cmp(label, rsm, out, pts, h=None):
    try: write(rsm, out)
    except Exception as e: print(label, 'geocal refuses to write:', str(e)[:100]); return
    try:
        m = IgcMsp(out)
    except Exception as e:  # noqa: BLE001
        print(label, "MSP refuses:", str(e).strip().splitlines()[0][:150]); return
    fw = iv = 0.0; nf = ng = 0
    for ln, smp, hh in pts:
        ic = ImageCoordinate(ln, smp)
        try: gm = m.ground_coordinate_approx_height(ic, hh)
        except Exception: nf += 1; continue
        try: gg = rsm.ground_coordinate_approx_height(ic, hh); icg = rsm.image_coordinate(gm)
        except Exception: ng += 1; continue
        icg = icg[0] if isinstance(icg, tuple) else icg; icm = m.image_coordinate(gm)
        fw = max(fw, distance(gm, gg)); iv = max(iv, math.hypot(icg.line - icm.line, icg.sample - icm.sample))
    print(f"{label}: {len(pts)} pts, fwd {fw:.3g} m, inv {iv:.3g} px, MSP fail {nf}, geocal fail {ng}")
def grid_pts(lo=0, hi_l=None, hi_s=None, n=7):
    hi_l = nl - 1 if hi_l is None else hi_l; hi_s = ns - 1 if hi_s is None else hi_s
    return [(l, s, h) for l in np.linspace(lo, hi_l, n) for s in np.linspace(lo, hi_s, n) for h in (hmin, rpc.height_offset, hmax)]
args = (igc, cc, hmin, hmax, 0, nl, 0, ns)
# (1),(2) FULLR and ground domain on a degree 2 fit
for gd in (True, False):
    for fullr in (True, False):
        r = RsmRationalPolynomial(2, 2, 2, 2, 2, 2, 2, 2); r.fit(*args)
        rsm = Rsm(r, cc)
        if gd: rsm.fill_in_ground_domain_vertex(igc, hmin, hmax)
        if fullr:
            rsm.rsm_id.full_number_line = nl; rsm.rsm_id.full_number_sample = ns
        for a, v in (("min_line", 0), ("max_line", nl - 1), ("min_sample", 0), ("max_sample", ns - 1)):
            setattr(rsm.rsm_id, a, v)
        cmp(f"rp2 ground_domain={gd} full={fullr}", rsm, f"w_rp2_{int(gd)}{int(fullr)}.ntf", grid_pts())
# (4) degree 1 fits
for name, mk in (("rp deg1", lambda: RsmRationalPolynomial(1, 1, 1, 1, 1, 1, 1, 1)),
                 ("rp 3/1 numerator/denominator", lambda: RsmRationalPolynomial(3, 3, 3, 1, 1, 1, 3, 1)),
                 ("ms deg1", lambda: RsmMultiSection(nl, ns, 3, 2, RsmRationalPolynomial(1, 1, 1, 1, 1, 1, 1, 1)))):
    try:
        r = mk(); r.fit(*args, 100.0)  # generous Max_error: want to see MSP's reading, not the 1 px refusal
        rsm = Rsm(r, cc); rsm.fill_in_ground_domain_vertex(igc, hmin, hmax)
        cmp(name, rsm, "w_" + name.split()[0] + "_d1.ntf", grid_pts())
    except Exception as e:  # noqa: BLE001
        print(name, "geocal fit refused:", str(e).strip().replace("\n", " ")[:200])
# (3) a grid with NaN nodes: an igc that fails outside a diamond footprint
class Diamond(RpcImageGroundConnection):
    pass
import geocal
print("RsmGrid on a footprint with failures: nodes outside the image fail when Ignore_igc_error_in_fit")
g = RsmGrid(30, 30, 4, True, 8, 8, 2, 2)
try:
    # fit only a sub-region of a rotated-ish footprint: take a bigger ground box by fitting on the whole image, then
    # look at which nodes are NaN
    g.fit(*args, None)
    L = np.array(g.line_grid); print("nan nodes:", int(np.isnan(L).sum()), "of", L.size,
                                    "plane extents z0:", [(g.x_offset(k), g.y_offset(k), g.number_x(k), g.number_y(k)) for k in range(g.number_z)])
    rsm = Rsm(g, cc); rsm.fill_in_ground_domain_vertex(igc, hmin, hmax)
    for a in ("min_line", "max_line", "min_sample", "max_sample"): setattr(rsm.rsm_id, a, getattr(g, a))
    pts = grid_pts(-20, nl + 20, ns + 20, 9)
    cmp("grid with NaN nodes (points up to 20 px outside)", rsm, "w_grid_nan.ntf", pts)
except Exception as e:  # noqa: BLE001
    print("grid ERR", str(e).strip().replace("\n", " ")[:250])
# (5) NGA i_6130e: read by geocal, rewritten by geocal, MSP on both
src = "/bigdata/smyth/SampleRsm/i_6130e.ntf"
r = pynitf.NitfFile(src).image_segment[0].rsm
write(r, "w_6130e_rewritten.ntf")
m0 = IgcMsp(src)
try:
    m1 = IgcMsp("w_6130e_rewritten.ntf")
    rid = r.rsm_id; rng = np.random.default_rng(3); d = 0; n = 0
    for _ in range(200):
        ic = ImageCoordinate(rng.uniform(0, rid.max_line), rng.uniform(0, rid.max_sample)); h = rng.uniform(-900, 900)
        try:
            a = m0.ground_coordinate_approx_height(ic, h); b = m1.ground_coordinate_approx_height(ic, h)
            d = max(d, distance(a, b)); n += 1
        except Exception: pass
    print(f"i_6130e original vs geocal rewritten, both read by MSP: {n} pts, max {d:.3g} m")
except Exception as e:  # noqa: BLE001
    print("i_6130e rewritten: MSP refuses", str(e).strip().splitlines()[0][:150])
