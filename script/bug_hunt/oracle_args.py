"""The oracles of step F5 for the methods that take arguments, one class
(run by oracle_drv.py with BH_ORACLE=args).

Usage: python oracle_args.py CLASS OUT.json            2.0: plan and call
       python oracle_args.py CLASS OUT.json PLAN.json  replay a plan (1.28)

oracle_one.py covers what an object says with no argument. Here each
method is called with valid arguments. An argument is made by a "recipe":
a name that stands for a value made from the object itself (the middle
pixel of its image, a time a third of the way through its time range, the
ground point its middle pixel sees) or a fixed value. Under 2.0 the
signature of each overload gives the types; for each parameter the
recipes of that type are tried until a call returns without an error. The
calls that worked are the plan, written to OUT.json.plan. The same plan is
replayed under 1.28, which has no signatures to read.

Checks made here: the same call twice; the call on a pickled copy that has
made no call before; all calls again in reverse order on another copy.
oracle_report.py compares the two versions and each method with its
_with_derivative form.

The share of overloads for which a call worked is reported: a probe where
most calls raise tests little.
"""

import inspect
import itertools
import json
import os
import pickle
import sys
import warnings

warnings.simplefilter("ignore")
import numpy as np

R = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, R)
import factory
import geocal
import oracle_one
from oracle_one import DENY, norm
from oracle_one_diff import diff

BaseExc = BaseException
SKIP = oracle_one.SKIP
MAXCOMBO = 24
KEEP = 2
PRE = "geocal_cxx._bindings."


def dims(o):
    """(number of lines, number of samples) of what the object describes."""
    r = []
    for n in ("number_line", "number_sample"):
        v = None
        try:
            v = getattr(o, n)
            if callable(v):
                try:
                    v = v()
                except TypeError:
                    v = v(0)
        except BaseExc:
            v = None
        r.append(int(v) if isinstance(v, (int, np.integer)) and 0 < v < 10**7 else 10)
    return r


def times(o):
    try:
        a, b = o.min_time, o.max_time
        if b - a > 0 and b - a < 1e7:
            return a, b
    except BaseExc:
        pass
    try:
        t = o.time
        if type(t).__name__ == "Time":
            return t - 1.0, t + 1.0
    except BaseExc:
        pass
    t = geocal.Time.parse_time("2015-06-01T12:00:00Z")
    return t, t + 100.0


def ic(o, fl, fs):
    nl, ns = dims(o)
    try:
        lo, hi = o.min_line, o.max_line
        return geocal.ImageCoordinate(lo + (hi - lo) * fl, (ns - 1) * fs)
    except BaseExc:
        return geocal.ImageCoordinate((nl - 1) * fl, (ns - 1) * fs)


def gc_self(o):
    if isinstance(o, geocal.GroundCoordinate):
        return o
    if hasattr(o, "ground_coordinate") and hasattr(o, "image_coordinate"):
        return o.ground_coordinate(ic(o, 0.5, 0.5))
    mi = o if type(o).__name__ == "MapInfo" else getattr(o, "map_info", None)
    if mi is not None:
        return mi.ground_coordinate(mi.number_x_pixel / 2.0, mi.number_y_pixel / 2.0)
    if hasattr(o, "position_cf") and not callable(o.position_cf):
        return o.position_cf
    raise ValueError("no ground point")


def gc_near(o):
    g = geocal.Geodetic(gc_self(o))
    return geocal.Geodetic(
        g.latitude + 1e-4, g.longitude - 2e-4, g.height_reference_surface + 10
    )


def ad(x, i=0, n=2):
    return geocal.AutoDerivativeDouble(float(x), i, n)


def pool(name):
    r = factory.instances(name, 1)
    if not r:
        raise ValueError("no object")
    return r[0][1]


