"""Candidate K73: ArgusOrbit keeps the first of two records of a camera in
one row, while its warning says it keeps the second.

Run: py.sh python candidates/k73_argus_orbit_duplicate_record.py

ArgusOrbit::init (argus_orbit.cc:315) puts each record in row_data with
std::map::insert, which leaves an existing entry alone, and when the
insert fails prints "Using the second file, and throwing away the first".
The orbit itself (orbit_data_map[t] = od, :299) keeps the last record of a
time. So for two records of one camera within row_time_tolerance (0.2 s)
nav(row, camera) is the first, the warning says the second; for two
records of one time, nav gives the first and the orbit the second.

Shown: a CSV with two records of CAM01 0.1 s apart (a.JPG then b.JPG), and
two records of CAM02 at the same time (c.JPG then d.JPG, different
heading). Right answer, by the warning: b.JPG and d.JPG; and nav and the
orbit should agree.
"""

import os
import tempfile

import geocal

csv = """File,Camera,Time,Lat,Lon,Alt,Roll,Pitch,Heading
2009-05-31 00:00:00
a.JPG,CAM01,100.0,12.5,-7.95,9156.0,0.0,0.0,10.0
b.JPG,CAM01,100.1,12.5,-7.95,9156.0,0.0,0.0,20.0
c.JPG,CAM02,100.05,12.5,-7.95,9156.0,0.0,0.0,30.0
d.JPG,CAM02,100.05,12.5,-7.95,9156.0,0.0,0.0,40.0
e.JPG,CAM01,110.0,12.6,-7.94,9156.0,0.0,0.0,50.0
"""
with tempfile.TemporaryDirectory() as d:
    fn = os.path.join(d, "nav.csv")
    with open(fn, "w") as fh:
        fh.write(csv)
    orb = geocal.ArgusOrbit(fn)
    print("number_row:", orb.number_row)
    n1 = orb.nav(0, 1)
    n2 = orb.nav(0, 2)
    print(f"nav(0, 1).file_name = {n1.file_name} (warning says b.JPG)")
    print(f"nav(0, 2).file_name = {n2.file_name} (warning says d.JPG)")
    od = orb.orbit_data(n2.time)
    print(
        f"at CAM02's time the orbit's sc_to_cf is {od.sc_to_cf}\n"
        f"  nav(0, 2)'s (heading {n2.heading}) is {n2.sc_to_cf}"
    )
