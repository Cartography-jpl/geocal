"""Run the oracles of step F5 (oracle_one.py) over the bound classes.

Usage:  py.sh python oracle_drv.py [class ...]       geocal 2.0
        py.sh env BH_ORACLE=args python oracle_drv.py [class ...]
            the methods with arguments (oracle_args.py); run 2.0 first,
            the other runs replay its plans
        asan.sh python oracle_drv.py [class ...]     the sanitizer build
        py128.sh oracle_drv.py [class ...]           geocal 1.28

One process per class; results in $BH_WORK/oracle_<version>[_asan]/<class>.json.
A call that crashes or runs over the time limit is put on the skip list
and the class is run again; the crashes are listed in <class>.err. Prints
one line per class. oracle_report.py reads the results.
"""

import concurrent.futures as cf
import os
import shutil
import subprocess
import sys
import tempfile
import time

R = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, R)
import factory

names = sys.argv[1:] or sorted(factory.bound_classes())
ASAN = "libasan" in os.environ.get("LD_PRELOAD", "")
# BH_ORACLE=args: the methods with arguments (oracle_args.py). Under 1.28
# the plans that the 2.0 run wrote are replayed.
ARGS = os.environ.get("BH_ORACLE") == "args"
STEM = "oracle_args_" if ARGS else "oracle_"
OUT = os.path.join(
    factory.WORK,
    STEM
    + factory.VERSION
    + ("_asan" if ASAN else "")
    + ("_alone" if os.environ.get("BH_DROP_ROOT") == "1" else ""),
)
PLANS = os.path.join(factory.WORK, STEM + "2.0")
SCRIPT = R + ("/oracle_args.py" if ARGS else "/oracle_one.py")
os.makedirs(OUT, exist_ok=True)
TIMEOUT = int(os.environ.get("BH_TIMEOUT", "1800" if ASAN else "600"))
JOBS = int(os.environ.get("BH_JOBS", "6"))
# A class gets at most RETRY runs and BUDGET seconds in all; after that it
# is reported as unfinished, so one call that hangs can't hold up the run.
RETRY = int(os.environ.get("BH_RETRY", "6"))
BUDGET = int(os.environ.get("BH_BUDGET", str(3 * TIMEOUT)))


def run1(n, skip):
    d = tempfile.mkdtemp(prefix="or_", dir=OUT)
    out = os.path.join(OUT, n + ".json")
    for f in (out, out + ".progress"):
        if os.path.exists(f):
            os.remove(f)
    plan = []
    if ARGS and (factory.VERSION == "1.28" or ASAN):
        plan = [os.path.join(PLANS, n + ".json.plan")]
        if not os.path.exists(plan[0]):
            return 0, "DONE", ""
    try:
        p = subprocess.run(
            [sys.executable, SCRIPT, n, out] + plan,
            cwd=d,
            capture_output=True,
            text=True,
            timeout=TIMEOUT,
            check=False,
            env=dict(
                os.environ,
                OMP_NUM_THREADS="1",
                OPENBLAS_NUM_THREADS="1",
                BH_SKIP="|".join(skip),
            ),
        )
        rc, err = p.returncode, p.stderr
    except subprocess.TimeoutExpired:
        rc, err = "TIMEOUT", ""
    shutil.rmtree(d, ignore_errors=True)
    last = ""
    if os.path.exists(out + ".progress"):
        with open(out + ".progress") as fh:
            lines = fh.read().splitlines()
        last = lines[-1] if lines else ""
        os.remove(out + ".progress")
    return rc, last, err


def run(n):
    skip = []
    res = []
    t0 = time.time()
    while True:
        rc, last, err = run1(n, skip)
        if rc == 0 and last == "DONE":
            break
        res.append((rc, last, err))
        tok = last.split(" ")[-1] if last else ""
        if not tok or tok in skip:
            res.append(("UNFINISHED", "nothing new to skip", ""))
            break
        if len(res) >= RETRY or time.time() - t0 > BUDGET:
            res.append(("UNFINISHED", "retry or time limit", ""))
            break
        skip.append(tok)
    return n, res


with cf.ThreadPoolExecutor(JOBS) as ex:
    for fut in cf.as_completed([ex.submit(run, n) for n in names]):
        n, res = fut.result()
        print(
            "ok  " if not res else "FAIL",
            n,
            " | ".join(f"{rc} {last}" for rc, last, _ in res),
            flush=True,
        )
        if res:
            with open(os.path.join(OUT, n + ".err"), "w") as fh:
                for rc, last, err in res:
                    e = err.split("Extension modules:")[0]
                    fh.write(f"{rc} {last}\n{e[-3000:]}\n=====\n")
