"""Candidate K51: SpiceHelper.kernel_data_array_double stops at 1000 values.

Run: py.sh python candidates/k51_kernel_data_array_1000.py

spice_helper.cc:1752 reads into a std::array<double, 1000> with
gdpool_c(..., 0, 1000, ...) and returns the n values it got, with no check
that the variable has no more. The contract (return the kernel data): all
the values, or an error.

Printed: for text kernel variables of 10, 1000 and 1500 values (written to
a temporary file and loaded with add_kernel), how many values come back and
the last one, against the variable.
"""

import os
import tempfile

import geocal

d = tempfile.mkdtemp()
fname = os.path.join(d, "k51_test.tk")
with open(fname, "w") as f:
    f.write("KPL/PCK\n\\begindata\n")
    for n in (10, 1000, 1500):
        f.write(f"K51_ARRAY_{n} = (\n")
        for i0 in range(0, n, 10):
            row = " ".join(f"{float(i + 1):.1f}" for i in range(i0, min(i0 + 10, n)))
            f.write(f"    {row}\n")
        f.write(")\n")
    f.write("\\begintext\n")
geocal.SpiceHelper.add_kernel(fname)
for n in (10, 1000, 1500):
    v = geocal.SpiceHelper.kernel_data_array_double(f"K51_ARRAY_{n}")
    print(
        f"variable of {n} values: {len(v)} returned, last {v[-1]:.1f}"
        f"  (expected {n} values, last {float(n):.1f})"
    )
