"""Run small programs with geocal 2.0 and with geocal 1.28 and show how each ends.

Usage: py.sh python cmp.py FILE
FILE holds programs separated by lines "#--"; the first line of each is a
comment with its title. Each runs in its own process, after
"import numpy as np; from geocal import *", with U set to the unit test data
directory and 16 GB of address space.
A program prints what is to be compared on lines starting "OUT ".
Prints per program: title | 2.0: result | 1.28: result, where the result is
"ok" and the OUT text, the last line of the error, CRASH or TIMEOUT.
"""

import os
import pathlib
import subprocess
import sys

R = os.path.dirname(os.path.abspath(__file__))
W = os.path.join(os.environ.get("BH_WORK", "."), "cmp")
os.makedirs(W, exist_ok=True)
U = os.path.dirname(os.path.dirname(R)) + "/unit_test_data/"
pre = (
    "import resource\nresource.setrlimit(resource.RLIMIT_AS, (16 << 30, 16 << 30))\n"
    f"import numpy as np\nfrom geocal import *\nU = {U!r}\n"
)
snips = pathlib.Path(sys.argv[1]).read_text().split("\n#--\n")


def end(cmd, env=None):
    try:
        p = subprocess.run(
            cmd,
            capture_output=True,
            text=True,
            timeout=300,
            cwd=W,
            env=env,
            check=False,
        )
    except subprocess.TimeoutExpired:
        return "TIMEOUT"
    if p.returncode == 0:
        out = [l for l in p.stdout.splitlines() if l.startswith("OUT")]
        return "ok " + " ".join(o[4:] for o in out)[:110]
    if p.returncode < 0 or p.returncode > 128:
        return f"CRASH ({p.returncode})"
    err = [
        l
        for l in p.stderr.splitlines()
        if l
        and not l.startswith((" ", "Traceback", "WARN", "nanobind", "See http"))
        and "RDRND" not in l
        and "CPU random" not in l
    ]
    return (err[-1] if err else f"exit {p.returncode}")[:110]


for s in snips:
    s = s.strip()
    if not s:
        continue
    title = s.splitlines()[0].lstrip("# ")
    code = pre + s
    a = end([sys.executable, "-c", code])
    b = end([R + "/py128.sh", "-c", code], env=dict(os.environ, BH_CD=W))
    print(f"{title[:52]:<52} | 2.0: {a:<60} | 1.28: {b}", flush=True)
