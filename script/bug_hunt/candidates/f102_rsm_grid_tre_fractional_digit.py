"""F102: RsmGrid.tre_string with more fractional digits overflows an int.

Run: py.sh python candidates/f102_rsm_grid_tre_fractional_digit.py

RsmGrid.tre_string writes each grid value as
static_cast<int>(floor((line - refrow) * 10**number_fractional_row_digit + 0.5))
(rsm_grid.cc:744, :755) in a field of total_number_row_digit characters
(default 11). The int holds 2147483647, so with 7 fractional digits a
value more than 214.7 lines above the smallest one doesn't fit (with 5,
21474 lines; with the default 2, 21 million). The field of 11 characters
would hold it (99999999999). The out of range conversion gives -2147483648
here, which is 11 characters, so the size check passes and the TRE is
written with no error.

Printed, for 2 (the default), 5 and 7 fractional digits on an image of
257 lines, and for 2 and 5 on one of 45000 lines (a large pushbroom
image): the largest difference between the grid and the grid read back
from its TRE, in pixels. Expected: about half of the last digit kept
(0.005, 5e-6, 5e-8), or an error from tre_string.
"""

import geocal
import numpy as np

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
conv = geocal.GeodeticRadianConverter()


def make_igc(nl):
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        256,
        2e-3,
        2e-3,
        2.85e3,
        geocal.FrameCoordinate(0, 128),
    )
    tt = geocal.ConstantSpacingTimeTable(t, t + 7.5e-5 * (nl - 1), 7.5e-5)
    ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
    return geocal.IpiImageGroundConnection(
        ipi, geocal.SimpleDem(), geocal.MemoryRasterImage(nl, 256)
    )


for nl, fracs in ((257, (2, 5, 7)), (45000, (2, 5))):
    igc = make_igc(nl)
    for nfrac in fracs:
        g = geocal.RsmGrid(8, 8, 3, False, 11, 11, nfrac, nfrac)
        g.fit(igc, conv, 0.0, 1000.0, 0, nl - 1, 0, 255)
        try:
            s = g.tre_string()
        except RuntimeError as e:
            print(
                f"{nl} lines, {nfrac} fractional digits: tre_string raises",
                str(e).split("\n")[0],
            )
            continue
        g2 = geocal.RsmGrid.read_tre_string(s)
        d = np.abs(g.line_grid - g2.line_grid)
        dl = np.nanmax(d)
        ds = np.nanmax(np.abs(g.sample_grid - g2.sample_grid))
        i = np.unravel_index(np.nanargmax(d), d.shape)
        print(
            f"{nl} lines, {nfrac} fractional digits: grid line"
            f" {np.nanmin(g.line_grid):.2f} to {np.nanmax(g.line_grid):.2f};"
            f" largest difference after the TRE round trip: line {dl:.3g},"
            f" sample {ds:.3g} pixel (expected about {0.5 * 10.0**-nfrac:.1g});"
            f" worst node: {g.line_grid[i]:.4f} written, {g2.line_grid[i]:.4f} read"
        )
