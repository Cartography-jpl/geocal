"""F106: RsmAdjustableParameterB after row_power or col_power is set.

Run: py.sh python candidates/f106_rsm_adjustable_parameter_b_powers.py

The number of parameters of an RsmAdjustableParameterB is
row_power.rows() + col_power.rows() (rsm_adjustable_parameter_b.h:44), but
the parameter array itself is only changed by setting `parameter`: the
row_power and col_power setters (:65, :69) leave it as it was (empty in a
new object), and the parameter setter (:79) takes an array of any size.
delta_ls (rsm_adjustable_parameter_b.cc:370) then reads
parameter(0 .. number_parameter - 1) with no check, and tre_string (:155)
writes the count from the powers and the values from the array.

Printed: number_parameter and len(parameter) after setting only the powers;
the line and sample correction the Rsm applies with the object as its
adjustable parameter, three times (the contract: a new object with no
parameter values set corrects nothing, or raises; adjustment() itself
can't be called from python, see the last step); and whether the TRE
written reads back. Each step in a subprocess, since reading past the
end of an array may crash.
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
adj = geocal.RsmAdjustableParameterB(igc, 0, 1000, rsm.rsm_id)
adj.row_power = np.array([[0, 0, 0], [1, 0, 0], [0, 1, 0]], dtype=int)
adj.col_power = np.array([[0, 0, 0], [1, 0, 0], [0, 1, 0]], dtype=int)
gp = igc.ground_coordinate_approx_height(geocal.ImageCoordinate(100, 100), 500)
print("number_parameter", adj.number_parameter, " len(parameter)", len(adj.parameter))
ic0, _ = rsm.image_coordinate(gp)
def delta():
    ic, _ = rsm.image_coordinate(gp)
    return (ic.line - ic0.line, ic.sample - ic0.sample)
"""

STEPS = {
    "adjustment, parameter never set": """
rsm.rsm_adjustable_parameter = adj
for i in range(3):
    junk = np.full(50, 7.0 + i)  # something else on the heap
    print("  correction (line, sample):", delta(), flush=True)
""",
    "parameter set to 2 values (6 needed)": """
adj.parameter = np.array([1.0, 2.0])
print("  len(parameter)", len(adj.parameter))
rsm.rsm_adjustable_parameter = adj
print("  correction (line, sample):", delta(), " (2 values can't fill 6 terms)")
""",
    "TRE round trip, parameter never set": """
s = adj.tre_string()
print("  TRE length", len(s))
a2 = geocal.RsmAdjustableParameterB.read_tre_string(s)
print("  read back: number_parameter", a2.number_parameter, "parameter", a2.parameter)
""",
    "adjustment() from python": """
print("  adjustment(gp) ->", adj.adjustment(gp))
""",
}

for name, code in STEPS.items():
    p = subprocess.run(
        [sys.executable, "-c", SETUP + code],
        check=False,
        capture_output=True,
        text=True,
    )
    out = [ln for ln in (p.stdout + p.stderr).splitlines() if "RDRND" not in ln]
    print(f"--- {name}")
    print("\n".join(out[-8:]))
    print(f"  [exit status {p.returncode}]")
