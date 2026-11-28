"""Run the conformance checks of step F4 (conform_one.py) over the classes.

Usage: py.sh python conform_drv.py [class ...]
       asan.sh python conform_drv.py [class ...]

One process per class, BH_JOBS at a time, each stopped after BH_TIMEOUT
seconds (600). Results in $BH_WORK/conform[_asan]/<class>.json; a class
that crashes or runs over is listed in <class>.err and printed as FAIL.
BH_CHECK names one interface to run alone. Run it under `timeout`.
conform_report.py reads the results.
"""

import concurrent.futures as cf
import os
import shutil
import subprocess
import sys
import tempfile

R = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, R)
import factory

ASAN = "libasan" in os.environ.get("LD_PRELOAD", "")
OUT = os.path.join(factory.WORK, "conform" + ("_asan" if ASAN else ""))
os.makedirs(OUT, exist_ok=True)
TIMEOUT = int(os.environ.get("BH_TIMEOUT", "600"))
JOBS = int(os.environ.get("BH_JOBS", "6"))
names = sys.argv[1:] or sorted(factory.index())


def run(n):
    d = tempfile.mkdtemp(prefix="cf_", dir=OUT)
    out = os.path.join(OUT, n + ".json")
    for f in (out, out[:-5] + ".err"):
        if os.path.exists(f):
            os.remove(f)
    try:
        p = subprocess.run(
            [sys.executable, R + "/conform_one.py", n, out],
            cwd=d,
            capture_output=True,
            text=True,
            timeout=TIMEOUT,
            check=False,
            env=dict(os.environ, OMP_NUM_THREADS="1", OPENBLAS_NUM_THREADS="1"),
        )
        rc, err = p.returncode, p.stderr
    except subprocess.TimeoutExpired:
        rc, err = "TIMEOUT", ""
    shutil.rmtree(d, ignore_errors=True)
    if rc != 0:
        with open(out[:-5] + ".err", "w") as fh:
            fh.write(f"{rc}\n{err[-6000:]}")
    return n, rc


with cf.ThreadPoolExecutor(JOBS) as ex:
    for fut in cf.as_completed([ex.submit(run, n) for n in names]):
        n, rc = fut.result()
        if rc != 0:
            print("FAIL", n, rc, flush=True)
print("done", len(names), "classes")
