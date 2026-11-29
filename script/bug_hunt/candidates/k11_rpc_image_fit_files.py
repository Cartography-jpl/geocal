"""Candidate K11: RpcImage::fit leaves files in the current directory.

Run: py.sh python candidates/k11_rpc_image_fit_files.py

RpcImage is not bound in python (no rpc_image_nb.cc), so fit can't be run
from here: C++ only. What this shows instead is what the C++ unit test
rpc_image/rpc_fit left in its run directory at the last "make check"
(the test changes to test_out and calls fit once, with no file names):
the four files of rpc_image.cc:342 to :345, with fixed names.
"""

import os
import time

import geocal

d = os.environ["GEOCAL_BUILD_ROOT"] + "/build-pixi/test_runs/rpc_image/rpc_fit/test_out"
print("RpcImage in geocal:", hasattr(geocal, "RpcImage"))
if not os.path.isdir(d):
    print("no test run directory", d)
else:
    print("left by the unit test in", d)
    for f in sorted(os.listdir(d)):
        st = os.stat(os.path.join(d, f))
        print(
            f"  {f:10s} {st.st_size:7d} bytes  {time.strftime('%Y-%m-%d %H:%M', time.localtime(st.st_mtime))}"
        )
    with open(os.path.join(d, "dump.txt")) as fh:
        print("  dump.txt starts:", fh.readline().strip()[:70])
