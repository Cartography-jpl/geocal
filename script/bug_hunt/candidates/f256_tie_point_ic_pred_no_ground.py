"""Candidate F256: TiePoint.ic_pred and ic_diff of a tie point that has
no ground location yet ends the process (an assertion in the build, a
segmentation fault without assertions).

Run: py.sh python candidates/f256_tie_point_ic_pred_no_ground.py
(also py128.sh FILE)

TiePoint::ic_pred dereferences ground_location() for each image with a
coordinate (tie_point.cc:155: `Igccol.image_coordinate(i,
*ground_location())`) with no check. A tie point has no ground location
until one is set (the copy constructor says so, :41; print and data_array
handle it with "None" and NaN). (ic_pred(None) is refused by the binding's
argument check: not a bug.)

Each call runs in a subprocess. "set" is the control, with a ground
location.
"""

import os
import subprocess
import sys

CHILD = r"""
import os, sys
import geocal
d = os.path.join(os.environ["BH_REPO"], "unit_test_data", "Stereo")
dem = geocal.SimpleDem(1291)
igc1 = geocal.VicarImageGroundConnection(os.path.join(d, "10MAY21-1.img"), dem)
igc2 = geocal.VicarImageGroundConnection(os.path.join(d, "10MAY21-2.img"), dem)
igccol = geocal.IgcArray([igc1, igc2])
tp = geocal.TiePoint(2)
tp.image_coordinate(0, geocal.ImageCoordinate(550, 550))
tp.image_coordinate(1, geocal.ImageCoordinate(553.659, 553.99))
case = sys.argv[1]
print("data_array of it:", geocal.TiePointCollection([tp]).data_array(None)[0, :5],
      flush=True)
if case == "set":
    tp.ground_location = igc1.ground_coordinate(geocal.ImageCoordinate(550, 550))
    print("ic_pred:", tp.ic_pred(igccol).tolist())
elif case == "unset":
    print("calling ic_pred with no ground location", flush=True)
    print("ic_pred:", tp.ic_pred(igccol).tolist())
elif case == "diff_unset":
    print("calling ic_diff with no ground location", flush=True)
    print("ic_diff:", tp.ic_diff(igccol).tolist())
else:
    print("calling ic_pred(None)", flush=True)
    print("ic_pred:", tp.ic_pred(None))
"""

for case in ("set", "unset", "diff_unset", "none"):
    r = subprocess.run(
        [sys.executable, "-c", CHILD, case],
        check=False,
        capture_output=True,
        text=True,
        env=os.environ,
    )
    out = "\n".join(
        "  " + x for x in (r.stdout + r.stderr).splitlines() if "RDRND" not in x
    )
    print(f"{case}: exit {r.returncode}\n{out[-600:]}")
print("expected: an exception (no ground location; Igccol can't be None)")
