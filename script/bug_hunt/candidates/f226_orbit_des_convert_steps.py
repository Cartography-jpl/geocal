"""Candidate F226: OrbitDes.convert_to_cf / convert_to_ci fail when the
attitude DES has samples outside the position DES's range, e.g. both made
from one orbit with different time steps.

Run: py.sh python candidates/f226_orbit_des_convert_steps.py

AttCsattb::convert_cf_and_ci (orbit_des.cc:777) calls orb.orbit_data(t) at
every attitude sample time, and PosCsephb::pos_vel range checks the time
against its own range (orbit_des.cc:235). PosCsephb(orbit, 3.0) of a 10 s
orbit covers 0 to 9 s (sz is floor(10/3)+1 = 4), AttCsattb(orbit, 1.0)
covers 0 to 10 s; OrbitDes itself takes the overlap (0 to 9 s) and works,
but converting it to the other frame asks for t = 10 s. A CSATTB at a
higher rate than the CSEPHB is the usual case.

Right answer: the conversion works (the attitude samples past 9 s could
use the position at 9 s, or be dropped), as it does with equal steps.
"""

import geocal

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
k = geocal.KeplerOrbit(t, t + 10)
for pstep, astep in ((1.0, 1.0), (3.0, 1.0)):
    p = geocal.PosCsephb(k, pstep)
    a = geocal.AttCsattb(k, astep)
    od = geocal.OrbitDes(p, a)
    print(
        f"pos step {pstep}: {p.min_time - t} to {p.max_time - t}; att step {astep}: "
        f"{a.min_time - t} to {a.max_time - t}; OrbitDes {od.min_time - t} to {od.max_time - t}"
    )
    od.orbit_data(t + 5)
    try:
        od.convert_to_cf()
        print("  convert_to_cf: ok, is_cf", od.pos_csephb.is_cf, od.att_csattb.is_cf)
    except RuntimeError as e:
        print("  convert_to_cf raises:", str(e).splitlines()[0])
