"""Finding 73: a new VicarRasterImage that is closed before every pixel is
written leaves memory that was never set in the file.

A new file is made, nothing (or one pixel) is written, the file is closed
and read back. The pixels never written should be 0 (or the write should be
refused); they are whatever the tile buffer held.
"""

import geocal
import numpy as np

for typ, nl, ns in (
    ("BYTE", 4, 70000),
    ("BYTE", 10, 10),
    ("HALF", 4, 70000),
    ("REAL", 50, 300),
):
    for one in (False, True):
        f = geocal.VicarRasterImage("f73.img", typ, nl, ns)
        if one:
            f.write(0, 0, 11)
        f.close()
        d = geocal.VicarLiteRasterImage("f73.img").read_double(0, 0, nl, ns).copy()
        d[0, 0] = 0
        print(
            f"{typ} {nl} x {ns}, {'one pixel' if one else 'nothing'} written:"
            f" {np.count_nonzero(d)} of {d.size} pixels are not 0; first: {d.ravel()[:6].tolist()}"
        )
