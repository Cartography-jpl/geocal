#!/usr/bin/env python
"""Compare compiler warnings or clang-tidy findings with a recorded baseline.

    compare_findings.py extract LOG ... > findings.txt
    compare_findings.py compare BASELINE LOG ...

"extract" reads build or clang-tidy logs and writes one line per distinct
finding, "COUNT<tab>FILE: warning: MESSAGE", sorted. The line and column
numbers are left out, so editing a file doesn't make its old findings look
new. Paths are made relative to the source tree, and paths in a pixi or
conda environment become "<env>/...", so build directories and
environments can be compared with each other.

"compare" does the same for the logs and reports every finding that is in
the logs more often than in BASELINE (a file written by "extract"). It
exits 1 if there are any, 0 otherwise, and also says how many baseline
findings are gone (so the baseline can be updated).

A warning in geocal's own code (lib/ and cxx_python_rules/lib/, the code built
with -Werror clean flags since Phase 2 of
claude_notes/cpp_modernization_and_library_plan.md) always counts as new,
baseline or not. The baseline is only for code geocal doesn't write: the
generated SWIG wrappers (bindings/) and headers outside the tree.

Used by script/check_all.sh for compiler warnings.
"""

from __future__ import annotations

import collections
import os
import re
import sys

FINDING = re.compile(r"^(?P<file>[^\s:][^:]*):\d+:\d+: warning: (?P<msg>.*)$")
ESC = re.compile(r"\x1b\[[0-9;]*m")
ENV = re.compile(r"^.*/(?:\.pixi/envs/[^/]+|envs/[^/]+)/")
SRCDIR = os.path.realpath(os.path.join(os.path.dirname(__file__), ".."))
# GeoCal's own code: any warning here fails, whatever the baseline says.
OWN_CODE = ("lib/", "cxx_python_rules/lib/")


def normalize(fname: str) -> str:
    m = ENV.match(fname)
    if m:
        return "<env>/" + fname[m.end() :]
    f = os.path.normpath(fname)
    # Paths in the logs are relative to the build directory (../../geocal-repo/...)
    # or absolute. Strip everything up to the source tree.
    for p in (SRCDIR, os.path.basename(SRCDIR)):
        i = f.find(p + "/")
        if i >= 0:
            return f[i + len(p) + 1 :]
    return f


def extract(logs: list[str]) -> collections.Counter[str]:
    res: collections.Counter[str] = collections.Counter()
    seen: set[str] = set()
    for log in logs:
        with open(log, errors="replace") as fh:
            for line in fh:
                line = ESC.sub("", line.rstrip("\n"))
                m = FINDING.match(line)
                if not m:
                    continue
                # A header warning is printed once per file that includes it;
                # count each location once.
                if line in seen:
                    continue
                seen.add(line)
                res[f"{normalize(m['file'])}: warning: {m['msg']}"] += 1
    return res


def read_baseline(fname: str) -> collections.Counter[str]:
    res: collections.Counter[str] = collections.Counter()
    with open(fname) as fh:
        for line in fh:
            if line.strip():
                cnt, key = line.rstrip("\n").split("\t", 1)
                res[key] = int(cnt)
    return res


def main(argv: list[str]) -> int:
    if len(argv) < 3 or argv[1] not in ("extract", "compare"):
        print(__doc__, file=sys.stderr)
        return 2
    if argv[1] == "extract":
        cur = extract(argv[2:])
        for key in sorted(cur):
            print(f"{cur[key]}\t{key}")
        return 0
    base = read_baseline(argv[2])
    cur = extract(argv[3:])
    new = {
        k: (n if k.startswith(OWN_CODE) else n - base[k])
        for k, n in cur.items()
        if k.startswith(OWN_CODE) or n > base[k]
    }
    gone = sum(n - cur[k] for k, n in base.items() if n > cur[k])
    for key in sorted(new):
        print(f"new ({new[key]}): {key}")
    print(
        f"{sum(cur.values())} findings, {sum(new.values())} new, "
        f"{gone} in the baseline are gone"
    )
    return 1 if new else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
