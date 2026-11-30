"""Candidate F225: OrbitOffsetCorrection with outside_is_error refuses a
time exactly at its first time point, and accepts one exactly at its last.

Run: py.sh python candidates/f225_orbit_offset_correction_first_point.py

pcorr, pcorr_with_derivative, acorr and acorr_with_derivative
(orbit_offset_correction.cc) take i = lower_bound(T), the first point not
before T, and raise "outside of range" when i == begin(). For T equal to
the first time point lower_bound returns begin(), so the first point
itself is refused. The last point is accepted (it is found, not end()).
Correction points are naturally put at the first and last time of an
image, so the first line's time fails.

Right answer: both ends accepted (the correction there is the point's own).
"""

import geocal

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
k = geocal.KeplerOrbit(t - 100, t + 100)
oc = geocal.OrbitOffsetCorrection(k, True)
oc.insert_position_time_point(t)
oc.insert_position_time_point(t + 10)
oc.insert_attitude_time_point(t)
oc.insert_attitude_time_point(t + 10)
for dt in (0.0, 1e-6, 5.0, 10.0):
    try:
        oc.orbit_data(t + dt)
        print(f"first point + {dt}: ok")
    except RuntimeError as e:
        print(f"first point + {dt}: raises {str(e).splitlines()[0]}")
