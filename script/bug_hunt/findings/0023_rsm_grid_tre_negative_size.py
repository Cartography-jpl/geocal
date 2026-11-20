"""0023: an RSM grid TRE whose number of x (or y) points is negative.

Usage: py.sh python findings/0023_rsm_grid_tre_negative_size.py   (or asan.sh)
The count is a 3 character field read from the TRE (rsm_grid.cc, read_tre_string)
and goes to Array::resize unchecked. Ordinary build: RuntimeError
"std::bad_alloc". Sanitizer build: abort, allocation of 2^64 - 1215 bytes.
"""

import os
import sys
import warnings

warnings.simplefilter("ignore")
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import factory

from geocal import RsmGrid

s = factory.instance("RsmGrid").tre_string()
# The base's 120 characters, then 49, the number of z (3), 6 numbers of 21,
# 2 of 9, 2 of 2, 2 of 1, and 8 per z plane after the first.
nz = int(s[169:172])
at = 322 + 8 * (nz - 1)
print("number of x, y in the string:", s[at : at + 3], s[at + 3 : at + 6])
for bad in ("-01", "-99"):
    try:
        RsmGrid.read_tre_string(s[:at] + bad + s[at + 3 :])
        print(bad, "read without an error")
    except (RuntimeError, MemoryError) as e:
        print(bad, type(e).__name__, str(e).splitlines()[0][:80])
