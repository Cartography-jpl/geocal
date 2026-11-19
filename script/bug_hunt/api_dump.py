"""Write what the bindings of this geocal version expose, for api_compare.py.

Usage: py.sh python api_dump.py        writes $BH_WORK/api_2.0.json
       py128.sh api_dump.py            writes $BH_WORK/api_1.28.json

Per bound class: its python bases, and per public attribute its kind
(method, static, property, attr) and its signatures: argument names,
types and default values. geocal 2.0 has them in nanobind's
__nb_signature__, 1.28 in the first lines of SWIG's docstrings.
"""

import inspect
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import factory


def split_args(body):
    """Split an argument list at the commas that aren't inside brackets."""
    depth = 0
    cur = ""
    parts = []
    for ch in body:
        if ch in "[(<":
            depth += 1
        if ch in "])>":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append(cur.strip())
            cur = ""
        else:
            cur += ch
    if cur.strip():
        parts.append(cur.strip())
    return parts


def nb_sigs(f):
    res = []
    for entry in getattr(f, "__nb_signature__", None) or ():
        s = entry[0]
        defaults = entry[2] if len(entry) > 2 and entry[2] else ()
        body = s[s.index("(") + 1 : s.rindex(")")]
        args = []
        for p in split_args(body):
            if p in ("self", "/", "*") or p.startswith("*") or ":" not in p:
                continue
            name, rest = p.split(":", 1)
            typ, _, dflt = rest.partition(" = ")
            dflt = dflt.strip() or None
            m = re.fullmatch(r"\\(\d+)", dflt or "")
            if m:
                dflt = repr(defaults[int(m.group(1))])
            args.append([name.strip(), typ.strip(), dflt])
        res.append(args)
    return res


def swig_sigs(doc, name):
    res = []
    for line in (doc or "").splitlines():
        line = line.strip()
        if not line.startswith(name + "("):
            if res:
                break
            continue
        body = line[line.index("(") + 1 : line.rindex(")")]
        args = []
        for p in split_args(body):
            p, _, dflt = p.partition("=")
            typ, _, aname = p.strip().rpartition(" ")
            if aname == "self":
                continue
            args.append([aname, typ, dflt.strip() or None])
        res.append(args)
    return res


def describe(cls, name):
    raw = inspect.getattr_static(cls, name)
    tn = type(raw).__name__
    if isinstance(raw, property):
        return {"kind": "property", "settable": raw.fset is not None}
    if factory.VERSION == "2.0":
        if tn == "nb_method":
            return {"kind": "method", "sigs": nb_sigs(raw)}
        if tn == "nb_func" or isinstance(raw, staticmethod):
            return {"kind": "static", "sigs": nb_sigs(getattr(cls, name))}
    else:
        if isinstance(raw, staticmethod):
            return {"kind": "static", "sigs": swig_sigs(raw.__func__.__doc__, name)}
        if callable(raw):
            return {
                "kind": "method",
                "sigs": swig_sigs(getattr(raw, "__doc__", None), name),
            }
    if callable(raw):
        return {"kind": "method", "sigs": []}
    return {"kind": "attr", "value": repr(raw)[:60]}


SKIP = {"thisown", "this"}
out = {}
for cname, cls in sorted(factory.bound_classes().items()):
    members = {}
    for name in dir(cls):
        if (name.startswith("_") and name != "__init__") or name in SKIP:
            continue
        try:
            members[name] = describe(cls, name)
        except factory.BaseExc as e:
            members[name] = {"kind": "error", "value": str(e)[:80]}
    out[cname] = {
        "bases": [b.__name__ for b in cls.__mro__[1:] if factory.is_bound(b)],
        "cxx_bases": list(getattr(cls, "_cxx_bases", ())),
        "members": members,
    }
dest = os.path.join(factory.WORK, f"api_{factory.VERSION}.json")
with open(dest, "w") as fh:
    json.dump(out, fh, indent=1, sort_keys=True)
print(
    dest, len(out), "classes", sum(len(c["members"]) for c in out.values()), "members"
)
