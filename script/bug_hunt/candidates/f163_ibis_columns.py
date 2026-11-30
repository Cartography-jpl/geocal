"""Candidate F163: IbisFile columns of each type, and set_column_type.

Run: py.sh python candidates/f163_ibis_columns.py

(a) One column of each type, written and read back (extreme values, a
string of exactly the column's width). Right: every value (REAL rounded
to float32). Result: all right.

(b) IbisFile::set_column_type (ibis_file.cc:490) replaces the column object
by one of the new type and leaves col_type as it was, so column_data_type()
and the python column() (which picks the class from column_data_type) still
say the old type.

(c) set_column_type sets the translation (U_FORMAT) on the open IBIS handle;
flush() closes the handle and the next use opens a new one
(ibis_file.cc:281, :317). Is a column changed after a flush written right?
"""

import os
import subprocess
import sys
import tempfile

import geocal
import numpy as np


def call(f, *a):
    try:
        return f(*a)
    except Exception as e:  # noqa: BLE001 (any error is printed)
        return "raises: " + str(e).split("\n")[0][:110]


def part_a(d):
    print("(a) each type, written and read back")
    fname = os.path.join(d, "a.ibis")
    vals = {
        "BYTE": [0, 1, 255],
        "HALF": [-32768, 0, 32767],
        "FULL": [-2147483648, 0, 2147483647],
        "REAL": [1.5, -2.25, 3.0e38],
        "DOUB": [0.1234567890123456, -1e300, 1e-300],
        "A8": ["abcdefgh", "", "a b"],
    }
    with geocal.IbisFile(fname, 3, list(vals)) as f:
        for j, v in enumerate(vals.values()):
            for i in range(3):
                f[i, j] = v[i]
    f = geocal.IbisFile(fname)
    for j, (t, v) in enumerate(vals.items()):
        got = [f[i, j] for i in range(3)]
        # A REAL column holds float32: the right answer is the value
        # rounded to float32 (3e38 is not a float32).
        right = [float(np.float32(x)) for x in v] if t == "REAL" else v
        print(
            f"  {t:5s} wrote {v} read {got}"
            f"{'' if got == right else '  <-- differs from ' + str(right)}"
        )


def part_b(d):
    print("(b) set_column_type on a file opened for reading")
    fname = os.path.join(d, "b.ibis")
    with geocal.IbisFile(fname, 3, ["HALF", "FULL"]) as f:
        for i in range(3):
            f[i, 0] = 100 + i
            f[i, 1] = 200 + i
    f = geocal.IbisFile(fname)
    f.set_column_type(0, geocal.IbisFile.VICAR_DOUBLE)
    t = f.column_data_type(0)
    print(
        f"  column_data_type(0) after set_column_type(0, VICAR_DOUBLE): {t} "
        f"(VICAR_DOUBLE is {geocal.IbisFile.VICAR_DOUBLE}, "
        f"VICAR_HALF is {geocal.IbisFile.VICAR_HALF})"
    )
    print(f"  f[1, 0]: {call(lambda: f[1, 0])}  (right: 101.0)")
    print(f"  f.column_double(0)[1]: {call(lambda: f.column_double(0)[1])}")


def part_c(d):
    print("(c) a changed type, a flush, then a change (UPDATE)")
    fname = os.path.join(d, "c.ibis")
    with geocal.IbisFile(fname, 3, ["HALF", "FULL"]) as f:
        for i in range(3):
            f[i, 0] = 100 + i
            f[i, 1] = 200 + i
    code = (
        "import geocal, sys\n"
        f"f = geocal.IbisFile({fname!r}, geocal.IbisFile.UPDATE)\n"
        "f.set_column_type(0, geocal.IbisFile.VICAR_DOUBLE)\n"
        "c = f.column_double(0)\n"
        "c[0] = 7.0\n"
        "if sys.argv[1] == 'flush':\n"
        "    f.flush()\n"
        "    c[1] = 8.0\n"
        "f.close()\n"
    )
    for how, right in (("no flush", [7, 101, 102]), ("flush", [7, 8, 102])):
        with geocal.IbisFile(fname, 3, ["HALF", "FULL"]) as f:
            for i in range(3):
                f[i, 0] = 100 + i
                f[i, 1] = 200 + i
        r = subprocess.run(
            [sys.executable, "-c", code, how],
            capture_output=True,
            text=True,
            check=False,
        )
        if r.returncode != 0:
            msg = [x for x in r.stderr.strip().split("\n") if "RDRND" not in x]
            print(f"  {how}: fails: {msg[-1][:100] if msg else r.returncode}")
            continue
        f = geocal.IbisFile(fname)
        got = [f[i, 0] for i in range(3)]
        got1 = [f[i, 1] for i in range(3)]
        print(
            f"  {how}: column 0 is {got} (right: {right})"
            f"{'' if got == right else '  <-- differs'}; column 1 is {got1}"
        )


with tempfile.TemporaryDirectory() as d:
    part_a(d)
    part_b(d)
    part_c(d)
