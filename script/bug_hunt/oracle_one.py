"""The oracles of step F5 for one class (run by oracle_drv.py).

Usage: python oracle_one.py CLASS OUT.json     (2.0 or 1.28)
       python oracle_one.py --load PICKLE OUT.json
           observe the pickled object in this (new) process

For each object the factory has of the class, what the object says about
itself is recorded: every property, and every method that can be called
with no argument. That is an "observation". The checks, none of which
knows anything about the class:

* twice: two observations of the same object agree (hidden state);
* copy: the observation of a copy made by pickling agrees (a member that
  isn't saved);
* proc: the observation made in another process, in another directory,
  agrees (state that doesn't travel);
* set: for each property that can be set, on a new object: observe (which
  fills the caches), set the property to a slightly different value, observe
  again (A), and compare with the observation of a pickled copy (B, which
  starts with empty caches) and of a new object that was set before it was
  ever observed (C). A != C is a stale cache, B != C a member that isn't
  saved.

The first observation of each object is written out, and oracle_cmp.py
compares the ones of 2.0 and 1.28.

The call being made is written to OUT.json.progress first, so the driver
can tell which call crashed or hung, and skips it in the next run
(BH_SKIP, names separated by "|").
"""

import inspect
import json
import math
import os
import pickle
import re
import subprocess
import sys
import tempfile
import warnings

warnings.simplefilter("ignore")
import numpy as np

R = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, R)
import factory
from oracle_one_diff import diff

BaseExc = BaseException
SKIP = {x for x in os.environ.get("BH_SKIP", "").split("|") if x}
# Methods that change the object, write files or draw: not observations.
DENY = re.compile(
    r"^(write|flush|close|remove|delete|clear|next_position|reset|push_back|pop"
    r"|append|show|plot|display|view|run|unlink|abort|exit|terminate|swap"
    r"|mark_|notify|add_|set_|update|destroy|erase|resize|reserve|sort|reverse"
    r"|this$|thisown$|disown|acquire|own$|next$|iterator$|set$)"
)
DEPTH = 2
ADDRESS = re.compile(r"0x[0-9a-f]{6,}")
BIG = 2000
_prog = None


QUIET = False


def progress(s):
    if _prog and not QUIET:
        with open(_prog, "a") as fh:
            fh.write(s + "\n")


def is_obj(v):
    return factory.is_bound(type(v))


def members(o):
    """([(property, can be set)], [method])"""
    props, meths = [], []
    for n in sorted(dir(type(o))):
        if n.startswith("_"):
            continue
        s = inspect.getattr_static(type(o), n, None)
        if isinstance(s, property):
            if n not in ("this", "thisown"):  # SWIG's own
                props.append((n, s.fset is not None))
        elif (
            callable(s) or isinstance(s, (staticmethod, classmethod))
        ) and not DENY.match(n):
            meths.append(n)
    return props, meths


def norm(v, depth=0):
    """A value as something json can hold and two versions can compare."""
    if v is None or isinstance(v, bool):
        return v
    if isinstance(v, str):
        return ADDRESS.sub("0x", v)
    if isinstance(v, (int, np.integer)):
        return int(v)
    if isinstance(v, (float, np.floating)):
        v = float(v)
        return v if math.isfinite(v) else {"nonfinite": repr(v)}
    if isinstance(v, complex):
        return {"complex": [norm(v.real), norm(v.imag)]}
    if isinstance(v, bytes):
        return {"bytes": len(v)}
    if isinstance(v, np.ndarray):
        if v.dtype == object:
            return [norm(x, depth + 1) for x in v.flat[:50]]
        a = np.asarray(v)
        r = {"shape": list(a.shape), "dtype": a.dtype.kind}
        if a.dtype.kind not in "biuf":
            r["text"] = str(a.ravel()[:20])
            return r
        f = a.astype(float).ravel()
        if f.size <= BIG:
            r["data"] = [norm(x) for x in f]
        else:
            g = np.where(np.isfinite(f), f, 0.0)
            w = np.cos(np.arange(f.size) * 0.37)
            r["sum"] = [
                norm(g.sum()),
                norm(np.abs(g).sum()),
                norm((g * w).sum()),
                int((~np.isfinite(f)).sum()),
            ]
            r["first"] = [norm(x) for x in f[:20]]
        return r
    if isinstance(v, (list, tuple)):
        return [norm(x, depth + 1) for x in v[:200]] + (
            [{"more": len(v) - 200}] if len(v) > 200 else []
        )
    if isinstance(v, dict):
        return {str(k): norm(x, depth + 1) for k, x in list(v.items())[:200]}
    if is_obj(v):
        r = {"class": type(v).__name__}
        if r["class"].startswith("AutoDerivative"):
            # Whatever the depth: the value is what a result is compared by.
            try:
                r[".value"] = norm(v.value)
                r[".gradient"] = norm(np.array(v.gradient), DEPTH)
            except BaseExc as e:
                r[".value"] = {"exc": type(e).__name__}
            return r
        if depth >= DEPTH:
            return r
        for n, _ in members(v)[0]:
            try:
                r["." + n] = norm(getattr(v, n), depth + 1)
            except BaseExc as e:
                r["." + n] = {"exc": type(e).__name__}
        if len(r) == 1:
            try:
                r["str"] = ADDRESS.sub("0x", str(v)[:300])
            except BaseExc:
                pass
        return r
    if isinstance(v, (set, frozenset)):
        return sorted(str(x) for x in v)[:200]
    if callable(v) or inspect.ismodule(v):
        return {"type": type(v).__name__}
    try:
        return {"type": type(v).__name__, "str": ADDRESS.sub("0x", str(v)[:300])}
    except BaseExc:
        return {"type": type(v).__name__}


