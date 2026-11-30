"""Finding 206: geocal writes RSMGGA INTORD = 1 (rsm_grid.cc:695) but evaluates
its grid with Lagrange cubic interpolation (rsm_grid.cc:213). Patch INTORD in a
copy of rsm_grid.ntf (from rsm_fit_msp_compare.py) and compare MSP with geocal.
The INTORD byte: TRE data offset 80 (IID) + 40 (EDITION) + 3 + 3 + 21 + 21."""
import shutil, numpy as np, pynitf
from geocal import IgcMsp, ImageCoordinate, distance
rsm = pynitf.NitfFile("rsm_grid.ntf").image_segment[0].rsm
data = open("rsm_grid.ntf", "rb").read()
p = data.index(b"RSMGGA") + 6 + 5 + 80 + 40 + 3 + 3 + 21 + 21
print("INTORD as written:", data[p:p + 1])
for v in (b"1", b"2", b"3"):
    fn = f"rsm_grid_intord{v.decode()}.ntf"
    open(fn, "wb").write(data[:p] + v + data[p + 1:])
    try:
        m = IgcMsp(fn)
    except Exception as e:  # noqa: BLE001
        print(v, "MSP refuses:", str(e).strip().splitlines()[0][:80]); continue
    d = 0
    for ln in np.linspace(100, 3643, 7):
        for smp in np.linspace(100, 5515, 7):
            ic = ImageCoordinate(ln, smp)
            d = max(d, distance(m.ground_coordinate_approx_height(ic, 105), rsm.ground_coordinate_approx_height(ic, 105)))
    print(f"INTORD {v.decode()}: max MSP - geocal {d:.3g} m")
