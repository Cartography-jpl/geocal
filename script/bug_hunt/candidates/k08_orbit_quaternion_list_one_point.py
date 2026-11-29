"""Candidate K8: OrbitQuaternionList with one point.

Run: py.sh python candidates/k08_orbit_quaternion_list_one_point.py

The constructor accepts one point ("needs at least one orbit data point",
orbit_quaternion_list.h:184). interpolate_or_extrapolate_data then steps from
begin() to end() and dereferences it (orbit_quaternion_list.cc:65 on). Each
call runs in its own process, since it may crash; the right answer for the
one time the orbit covers is the point itself. Two points are run the same
way for comparison. (Seen: reading end() finds a null entry, so the error
is "orbit_data_create not implemented"; it is undefined behaviour and could
as well crash.)
"""

import subprocess
import sys

CHILD = """
import geocal
t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
korb = geocal.KeplerOrbit(t - 100, t + 100)
n = int(sys.argv[1])
orb = geocal.OrbitQuaternionList([korb.orbit_data(t + i) for i in range(n)])
print("constructed; min_time == max_time:", orb.min_time == orb.max_time, flush=True)
print("expect position", korb.position_cf(t).position, flush=True)
what = sys.argv[2]
if what == "orbit_data":
    print("orbit_data(t).position_cf", orb.orbit_data(t).position_cf.position)
else:
    print("position_cf(t)", orb.position_cf(t).position)
"""

for n in (2, 1):
    for what in ("orbit_data", "position_cf"):
        try:
            r = subprocess.run(
                [sys.executable, "-c", "import sys\n" + CHILD, str(n), what],
                check=False,
                capture_output=True,
                text=True,
                timeout=120,
            )
            rc = r.returncode
            out = r.stdout.splitlines()
            err = [ln for ln in r.stderr.splitlines() if "RDRND" not in ln][-1:]
        except subprocess.TimeoutExpired:
            rc, out, err = "timeout (hang)", [], []
        print(f"--- {n} point(s), {what}: exit status {rc}")
        for ln in out + err:
            print("   ", ln[:150])
