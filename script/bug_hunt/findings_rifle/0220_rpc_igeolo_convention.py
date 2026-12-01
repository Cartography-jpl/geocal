"""RPC and IGEOLO pixel convention vote (claude_notes/rpc_and_nitf_corner_pixel_convention.md), MSP's vote.
1. Where does MSP put RPC line/sample (0,0)? Compare MSP ground_coordinate_approx_height (IgcMsp passes line,
   sample through unchanged, python/geocal/igc_msp.py and lib/Msp/msp.cc) with geocal's Rpc (centre convention)
   at the same (line, sample), shifted by +/-0.5 px.
2. Does MSP use IGEOLO at all for an RPC NITF? Patch IGEOLO by a large amount and compare.
Usage: BH_PAM=YES py.sh python 0220_rpc_igeolo_convention.py RPC.ntf"""
import sys, math, numpy as np, pynitf
from geocal import GdalRasterImage, IgcMsp, ImageCoordinate, distance
fn = sys.argv[1]
img = GdalRasterImage(fn); rpc = img.rpc
m = IgcMsp(fn); nl, ns = m.number_line, m.number_sample
print("image", nl, ns)
h = rpc.height_offset
for ln, smp in ((0, 0), (nl - 1, ns - 1), (nl / 2, ns / 2)):
    g = m.ground_coordinate_approx_height(ImageCoordinate(ln, smp), h)
    res = {}
    for dl, ds in ((0, 0), (0.5, 0.5), (-0.5, -0.5), (1, 1)):
        res[(dl, ds)] = distance(g, rpc.ground_coordinate(ImageCoordinate(ln + dl, smp + ds), h))
    print(f"MSP at ({ln:.0f},{smp:.0f}) vs geocal RPC at (+dl,+ds): " + ", ".join(f"{k}: {v:.4g} m" for k, v in res.items()))
# inverse: ground point where geocal RPC gives (0,0); what does MSP return?
g0 = rpc.ground_coordinate(ImageCoordinate(0, 0), h)
ic = m.image_coordinate(g0)
print("ground point of geocal RPC (0,0): MSP image_coordinate =", ic.line, ic.sample)
# GSD for scale
a = m.ground_coordinate_approx_height(ImageCoordinate(1000, 1000), h); b = m.ground_coordinate_approx_height(ImageCoordinate(1001, 1000), h)
print("GSD along line %.4f m" % distance(a, b))
# IGEOLO
f = pynitf.NitfFile(fn); sh = f.image_segment[0].subheader
print("ICORDS", repr(sh.icords), "IGEOLO", repr(sh.igeolo))
data = open(fn, "rb").read()
ig = sh.igeolo if isinstance(sh.igeolo, bytes) else str(sh.igeolo).encode()
p = data.index(ig) if ig and ig in data else -1
print("IGEOLO offset in file", p)
if p >= 0:
    # shift the first corner's latitude seconds by a lot (change digits), keep length
    new = bytearray(data); 
    new[p:p + 7] = b"0000000"
    open("igeolo_patch.ntf", "wb").write(bytes(new))
    m2 = IgcMsp("igeolo_patch.ntf")
    g1 = m.ground_coordinate_approx_height(ImageCoordinate(1000, 1000), h)
    g2 = m2.ground_coordinate_approx_height(ImageCoordinate(1000, 1000), h)
    print("MSP result after zeroing the first 7 bytes of IGEOLO: moved", distance(g1, g2), "m")
