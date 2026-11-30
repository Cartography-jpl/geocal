"""Candidate F253: AutoDerivative and ArrayAd with mismatched numbers of
variables, and ArrayAd's constructors for another rank.

Run: py.sh python candidates/f253_ad_mismatched_variables.py
(also py128.sh FILE)

(a) AutoDerivative += -= *= /= (auto_derivative.h:329 to :404) combine the
two gradients with blitz, which doesn't check sizes: x with 2 variables
plus y with 3 keeps 2 (y's third dropped); 3 plus 2 reads past the end of
the shorter gradient. ArrayAd's assignment checks this case ("such a common
error", array_ad.h:67) and AutoDerivativeRef's assignment does too.
(b) An ArrayAd made from an array of AutoDerivative whose elements have
different numbers of variables (jacobian(), auto_derivative.h:527, takes the
first non constant one's).
(c) ArrayAd_double_1(n1, n2, nvar) is bound (array_ad_nb.cc:44) and calls
the rank 2 constructor on a rank 1 array: blitz ignores the extra extent,
so the Jacobian gets n2 variables, not nvar.

Each case runs in a subprocess, since reading past an array may crash.
"""

import subprocess
import sys

CHILD = r"""
import sys
import geocal
AD = geocal.AutoDerivativeDouble
c = sys.argv[1]
if c == "add_2_3":
    r = AD(1.0, 0, 2) + AD(2.0, 2, 3)
    print("AD(1, var 0 of 2) + AD(2, var 2 of 3): gradient", list(r.gradient),
          "; a list-like sum would be [1, 0, 1] or an error")
elif c == "add_3_2":
    r = AD(1.0, 2, 3) + AD(2.0, 0, 2)
    print("AD(1, var 2 of 3) + AD(2, var 0 of 2): gradient", list(r.gradient),
          "; expected an error")
elif c == "mul_3_2":
    r = AD(1.0, 2, 3) * AD(2.0, 0, 2)
    print("AD(1, var 2 of 3) * AD(2, var 0 of 2): gradient", list(r.gradient),
          "; expected an error")
elif c == "arrayad_mixed":
    a = geocal.ArrayAd_double_1((AD(1.0, 0, 2), AD(2.0, 2, 3), AD(3.0)))
    print("ArrayAd of (var 0 of 2, var 2 of 3, constant): jacobian",
          a.jacobian.tolist(), "; expected an error")
elif c == "arrayad_const_first":
    a = geocal.ArrayAd_double_1((AD(3.0), AD(1.0, 1, 2)))
    print("ArrayAd of (constant, var 1 of 2): jacobian", a.jacobian.tolist(),
          "; expected [[0, 0], [0, 1]]")
elif c == "ctor_rank":
    a = geocal.ArrayAd_double_1(3, 4, 2)
    print("ArrayAd_double_1(3, 4, 2): value shape", a.value.shape,
          "number_variable", a.number_variable,
          "; expected an error (or 2 variables)")
"""

for case in (
    "add_2_3",
    "add_3_2",
    "mul_3_2",
    "arrayad_mixed",
    "arrayad_const_first",
    "ctor_rank",
):
    r = subprocess.run(
        [sys.executable, "-c", CHILD, case], check=False, capture_output=True, text=True
    )
    out = "\n".join(x for x in (r.stdout + r.stderr).splitlines() if "RDRND" not in x)
    print(f"{case}: exit {r.returncode}\n  {out[-400:]}")
