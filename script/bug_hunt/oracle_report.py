"""What the oracles of step F5 found (the results of oracle_drv.py).

Usage: python oracle_report.py DIR            one version: twice, copy, proc, set
       python oracle_report.py DIR20 DIR128   the observations of 2.0 against 1.28

Plain python, no geocal needed.
"""

import glob
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))


def load(d):
    r = {}
    for f in sorted(glob.glob(d + "/*.json")):
        with open(f) as fh:
            x = json.load(fh)
        r[x["class"]] = x["objects"]
    return r


def show(d, n=6):
    for path, a, b in d[:n]:
        print(f"        {path}: {a!r:.150} | {b!r:.150}")
    if len(d) > n:
        print(f"        ... {len(d) - n} more")


def one(d):
    res = load(d)
    nobj = nobs = nexc = nset = nsetdone = 0
    for cls, objs in res.items():
        for label, r in objs.items():
            nobj += 1
            nobs += len(r["obs"])
            nexc += sum(isinstance(v, dict) and "exc" in v for v in r["obs"].values())
            lines = []
            if r.get("mutators"):
                lines.append(("mutators", r["mutators"]))
            for k in ("twice", "copy", "proc"):
                if k in r:
                    lines.append((k, r[k]))
            for p, s in r.get("set", {}).items():
                nset += 1
                nsetdone += "changed" in s
                for k in ("set_get", "A_B", "A_C", "B_C", "copy", "fresh"):
                    if k in s:
                        lines.append((f"set {p} {k}", s[k]))
            if lines:
                print(f"{cls}  [{label}]")
                for k, v in lines:
                    print(
                        "    "
                        + k
                        + (
                            ": " + str(v)
                            if not isinstance(v, list) or k == "mutators"
                            else ""
                        )
                    )
                    if isinstance(v, list) and k != "mutators":
                        show(v)
    errs = sorted(glob.glob(d + "/*.err"))
    for f in errs:
        with open(f) as fh:
            t = fh.read()
        print(
            "CRASH",
            os.path.basename(f)[:-4],
            [b.strip().splitlines()[0] for b in t.split("=====") if b.strip()],
        )
    print(
        f"\n{len(res)} classes with a result, {nobj} objects, {nobs} observations "
        f"({nexc} of them an exception), {nset} settable properties, {nsetdone} set"
    )


def strip(v):
    """Without the printed forms, which differ between the versions."""
    if isinstance(v, dict):
        return {
            k: strip(x)
            for k, x in v.items()
            if k not in ("str", "msg", "m:print_to_string")
        }
    if isinstance(v, list):
        return [strip(x) for x in v]
    return v


def two(d20, d128):
    import oracle_one_diff

    a, b = load(d20), load(d128)
    ncls = nobj = nkey = 0
    for cls in sorted(set(a) & set(b)):
        both = sorted(set(a[cls]) & set(b[cls]))
        ncls += bool(both)
        for label in both:
            x, y = strip(a[cls][label]["obs"]), strip(b[cls][label]["obs"])
            nobj += 1
            keys = sorted(set(x) & set(y))
            nkey += len(keys)
            d = []
            for k in keys:
                oracle_one_diff.diff(x[k], y[k], 1e-9, "/" + k, d, 60)
            only = [k for k in sorted(set(x) ^ set(y))]
            if d or only:
                print(f"{cls}  [{label}]")
                show(d, 12)
                if only:
                    print("    only 2.0:", [k for k in only if k in x])
                    print("    only 1.28:", [k for k in only if k in y])
    print(f"\n{ncls} classes and {nobj} objects in both, {nkey} observations compared")
    print("only in 2.0:", sorted(set(a) - set(b)))
    print("only in 1.28:", sorted(set(b) - set(a)))


if __name__ == "__main__":
    if len(sys.argv) == 2:
        one(sys.argv[1])
    else:
        two(sys.argv[1], sys.argv[2])