# name -> function of the object. The name is what a plan holds.
RECIPE = {
    "i0": lambda o: 0,
    "i1": lambda o: 1,
    "i2": lambda o: 2,
    "i5": lambda o: 5,
    "f0": lambda o: 0.0,
    "f1": lambda o: 1.0,
    "f.3": lambda o: 0.3,
    "f100": lambda o: 100.0,
    "true": lambda o: True,
    "false": lambda o: False,
    "none": lambda o: None,
    "ic_mid": lambda o: ic(o, 0.5, 0.5),
    "ic_q": lambda o: ic(o, 0.26, 0.71),
    "ic_11": lambda o: geocal.ImageCoordinate(1, 1),
    "fc_mid": lambda o: geocal.FrameCoordinate(
        (dims(o)[0] - 1) * 0.5, (dims(o)[1] - 1) * 0.5
    ),
    "fc_q": lambda o: geocal.FrameCoordinate(
        (dims(o)[0] - 1) * 0.26, (dims(o)[1] - 1) * 0.71
    ),
    "fcwd_q": lambda o: geocal.FrameCoordinateWithDerivative(
        ad((dims(o)[0] - 1) * 0.26, 0), ad((dims(o)[1] - 1) * 0.71, 1)
    ),
    "t_mid": lambda o: times(o)[0] + (times(o)[1] - times(o)[0]) * 0.5,
    "t_q": lambda o: times(o)[0] + (times(o)[1] - times(o)[0]) * 0.3,
    "twd_q": lambda o: (
        geocal.TimeWithDerivative(times(o)[0])
        + ad((times(o)[1] - times(o)[0]) * 0.3, 0)
    ),
    "gc_self": gc_self,
    "gc_near": gc_near,
    "gc_fix": lambda o: geocal.Geodetic(35.0, -118.0, 100.0),
    "cf_self": lambda o: geocal.Ecr(gc_self(o)),
    "cf_near": lambda o: geocal.Ecr(gc_near(o)),
    "cf_fix": lambda o: geocal.Ecr(geocal.Geodetic(35.0, -118.0, 100.0)),
    "dem100": lambda o: geocal.SimpleDem(100.0),
    "dem_self": lambda o: o.dem,
    "slv": lambda o: geocal.ScLookVector(0.01, 0.02, 1.0),
    "slvwd": lambda o: geocal.ScLookVectorWithDerivative(
        ad(0.01, 0), ad(0.02, 1), ad(1.0)
    ),
    "dcs": lambda o: geocal.DcsLookVector(0.01, 0.02, 1.0),
    "cflv": lambda o: geocal.CartesianFixedLookVector(-0.3, 0.2, -0.9),
    "cilv": lambda o: geocal.CartesianInertialLookVector(-0.3, 0.2, -0.9),
    "ad1": lambda o: ad(1.0, 0),
    "ad.3": lambda o: ad(0.3, 0),
    "sf3": lambda o: [1.0, 2.0, 3.0],
    "si2": lambda o: [0, 1],
    "a3": lambda o: np.array([1.0, 2.0, 3.0]),
    "a2": lambda o: np.array([1.0, 2.0]),
    "a33": lambda o: np.eye(3),
    "a_parm": lambda o: np.array(o.parameter) * 1.0,
    "a_lines": lambda o: np.array([1.0, 2.0, 3.5]),
    "q": lambda o: geocal.Quaternion_double(1, 0, 0, 0),
}

BY_TYPE = {
    "int": ["i0", "i1", "i2", "i5"],
    "float": ["f1", "f.3", "f100", "f0"],
    "bool": ["true", "false"],
    "ImageCoordinate": ["ic_q", "ic_mid", "ic_11"],
    "FrameCoordinate": ["fc_q", "fc_mid"],
    "FrameCoordinateWithDerivative": ["fcwd_q"],
    "Time": ["t_q", "t_mid"],
    "TimeWithDerivative": ["twd_q"],
    "GroundCoordinate": ["gc_near", "gc_self", "gc_fix", "cf_self"],
    "CartesianFixed": ["cf_near", "cf_self", "cf_fix"],
    "Dem": ["dem_self", "dem100"],
    "ScLookVector": ["slv"],
    "ScLookVectorWithDerivative": ["slvwd"],
    "DcsLookVector": ["dcs"],
    "CartesianFixedLookVector": ["cflv"],
    "CartesianInertialLookVector": ["cilv"],
    "AutoDerivativeDouble": ["ad.3", "ad1"],
    "collections.abc.Sequence[float]": ["sf3"],
    "collections.abc.Sequence[int]": ["si2"],
    "numpy.typing.ArrayLike": ["a_parm", "a3", "a2", "a33", "a_lines"],
    "Quaternion_double": ["q"],
}


def make(recipe, o):
    if recipe.startswith("pool:"):
        return pool(recipe[5:])
    return RECIPE[recipe](o)


_cands = {}


def candidates(t):
    """The recipes for a parameter annotated t (2.0 only)."""
    t = t.strip()
    extra = []
    if t.endswith("| None"):
        t = t[:-6].strip()
        extra = ["none"]
    t = t.removeprefix(PRE)
    if t in BY_TYPE:
        return BY_TYPE[t] + extra
    if t not in _cands:
        r = []
        import geocal_cxx._bindings as b

        c = getattr(b, t, None) if "." not in t and "[" not in t else None
        if inspect.isclass(c):
            import typed_one_bases

            names = [t] + sorted(n for n in typed_one_bases.subclasses(t) if n != t)
            for n in names:
                if factory.instances(n, 1):
                    r.append("pool:" + n)
                if len(r) >= 2:
                    break
        _cands[t] = r
    return _cands[t] + extra


def split_sig(s):
    body = s[s.index("(") + 1 : s.rindex(")")]
    depth = 0
    cur = ""
    parts = []
    for ch in body:
        if ch in "[(":
            depth += 1
        if ch in "])":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append(cur)
            cur = ""
        else:
            cur += ch
    if cur.strip():
        parts.append(cur)
    ts = []
    for p in parts:
        p = p.strip()
        if p in ("self", "/", "*") or p.startswith("*") or ":" not in p:
            continue
        ts.append(p.split(":", 1)[1].rsplit(" = ", 1)[0].strip())
    return ts


