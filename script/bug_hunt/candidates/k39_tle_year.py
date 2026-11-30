"""Candidate K39: KeplerOrbit.orbit_from_tle and a TLE from before 2000.

Run: py.sh python candidates/k39_tle_year.py

_kepler_orbit_from_tle (python/geocal/orbit_extension.py:31) builds the
epoch as "20" + the two digit year (:46; a code comment says 19xx isn't
handled, the docstring doesn't). The TLE convention (NORAD): 57 to 99 are
1957 to 1999, 00 to 56 are 2000 to 2056.

Printed: the epoch of the orbit for the Wikipedia ISS TLE (year 08) and
the same TLE with the year 98, against the convention.
"""

import geocal

LINE2 = "2 25544  51.6416 247.4627 0006703 130.5360 325.0288 15.72125391563537"
for yy, expected in (("08", "2008-09-20T12:25:40"), ("98", "1998-09-20T12:25:40")):
    line1 = f"1 25544U 98067A   {yy}264.51782528 -.00002182  00000-0 -11606-4 0  2927"
    orb = geocal.KeplerOrbit.orbit_from_tle(line1 + "\n" + LINE2)
    print(f"year field {yy}: epoch {orb.epoch}   (expected {expected}Z)")
