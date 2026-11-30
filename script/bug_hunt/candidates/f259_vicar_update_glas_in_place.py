"""Candidate F259: vicar_update_glas(f, f, orbit), the update made in place,
deletes the file and then fails.

Run: py.sh python candidates/f259_vicar_update_glas_in_place.py
(also py128.sh FILE)

vicar_update_glas (mars_igc.py:462) removes fout (:467) and then runs
`cp fin fout` (:470). With fin and fout the same file (or two names of one
file), the remove deletes the input first, cp fails, and the file is gone.
The docstring says "Copy an existing VICAR file ... and update the orbit";
nothing refuses fin == fout. A file that isn't a GLAS VICAR file shows it as
well as a real one, since the loss happens before the file is opened (a GLAS
file needs Mars kernels to make, not here).
"""

import os
import tempfile

from geocal.mars_igc import vicar_update_glas

d = tempfile.mkdtemp()
fn = os.path.join(d, "glas.img")
with open(fn, "wb") as f:
    f.write(b"stand in for a VICAR file with a GLAS label\n")
print("before: exists", os.path.exists(fn))
try:
    vicar_update_glas(fn, fn, None)
except Exception as e:  # noqa: BLE001
    print(
        f"vicar_update_glas raised {type(e).__name__}: {str(e).splitlines()[0][:100]}"
    )
print("after: exists", os.path.exists(fn))
print("expected: the file is still there (an error before anything is removed)")
