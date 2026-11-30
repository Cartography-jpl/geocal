"""Candidate K41: AutoDerivativeDouble.gradient is a view of the object.

Run: py.sh python candidates/k41_ad_gradient_view.py
     py128.sh candidates/k41_ad_gradient_view.py   (1.28)

The getter returns blitz::Array<double, 1>(self.gradient())
(auto_derivative_nb.cc:118), which shares the object's data, and the
caster makes a numpy array over it. So a gradient read earlier changes
when the AutoDerivative is changed in place (the kind of finding 112).
The contract (a value read from a property): it keeps its value.

Printed: g = x.gradient; then x *= 3, x += y, x.gradient = [...] and
what g shows after each; and whether g can be written (and what that does
to x).
"""

import geocal
import numpy as np

x = geocal.AutoDerivativeDouble(2.0, np.array([1.0, 2.0]))
y = geocal.AutoDerivativeDouble(5.0, np.array([10.0, 20.0]))
g = x.gradient
g0 = np.array(g, copy=True)
print(
    f"g = x.gradient: {g}  writeable {getattr(g, 'flags', None) and g.flags.writeable}"
)
x *= 3
print(f"after x *= 3:          g {g}  (read before: {g0}); x.gradient {x.gradient}")
x += y
print(f"after x += y:          g {g}; x.gradient {x.gradient}")
x.gradient = np.array([7.0, 8.0])
print(f"after x.gradient = ..: g {g}; x.gradient {x.gradient}")
g2 = x.gradient
try:
    g2[0] = 100.0
    print(f"g2[0] = 100 accepted: x.gradient now {x.gradient}")
except Exception as e:  # noqa: BLE001
    print(f"g2[0] = 100: {type(e).__name__}: {e}")
