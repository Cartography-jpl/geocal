"""Candidate F197: an IBIS column object held in python across
set_column_type.

Run: py.sh python candidates/f197_ibis_column_after_set_type.py
Also run with asan.sh python FILE: no report.

IbisFile.column(i) (ibis_file_extension.py:15, binding ibis_file_nb.cc:231
to :265) returns a reference into the file's column list with
rv_policy::reference_internal, and IbisFile::set_column_type
(ibis_file.cc:516 to :535) replaces the column (col[i].reset(new ...)).
The suspicion was a use after free of the old column. Result: not one (the
sanitizer build reports nothing; the old object stays alive), but the old
handle is a detached column: what is written through it (c[0] = 99) goes
nowhere, and the values written before set_column_type and not flushed
are gone from the new column (all 0.0). The type confusion after
set_column_type (column(0) refuses, the file reads back as FULL) is f163.
"""

import subprocess
import sys
import tempfile

CODE = r"""
import os, gc, numpy as np, geocal
os.chdir({d!r})
f = geocal.IbisFile("t.ibis", 5, ["FULL", "FULL"])
c = f.column(0)
for i in range(5):
    c[i] = 10 + i
print("before:", [c[i] for i in range(5)], flush=True)
f.set_column_type(0, geocal.IbisFile.VICAR_DOUBLE)
junk = [np.full(8, 123456789) for _ in range(2000)]
gc.collect()
print("old handle after set_column_type:", [c[i] for i in range(5)], flush=True)
c[0] = 99
c2 = f.column_double(0)  # f.column(0) fails: f163 (b)
print("same object:", c2 is c, type(c).__name__, type(c2).__name__, flush=True)
print("new column after c[0] = 99:", c2[:], flush=True)
f.close()
g = geocal.IbisFile("t.ibis")
print("file read back:", g.column_double(0)[:], flush=True)
"""

d = tempfile.mkdtemp()
r = subprocess.run(
    [sys.executable, "-c", CODE.format(d=d)],
    check=False,
    capture_output=True,
    text=True,
)
print(r.stdout.strip())
err = [x for x in r.stderr.splitlines() if "RDRND" not in x]
print("exit", r.returncode, ":", "\n".join(err[-4:])[:600])
