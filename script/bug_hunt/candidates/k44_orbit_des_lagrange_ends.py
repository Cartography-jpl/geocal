"""Candidate K44: the Lagrange window of PosCsephb and AttCsattb at the ends.

Run: py.sh python candidates/k44_orbit_des_lagrange_ends.py

pos_vel and att_q (orbit_des.cc:202, :251) take the nodes
max(0, i - d) to min(i + d + 2, rows) - 1, d = (order - 1) / 2: near the
first and last records the window is clipped, so fewer nodes (a lower
order) are used, where shifting the window would keep the order. The
question is how much accuracy that costs.

Printed: for a KeplerOrbit sampled every 10 s over 10 minutes, the
largest position error (m) and velocity error (m/s) of pos_vel against the
orbit, and the attitude error (micro radians), in the first interval, the
middle and the last interval, for orders 3, 5 and 7.
"""

import geocal
import numpy as np

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
orb = geocal.KeplerOrbit(t, t + 600)
tstep = 10.0


def att_err(q1, q2):
    # angle of q1 * conj(q2), q and -q the same rotation
    a = np.array(
        [q1.R_component_1, q1.R_component_2, q1.R_component_3, q1.R_component_4]
    )
    b = np.array(
        [q2.R_component_1, q2.R_component_2, q2.R_component_3, q2.R_component_4]
    )
    c = min(1.0, abs(float(np.dot(a, b))))
    return 2 * np.arccos(c) * 1e6


for oname in ("LAGRANGE_3", "LAGRANGE_5", "LAGRANGE_7"):
    p = geocal.PosCsephb(
        orb, tstep, geocal.PosCsephb.LAGRANGE, getattr(geocal.PosCsephb, oname)
    )
    a = geocal.AttCsattb(
        orb, tstep, geocal.AttCsattb.LAGRANGE, getattr(geocal.AttCsattb, oname)
    )
    print(f"{oname}:")
    for region, t0 in (
        ("first interval", 0.0),
        ("middle", 300.0),
        ("last interval", 590.0),
    ):
        pe = ve = ae = 0.0
        for f in np.linspace(0.05, 0.95, 19):
            tm = t + t0 + f * tstep
            od = orb.orbit_data(tm)
            pv = np.array(p.pos_vel(tm))
            pe = max(pe, np.linalg.norm(pv[:3] - np.array(od.position_ci.position)))
            ve = max(ve, np.linalg.norm(pv[3:] - np.array(od.velocity_ci)))
            ae = max(ae, att_err(a.att_q(tm), od.sc_to_ci))
        print(
            f"   {region:15s}: position {pe:.2e} m  velocity {ve:.2e} m/s"
            f"  attitude {ae:.2e} urad"
        )
