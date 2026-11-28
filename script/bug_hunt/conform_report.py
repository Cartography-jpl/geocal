"""Print the results of conform_drv.py.

Usage: python conform_report.py DIR [--all] [--raised]

Per check that failed: the class, the object, how often, the worst value
against the tolerance and examples. --raised lists the calls that raised
as well; --all the checks that passed. The last lines count, per check,
the classes and objects it ran on.
"""

import collections
import glob
import json
import os
import re
import sys

R = os.path.dirname(os.path.abspath(__file__))


def accepted():
    """[(class, object, check, reason)] of regular expressions from
    conform_accepted.tsv: failures that were read and are not the library's."""
    r = []
    with open(os.path.join(R, "conform_accepted.tsv")) as fh:
        for ln in fh:
            f = ln.rstrip("\n").split("\t")
            if len(f) == 4 and not ln.startswith("#"):
                r.append((re.compile(f[0]), re.compile(f[1]), re.compile(f[2]), f[3]))
    return r


ACC = accepted()
nacc = collections.Counter()
d = sys.argv[1]
ALL = "--all" in sys.argv
RAISED = "--raised" in sys.argv
tot = collections.defaultdict(lambda: [set(), 0, 0, 0])
for f in sorted(glob.glob(os.path.join(d, "*.json"))):
    with open(f) as fh:
        r = json.load(fh)
    for label, checks in r["objects"].items():
        for name, c in sorted(checks.items()):
            t = tot[name]
            t[0].add(r["class"])
            t[1] += 1
            t[2] += c["n"]
            t[3] += c["fail"]
            is_raised = name.endswith("(raised)")
            why = next(
                (
                    w
                    for a, b, k, w in ACC
                    if a.fullmatch(r["class"]) and b.search(label) and k.search(name)
                ),
                None,
            )
            if c["fail"] and why and not ALL:
                nacc[why] += c["fail"]
                continue
            if c["fail"] or ALL or (RAISED and is_raised):
                tol = (
                    ""
                    if c["tol"] is None
                    else f", worst {c['worst']:.4g} (tolerance {c['tol']:g})"
                )
                what = (
                    f"{c['n']} raised"
                    if is_raised
                    else f"{c['fail']} of {c['n']} failed"
                )
                print(f"{r['class']}  [{label}]  {name}: {what}{tol}")
                for e in c["ex"]:
                    print("      ", e)
for f in sorted(glob.glob(os.path.join(d, "*.err"))):
    with open(f) as fh:
        print("NOT RUN", os.path.basename(f)[:-4], fh.readline().strip())
print()
for why, n in sorted(nacc.items()):
    print(f"accepted ({n} failed checks): {why}")
print()
for name, (cls, nobj, n, fail) in sorted(tot.items()):
    print(f"{name}: {len(cls)} classes, {nobj} objects, {n} checks, {fail} failed")
