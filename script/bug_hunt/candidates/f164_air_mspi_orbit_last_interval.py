"""Candidate F164: AirMspiOrbit near its max_time.

Run: py.sh python candidates/f164_air_mspi_orbit_last_interval.py

AirMspiOrbit::orbit_data(T) accepts min_time() <= T < max_time()
(air_mspi_orbit.cc:262) and then asks for orbit_data_index(i) and (i + 1),
where orbit_data_index needs row Index + 1 as well (for the velocity) and
so refuses the last row (:216, :238: range_check(Index, 0, number_line - 1)).
position_cf(T) reads rows i, i + 1 and i + 2 (:286). If max_time is the time
of the last row, the last interval of the file can't be used, although it is
inside min_time() to max_time().

Right answer by the Orbit contract: any time in [min_time, max_time) gives
orbit data. Shown: the number of rows, what min_time + (rows - 1) *
time_spacing is against max_time, and calls at the middle of the last three
intervals.
"""

import os

import geocal

fname = os.path.join(
    os.environ["BH_REPO"], "unit_test_data", "airmspi_orbit_file_test.hdf"
)
orb = geocal.AirMspiOrbit(fname, geocal.MspiGimbal(0, 0, 0), geocal.SimpleDatum(-26))
nrow = geocal.GdalRasterImage(fname).number_line
dt = orb.time_spacing
print(f"rows {nrow}, time spacing {dt}")
print(
    f"max_time - min_time = {orb.max_time - orb.min_time!r}; "
    f"(rows - 1) * spacing = {(nrow - 1) * dt!r}"
)


def call(f, *a):
    try:
        f(*a)
        return "ok"
    except RuntimeError as e:
        m = str(e).split("\n")
        return "raises: " + " ".join(x.strip() for x in m[:4])[:150]


for k in (3, 2, 1):
    t = orb.min_time + (nrow - 1 - k + 0.5) * dt
    print(
        f"interval {nrow - 1 - k} of {nrow - 1} "
        f"({orb.max_time - t:.4f} s before max_time):"
    )
    print(f"  orbit_data : {call(orb.orbit_data, t)}")
    print(f"  position_cf: {call(orb.position_cf, t)}")
    print(f"  nav_data   : {call(orb.nav_data, t)}")
    twd = geocal.TimeWithDerivative(t)
    print(f"  orbit_data (with derivative): {call(orb.orbit_data, twd)}")
