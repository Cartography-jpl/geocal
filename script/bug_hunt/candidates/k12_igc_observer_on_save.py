"""Candidate K12: OrbitDataImageGroundConnection registers with its orbit
again each time it is saved.

Run: py.sh python candidates/k12_igc_observer_on_save.py

serialize() runs for save and load, and calls orb->add_observer(*this) in
both (orbit_data_image_ground_connection.cc:16); add_observer does not look
for an entry already there (observer.h:164). So each pickle.dumps of the
object adds one more entry to the orbit's observer list, and each later
change of the orbit's parameters notifies the object once per entry (it
recomputes its orbit data each time). Printed: the time of one parameter
update, and the result, before and after 100, 400 and 1000 saves; the results are the
same, the time is not.
"""

import pickle
import time

import geocal
import numpy as np

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
orb = geocal.OrbitOffsetCorrection(geocal.KeplerOrbit(t, t + 1000.0))
orb.insert_position_time_point(t + 10)
cam = geocal.QuaternionCamera(
    geocal.Quaternion_double(1, 0, 0, 0),
    1,
    256,
    2e-3,
    2e-3,
    2.85e3,
    geocal.FrameCoordinate(0, 128),
)
igc = geocal.OrbitDataImageGroundConnection(
    orb, t + 10, cam, geocal.SimpleDem(), geocal.MemoryRasterImage(1, 256), "T"
)
NUPD = 20


def update_time(dx):
    p = np.array(orb.parameter)
    t0 = time.perf_counter()
    for i in range(NUPD):
        p[0] = dx + i * 1e-3
        orb.parameter = p
    el = (time.perf_counter() - t0) / NUPD
    return el, igc.ground_coordinate(geocal.ImageCoordinate(0, 100))


e0, g0 = update_time(5.0)
print(f"before any save: one parameter update takes {e0 * 1e6:9.1f} us", flush=True)
for nsave in (100, 300, 600):
    for _ in range(nsave):
        s = pickle.dumps(igc)
    e1, g1 = update_time(5.0)
    print(
        f"after {nsave:5d} more saves ({len(s)} bytes each): {e1 * 1e6:9.1f} us"
        f"  ({e1 / e0:7.1f} times); ground point moved by {geocal.distance(g0, g1):.2e} m",
        flush=True,
    )
