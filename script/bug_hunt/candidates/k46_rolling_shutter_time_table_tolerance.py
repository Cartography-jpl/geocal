"""Candidate K46: IgcRollingShutter's time_table setter keeps the old
time tolerance.

Run: py.sh python candidates/k46_rolling_shutter_time_table_tolerance.py

initialize sets time_tolerance_ to 0.01 of the time between the first two
lines of the time table (igc_rolling_shutter.cc:69), the stopping
tolerance of the root finder in image_coordinate (:280). The time_table
setter (igc_rolling_shutter.h:192) replaces the table and doesn't
recompute it. With a new table whose lines are 100 times closer, the
tolerance is a whole line. The contract: image_coordinate to about 0.01
line, as for a connection made with the new table.

Printed: the largest line error of image_coordinate(ground_coordinate(ic))
over 20 points, for a connection made with the 1e-5 s table, and for ones
made with a 1e-3, 0.1 and 1 s table and then given the 1e-5 s table; and, as a
control, the same after pickling (the archive keeps the tolerance too).
"""

import pickle

import geocal
import numpy as np

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
cam = geocal.QuaternionCamera(
    geocal.Quaternion_double(1, 0, 0, 0),
    1024,
    1024,
    2e-3,
    2e-3,
    2.85e3,
    geocal.FrameCoordinate(512, 512),
)


def tt_of(tspace):
    return geocal.RollingShutterConstantTimeTable(t, t + 1024 * tspace, tspace)


def make(tspace):
    return geocal.IgcRollingShutter(
        geocal.KeplerOrbit(t - 100, t + 2000),
        tt_of(tspace),
        cam,
        geocal.SimpleDem(),
        geocal.MemoryRasterImage(1024, 1024),
        geocal.IgcRollingShutter.ROLL_LINE_DIRECTION,
        "test",
    )


def worst(igc):
    w = 0.0
    rng = np.random.default_rng(1)
    for _ in range(20):
        ic = geocal.ImageCoordinate(rng.uniform(10, 1010), rng.uniform(10, 1010))
        ic2 = igc.image_coordinate(igc.ground_coordinate(ic))
        w = max(w, abs(ic2.line - ic.line), abs(ic2.sample - ic.sample))
    return w


fresh = make(1e-5)
print(
    f"made with the 1e-5 s table:                 largest error {worst(fresh):.4f} line"
)
for old in (1e-3, 1e-1, 1.0):
    changed = make(old)
    changed.time_table = tt_of(1e-5)
    print(
        f"{old:g} s table, then time_table = 1e-5 s one: largest error"
        f" {worst(changed):.4f} line"
    )
again = pickle.loads(pickle.dumps(changed))
print(
    f"the same after a pickle round trip:         largest error {worst(again):.4f} line"
)
