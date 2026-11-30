"""Candidate K18: SimultaneousBundleAdjustment with an empty tie point
collection, and with a tie point line/sample sigma of 0.

Run: py.sh python candidates/k18_sba_empty_and_zero_sigma.py
     py128.sh candidates/k18_sba_empty_and_zero_sigma.py   (1.28, the same)

(a) An empty TiePointCollection: construct, sba_eq, sba_jacobian. The
jacobian calls np.repeat(np.arange(0), []) (simultaneous_bundle_adjustment.py,
__collinearity_constraint_jacobian) before the `len(tp_start) > 0` guard.
(b) One tie point whose line_sigma is 0: what sba_eq gives for its
collinearity rows. 1.28 computed 1.0 / lsigma in python (ZeroDivisionError);
2.0 does it in C++ (TiePointCollection::collinearity_residual).
Two images of a KeplerOrbit, a QuaternionCamera and a SimpleDem.
"""

import traceback

import geocal
import numpy as np
import scipy.optimize

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
orb = geocal.KeplerOrbit(t - 100, t + 100)
cam = geocal.QuaternionCamera(
    geocal.Quaternion_double(1, 0, 0, 0),
    1024,
    1024,
    2e-3,
    2e-3,
    2.85e3,
    geocal.FrameCoordinate(512, 512),
)
dem = geocal.SimpleDem(100)
igcs = [
    geocal.OrbitDataImageGroundConnection(
        orb.orbit_data(t + dt), cam, dem, geocal.MemoryRasterImage(1024, 1024)
    )
    for dt in (0.0, 0.5)
]
igccol = geocal.IgcArray(igcs)
print("parameter_subset size:", len(igccol.parameter_subset))


def step(name, f):
    try:
        r = f()
        print(f"  {name}: ok, {type(r).__name__} shape {getattr(r, 'shape', None)}")
        return r
    except Exception as e:  # noqa: BLE001
        print(f"  {name}: {type(e).__name__}: {e}")
        tb = traceback.extract_tb(e.__traceback__)[-1]
        print(f"    at {tb.filename.split('/')[-1]}:{tb.lineno}: {tb.line}")
        return None


print("(a) empty TiePointCollection")
tpcol = geocal.TiePointCollection()
sba = step(
    "constructor", lambda: geocal.SimultaneousBundleAdjustment(igccol, tpcol, dem)
)
if sba is not None:
    p = sba.parameter
    step("sba_eq", lambda sba=sba, p=p: sba.sba_eq(p))
    step("sba_jacobian", lambda sba=sba, p=p: sba.sba_jacobian(p))

print("(b) a tie point with line_sigma 0")
gp = igcs[0].ground_coordinate(geocal.ImageCoordinate(300.25, 400.75))
for lsig in (0.1, 0.0):
    tp = geocal.TiePoint(2)
    tp.ground_location = geocal.Ecr(gp)
    for i in range(2):
        ic = igcs[i].image_coordinate(gp)
        # move it off by 0.5 line, so the residual isn't 0
        tp.image_coordinate(i, geocal.ImageCoordinate(ic.line + 0.5, ic.sample), lsig)
    tpcol = geocal.TiePointCollection()
    tpcol.append(tp)
    sba = geocal.SimultaneousBundleAdjustment(igccol, tpcol, dem)
    p = sba.parameter
    eq = step(f"sba_eq, line_sigma {lsig}", lambda sba=sba, p=p: sba.sba_eq(p))
    if eq is not None:
        print("    collinearity rows:", eq[sba.collinearity_constraint_slice])
        print("    all finite:", bool(np.all(np.isfinite(eq))))
    jac = step(
        f"sba_jacobian, line_sigma {lsig}", lambda sba=sba, p=p: sba.sba_jacobian(p)
    )
    if jac is not None:
        print("    jacobian all finite:", bool(np.all(np.isfinite(jac.toarray()))))
    if eq is not None and lsig == 0.0:
        # What the two optimizers the SBA is used with do with it.
        step(
            "lm_optimize",
            lambda sba=sba: geocal.lm_optimize(
                sba.sba_eq, sba.parameter, sba.sba_jacobian
            ),
        )
        step(
            "scipy least_squares",
            lambda sba=sba: scipy.optimize.least_squares(sba.sba_eq, sba.parameter),
        )
