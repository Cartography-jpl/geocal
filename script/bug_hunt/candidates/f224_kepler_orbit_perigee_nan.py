"""Candidate F224: KeplerOrbit gives a NaN velocity, and so a NaN attitude,
at perigee and apogee when the eccentric anomaly comes out exactly 0 (or
pi), e.g. at the epoch of an orbit whose mean anomaly at epoch is 0.

Run: py.sh python candidates/f224_kepler_orbit_perigee_nan.py

orbit.cc:366 computes the angular rate as
    thetadot = spsi * (1 - e^2) / (sin(theta) * (1 - e cos psi)^2) * psidot
which is 0 / 0 where sin(psi) = sin(theta) = 0. The same quantity is
sqrt(1 - e^2) / (1 - e cos psi) * psidot, which has no singularity. The
velocity then goes into the spacecraft x axis (orbit.cc:399), so the
attitude is NaN too. The derivative form (:431) has the same expression.

Right answer: a velocity of about 7.5 km/s, the same as 1 ms later.
"""

import geocal

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
for ecc in (0.001281620, 0.0):
    k = geocal.KeplerOrbit(t - 100, t + 6000, t, 7086930, ecc, 98.2, 255.3, 69.0, 0.0)
    for dt in (0.0, 1e-3):
        od = k.orbit_data(t + dt)
        print(f"e={ecc} t=epoch+{dt}: velocity_cf {od.velocity_cf}")
    od = k.orbit_data(t)
    cam = geocal.SimpleCamera()
    try:
        gc = od.reference_surface_intersect_approximate(
            cam, geocal.FrameCoordinate(0, 700)
        )
        print("  ground point at epoch:", gc)
    except RuntimeError as e:
        print("  ground point at epoch raises:", str(e).splitlines()[0])
    tw = geocal.TimeWithDerivative(t)
    print(
        "  derivative form velocity:",
        [v.value for v in k.orbit_data(tw).velocity_cf_with_derivative],
    )
