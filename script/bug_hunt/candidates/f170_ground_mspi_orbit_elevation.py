"""Candidate F170: GroundMspiOrbit's "start elevation angle" is used as a
zenith angle.

Run: py.sh python candidates/f170_ground_mspi_orbit_elevation.py

The header documents the constructor argument and its accessor as
"Starting elevation angle, in degrees" and the rate as "Rotation rate of
elevation angle" (ground_mspi_orbit.h:46, :52). orbit_data
(ground_mspi_orbit.cc:23) computes

    double zenith = (start_elevation_angle_ + (T - tstart) * rotation_rate_);
    sc_to_ln = quat_rot("zy", (90 - azimuth_) deg, -zenith deg);

and the comment of the .cc says "The azimuth and zenith angles should be in
degrees". So the value is taken as a zenith angle: the spacecraft +z axis
(the camera boresight) points 90 - value above the horizon.

Second, the azimuth: the unit test (ground_mspi_orbit_test.cc:30) says the
horizontal component of +z "is along the azimuth" and then compares only
absolute values (fabs) of the east and north parts, so a +z axis pointing
the opposite way passes. The program prints the azimuth too: for 45 it is
-135 (225), the opposite direction.

Shown: the elevation and azimuth (in local east-north-up) of the
spacecraft +z axis for start values 0, 30 and 80 at the start time and
1 s later (rate 10 deg/s). By the header, the elevation is the value given
(and grows by 10 a second); by the code's own comment it is 90 minus it.
"""

import math

import geocal

t0 = geocal.Time.parse_time("2015-02-03T10:00:00Z")
pos = geocal.Geodetic(34.2, -118.17, 400)
for start in (0.0, 30.0, 80.0):
    orb = geocal.GroundMspiOrbit(t0, pos, 45.0, start, 10.0)
    for dt in (0.0, 1.0):
        od = orb.orbit_data(t0 + dt)
        cf = od.cf_look_vector(geocal.ScLookVector(0, 0, 1))
        ln = geocal.LnLookVector(cf, pos)
        e, n, u = ln.look_vector
        nrm = math.sqrt(e * e + n * n + u * u)
        elev = math.degrees(math.asin(u / nrm))
        azm = math.degrees(math.atan2(e, n))
        print(
            f"start {start:5.1f}, t0 + {dt:.0f} s: +z axis elevation {elev:6.2f}, "
            f"azimuth {azm:7.2f} (header: elevation {start + 10 * dt:.1f})"
        )
