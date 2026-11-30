"""Candidate K55: `depth` (and `cols`) of a rank 1 or rank 2 ArrayAd.

Run: py.sh python candidates/k55_array_ad_depth.py

Fix plan 2 §2.3 item 5 (sibling of finding 34). array_ad_nb.cc binds
`rows`, `cols` and `depth` for every rank (:101 to :109 for rank 1, :203 to
:211 for rank 2); they are val.rows(), val.cols(), val.depth()
(array_ad.h:387), blitz's extent(0), (1), (2), whatever the rank. The
contract: an extent the array doesn't have is an error (or at least not a
number that changes from object to object).

Printed: rows, cols, depth of several rank 1 and rank 2 arrays, each made
in a subprocess so a crash still prints. Also what the constructors that
take more extents than the rank (ArrayAd_double_1(n1, n2, nvar),
array_ad_nb.cc:48) make.
"""

import subprocess
import sys

CODE = """
import geocal
import numpy as np
for n in (3, 5, 7):
    a = geocal.ArrayAd_double_1(n, 2)
    print(f"  ArrayAd_double_1({n}, 2): rows {a.rows} cols {a.cols} depth {a.depth}")
for n1, n2 in ((3, 4), (5, 6)):
    a = geocal.ArrayAd_double_2(n1, n2, 2)
    print(f"  ArrayAd_double_2({n1}, {n2}, 2): rows {a.rows} cols {a.cols} depth {a.depth}")
try:
    a = geocal.ArrayAd_double_1(3, 4, 2)
    print(f"  ArrayAd_double_1(3, 4, 2): rows {a.rows} number_variable"
          f" {a.number_variable} value shape {np.asarray(a.value).shape}")
except Exception as e:
    print(f"  ArrayAd_double_1(3, 4, 2): {type(e).__name__}: {e}")
"""

for run in range(2):
    p = subprocess.run(
        [sys.executable, "-c", CODE], capture_output=True, text=True, check=False
    )
    out = [ln for ln in (p.stdout + p.stderr).splitlines() if "RDRND" not in ln]
    print(f"--- run {run + 1} (exit status {p.returncode})")
    print("\n".join(out[-12:]))
print("Expected: rank 1 has rows only, rank 2 rows and cols; the rest an error.")
