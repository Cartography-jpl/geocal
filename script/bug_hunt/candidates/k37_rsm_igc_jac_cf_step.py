"""Candidate K37: RsmImageGroundConnection.image_coordinate_jac_cf's 10 m
one sided step.

Run: py.sh python candidates/k37_rsm_igc_jac_cf_step.py

image_coordinate_jac_cf (rsm_image_ground_connection.cc:86) takes the
derivative of the coordinate conversion (Ecr to the RSM's X, Y, Z) by a
forward difference with a 10 m step and multiplies it with the RSM's
analytic jacobian. The question is how big the error of the 10 m forward
difference is against the jacobian of image_coordinate.

Printed: jac_cf and a central difference of image_coordinate with a 0.1 m
step, at three points, for a geodetic converter and a LocalRcConverter
(no adjustable parameter, so K36 doesn't enter), and the relative error.
"""

import geocal
import numpy as np

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
cam = geocal.QuaternionCamera(
    geocal.Quaternion_double(1, 0, 0, 0),
    1,
    256,
    2e-3,
    2e-3,
    2.85e3,
    geocal.FrameCoordinate(0, 128),
)
tt = geocal.ConstantSpacingTimeTable(t, t + 7.5e-5 * 256, 7.5e-5)
ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
igc = geocal.IpiImageGroundConnection(
    ipi, geocal.SimpleDem(), geocal.MemoryRasterImage(257, 256)
)
for cname, cconv in (
    ("geodetic radian", geocal.GeodeticRadianConverter()),
    ("local rc", geocal.LocalRcConverter(geocal.LocalRcParameter(igc))),
):
    rsm = geocal.Rsm(geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3), cconv)
    rsm.fit(igc, 0, 1000)
    rigc = geocal.RsmImageGroundConnection(
        rsm, geocal.SimpleDem(), geocal.MemoryRasterImage(257, 256)
    )
    worst = 0.0
    for ln, smp in ((10, 10), (130, 120), (250, 240)):
        gp = geocal.Ecr(
            igc.ground_coordinate_approx_height(geocal.ImageCoordinate(ln, smp), 500)
        )
        j = np.array(rigc.image_coordinate_jac_cf(gp))
        jn = np.zeros((2, 3))
        h = 0.1
        for k in range(3):
            p = list(gp.position)
            m = list(gp.position)
            p[k] += h
            m[k] -= h
            icp = rigc.image_coordinate(geocal.Ecr(*p))
            icm = rigc.image_coordinate(geocal.Ecr(*m))
            jn[0, k] = (icp.line - icm.line) / (2 * h)
            jn[1, k] = (icp.sample - icm.sample) / (2 * h)
        err = np.abs(j - jn).max() / np.abs(jn).max()
        worst = max(worst, err)
        print(
            f"{cname} ({ln}, {smp}): jac_cf {np.array2string(j.ravel(), precision=5)}"
        )
        print(
            f"{' ' * len(cname)}            difference {np.array2string(jn.ravel(), precision=5)}"
        )
    print(f"{cname}: largest error / largest entry {worst:.2e}")
