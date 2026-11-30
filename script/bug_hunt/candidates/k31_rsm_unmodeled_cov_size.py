"""Candidate K31: RsmBUnmodeledCovariance with a covariance that isn't 2 x 2.

Run: py.sh python candidates/k31_rsm_unmodeled_cov_size.py

The constructors check only that Cov is square
(rsm_indirect_covariance_b.cc:307, :334). tre_string writes the upper
triangle of whatever size it is (:392), and read_tre_string always reads
a 2 x 2 (:426). The RSMECB unmodeled covariance is line and sample, so
2 x 2 is the only meaningful size: the contract is an error for any other.

Printed: for a 2 x 2 (the control), a 3 x 3 and a 1 x 1 unmodeled
covariance set on an RsmIndirectCovarianceB: whether the constructor and
tre_string accept it, and what reads back (covariance and row time
correlation). Each case in a subprocess.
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
cov = geocal.RsmIndirectCovarianceB(igc, 0, 1000, rsm.rsm_id, "t")
N = {n}
c = np.diag(np.arange(1.0, N + 1)) + 0.1
u = geocal.RsmBUnmodeledCovariance(c, 1, 0, 0, 10, 2, 0.1, 0.2, 11)
print("  constructor accepted", c.shape)
cov.unmodeled_covariance = u
s = cov.tre_string()
print("  tre_string accepted, length", len(s))
c2 = geocal.RsmIndirectCovarianceB.read_tre_string(s)
uu = c2.unmodeled_covariance
print("  read back covariance:", np.array(uu.covariance).tolist())
print("  read back row time correlation:", np.array(uu.row_time_correlation).tolist())
print("  read back col time correlation:", np.array(uu.col_time_correlation).tolist())
print("  set: covariance", c.tolist(), " row (1, 0, 0, 10) col (2, 0.1, 0.2, 11)")
"""

for n in (2, 3, 1):
    p = subprocess.run(
        [sys.executable, "-c", SETUP.replace("{n}", str(n))],
        capture_output=True,
        text=True,
        check=False,
    )
    out = [ln for ln in (p.stdout + p.stderr).splitlines() if "RDRND" not in ln]
    print(f"--- {n} x {n} unmodeled covariance (exit status {p.returncode})")
    print("\n".join(out[-8:]))
