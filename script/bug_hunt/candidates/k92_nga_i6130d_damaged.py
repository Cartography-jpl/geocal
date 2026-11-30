"""Candidate K92: NGA's sample i_6130d.ntf (case 4) is damaged; it can't be
read by anything, whatever geocal does.

Run: py.sh python candidates/k92_nga_i6130d_damaged.py

Finding 202 says i_6130d and i_6130e can't be read because of their nonzero
RSMGGA offsets, and rifle saw MSP refuse i_6130d too ("not traced", F10.3).
On frenchpeas i_6130d.ntf is byte for byte the same as the copy named
i_6130d.ntf_corrupt, and i_6130d.zip doesn't unzip ("missing 3 bytes in
zipfile"). NGA's Case4_parsed.txt has the TREs as NGA parsed them before the
damage.

Printed:
* whether i_6130d.ntf and i_6130d.ntf_corrupt are the same bytes;
* every RSM TRE of the file against the same TRE rebuilt from
  Case4_parsed.txt (rsm_samples_independent.read_tres_parsed): length, the
  number of differing characters, the first difference, and non-ASCII bytes
  (the RSMIDA, RSMDCA and RSMECA differences are formatting, blank fields
  the parse shows as zeros, as in every case; for cases 1 to 3, 5 and 6 the
  RSMPCA, RSMPIA, RSMGIA and RSMGGA TREs are identical to their parse);
* what pynitf says reading the file.
So case 4 can be tested only from Case4_parsed.txt (k91 does), and i_6130d
should not be on the list of files the Phase 11 fix of 202 must read; i_6130e
should (k90). MSP's refusal of i_6130d is the damage, most likely.
"""

import filecmp
import os
import sys
import warnings

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))

import rsm_samples_independent as ind

fn = os.path.join(ind.SRC, "i_6130d.ntf")
corrupt = fn + "_corrupt"
if os.path.exists(corrupt):
    print(
        f"i_6130d.ntf and i_6130d.ntf_corrupt identical: {filecmp.cmp(fn, corrupt, shallow=False)}"
    )
for case, f in ((4, fn), (5, os.path.join(ind.SRC, "i_6130e.ntf"))):
    a = ind.read_tres(f)
    b = ind.read_tres_parsed(os.path.join(ind.SRC, f"Case{case}_parsed.txt"))
    print(
        f"\ncase {case}, {os.path.basename(f)}: RSM TREs in the file against Case{case}_parsed.txt"
    )
    for tag in ("RSMIDA", "RSMGIA", "RSMGGA", "RSMPCA", "RSMPIA"):
        fa = [s for t, s in a if t == tag]
        fb = [s for t, s in b if t == tag]
        for k, (x, y) in enumerate(zip(fa, fb)):
            nd = sum(1 for p, q in zip(x, y) if p != q)
            bad = sum(1 for ch in x if ord(ch) > 126)
            first = next((i for i, (p, q) in enumerate(zip(x, y)) if p != q), None)
            msg = f"  {tag}[{k}]: length file {len(x)}, parse {len(y)}; {nd} chars differ, {bad} non-ASCII"
            if first is not None:
                msg += f"; first at {first}: file {x[first : first + 24]!r}, parse {y[first : first + 24]!r}"
            print(msg)

print("\npynitf reading i_6130d.ntf:")
import geocal  # noqa: F401
import pynitf

with warnings.catch_warnings(record=True) as w:
    warnings.simplefilter("always")
    try:
        r = pynitf.NitfFile(fn).image_segment[0].rsm
        print("  rsm:", type(r).__name__)
    except Exception as e:  # noqa: BLE001
        print(f"  {type(e).__name__}: {e!r}")
    for x in w:
        print("  warning:", str(x.message).splitlines()[0][:150])
