"""Candidate F190: MapInfo.coordinate_to_index with arrays returns nothing.

Run: py.sh python candidates/f190_map_info_coordinate_to_index_arrays.py
(also py128.sh FILE)

map_info_nb.cc:100 and :107 bind the C++ array forms of
coordinate_to_index as they are, with the two results as arguments
(blitz::Array<double, N>& Pixel_x_index, Pixel_y_index). The blitz caster
passes a view of the numpy array the caller gives, but the C++ function
starts with Pixel_x_index.resize(...) (map_info.h:218, :235), and blitz's
resize always allocates new memory, so what it computes goes into an array
python never sees. The call returns None and the caller's arrays are
unchanged: zeros stay zeros, and an array of the wrong size isn't refused.
index_to_coordinate (the inverse, :68 and :78) returns a tuple instead.
The right answer is the scalar form applied to each element.
"""

import geocal
import numpy as np

mi = geocal.MapInfo(geocal.GeodeticConverter(), 10, 20, 11, 19, 100, 100)
x = np.array([10.1, 10.2, 10.3])
y = np.array([19.9, 19.8, 19.7])
expect = [mi.coordinate_to_index(a, b) for a, b in zip(x, y)]
print("expected (scalar form per element):")
print("  x index", [round(e[0], 6) for e in expect])
print("  y index", [round(e[1], 6) for e in expect])

for label, xo, yo in [
    ("1d, right size", np.zeros(3), np.zeros(3)),
    ("1d, wrong size", np.full(1, -7.0), np.full(1, -7.0)),
]:
    try:
        r = mi.coordinate_to_index(x, y, xo, yo)
        print(f"{label}: returns {r}, x index {xo}, y index {yo}")
    except Exception as e:  # noqa: BLE001
        print(f"{label}: raises {type(e).__name__}: {str(e).splitlines()[0][:120]}")

x2 = x.reshape(1, 3).copy()
y2 = y.reshape(1, 3).copy()
xo = np.zeros((1, 3))
yo = np.zeros((1, 3))
try:
    r = mi.coordinate_to_index(x2, y2, xo, yo)
    print(f"2d: returns {r}, x index {xo}, y index {yo}")
except Exception as e:  # noqa: BLE001
    print(f"2d: raises {type(e).__name__}: {str(e).splitlines()[0][:120]}")
try:
    print(
        "index_to_coordinate, arrays:",
        mi.index_to_coordinate(np.array([0.0, 1.0]), np.array([0.0, 1.0])),
    )
except Exception as e:  # noqa: BLE001
    print(f"index_to_coordinate arrays raises {type(e).__name__}")
