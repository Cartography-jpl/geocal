"""Candidate K57: RsmAdjustableParameterA/B.adjustment_with_derivative from
python (output arguments bound directly).

Run: py.sh python candidates/k57_rsm_adjustment_with_derivative.py

Fix plan 2 §2.3 item 7 (sibling of finding 114). The binding passes
Cf_adjusted (ArrayAd<double, 1>&), Lndelta and Smpdelta
(AutoDerivative<double>&) straight through (rsm_adjustable_parameter_a_nb.cc
:29, rsm_adjustable_parameter_b_nb.cc:175). They are bound classes, so the
C++ may write into the caller's objects. The question: do the results come
back, and are they right.

Printed: for B with a line correction 0.5 + 20 x and A with an image row
correction, the objects passed in after the call, against the correction
the Rsm applies (image_coordinate with the adjustment minus without).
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
ic0, _ = rsm.image_coordinate(gp)

adjb = geocal.RsmAdjustableParameterB(igc, 0, 1000, rsm.rsm_id)
adjb.row_power = np.array([[0, 0, 0], [1, 0, 0]], dtype=int)
adjb.col_power = np.array([[0, 0, 0]], dtype=int)
adjb.parameter = np.array([0.5, 20.0, 0.25])
adja = geocal.RsmAdjustableParameterA(igc, rsm.rsm_id, "t", True)
p = np.zeros(len(adja.parameter_name))
names = list(adja.parameter_name)
p[names.index("Image row constant")] = 0.5
p[names.index("Image col constant")] = 0.25
adja.parameter = p

for name, adj in (("B", adjb), ("A", adja)):
    rsm.rsm_adjustable_parameter = adj
    ic1, _ = rsm.image_coordinate(gp)
    cf = geocal.ArrayAd_double_1(3, 0)
    ln = geocal.AutoDerivativeDouble(-999.0)
    smp = geocal.AutoDerivativeDouble(-999.0)
    try:
        adj.adjustment_with_derivative(gp, cf, ln, smp)
        print(
            f"{name}: Lndelta {ln.value:.6f} Smpdelta {smp.value:.6f}"
            f" Cf_adjusted {np.array(cf.value)}"
        )
    except Exception as e:  # noqa: BLE001
        print(f"{name}: {type(e).__name__}: {str(e).splitlines()[0]}")
    print(
        f"   the Rsm's correction: line {ic1.line - ic0.line:.6f}"
        f" sample {ic1.sample - ic0.sample:.6f};"
        f" the point (Ecr) {np.array(geocal.Ecr(gp).position)}"
    )
