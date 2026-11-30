"""Candidate K43: PosCsephb and AttCsattb with one record.

Run: py.sh python candidates/k43_orbit_des_one_record.py

pos_vel and att_q (orbit_des.cc:182, :232) compute the interval
i = floor((T - min_time) / tstep) and decrement it when i >= rows - 1.
With one record, max_time == min_time, the range check accepts exactly
T = min_time, i becomes -1, and row -1 is read. One record is what the
sampling constructors make for a time step longer than the orbit (the
size is floor(span / tstep) + 1, orbit_des.cc:85). The contract: the
position at the one sample (for NEAREST_NEIGHBOR or LINEAR), or an error.

Printed: for a KeplerOrbit 10 s long sampled with a step of 30 s, the
number of records and pos_vel(min_time) for each interpolation type,
against the orbit's position; then AttCsattb the same. Each in a
subprocess.
"""

import subprocess
import sys

SETUP = """
import numpy as np
import geocal
t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
orb = geocal.KeplerOrbit(t, t + 10)
# KeplerOrbit prefers inertial, so the DES holds CI positions and sc_to_ci
od = orb.orbit_data(t)
truth = np.array(od.position_ci.position)
vtruth = np.array(od.velocity_ci)
"""

CASES = {}
for itype, order in (
    ("NEAREST_NEIGHBOR", "NO_LAGRANGE"),
    ("LINEAR", "NO_LAGRANGE"),
    ("LAGRANGE", "LAGRANGE_5"),
):
    CASES[f"PosCsephb {itype}"] = f"""
p = geocal.PosCsephb(orb, 30.0, geocal.PosCsephb.{itype}, geocal.PosCsephb.{order})
print(f"  records {{p.max_time - p.min_time}} s span; min_time - t = {{p.min_time - t}}")
for k in range(2):
    pv = np.array(p.pos_vel(t))
    print("  pos_vel(min_time) position", pv[:3], " velocity", pv[3:])
print("  orbit position              ", truth, " velocity", vtruth)
"""
    CASES[f"AttCsattb {itype}"] = f"""
a = geocal.AttCsattb(orb, 30.0, geocal.AttCsattb.{itype}, geocal.AttCsattb.{order})
q = a.att_q(t)
print("  att_q(min_time)", q)
print("  orbit sc_to_ci ", od.sc_to_ci)
"""

for name, code in CASES.items():
    p = subprocess.run(
        [sys.executable, "-c", SETUP + code],
        capture_output=True,
        text=True,
        check=False,
    )
    out = [ln for ln in (p.stdout + p.stderr).splitlines() if "RDRND" not in ln]
    print(f"--- {name} (exit status {p.returncode})")
    print("\n".join(out[-6:]))
