"""Candidate K69: MapReprojectedImage picks its averaging from a diagonal
step, which is wrong for a rotated output map.

Run: py.sh python candidates/k69_map_reprojected_rotated_average.py

The constructor (map_reprojected_image.cc:18) maps the input pixels
(nl/2, ns/2) and (nl/2 + 1, ns/2 + 1) into the output map and takes
line_avg = round(1 / |dline|), samp_avg = round(1 / |dsample|). For a map
turned by an angle a, a diagonal step of the input moves cos a - sin a
output lines, which is 0 at 45 degrees (1 / 0, then a cast of inf to int,
undefined) and small near it: the image is then averaged over many input
pixels though input and output have the same pixel size. A rotated map is
what MapInfo.rotated_map (map_info_extension.py:49) makes.

Shown: an input image of 200 x 200 random values on a geodetic map; the
output is the same map rotated about its centre by a, with the same pixel
size. Printed: the averaging chosen (from print(), which shows the
RasterAveraged if there is one), and the rms difference between the value
at the centre region read through MapReprojectedImage with the averaging
it picked and with Line_avg = Sample_avg = 1. Right answer: no averaging
(1 x 1) at every angle, since the pixel sizes are equal.
"""

import math
import re

import geocal
import numpy as np

n = 200
mi = geocal.MapInfo(geocal.GeodeticConverter(), 10.0, 11.0, 10.2, 10.8, n, n)
img = geocal.MemoryRasterImage(mi)
rng = np.random.default_rng(1)
img.write(0, 0, rng.integers(0, 1000, (n, n)).astype(np.int32))
p = np.array(mi.transform)
cx, cy = mi.index_to_coordinate(n / 2, n / 2)
for deg in (0, 20, 40, 44, 45, 46, 60, 90):
    a = math.radians(deg)
    rot = np.array([[math.cos(a), -math.sin(a)], [math.sin(a), math.cos(a)]])
    pm = rot @ np.array([[p[1], p[2]], [p[4], p[5]]])
    # keep the centre at the same place
    off = np.array([cx, cy]) - pm @ np.array([n / 2 + 0.5, n / 2 + 0.5])
    mir = geocal.MapInfo(
        geocal.GeodeticConverter(),
        np.array([off[0], pm[0, 0], pm[0, 1], off[1], pm[1, 0], pm[1, 1]]),
        n,
        n,
    )
    r = geocal.MapReprojectedImage(img, mir)
    r1 = geocal.MapReprojectedImage(img, mir, 1, 1)
    m = re.search(
        r"Number line per pixel:\s*(\d+).*?Number sample per pixel:\s*(\d+)",
        str(r),
        re.DOTALL,
    )
    avg = f"{m.group(1)} x {m.group(2)}" if m else "1 x 1"
    a1 = np.array(
        [
            [r.unchecked_read_double(i, j) for j in range(90, 110)]
            for i in range(90, 110)
        ]
    )
    b1 = np.array(
        [
            [r1.unchecked_read_double(i, j) for j in range(90, 110)]
            for i in range(90, 110)
        ]
    )
    print(
        f"rotation {deg:3d} deg: averaging {avg:>9s}; centre 20 x 20 rms "
        f"difference from no averaging {np.sqrt(np.mean((a1 - b1) ** 2)):7.2f} "
        f"(values 0..999, rms {np.std(b1):.0f})"
    )
print("Right answer: averaging 1 x 1 and difference 0 at every angle")
