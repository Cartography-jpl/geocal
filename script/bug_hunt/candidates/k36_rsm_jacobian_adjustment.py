"""Candidate K36: Rsm.image_coordinate_jacobian with an adjustable parameter.

Run: py.sh python candidates/k36_rsm_jacobian_adjustment.py

With an adjustable parameter, image_coordinate(X, Y, Z) is
rp(adjusted ground point) + (line, sample) correction. The jacobian
(rsm.cc:475) returns rp's jacobian at the adjusted point only: it leaves
out the derivative of the image space correction with respect to the
ground point, and the derivative of the ground adjustment (the chain
rule factor). The contract: the jacobian of image_coordinate(X, Y, Z).
It is used by Rsm::ground_coordinate_z (a Newton solve, rsm.cc:353) and by
RsmImageGroundConnection::image_coordinate_jac_cf (the bundle adjustment's
ground point columns).

Printed: the jacobian and a central difference of image_coordinate, for
no adjustment (control), RsmAdjustableParameterB with a correction
linear in x and y, and RsmAdjustableParameterA with a ground rotation and
an image correction; and the relative error of the jacobian. Then what it
does to the result: ground_coordinate_z (the Newton solve that uses the
jacobian) and back with image_coordinate, at 5 image points.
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
rsm = geocal.Rsm(
    geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3), geocal.GeodeticRadianConverter()
)
rsm.fit(igc, 0, 1000)
gp = igc.ground_coordinate_approx_height(geocal.ImageCoordinate(130, 120), 500)
X, Y, Z = rsm.coordinate_converter.convert_to_coordinate(gp)


def num_jac(r):
    res = np.zeros((2, 3))
    steps = (1e-7, 1e-7, 1.0)  # radians, radians, meters
    for k in range(3):
        p = [X, Y, Z]
        m = [X, Y, Z]
        p[k] += steps[k]
        m[k] -= steps[k]
        icp, _ = r.image_coordinate(*p)
        icm, _ = r.image_coordinate(*m)
        res[0, k] = (icp.line - icm.line) / (2 * steps[k])
        res[1, k] = (icp.sample - icm.sample) / (2 * steps[k])
    return res


def show(name):
    j = np.array(rsm.image_coordinate_jacobian(X, Y, Z))
    jn = num_jac(rsm)
    err = np.abs(j - jn).max() / np.abs(jn).max()
    print(f"--- {name}")
    print(
        "  jacobian:   ", np.array2string(j, precision=6).replace("\n", "\n" + " " * 15)
    )
    print(
        "  difference: ",
        np.array2string(jn, precision=6).replace("\n", "\n" + " " * 15),
    )
    print(f"  largest error / largest entry: {err:.2e}")
    worst = 0.0
    for ln, smp in ((10, 10), (130, 120), (250, 240), (20, 230), (240, 15)):
        ic = geocal.ImageCoordinate(ln, smp)
        g = rsm.ground_coordinate_z(ic, 500)
        ic2, _ = rsm.image_coordinate(g)
        worst = max(worst, abs(ic2.line - ln), abs(ic2.sample - smp))
    print(
        f"  ground_coordinate_z then image_coordinate: largest error {worst:.2e} pixel"
    )


show("no adjustable parameter")

adjb = geocal.RsmAdjustableParameterB(igc, 0, 1000, rsm.rsm_id)
adjb.row_power = np.array([[0, 0, 0], [1, 0, 0], [0, 1, 0]], dtype=int)
adjb.col_power = np.array([[0, 0, 0], [1, 0, 0], [0, 1, 0]], dtype=int)
adjb.parameter = np.array([0.5, 20.0, -10.0, 0.25, 15.0, 30.0])
rsm.rsm_adjustable_parameter = adjb
show(
    "RsmAdjustableParameterB, line and sample corrections 20 x + ... (normalized x, y)"
)

adja = geocal.RsmAdjustableParameterA(igc, rsm.rsm_id, "t")
adja.activate_ground_rotation()
adja.activate_image_correction()
names = list(adja.parameter_name)
p = np.zeros(len(names))
for i, n in enumerate(names):
    if "otation" in n:
        p[i] = 1e-3
    elif n.startswith("Image") and n.endswith((" X", " Y")):
        p[i] = 0.05
print("RsmAdjustableParameterA parameters:", list(zip(names, p, strict=True)))
adja.parameter = p
rsm.rsm_adjustable_parameter = adja
show("RsmAdjustableParameterA, ground rotation 1e-3 rad and image correction")
