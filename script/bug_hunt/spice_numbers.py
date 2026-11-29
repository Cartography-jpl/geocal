"""Numbers that go through CSPICE, for comparing two environments."""

import numpy as np
from geocal import *

np.set_printoptions(precision=17)
for s in (
    "2015-02-03T10:00:00Z",
    "1998-12-31T23:59:60Z",
    "2016-12-31T23:59:59.5Z",
    "2030-06-01T00:00:00.123456Z",
):
    t = Time.parse_time(s)
    print(s, repr(t.pgs), repr(t.et), repr(t.gps), repr(t.j2000), str(t))
t = Time.parse_time("2015-02-03T10:00:00Z")
for dt in (0.0, 1234.5, 86400.0 * 400, -86400.0 * 3000):
    ti = t + dt
    g = Geodetic(10, 20, 300)
    e = Ecr(g)
    ci = e.convert_to_ci(ti)
    print("eci", dt, [repr(x) for x in ci.position])
    print("back", [repr(x) for x in ci.convert_to_cf(ti).position])
    print("sub_solar", [repr(x) for x in Ecr.sub_solar_point(ti).position])
    print("solar_dist", repr(Ecr.solar_distance(ti)))
    orb = KeplerOrbit(ti - 100, ti + 100)
    od = orb.orbit_data(ti)
    print(
        "orbit",
        [repr(x) for x in od.position_ci.position],
        [repr(x) for x in od.position_cf.position],
    )
    print("sc_to_cf", str(od.sc_to_cf), str(od.sc_to_ci))
    print("vel", [repr(x) for x in od.velocity_ci], [repr(x) for x in od.velocity_cf])
tle = """1 25544U 98067A   15034.15138889  .00016717  00000-0  10270-3 0  9002
2 25544  51.6416 247.4627 0006703 130.5360 325.0288 15.72125391563537"""
o = TleOrbit(tle)
for dt in (0.0, 600.0, 86400.0):
    od = o.orbit_data(Time.parse_time("2015-02-03T10:00:00Z") + dt)
    print("tle", dt, [repr(x) for x in od.position_ci.position], str(od.sc_to_cf))
