"""Candidate F251: a kernel that fails to load is still reloaded in every
forked child, and the kernels added after it are then never loaded there.

Run: py.sh python candidates/f251_failed_kernel_fork.py

SpiceHelper::add_kernel puts the kernel into kernel_list before furnsh_c
(spice_helper.cc:687, :695), and nothing takes it out when furnsh_c fails.
A forked child (multiprocessing) reloads kernel_list on its first SPICE
call (spice_setup, :752 to :763). pid is set first (:753), so when the bad
kernel throws there, the child's later calls don't retry, and the kernels
after the bad one in the list stay unloaded.

The parent here loads a bad kernel (the error is caught, as a program
would), then a good text kernel that defines a variable. The parent reads
the variable. The child is asked for the same variable twice.
"""

import os
import sys
import tempfile

import geocal

S = geocal.SpiceHelper
d = tempfile.mkdtemp()
good = os.path.join(d, "good.tk")
with open(good, "w") as f:
    f.write("\\begindata\nGEOCAL_F251_VALUE = 42.5\n\\begintext\n")
bad = os.path.join(d, "missing.bsp")

geocal.Time.parse_time("2015-02-03T10:00:00Z")  # SPICE set up
try:
    S.add_kernel(bad)
    print("parent: bad kernel loaded?")
except RuntimeError as e:
    print("parent: add_kernel(bad) raised, as it should:", str(e).split("\n")[1][:70])
S.add_kernel(good)
print("parent: GEOCAL_F251_VALUE =", S.kernel_data_double("GEOCAL_F251_VALUE"))
sys.stdout.flush()

pid = os.fork()
if pid == 0:
    for i in range(2):
        try:
            v = S.kernel_data_double("GEOCAL_F251_VALUE")
            print(f"child call {i + 1}: GEOCAL_F251_VALUE = {v}")
        except RuntimeError as e:
            msg = " ".join(str(e).split())
            print(f"child call {i + 1}: RuntimeError: {msg[:110]}")
        sys.stdout.flush()
    os._exit(0)
os.waitpid(pid, 0)
print("expected: the child reads 42.5 both times, as the parent does")
