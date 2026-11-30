"""Finding 107 with MSP: does MSP use RSMIDA FULLR/FULLC or the MINR..MAXC
range? Patch them in a copy of iso_geodetic_deg2.ntf (from 0205_isolate.py,
accepted by MSP) and compare MSP's results at interior and edge points."""
import numpy as np
from geocal import IgcMsp, ImageCoordinate, distance
data = open("iso_geodetic_deg2.ntf", "rb").read()
i = data.index(b"RSMIDA") + 11
# RSMIDA: IID 80, EDITION 40, ISID 40, SID 40, STID 40, YEAR 4, MONTH 2, DAY 2, HOUR 2, MINUTE 2, SECOND 9,
# NRG 8, NCG 8, TRG 21, TCG 21, GRNDD 1, XUOR..ZUZR 12*21, V1X..V8Z 24*21, GRPX..GRPZ 3*21, FULLR 8, FULLC 8, MINR 8, MAXR 8, MINC 8, MAXC 8
p = i + 80 + 40 * 4 + 4 + 2 * 4 + 9 + 8 + 8 + 21 + 21 + 1 + 12 * 21 + 24 * 21 + 3 * 21
print("FULLR..MAXC as written:", data[p:p + 48])
def ev(fn):
    m = IgcMsp(fn); out = []
    for ln, smp in ((1000, 1000), (3743, 5615), (3800, 5700)):
        try:
            out.append(m.ground_coordinate_approx_height(ImageCoordinate(ln, smp), 105))
        except Exception as e:  # noqa: BLE001
            out.append(type(e).__name__)
    return out
base = ev("iso_geodetic_deg2.ntf")
for name, field in (("FULLR/FULLC 00000100", b"00000100" * 2 + data[p + 16:p + 48]),
                    ("MAXR/MAXC 00000100", data[p:p + 24] + b"00000100" + data[p + 32:p + 40] + b"00000100")):
    fn = "iso_patch.ntf"
    open(fn, "wb").write(data[:p] + field + data[p + 48:])
    r = ev(fn)
    print(name, ["same" if not isinstance(a, str) and not isinstance(b, str) and distance(a, b) < 1e-6 else f"{a} vs {b}" for a, b in zip(base, r)])
