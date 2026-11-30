"""Candidate K33: RsmPolynomial.check_zero_crossing with a constant term not 1.

Run: py.sh python candidates/k33_check_zero_crossing_constant.py

The quick test (rsm_polynomial.cc:61) sums |c| over the terms that aren't
positive with all even powers (the constant term is one of those, so it is
left out) and answers "no crossing" if the sum is < 1. That bound is right
only when the constant term is (at least) 1, which the fitted denominators
have by convention (rsm_polynomial.cc:24). A polynomial read from a TRE
(read_tre_string sets is_denominator false and reads the constant,
:455, :471) or made with Is_denominator false can have another constant.
The contract: True if the polynomial is 0 somewhere in [-1, 1]^3. The
answer should also not change when the polynomial is multiplied by a
positive number (the zeros don't move).

Printed: for p(x) = c0 + c1 x (zero at x = -c0/c1), the sampled minimum
and maximum over [-1, 1], where it crosses, and check_zero_crossing; the
same polynomial times 2.
"""

import geocal
import numpy as np

xs = np.linspace(-1, 1, 2001)
for c0, c1 in ((1.0, 0.8), (0.5, 0.8), (1.0, 1.6), (0.25, 0.5), (-0.5, 0.8)):
    p = geocal.RsmPolynomial(1, 0, 0, False)
    p.fitted_coefficent = np.array([c0, c1])
    vals = np.array([p(x, 0.0, 0.0) for x in xs])
    crosses = vals.min() < 0 < vals.max()
    where = f"crosses at x = {-c0 / c1:+.3f}" if crosses else "no zero in [-1, 1]"
    print(
        f"p = {c0:+.2f} {c1:+.2f} x: min {vals.min():+.3f} max {vals.max():+.3f},"
        f" {where}; check_zero_crossing -> {p.check_zero_crossing()}"
        f"  (expected {crosses})"
    )
