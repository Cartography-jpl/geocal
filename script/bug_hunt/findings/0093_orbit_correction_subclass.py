"""Finding 93: a python subclass of OrbitCorrection can't be given its orbit.

Run: py.sh python findings/0093_orbit_correction_subclass.py   (and py128.sh)

OrbitCorrection is made to be subclassed in python (it has a trampoline;
a director in 1.28). C++ has OrbitCorrection(Orb_uncorr) and a default
constructor; 1.28 exposed both, 2.0 binds only the default one
(orbit_correction_nb.cc: abstract_init<>(c)), and orbit_uncorrected has no
setter. So the subclass has no uncorrected orbit to correct.
"""

import os
import sys

if os.environ.get("BH_VERSION") == "1.28":
    import geocal_swig as geocal
else:
    import geocal

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
orb = geocal.KeplerOrbit(t - 100, t + 100)


class MyCorrection(geocal.OrbitCorrection):
    def __init__(self, o):
        super().__init__(o)


try:
    c = MyCorrection(orb)
    print("constructed with the uncorrected orbit:", c.orbit_uncorrected is not None)
    print("min_time", c.min_time)
except TypeError as e:
    print("TypeError:", " ".join(str(e).split())[:200])


class MyCorrection2(geocal.OrbitCorrection):
    def __init__(self):
        super().__init__()


c = MyCorrection2()
print("default constructed; orbit_uncorrected:", c.orbit_uncorrected)
try:
    c.orbit_uncorrected = orb
    print("set afterwards")
except AttributeError as e:
    print("orbit_uncorrected can't be set:", e)
sys.stdout.flush()