# Methods found to change the object (find_mutators): not called by observe.
MUT = {x for x in os.environ.get("BH_MUT", "").split("|") if x}


def observe(o, tag, with_str=True, only=None):
    """{"p:NAME" or "m:NAME": value} for the properties and the methods that
    take no argument. With only, the properties and that one method."""
    props, meths = members(o)
    meths = [n for n in meths if n not in MUT]
    if only is not None:
        meths = [n for n in meths if n == only]
        with_str = False
    r = {}
    for n, _ in props:
        k = "p:" + n
        if f"{type(o).__name__}.{k}" in SKIP:
            continue
        progress(f"{tag} {type(o).__name__}.{k}")
        try:
            r[k] = norm(getattr(o, n))
        except BaseExc as e:
            if isinstance(e, (KeyboardInterrupt, SystemExit)):
                raise
            r[k] = {"exc": type(e).__name__, "msg": str(e)[:200]}
    for n in meths:
        k = "m:" + n
        if f"{type(o).__name__}.{k}" in SKIP:
            continue
        progress(f"{tag} {type(o).__name__}.{k}")
        try:
            f = getattr(o, n)
            r[k] = norm(f())
        except (TypeError, NotImplementedError):
            continue  # it needs arguments
        except BaseExc as e:
            if isinstance(e, (KeyboardInterrupt, SystemExit)):
                raise
            r[k] = {"exc": type(e).__name__, "msg": str(e)[:200]}
    if with_str:
        progress(f"{tag} {type(o).__name__}.str")
        try:
            r["str"] = ADDRESS.sub("0x", str(o)[:4000])
        except BaseExc as e:
            r["str"] = {"exc": type(e).__name__}
    return r


def copy(o):
    return pickle.loads(pickle.dumps(o))


def other_process(o, tag):
    """The observation of the object made in a new process, in an empty
    directory (None if it can't be pickled)."""
    d = tempfile.mkdtemp(prefix="orc_", dir=".")
    try:
        with open(d + "/o.pkl", "wb") as fh:
            pickle.dump(o, fh)
        emptydir = os.path.join(d, "cwd")
        os.mkdir(emptydir)
        p = subprocess.run(
            [
                sys.executable,
                os.path.abspath(__file__),
                "--load",
                "../o.pkl",
                "../o.json",
            ],
            cwd=emptydir,
            capture_output=True,
            text=True,
            timeout=200,
            check=False,
            env=dict(os.environ, BH_MUT="|".join(sorted(MUT))),
        )
        if p.returncode != 0 or not os.path.exists(d + "/o.json"):
            return {"failed": f"rc {p.returncode}: " + p.stderr[-300:]}
        with open(d + "/o.json") as fh:
            return json.load(fh)
    finally:
        import shutil

        shutil.rmtree(d, ignore_errors=True)


def perturb(v, depth=0):
    """A value a little different from v, of the same kind; None if we have
    no way to make one."""
    if isinstance(v, bool):
        return not v
    if isinstance(v, (int, np.integer)):
        return int(v) + 1
    if isinstance(v, (float, np.floating)):
        if not math.isfinite(v):
            return None
        return float(v) + max(abs(float(v)), 1.0) * 1e-3
    if isinstance(v, np.ndarray):
        if v.size == 0:
            return None
        if v.dtype.kind == "f":
            a = v.copy()
            a += np.maximum(np.abs(a), 1.0) * 1e-3
            return a
        if v.dtype.kind == "b":
            a = v.copy()
            a.flat[0] = not a.flat[0]
            return a
        return None
    if is_obj(v) and depth < 2:
        try:
            c = copy(v)
        except BaseExc:
            return None
        for n, can_set in members(c)[0]:
            if not can_set:
                continue
            try:
                x = perturb(getattr(c, n), depth + 1)
                if x is None:
                    continue
                setattr(c, n, x)
                return c
            except BaseExc:
                continue
        return None
    return None


