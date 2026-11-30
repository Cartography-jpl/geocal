"""Candidate F252: atan2 of AutoDerivative where one argument is a constant
(no gradient) and the other is not is a segmentation fault.

Run: py.sh python candidates/f252_atan2_mixed_constant.py
(also py128.sh FILE)

std::atan2(y, x) (auto_derivative.h:811) has a short cut only for both
constant. Otherwise it computes
  (y.gradient() * x.value() - x.gradient() * y.value()) / (...)
where one gradient has size 0 (a constant AutoDerivative has an empty
gradient); blitz doesn't check that the two operands have one size. Every
other function of two AutoDerivatives (+=, *=, /=) handles a constant
operand. Reached from python by LnLookVectorWithDerivative.view_azimuth
(look_vector.h:594, atan2(x, y)), and by QuaternionCamera
euler_with_derivative and ypr_with_derivative (quat_to_euler,
geocal_quaternion.h:239, :241) for a frame_to_sc_with_derivative whose
components don't all have a gradient (quat_rot_z(AutoDerivative) has two
constant components). With add_identity_gradient every component has one,
which is why the camera tests pass.

Each case runs in a subprocess. "both" is the control: both arguments have
a gradient. The expected gradient is by central difference.
"""

import subprocess
import sys

CHILD = r"""
import sys, math
import geocal
AD = geocal.AutoDerivativeDouble
case = sys.argv[1]
x0, y0, z0 = 0.3, 0.4, 0.8
def az(x, y):
    return math.degrees(math.atan2(x, y)) + 180.0
h = 1e-6
dx = (az(x0 + h, y0) - az(x0 - h, y0)) / (2 * h)
dy = (az(x0, y0 + h) - az(x0, y0 - h)) / (2 * h)
if case == "camera":
    cam = geocal.QuaternionCamera(geocal.Quaternion_double(1, 0, 0, 0), 10, 10,
        1e-3, 1e-3, 100.0, geocal.FrameCoordinate(5, 5))
    cam.frame_to_sc_with_derivative = geocal.quat_rot_z(AD(0.3, 0, 1))
    print("calling euler_with_derivative, expected epsilon 0.3 gradient [1]",
          flush=True)
    e = cam.euler_with_derivative
    print("  got", [(round(v.value, 6), list(v.gradient)) for v in e])
    sys.exit(0)
if case == "both":
    lv = geocal.LnLookVectorWithDerivative(AD(x0, 0, 2), AD(y0, 1, 2), AD(z0))
    want = [dx, dy]
elif case == "x_var":
    lv = geocal.LnLookVectorWithDerivative(AD(x0, 0, 2), AD(y0), AD(z0))
    want = [dx, 0.0]
else:
    lv = geocal.LnLookVectorWithDerivative(AD(x0), AD(y0, 1, 2), AD(z0))
    want = [0.0, dy]
print(f"calling view_azimuth, expected {az(x0, y0):.6f} gradient "
      f"[{want[0]:.4f}, {want[1]:.4f}]", flush=True)
v = lv.view_azimuth
print(f"  got {v.value:.6f} gradient {[round(float(g), 4) for g in v.gradient]}")
"""

for case in ("both", "x_var", "y_var", "camera"):
    r = subprocess.run(
        [sys.executable, "-c", CHILD, case], check=False, capture_output=True, text=True
    )
    out = "\n".join(x for x in (r.stdout + r.stderr).splitlines() if "RDRND" not in x)
    print(f"{case}: exit {r.returncode}\n  {out}")
