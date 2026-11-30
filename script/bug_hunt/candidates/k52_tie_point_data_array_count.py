"""Candidate K52: TiePointCollection.data_array takes the image count from
the first tie point.

Run: py.sh python candidates/k52_tie_point_data_array_count.py

data_array (tie_point.cc:412) sizes its columns from
(*this)[0]->number_image() and then reads tp->image_coordinate(ii) for
ii < that count from every tie point. data_frame (tie_point_extension.py:480)
builds its header the same way. Tie points of one collection normally have
the same number of images; the question is what happens when they don't
(a collection appended from two runs, or a tie point made with the wrong
count): an error, NaN, or data lost or read out of range.

Printed: data_array's shape and rows for [TiePoint(3), TiePoint(2)] and
[TiePoint(2), TiePoint(3)], each tie point with every image coordinate set.
Each case in a subprocess.
"""

import subprocess
import sys

CODE = """
import numpy as np
import geocal
np.set_printoptions(linewidth=200)
tps = geocal.TiePointCollection()
for tid, n in enumerate(ORDER):
    tp = geocal.TiePoint(n)
    tp.id = tid + 1
    for i in range(n):
        tp.image_coordinate(i, geocal.ImageCoordinate(10 * (tid + 1) + i, 100 + i), 0.5, 0.5)
    tps.append(tp)
a = np.array(tps.data_array(None))
print("  shape", a.shape)
for row in a:
    print("  ", row)
"""

for order in ((3, 2), (2, 3)):
    p = subprocess.run(
        [sys.executable, "-c", CODE.replace("ORDER", str(order))],
        capture_output=True,
        text=True,
        check=False,
    )
    out = [ln for ln in (p.stdout + p.stderr).splitlines() if "RDRND" not in ln]
    print(f"--- tie points with {order} images (exit status {p.returncode})")
    print("\n".join(out[-6:]))
