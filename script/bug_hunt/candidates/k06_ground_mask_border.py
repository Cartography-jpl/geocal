"""Candidate K6: GroundMaskImage.mask in the border half pixel.

Run: py.sh python candidates/k06_ground_mask_border.py

"For any point, we look at the four neighboring pixels ... If we are outside
of the RasterImage" the answer is the Outside_is_masked flag (default false).
The code (ground_mask_image.cc:27) needs all four neighbours, so a point in
the outer half pixel of the image, and one at the centre of a last row or
column pixel, counts as outside. The image here is all mask value: every
point on it is in a masked pixel. Printed: mask() along the diagonal, for
both settings of the flag; "inside image" is -0.5 <= coordinate < n - 0.5.
"""

import geocal
import numpy as np

N = 10
mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 20.0, 10.01, 19.99, N, N)
img = geocal.MemoryRasterImage(mi)
img.write(0, 0, np.zeros((N, N), dtype=np.int32))
m_def = geocal.GroundMaskImage(img, 0)
m_out = geocal.GroundMaskImage(img, 0, True)
print("coordinate  inside image  mask(outside not masked)  mask(outside masked)")
nwrong = 0
pts = (
    -0.7,
    -0.5,
    -0.3,
    0.0,
    0.3,
    N - 2.0,
    N - 1.5,
    N - 1.001,
    N - 1.0,
    N - 0.7,
    N - 0.4,
)
for c in pts:
    gc = mi.ground_coordinate(c, c)
    ic = img.coordinate(gc)
    inside = -0.5 <= c < N - 0.5
    a, b = m_def.mask(gc), m_out.mask(gc)
    nwrong += inside and not a
    print(
        f"{c:9.3f} ({ic.line:7.4f})  {inside!s:5}        {a!s:5}                    {b!s:5}"
    )
print("points inside the all masked image reported as not masked:", nwrong)
print(
    "region_masked over pixels 0..1 with a corner at -0.3:",
    m_def.region_masked(mi.ground_coordinate(-0.3, -0.3), mi.ground_coordinate(1, 1)),
    " and with the corner at 0:",
    m_def.region_masked(mi.ground_coordinate(0, 0), mi.ground_coordinate(1, 1)),
)
print(
    "region_masked over the last pixels, corner at n-1:",
    m_def.region_masked(
        mi.ground_coordinate(N - 2, N - 2), mi.ground_coordinate(N - 1, N - 1)
    ),
    " corner at n-0.7:",
    m_def.region_masked(
        mi.ground_coordinate(N - 2, N - 2), mi.ground_coordinate(N - 0.7, N - 0.7)
    ),
)
print(
    "region_masked over pixels 1..8 (interior):",
    m_def.region_masked(mi.ground_coordinate(1, 1), mi.ground_coordinate(N - 2, N - 2)),
)
ic = img.coordinate(mi.ground_coordinate(0, 0))
print(
    f"coordinate of the centre of pixel (0, 0) as mask() sees it: {ic.line!r}, {ic.sample!r}"
)
