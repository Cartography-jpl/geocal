"""F10.3 on rifle: NGA's own multi-section RSM (i_6130c, i_6130g), which MSP
reads, read by geocal and written back with geocal. Does MSP read geocal's copy,
and does it give the same numbers as the original?"""
import numpy as np, pynitf, geocal
from geocal import IgcMsp, ImageCoordinate, distance
for x in "cg":
    src = f"/bigdata/smyth/SampleRsm/i_6130{x}.ntf"
    f = pynitf.NitfFile(src)
    rsm = f.image_segment[0].rsm
    out = pynitf.NitfFile()
    img = pynitf.NitfImageWriteNumpy(16, 16, np.uint8)
    img.subheader.idlvl = 1
    img.subheader.iid1 = "Test data"
    out.image_segment.append(pynitf.NitfImageSegment(img))
    out.image_segment[0].rsm = rsm
    fn = f"rewrite_{x}.ntf"
    out.write(fn)
    try:
        m0 = IgcMsp(src)
        m1 = IgcMsp(fn)
    except Exception as e:
        print(x, "MSP refuses geocal's rewrite:", e)
        continue
    dmax = 0
    for ln in np.linspace(0, 9000, 7):
        for smp in np.linspace(0, 9000, 7):
            ic = ImageCoordinate(ln, smp)
            dmax = max(dmax, distance(m0.ground_coordinate_approx_height(ic, 0),
                                      m1.ground_coordinate_approx_height(ic, 0)))
    print(x, "MSP reads geocal's rewrite; max diff from the original", dmax, "m")
