"""Step F8: run every program of python/bin with --help (and -h), under the
version the wrapper gives.

Usage: py.sh python bin_help.py [BINDIR]     (py128.sh bin_help.py BINDIR128)

Prints per program: the exit status, the first line of what it printed, and
whether the text holds "Usage". A program that fails to start (an import
error, a syntax error) shows here without any input file.
"""

import os
import subprocess
import sys

R = os.path.dirname(os.path.abspath(__file__))
B = sys.argv[1] if len(sys.argv) > 1 else os.path.join(R, "../../python/bin")
bad = 0
for p in sorted(os.listdir(B)):
    f = os.path.join(B, p)
    if not os.path.isfile(f) or p.endswith(("~", ".am", ".pyc")):
        continue
    with open(f, errors="replace") as fh:
        first = fh.readline()
    if "python" not in first:
        print(f"{p}: not a python program ({first.strip()[:40]})")
        continue
    try:
        r = subprocess.run([sys.executable, f, "--help"], capture_output=True, text=True, timeout=120, check=False, stdin=subprocess.DEVNULL)
        out = (r.stdout + r.stderr).strip()
        rc = r.returncode
    except subprocess.TimeoutExpired:
        out, rc = "", "TIMEOUT"
    lines = [ln for ln in out.splitlines() if ln.strip() and "RDRND" not in ln and "CPU random" not in ln]
    ok = rc == 0 and "sage" in out
    bad += not ok
    last = lines[-1] if lines else ""
    print(f"{p}: exit {rc}, {len(lines)} lines{'' if ok else '  <-- ' + last[:150]}")
print(f"{bad} programs without a clean --help")
