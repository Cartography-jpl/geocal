"""Candidate F192: bound functions whose results are C++ output arguments
take python numbers and return None, the results lost.

Run: py.sh python candidates/f192_double_ref_outputs_lost.py
(also py128.sh FILE)

rsm_base_nb.cc:43 binds RsmBase::initial_guess(Line, Sample, Z,
double& X_guess, double& Y_guess) as it is, and
rsm_adjustable_parameter_nb.cc:22 (also _a_nb.cc:41, _b_nb.cc) binds
RsmAdjustableParameter::adjustment(Gc, shared_ptr<GroundCoordinate>&
Gc_adjusted, double& Lndelta, double& Smpdelta) as it is. nanobind passes a
double& to a temporary converted from the python float, so the call
succeeds, returns None, and the guess or the adjustment is thrown away:
there is no way to get it from python. Other output arguments in the same
kind of binding are returned as a tuple by a lambda (MapInfo.
index_to_coordinate, Orbit.interpolate, ...). Compared here with what C++
computes, read another way: RsmRationalPolynomial's initial guess is its x
and y offset (rsm_rational_polynomial.h:104); the adjustment of
RsmAdjustableParameterA with parameters set is not zero.
"""

import os
import sys

import numpy as np

sys.path.insert(0, os.environ["BH_REPO"] + "/script/bug_hunt")
import factory
import geocal

rp = factory.instances("RsmRationalPolynomial", limit=1)[0][1]
print(f"RsmRationalPolynomial x_offset {rp.x_offset}, y_offset {rp.y_offset}")
try:
    r = rp.initial_guess(10.0, 20.0, 0.0, 0.0, 0.0)
    print(f"initial_guess(10, 20, 0, 0.0, 0.0) returns {r!r}: the guess is lost")
except Exception as e:  # noqa: BLE001
    print(f"initial_guess raises {type(e).__name__}: {str(e).splitlines()[0][:150]}")

ap = factory.instances("RsmAdjustableParameterA", limit=1)[0][1]
p = np.array(ap.parameter)
p[:] = 0.1
ap.parameter = p
gc = geocal.Geodetic(0, 0, 0)
try:
    out = geocal.Geodetic(0, 0, 0)
    r = ap.adjustment(gc, out, 0.0, 0.0)
    print(f"adjustment(gc, Geodetic, 0.0, 0.0) returns {r!r}, Gc_adjusted {out}")
except Exception as e:  # noqa: BLE001
    print(f"adjustment raises {type(e).__name__}: {str(e).splitlines()[0][:150]}")
try:
    print("adjustment(gc) ->", ap.adjustment(gc))
except Exception as e:  # noqa: BLE001
    print(f"adjustment(gc) raises {type(e).__name__}: {str(e).splitlines()[0][:100]}")