def new_object(name, label):
    for lab, o in factory.instances(name, 8):
        if lab == label:
            return o
    return None


def find_mutators(name, label):
    """The methods without arguments that change what the properties say."""
    o = new_object(name, label)
    if o is None:
        return []
    r = []
    p0 = observe(o, label + " mut", only="")
    for n in members(o)[1]:
        if n in MUT:
            continue
        observe(o, label + " mut", only=n)
        p1 = observe(o, label + " mut", only="")
        if diff(p0, p1):
            r.append(n)
            p0 = p1
    return r


def set_check(name, label, n):
    """The set oracle for property n of the object with this label."""
    tag = f"{label} set:{n}"
    if f"{name}.set:{n}" in SKIP:
        return {"skipped": True}

    def new():
        return new_object(name, label)

    o = new()
    if o is None:
        return {"note": "no object"}
    before = observe(o, tag, with_str=False)
    progress(f"{tag} {name}.set:{n}")
    try:
        v = perturb(getattr(o, n))
    except BaseExc as e:
        return {"note": "get: " + type(e).__name__}
    if v is None:
        return {"note": "no value to set"}
    try:
        setattr(o, n, v)
    except BaseExc as e:
        if isinstance(e, (KeyboardInterrupt, SystemExit)):
            raise
        return {"note": "set raised " + type(e).__name__ + ": " + str(e)[:120]}
    r = {}
    a = observe(o, tag, with_str=False)
    r["changed"] = len(diff(before, a))
    got = diff(norm(v), a.get("p:" + n), tol=1e-12)
    if got:
        r["set_get"] = got[:5]
    try:
        b = observe(copy(o), tag, with_str=False)
        d = diff(a, b)
        if d:
            r["A_B"] = d
    except BaseExc as e:
        r["copy"] = type(e).__name__ + ": " + str(e)[:120]
        b = None
    o2 = new()
    try:
        v2 = perturb(getattr(o2, n))
        setattr(o2, n, v2)
        c = observe(o2, tag, with_str=False)
        d = diff(a, c)
        if d:
            r["A_C"] = d
        if b is not None:
            d = diff(b, c)
            if d:
                r["B_C"] = d
    except BaseExc as e:
        r["fresh"] = type(e).__name__ + ": " + str(e)[:120]
    return r


def run_class(name):
    res = {}
    for label, o in factory.instances(name, 4):
        r = {}
        res[label] = r
        obs = observe(o, label)
        d = diff(obs, observe(o, label + " twice"))
        if d:
            # Is it a method that changes the object? Then leave it out.
            m = [n for n in find_mutators(name, label) if n not in MUT]
            if m:
                MUT.update(m)
                o = new_object(name, label)
                obs = observe(o, label)
                d = diff(obs, observe(o, label + " twice"))
        if MUT:
            r["mutators"] = sorted(MUT)
        r["obs"] = obs
        if d:
            r["twice"] = d
        progress(f"{label} {name}.copy")
        if f"{name}.copy" not in SKIP:
            try:
                c = copy(o)
            except BaseExc as e:
                c = None
                r["copy"] = "can't: " + type(e).__name__ + ": " + str(e)[:120]
            if c is not None:
                d = diff(obs, observe(c, label + " copy"))
                if d:
                    r["copy"] = d
                progress(f"{label} {name}.proc")
                if f"{name}.proc" not in SKIP:
                    try:
                        po = other_process(o, label)
                        d = (
                            [("", "", po["failed"])]
                            if "failed" in po
                            else diff(obs, po)
                        )
                    except BaseExc as e:
                        d = [("", "", type(e).__name__ + ": " + str(e)[:200])]
                    if d:
                        r["proc"] = d
        st = {}
        for n, can_set in members(o)[0]:
            if can_set:
                x = set_check(name, label, n)
                if x:
                    st[n] = x
        if st:
            r["set"] = st
    return res


def main():
    global _prog
    if sys.argv[1] == "--load":
        with open(sys.argv[2], "rb") as fh:
            o = pickle.load(fh)
        r = observe(o, "load")
        with open(sys.argv[3], "w") as fh:
            json.dump(r, fh)
        return
    name, out = sys.argv[1:3]
    _prog = out + ".progress"
    res = run_class(name)
    with open(out, "w") as fh:
        json.dump(
            {"class": name, "version": factory.VERSION, "objects": res}, fh, indent=0
        )
    progress("DONE")


if __name__ == "__main__":
    main()
