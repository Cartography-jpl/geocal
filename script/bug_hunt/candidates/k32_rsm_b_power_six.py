"""Candidate K32: an RsmAdjustableParameterB power of 6 or more.

Run: py.sh python candidates/k32_rsm_b_power_six.py

delta_ls (rsm_adjustable_parameter_b.cc:365 and :396) tabulates the powers
of x, y, z in a 6 x 3 array, xpow(0..5), and indexes it with the powers in
row_power and col_power unchecked. The TRE field is one digit (:85,
:129), so a TRE (or the row_power setter, :65) can hold 6 to 9, and then
xpow(6.., k) reads past the array. The contract: p * x^6 (the polynomial
term the power names), or an error.

The correction is additive in line (image space parameters: the ground
point isn't moved), so with one row term p * x^a y^b z^c and p = 1 the
line moves by exactly x^a y^b z^c. The program takes x^3 from the power
(3, 0, 0) term and compares the (6, 0, 0) term with (x^3)^2, the (5, 0, 0)
term with x^3 * x^2 as a control; each in a subprocess (it may crash).
"""

import subprocess
import sys

SETUP = """
import numpy as np
import geocal
t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
cam = geocal.QuaternionCamera(geocal.Quaternion_double(1, 0, 0, 0), 1, 256,
                              2e-3, 2e-3, 2.85e3, geocal.FrameCoordinate(0, 128))
tt = geocal.ConstantSpacingTimeTable(t, t + 7.5e-5 * 256, 7.5e-5)
ipi = geocal.Ipi(geocal.KeplerOrbit(), cam, 0, tt.min_time, tt.max_time, tt)
igc = geocal.IpiImageGroundConnection(ipi, geocal.SimpleDem(),
                                      geocal.MemoryRasterImage(257, 256))
rsm = geocal.Rsm(geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3),
                 geocal.GeodeticRadianConverter())
rsm.fit(igc, 0, 1000)
gp = igc.ground_coordinate_approx_height(geocal.ImageCoordinate(230, 240), 900)
ic0, _ = rsm.image_coordinate(gp)
def dline(pw):
    adj = geocal.RsmAdjustableParameterB(igc, 0, 1000, rsm.rsm_id)
    adj.row_power = np.array([pw], dtype=int)
    adj.col_power = np.array([[0, 0, 0]], dtype=int)
    adj.parameter = np.array([1.0, 0.0])
    rsm.rsm_adjustable_parameter = adj
    ic, _ = rsm.image_coordinate(gp)
    return ic.line - ic0.line
"""

CASES = {
    "x^1, x^2, x^3": """
for k in (1, 2, 3):
    print(f"  power ({k}, 0, 0): line moves {dline([k, 0, 0]):.10g}")
""",
    "x^5 (control, last row of the table)": """
x2, x3 = dline([2, 0, 0]), dline([3, 0, 0])
print(f"  power (5, 0, 0): {dline([5, 0, 0]):.10g}   expected x^3 * x^2 = {x3 * x2:.10g}")
""",
    "x^6": """
x3 = dline([3, 0, 0])
for i in range(3):
    print(f"  power (6, 0, 0): {dline([6, 0, 0]):.10g}   expected (x^3)^2 = {x3 * x3:.10g}")
""",
    "x^9 and z^7": """
x3 = dline([3, 0, 0])
print(f"  power (9, 0, 0): {dline([9, 0, 0]):.10g}   expected (x^3)^3 = {x3**3:.10g}")
z1 = dline([0, 0, 1])
print(f"  power (0, 0, 7): {dline([0, 0, 7]):.10g}   expected z^7 = {z1**7:.10g}")
""",
    "TRE round trip of a power 7": """
adj = geocal.RsmAdjustableParameterB(igc, 0, 1000, rsm.rsm_id)
adj.row_power = np.array([[7, 0, 0]], dtype=int)
adj.col_power = np.array([[0, 0, 0]], dtype=int)
adj.parameter = np.array([1.0, 0.0])
a2 = geocal.RsmAdjustableParameterB.read_tre_string(adj.tre_string())
print("  written and read back without error; row_power", np.array(a2.row_power).tolist())
""",
}

for name, code in CASES.items():
    p = subprocess.run(
        [sys.executable, "-c", SETUP + code],
        capture_output=True,
        text=True,
        check=False,
    )
    out = [ln for ln in (p.stdout + p.stderr).splitlines() if "RDRND" not in ln]
    print(f"--- {name} (exit status {p.returncode})")
    print("\n".join(out[-6:]))
