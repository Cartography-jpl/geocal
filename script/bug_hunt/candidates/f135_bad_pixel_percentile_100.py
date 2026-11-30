"""F135: linear_gradient_bad_pixel_detection with a percentile of 100.

Run: py.sh python candidates/f135_bad_pixel_percentile_100.py

The function checks 0 <= Percentile <= 100 (misc_array_function.cc:197), then
takes element round(size * Percentile / 100) of the sorted differences and
checks it is < size (:227 to :232): at 100 (and anything that rounds to the
size) the index is one past the end, so a value the first check accepts is
refused. The python reference implementation (np.percentile) accepts 100: the
threshold is then twice the largest difference and nothing is bad. Printed:
what the C++ function and the python reference return for a 40 x 50 image
with three bad pixels.
"""

import contextlib
import io

import geocal
import numpy as np

r = np.random.default_rng(1)
img = r.normal(1000, 5, (40, 50))
for ln, sm in ((5, 7), (20, 20), (33, 41)):
    img[ln, sm] += 500
det = geocal.LinearGradientBadPixelDetection
for p in (90.0, 99.0, 99.97, 99.98, 100.0):
    d = det(percentile=p)
    with contextlib.redirect_stdout(io.StringIO()):
        ref = d._bad_pixel_detection_python(img)
    try:
        res = geocal.linear_gradient_bad_pixel_detection(img, 7, p)
        txt = f"{res.sum()} bad pixels" + (
            "" if np.array_equal(res, ref) else "   (differs from the reference)"
        )
    except RuntimeError as e:
        txt = "raises: " + str(e).split("\n")[0][:80] + "   WRONG"
    print(f"percentile {p:6.2f}: python reference {ref.sum()} bad pixels; C++ {txt}")
