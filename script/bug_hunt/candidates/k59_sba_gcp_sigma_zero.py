"""Candidate K59: a sigma of 0 for a GCP (SimultaneousBundleAdjustment) and
for Rpc::fit.

Run: py.sh python candidates/k59_sba_gcp_sigma_zero.py

Fix plan 2 §2.3 item 9 (sibling of finding 159). gcp_constraint divides
the offset by gcp_sigma (simultaneous_bundle_adjustment.py:374, a numpy
array over a python float: inf, a warning) and the jacobian takes
1.0 / self.gcp_sigma (:385, two python floats: ZeroDivisionError); the
same for tp_sigma and dem_sigma. Rpc::fit weights by 1.0 / Line_sigma
(geocal_rpc.cc:519) but can't be called from python (K40), so that half is
by reading. A sigma of 0 is how a user might say "hold this exactly"
(hold_gcp_fixed is the way that exists). The contract: an error that
says so, or the point held fixed.

Printed: sba_eq and sba_jacobian with one GCP and gcp_sigma 10 (control)
and 0, and dem_sigma 0.
"""

import traceback
import warnings

import geocal
import numpy as np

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
gp = igcs[0].ground_coordinate(geocal.ImageCoordinate(300.25, 400.75))
tp = geocal.TiePoint(2)
tp.ground_location = geocal.Ecr(gp)
tp.is_gcp = True
for i in range(2):
    ic = igcs[i].image_coordinate(gp)
    tp.image_coordinate(i, geocal.ImageCoordinate(ic.line + 0.5, ic.sample), 0.1)
tpcol = geocal.TiePointCollection()
tpcol.append(tp)


def step(name, f):
    with warnings.catch_warnings(record=True) as w:
        warnings.simplefilter("always")
        try:
            r = f()
            r = r.toarray() if hasattr(r, "toarray") else np.asarray(r)
            msg = f"ok, all finite {bool(np.all(np.isfinite(r)))}"
        except Exception as e:  # noqa: BLE001
            tb = traceback.extract_tb(e.__traceback__)[-1]
            msg = (
                f"{type(e).__name__}: {e} (at {tb.filename.split('/')[-1]}:{tb.lineno})"
            )
    wmsg = f"; warning: {w[0].message}" if w else ""
    print(f"  {name}: {msg}{wmsg}")


for kw in ({"gcp_sigma": 10.0}, {"gcp_sigma": 0.0}, {"dem_sigma": 0.0}):
    print(f"--- {kw}")
    sba = geocal.SimultaneousBundleAdjustment(igccol, tpcol, dem, **kw)
    p = sba.parameter
    step("sba_eq", lambda sba=sba, p=p: sba.sba_eq(p))
    step("sba_jacobian", lambda sba=sba, p=p: sba.sba_jacobian(p))
