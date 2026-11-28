"""What the argument oracles of step F5 found (oracle_drv.py with
BH_ORACLE=args).

Usage: python oracle_args_report.py DIR           twice, copy, order, and each
                                                  method against its
                                                  _with_derivative form
       python oracle_args_report.py DIR20 DIR128  the calls of 2.0 against 1.28

Plain python, no geocal needed.
"""

import glob
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from oracle_one_diff import diff
from oracle_report import show, strip

WD = "_with_derivative"
# The recipe of a derivative argument and the plain one with the same value.
PLAIN = {"fcwd_q": "fc_q", "twd_q": "t_q", "slvwd": "slv", "ad.3": "f.3", "ad1": "f1"}


def load(d):
    r = {}
    for f in sorted(glob.glob(d + "/*.json")):
        with open(f) as fh:
            r[os.path.basename(f)[:-5]] = json.load(fh)
    return r


def value(v):
    """A normalized result without its derivatives."""
    if isinstance(v, list):
        return [value(x) for x in v]
    if isinstance(v, dict):
        c = v.get("class", "")
        if c.startswith(("AutoDerivative", "ArrayAd")):
            return value(v.get(".value"))
        if "shape" in v and "data" in v:
            return v["data"]  # an array, as the list its derivative form gives
        r = {}
        for k, x in v.items():
            if k in ("class", "str") or k.endswith(WD):
                continue
            r[k] = value(x)
        return r
    return v


def common(a, b):
    """a and b cut down to the keys both have (a plain object and its
    derivative form don't have the same properties)."""
    if isinstance(a, dict) and isinstance(b, dict):
        ks = set(a) & set(b)
        x, y = {}, {}
        for k in ks:
            x[k], y[k] = common(a[k], b[k])
        return x, y
    if isinstance(a, list) and isinstance(b, list) and len(a) == len(b):
        p = [common(x, y) for x, y in zip(a, b)]
        return [q[0] for q in p], [q[1] for q in p]
    return a, b


def one(d):
    res = load(d)
    tot = {"overloads": 0, "no_recipe": 0, "worked": 0}
    ncall = nexc = npair = 0
    for cls, x in res.items():
        for k in tot:
            tot[k] += x["stat"][k]
        for label, r in x["objects"].items():
            calls = r.get("calls", {})
            ncall += len(calls)
            nexc += sum(isinstance(v, dict) and "exc" in v for v in calls.values())
            lines = [
                (k, r[k]) for k in ("mutators", "twice", "copy", "order") if k in r
            ]
            wd = []
            for k, v in calls.items():
                m, rest = k.split("(", 1)
                if not m.endswith(WD):
                    continue
                rec = rest[:-1].split(",") if rest[:-1] else []
                k2 = m[: -len(WD)] + "(" + ",".join(PLAIN.get(x, x) for x in rec) + ")"
                if k2 not in calls:
                    continue
                npair += 1
                a, b = common(value(calls[k2]), value(v))
                diff(a, b, 1e-10, "/" + k2, wd)
            if wd:
                lines.append(("value against with_derivative", wd))
            if lines:
                print(f"{cls}  [{label}]")
                for k, v in lines:
                    if k == "mutators":
                        print("    mutators:", v)
                    else:
                        print("    " + k)
                        show(v, 8)
    for f in sorted(glob.glob(d + "/*.err")):
        with open(f) as fh:
            t = fh.read()
        print(
            "CRASH",
            os.path.basename(f)[:-4],
            [b.strip().splitlines()[0] for b in t.split("=====") if b.strip()],
        )
    print(
        f"\n{len(res)} classes, {tot['overloads']} overloads with arguments, "
        f"{tot['no_recipe']} with a type we have no value for, a call worked for "
        f"{tot['worked']}; {ncall} calls replayed ({nexc} raised), "
        f"{npair} pairs with a derivative form"
    )


OPAQUE = re.compile(r"(Boost|Blitz)?Array|Vector_|vector_")


def prune(x, y):
    """The two values with the parts 1.28 can't show taken out of both: its
    SWIG array and vector classes are opaque objects, where 2.0 gives the
    values."""
    if (
        isinstance(y, dict)
        and OPAQUE.match(str(y.get("class", "")))
        and not (isinstance(x, dict) and x.get("class") == y.get("class"))
    ):
        return None, None
    if isinstance(x, dict) and isinstance(y, dict):
        r = {k: prune(x[k], y[k]) for k in set(x) & set(y)}
        x2 = {k: v for k, v in x.items() if k not in r}
        y2 = {k: v for k, v in y.items() if k not in r}
        x2.update({k: v[0] for k, v in r.items()})
        y2.update({k: v[1] for k, v in r.items()})
        return x2, y2
    if isinstance(x, list) and isinstance(y, list) and len(x) == len(y):
        r = [prune(u, v) for u, v in zip(x, y, strict=True)]
        return [u for u, _ in r], [v for _, v in r]
    return x, y


def two(d20, d128):
    a, b = load(d20), load(d128)
    nobj = ncall = 0
    for cls in sorted(set(a) & set(b)):
        for label in sorted(set(a[cls]["objects"]) & set(b[cls]["objects"])):
            x = strip(a[cls]["objects"][label].get("calls", {}))
            y = strip(b[cls]["objects"][label].get("calls", {}))
            nobj += 1
            d = []
            for k in sorted(set(x) & set(y)):
                ncall += 1
                diff(*prune(x[k], y[k]), 1e-9, "/" + k, d, 60)
            if d:
                print(f"{cls}  [{label}]")
                show(d, 12)
    print(f"\n{nobj} objects in both, {ncall} calls compared")


if len(sys.argv) == 2:
    one(sys.argv[1])
else:
    two(sys.argv[1], sys.argv[2])
