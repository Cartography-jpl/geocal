"""Finding 91: the interpolation type in a CSEPHB or CSATTB DES isn't checked.

Run: py.sh python findings/0091_des_interpolation_type.py

The type is one digit (0 nearest neighbour, 1 linear, 2 Lagrange). Any other
digit is stored as it is and the object is made; its position is then
whatever the functions give when none of the three branches is taken.
(Found by the fuzzer, orbit_des.cc:446 and :647.)
"""

import io

import geocal
import numpy as np

t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
pos = np.array([[7e6 + 100.0 * i, 10.0 * i, 20.0 * i] for i in range(10)])
p = geocal.PosCsephb(pos, t, 1.0, False, geocal.PosCsephb.LINEAR)
f = io.BytesIO()
p.des_write(f)
s = f.getvalue()
print("DES starts:", repr(s[:8]), "interpolation type is the second digit")
print("linear, 2.5 s in:", p.pos_vel(t + 2.5)[:3])
for digit in b"0", b"5", b"9":
    bad = s[:1] + digit + s[2:]
    try:
        q = geocal.PosCsephb.des_read(io.BytesIO(bad))
        print(f"type {digit}: read with no error")
        print("    position 2.5 s in:", q.pos_vel(t + 2.5)[:3])
    except Exception as e:  # noqa: BLE001
        print(f"type {digit}: {type(e).__name__}: {str(e).splitlines()[-1][:100]}")