def call(o, m, recipes):
    """The normalized result of the call, or {"exc": ...}."""
    try:
        args = [make(r, o) for r in recipes]
    except BaseExc as e:
        return {"exc": "recipe", "msg": type(e).__name__ + ": " + str(e)[:100]}
    try:
        return norm(getattr(o, m)(*args))
    except BaseExc as e:
        if isinstance(e, (KeyboardInterrupt, SystemExit)):
            raise
        return {"exc": type(e).__name__, "msg": str(e)[:200]}


def key(m, recipes):
    return m + "(" + ",".join(recipes) + ")"


def skipped(name, m, recipes):
    return f"{name}.{m}" in SKIP or f"{name}.{key(m, recipes)}" in SKIP


def mark(label, name, m, recipes):
    """Name the call about to be made in the progress file (the last word
    is what the driver puts on the skip list if the call never returns)."""
    oracle_one.progress(f"{label} {name}.{key(m, recipes)}".replace("\n", " "))


def state(o):
    """What the object says about itself, to see whether a call changed it."""
    # Quiet: the progress file has to keep naming the call being tried.
    oracle_one.QUIET = True
    try:
        return json.dumps(
            [str(o), oracle_one.observe(o, "state", only="")], sort_keys=True
        )
    except BaseExc:
        return None
    finally:
        oracle_one.QUIET = False


def plan_object(name, label, o, stat):
    """[[method, [recipe...]]] of calls that work on the object."""
    plan = []
    mut = set()
    for m in sorted(dir(type(o))):
        if m.startswith("_") or DENY.match(m) or f"{name}.{m}" in SKIP:
            continue
        raw = inspect.getattr_static(type(o), m, None)
        if type(raw).__name__ != "nb_method":
            continue
        for s in raw.__nb_signature__:
            try:
                ts = split_sig(s[0])
            except BaseExc:
                continue
            if not ts:
                continue
            stat["overloads"] += 1
            cs = [candidates(t) for t in ts]
            if any(not c for c in cs):
                stat["no_recipe"] += 1
                continue
            got = 0
            for combo in itertools.islice(itertools.product(*cs), MAXCOMBO):
                combo = list(combo)
                if [m, combo] in plan:
                    got += 1
                    continue
                if skipped(name, m, combo):
                    continue
                s0 = state(o)
                mark(label, name, m, combo)
                r = call(o, m, combo)
                if isinstance(r, dict) and "exc" in r:
                    continue
                if state(o) != s0:
                    mut.add(m)
                    o = oracle_one.new_object(name, label)
                    break
                plan.append([m, combo])
                got += 1
                if got >= KEEP:
                    break
            stat["worked"] += got > 0
    return [p for p in plan if p[0] not in mut], sorted(mut)


def run_object(name, label, plan):
    r = {}
    o = oracle_one.new_object(name, label)
    if o is None:
        return {"note": "no object"}
    try:
        c1, c2 = pickle.loads(pickle.dumps(o)), pickle.loads(pickle.dumps(o))
    except BaseExc:
        c1 = c2 = None
    calls = {}
    twice = []
    for m, rec in plan:
        k = key(m, rec)
        mark(label, name, m, rec)
        calls[k] = call(o, m, rec)
        diff(calls[k], call(o, m, rec), 1e-13, "/" + k, twice)
    r["calls"] = calls
    if twice:
        r["twice"] = twice
    if c1 is not None:
        d = []
        for m, rec in plan:
            mark(label + " copy", name, m, rec)
            diff(calls[key(m, rec)], call(c1, m, rec), 1e-13, "/" + key(m, rec), d)
        if d:
            r["copy"] = d
        d = []
        for m, rec in reversed(plan):
            mark(label + " order", name, m, rec)
            diff(calls[key(m, rec)], call(c2, m, rec), 1e-13, "/" + key(m, rec), d)
        if d:
            r["order"] = d
    return r


def main():
    name, out = sys.argv[1:3]
    oracle_one._prog = out + ".progress"
    stat = {"overloads": 0, "no_recipe": 0, "worked": 0}
    res = {}
    if len(sys.argv) > 3:
        with open(sys.argv[3]) as fh:
            plans = json.load(fh)
    else:
        plans = {}
        for label, o in factory.instances(name, 2):
            plan, mut = plan_object(name, label, o, stat)
            plans[label] = plan
            if mut:
                res.setdefault(label, {})["mutators"] = mut
        with open(out + ".plan", "w") as fh:
            json.dump(plans, fh)
    for label, plan in plans.items():
        plan = [p for p in plan if not skipped(name, p[0], p[1])]
        res.setdefault(label, {}).update(run_object(name, label, plan))
    with open(out, "w") as fh:
        json.dump(
            {"class": name, "version": factory.VERSION, "stat": stat, "objects": res},
            fh,
            indent=0,
        )
    oracle_one.progress("DONE")


if __name__ == "__main__":
    main()
