"""Conformance checks of step F4 for the objects of one class.

Usage: py.sh python conform_one.py CLASS OUT.json

A check is written once per interface (Camera, Orbit, TimeTable,
ImageGroundConnection, WithParameter ...) and run on every factory object
whose class has that interface, with valid input made from the object
itself. Each check is a number that has to be below a tolerance (a round
trip error, a value against its derivative form, a jacobian against a
finite difference) or a condition that has to hold. Per object and check
the result holds how often it ran, how often it failed, the worst value and
a few examples. A call that raises is counted under the check's name with
" (raised)" added: for a point off the detector that may be right, so it is
read, not counted as a failure.

conform_drv.py runs this over all classes, conform_report.py prints it.
"""

import json
import math
import os
import pickle
import sys

import numpy as np

R = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, R)
import factory
import geocal as g
import typed_one_bases

BaseExc = Exception
AD = g.AutoDerivativeDouble
ONLY = os.environ.get("BH_CHECK")  # run only the interface named


class Result:
    """The checks of one object."""

    def __init__(self):
        self.c = {}

    def _e(self, name, tol=None):
        return self.c.setdefault(
            name, {"n": 0, "fail": 0, "worst": 0.0, "tol": tol, "ex": []}
        )

    def num(self, name, err, tol, detail=""):
        """A number that has to be at most tol. NaN fails."""
        e = self._e(name, tol)
        e["n"] += 1
        err = float(err)
        bad = not (err <= tol)
        if bad:
            e["fail"] += 1
        if math.isnan(err) or err > e["worst"] or (bad and not e["ex"]):
            e["worst"] = err if not math.isnan(err) else float("inf")
            if bad:
                e["ex"] = ([f"{detail}: {err:.6g}"] + e["ex"])[:4]

    def ok(self, name, cond, detail=""):
        e = self._e(name)
        e["n"] += 1
        if not cond:
            e["fail"] += 1
            if len(e["ex"]) < 4:
                e["ex"].append(str(detail)[:200])

    def raised(self, name, exc, detail=""):
        e = self._e(name + " (raised)")
        e["n"] += 1
        if len(e["ex"]) < 3:
            m = str(exc).strip().splitlines()
            e["ex"].append(f"{detail}: {type(exc).__name__}: {m[0][:120] if m else ''}")


def unit(v):
    v = np.array(v, dtype=float)
    n = np.linalg.norm(v)
    return v / n if n > 0 else v


def vals(v):
    """The values of a sequence of AutoDerivative."""
    return np.array([x.value for x in v])


def grads(v, n):
    """The gradients of a sequence of AutoDerivative, as rows of n."""
    r = np.zeros((len(v), n))
    for i, x in enumerate(v):
        gr = np.array(x.gradient)
        if gr.size == n:
            r[i] = gr
    return r


def adv(a):
    """The values of an ArrayAd, or of a sequence of AutoDerivative."""
    return np.array(a.value, dtype=float).ravel() if hasattr(a, "jacobian") else vals(a)


def adj(a, n):
    """The jacobian of an ArrayAd or a sequence of AutoDerivative, n columns
    (zeros if it has no gradient)."""
    if not hasattr(a, "jacobian"):
        return grads(a, n)
    j = np.array(a.jacobian, dtype=float)
    return (
        j if j.ndim == 2 and j.shape[1] == n else np.zeros((np.array(a.value).size, n))
    )


def copy_of(o):
    """A copy to change, so the factory's object stays as it is. None if the
    class doesn't pickle."""
    try:
        return pickle.loads(pickle.dumps(o))
    except BaseExc:
        return None


def jac_err(an, fd):
    """How far an analytic jacobian is from a finite difference one, relative
    to the size of the larger column entry (so a column of zeros against a
    column of numbers shows, and noise on a tiny entry doesn't)."""
    an, fd = np.array(an, dtype=float), np.array(fd, dtype=float)
    if an.shape != fd.shape:
        return float("inf")
    if an.size == 0:
        return 0.0
    scale = np.maximum(np.abs(an), np.abs(fd)).max(axis=0, keepdims=True)
    scale = np.where(scale > 0, scale, 1.0)
    return float(np.abs((an - fd) / scale).max())


def fd_parameter(o, f, rel=1e-6):
    """Central finite difference of f() (an array) with the object's
    parameter_subset: one column per parameter. The parameter is put back."""
    p0 = np.array(o.parameter_subset, dtype=float)
    cols = []
    try:
        for k in range(p0.size):
            # Relative to the parameter (a pitch of 4e-7 can't take a step of
            # 1e-6); an absolute step only for a parameter that is zero.
            h = rel * abs(p0[k]) if abs(p0[k]) > 1e-12 else rel
            p = p0.copy()
            p[k] = p0[k] + h
            o.parameter_subset = p
            a = np.array(f(), dtype=float).ravel()
            p[k] = p0[k] - h
            o.parameter_subset = p
            b = np.array(f(), dtype=float).ravel()
            cols.append((a - b) / (2 * h))
    finally:
        o.parameter_subset = p0
    return np.array(cols).T if cols else np.zeros((0, 0))


def jac_parameter_err(o, f, an):
    """The analytic jacobian `an` of f() with parameter_subset against finite
    differences. The right step isn't known (parameters are meters,
    arcseconds, pixels, and often zero), so three step sizes are tried and
    the best agreement is returned: a wrong jacobian agrees with none."""
    return min(jac_err(an, fd_parameter(o, f, rel)) for rel in (1e-6, 1e-4, 1e-2))


# ---------------------------------------------------------------------
# WithParameter


def with_parameter(o, r, label):
    try:
        p = np.array(o.parameter, dtype=float)
        mask = np.array(o.parameter_mask, dtype=bool)
        sub = np.array(o.parameter_subset, dtype=float)
        names = list(o.parameter_name)
        nsub = list(o.parameter_name_subset)
    except BaseExc as e:
        r.raised("parameter read", e)
        return
    r.ok(
        "parameter_mask has the size of parameter",
        mask.size == p.size,
        (mask.size, p.size),
    )
    r.ok(
        "parameter_name has the size of parameter",
        len(names) == p.size,
        (len(names), p.size),
    )
    if mask.size == p.size:
        r.ok(
            "parameter_subset is parameter[mask]",
            sub.size == mask.sum() and np.array_equal(sub, p[mask]),
            (sub.tolist()[:6], p[mask].tolist()[:6]),
        )
        if len(names) == p.size:
            r.ok(
                "parameter_name_subset is parameter_name[mask]",
                nsub == [n for n, m in zip(names, mask, strict=True) if m],
                nsub[:4],
            )
    try:
        pw = o.parameter_with_derivative
        r.num(
            "parameter_with_derivative value",
            np.abs(np.array(pw.value, dtype=float).ravel() - p).max()
            if p.size
            else 0.0,
            0.0,
        )
    except BaseExc as e:
        r.raised("parameter_with_derivative", e)
    c = copy_of(o)
    if c is None or p.size == 0:
        return
    # Set what was read: nothing may change.
    try:
        c.parameter = p
        r.num(
            "parameter set to itself",
            np.abs(np.array(c.parameter, dtype=float) - p).max(),
            1e-12 * max(1.0, np.abs(p).max()),
        )
    except BaseExc as e:
        r.raised("parameter set to itself", e)
        return
    # Set a nearby value, read it back, and see that a copy has it too.
    if sub.size:
        s2 = sub * (1 + 1e-7) + 1e-9
        try:
            c.parameter_subset = s2
            got = np.array(c.parameter_subset, dtype=float)
            r.num(
                "parameter_subset set then get",
                np.abs(got - s2).max() / max(1.0, np.abs(s2).max()),
                1e-12,
                "relative",
            )
            full = np.array(c.parameter, dtype=float)
            if mask.size == p.size:
                r.num(
                    "parameter_subset set leaves the unmasked alone",
                    np.abs(full[~mask] - p[~mask]).max() if (~mask).any() else 0.0,
                    0.0,
                )
            c2 = copy_of(c)
            if c2 is not None:
                r.num(
                    "parameter after set is in the pickled copy",
                    np.abs(np.array(c2.parameter, dtype=float) - full).max()
                    / max(1.0, np.abs(full).max()),
                    1e-14,
                    "relative",
                )
        except BaseExc as e:
            r.raised("parameter_subset set then get", e)
    # The identity gradient.
    try:
        c = copy_of(o)
        c.add_identity_gradient()
        pw = c.parameter_with_derivative_subset
        jac = np.array(pw.jacobian, dtype=float)
        r.ok(
            "add_identity_gradient gives the identity",
            jac.shape == (sub.size, sub.size)
            and np.allclose(jac, np.eye(sub.size), rtol=0, atol=1e-9),
            jac.shape,
        )
    except BaseExc as e:
        r.raised("add_identity_gradient", e)


# ---------------------------------------------------------------------
# Camera


def camera_points(nl, ns):
    return [
        (0, 0),
        (0, ns - 1),
        (nl - 1, 0),
        (nl - 1, ns - 1),
        ((nl - 1) / 2, (ns - 1) / 2),
        (0.3, 0.7),
        (max(nl - 1.3, 0), ns / 3),
        (-0.5, -0.5),
        (nl - 0.5, ns - 0.5),
        (-5, -5),
        (nl + 5, ns + 5),
    ]


def camera(o, r, label):
    try:
        nb = o.number_band
    except BaseExc as e:
        r.raised("number_band", e)
        return
    for b in range(nb):
        nl, ns = o.number_line(b), o.number_sample(b)
        for ln, smp in camera_points(nl, ns):
            d = f"band {b} ({ln:g}, {smp:g})"
            try:
                slv = o.sc_look_vector(g.FrameCoordinate(ln, smp), b)
                fc2 = o.frame_coordinate(slv, b)
            except BaseExc as e:
                r.raised("camera round trip", e, d)
                continue
            r.num(
                "frame_coordinate(sc_look_vector(fc)) is fc, pixels",
                max(abs(fc2.line - ln), abs(fc2.sample - smp)),
                1e-3,
                d,
            )
            try:
                r.num(
                    "frame_line_coordinate is the line of frame_coordinate",
                    abs(o.frame_line_coordinate(slv, b) - fc2.line),
                    1e-9,
                    d,
                )
            except BaseExc as e:
                r.raised("frame_line_coordinate", e, d)
            try:
                sw = o.sc_look_vector_with_derivative(
                    g.FrameCoordinateWithDerivative(AD(ln), AD(smp)), b
                )
                r.num(
                    "sc_look_vector direction, value against with_derivative",
                    np.abs(unit(vals(sw.direction)) - unit(slv.direction)).max(),
                    1e-12,
                    d,
                )
                fw = o.frame_coordinate_with_derivative(
                    g.ScLookVectorWithDerivative(slv), b
                )
                r.num(
                    "frame_coordinate, value against with_derivative, pixels",
                    max(
                        abs(fw.line.value - fc2.line), abs(fw.sample.value - fc2.sample)
                    ),
                    1e-9,
                    d,
                )
            except BaseExc as e:
                r.raised("camera with_derivative", e, d)
            # d(look direction)/d(frame coordinate) against a finite difference.
            try:
                sw = o.sc_look_vector_with_derivative(
                    g.FrameCoordinateWithDerivative(AD(ln, 0, 2), AD(smp, 1, 2)), b
                )
                an = grads(sw.direction, 2)
                h = 1e-4
                fd = np.zeros((3, 2))
                for k, (dl, ds) in enumerate([(h, 0), (0, h)]):
                    a = vals(
                        o.sc_look_vector_with_derivative(
                            g.FrameCoordinateWithDerivative(AD(ln + dl), AD(smp + ds)),
                            b,
                        ).direction
                    )
                    c = vals(
                        o.sc_look_vector_with_derivative(
                            g.FrameCoordinateWithDerivative(AD(ln - dl), AD(smp - ds)),
                            b,
                        ).direction
                    )
                    fd[:, k] = (a - c) / (2 * h)
                r.num(
                    "d sc_look_vector / d frame coordinate against finite difference",
                    jac_err(an, fd),
                    1e-4,
                    d,
                )
            except BaseExc as e:
                r.raised("camera frame derivative", e, d)
    # d(frame coordinate)/d(parameter) against a finite difference.
    c = copy_of(o)
    if c is None:
        return
    try:
        n = np.array(c.parameter_subset).size
    except BaseExc:
        return
    if n == 0:
        return
    for b in range(nb):
        nl, ns = c.number_line(b), c.number_sample(b)
        for ln, smp in [((nl - 1) / 2, (ns - 1) / 2), (0.3, 0.7), (nl - 1, ns - 1)]:
            d = f"band {b} ({ln:g}, {smp:g})"
            try:
                slv = c.sc_look_vector(g.FrameCoordinate(ln, smp), b)
                c.add_identity_gradient()
                fw = c.frame_coordinate_with_derivative(
                    g.ScLookVectorWithDerivative(slv), b
                )
                an = grads([fw.line, fw.sample], n)

                def f(slv=slv, b=b):
                    fc = c.frame_coordinate(slv, b)
                    return [fc.line, fc.sample]

                r.num(
                    "d frame_coordinate / d parameter against finite difference",
                    jac_parameter_err(c, f, an),
                    1e-4,
                    d,
                )
            except BaseExc as e:
                r.raised("camera parameter jacobian", e, d)


# ---------------------------------------------------------------------
# TimeTable


def time_table(o, r, label):
    try:
        l0, l1 = o.min_line, o.max_line
        t0, t1 = o.min_time, o.max_time
    except BaseExc as e:
        r.raised("time table range", e)
        return
    r.ok(
        "min_line < max_line and min_time < max_time",
        l0 < l1 and t0 < t1,
        (l0, l1, str(t0), str(t1)),
    )
    lines = sorted(
        {l0, l0 + 0.5, l0 + 1, (l0 + l1) / 2, (l0 + l1) // 2, l1 - 1, l1 - 0.5}
    )
    far = max(1000, l1 - l0)  # well past any border a table allows
    last = None
    for ln in lines:
        for smp in (0.0, 10.25):
            d = f"({ln:g}, {smp:g})"
            try:
                t, fc = o.time(g.ImageCoordinate(ln, smp))
                ic = o.image_coordinate(t, fc)
            except BaseExc as e:
                r.raised("time table round trip", e, d)
                continue
            r.num(
                "image_coordinate(time(ic)) is ic, pixels",
                max(abs(ic.line - ln), abs(ic.sample - smp)),
                1e-3,
                d,
            )
            r.ok("time within min_time and max_time", t0 <= t <= t1, (d, str(t)))
            if smp == 0.0:
                if last is not None:
                    r.ok(
                        "time does not go back with the line",
                        t >= last[1],
                        (last[0], ln, t - last[1]),
                    )
                last = (ln, t)
            try:
                tw, fw = o.time_with_derivative(
                    g.ImageCoordinateWithDerivative(AD(ln), AD(smp))
                )
                r.num(
                    "time, value against with_derivative, seconds",
                    abs(tw.value - t),
                    1e-9,
                    d,
                )
                r.num(
                    "time frame coordinate, value against with_derivative",
                    max(abs(fw.line.value - fc.line), abs(fw.sample.value - fc.sample)),
                    1e-9,
                    d,
                )
                iw = o.image_coordinate_with_derivative(
                    g.TimeWithDerivative(t), g.FrameCoordinateWithDerivative(fc)
                )
                r.num(
                    "image_coordinate, value against with_derivative, pixels",
                    max(abs(iw.line.value - ic.line), abs(iw.sample.value - ic.sample)),
                    1e-9,
                    d,
                )
            except BaseExc as e:
                r.raised("time table with_derivative", e, d)
    for ln in (l0 - far, l1 + far):
        try:
            o.time(g.ImageCoordinate(ln, 0))
            r.ok(
                "time of a line outside the range raises",
                False,
                f"line {ln:g}, range {l0:g} to {l1:g}",
            )
        except BaseExc:
            r.ok("time of a line outside the range raises", True)
    for t in (t0 - 10, t1 + 10):
        try:
            o.image_coordinate(t, g.FrameCoordinate(0, 0))
            r.ok("image_coordinate of a time outside the range raises", False, str(t))
        except BaseExc:
            r.ok("image_coordinate of a time outside the range raises", True)


# ---------------------------------------------------------------------
# Orbit


def orbit_range(o):
    """The time range to test. An orbit good for all time (a KeplerOrbit by
    default is 1961 to 9999) is tested around a date the SPICE kernels of
    the test data cover."""
    t0, t1 = o.min_time, o.max_time
    if t1 - t0 > 1e8:
        t = g.Time.parse_time("2015-02-03T10:00:00Z")
        if t0 < t - 500 and t + 500 < t1:
            return t - 500, t + 500, False
    return t0, t1, True


def orbit_times(t0, t1):
    span = t1 - t0
    eps = min(1e-3, span / 1000)
    return [
        t0,
        t0 + eps,
        t0 + span * 0.25,
        t0 + span * 0.5,
        t0 + span * 0.731,
        t1 - eps,
    ]


def orbit(o, r, label):
    try:
        r.ok(
            "min_time < max_time",
            o.min_time < o.max_time,
            (str(o.min_time), str(o.max_time)),
        )
        t0, t1, whole = orbit_range(o)
    except BaseExc as e:
        r.raised("orbit range", e)
        return
    span = t1 - t0
    slv = g.ScLookVector(0.01, 0.02, 1.0)
    for t in orbit_times(t0, t1):
        d = f"min_time + {t - t0:.6g} s of {span:.6g}"
        try:
            od = o.orbit_data(t)
            pci = np.array(od.position_ci.position)
            pcf = np.array(od.position_cf.position)
        except BaseExc as e:
            r.raised("orbit_data inside the range", e, d)
            continue
        try:
            r.num(
                "orbit.position_ci is orbit_data.position_ci, m",
                np.abs(np.array(o.position_ci(t).position) - pci).max(),
                1e-6,
                d,
            )
            r.num(
                "orbit.position_cf is orbit_data.position_cf, m",
                np.abs(np.array(o.position_cf(t).position) - pcf).max(),
                1e-6,
                d,
            )
        except BaseExc as e:
            r.raised("orbit position", e, d)
        try:
            r.num(
                "position_cf is position_ci converted at the time, m",
                np.abs(np.array(od.position_ci.convert_to_cf(t).position) - pcf).max(),
                1e-3,
                d,
            )
        except BaseExc as e:
            r.raised("ci to cf", e, d)
        # Velocity against a finite difference of position, inside the range.
        h = min(1e-2, span / 100)
        ta, tb = max(t - h, t0), min(t + h, t1 - min(1e-6, span / 1e6))
        if tb - ta > 0:
            try:
                va = (
                    np.array(o.position_ci(tb).position)
                    - np.array(o.position_ci(ta).position)
                ) / (tb - ta)
                v = np.array(od.velocity_ci)
                r.num(
                    "velocity_ci against finite difference of position_ci, relative",
                    np.abs(va - v).max() / max(np.linalg.norm(v), 1e-3),
                    1e-4,
                    d,
                )
            except BaseExc as e:
                r.raised("velocity finite difference", e, d)
        # Look vectors there and back.
        for ab in (False, True):
            # With aberration the two directions are not exact inverses
            # (first order in v/c each way): 1e-7 is 7 cm from 700 km.
            tol = 1e-7 if ab else 1e-12
            try:
                ci = od.ci_look_vector(slv, ab)
                r.num(
                    f"sc_look_vector(ci_look_vector(slv)) is slv, aberration {ab}",
                    np.abs(
                        unit(od.sc_look_vector(ci, ab).direction) - unit(slv.direction)
                    ).max(),
                    tol,
                    d,
                )
                cf = od.cf_look_vector(slv, ab)
                r.num(
                    f"sc_look_vector(cf_look_vector(slv)) is slv, aberration {ab}",
                    np.abs(
                        unit(od.sc_look_vector(cf, ab).direction) - unit(slv.direction)
                    ).max(),
                    tol,
                    d,
                )
            except BaseExc as e:
                r.raised("look vector round trip", e, d)
        try:
            r.num(
                "orbit.cf_look_vector is orbit_data.cf_look_vector",
                np.abs(
                    unit(o.cf_look_vector(t, slv).direction)
                    - unit(od.cf_look_vector(slv, True).direction)
                ).max(),
                1e-12,
                d,
            )
        except BaseExc as e:
            r.raised("orbit.cf_look_vector", e, d)
        # Rotations keep angles: two look vectors, the angle between them.
        try:
            s2 = g.ScLookVector(-0.3, 0.1, 0.9)
            a0 = float(np.dot(unit(slv.direction), unit(s2.direction)))
            a1 = float(
                np.dot(
                    unit(od.ci_look_vector(slv, False).direction),
                    unit(od.ci_look_vector(s2, False).direction),
                )
            )
            r.num(
                "sc to ci keeps the angle between two look vectors",
                abs(a0 - a1),
                1e-12,
                d,
            )
        except BaseExc as e:
            r.raised("angle kept", e, d)
        # The derivative forms.
        try:
            odw = o.orbit_data(g.TimeWithDerivative(t))
            r.num(
                "position_ci, value against with_derivative, m",
                np.abs(adv(odw.position_ci_with_derivative) - pci).max(),
                1e-6,
                d,
            )
            r.num(
                "velocity_ci, value against with_derivative",
                np.abs(
                    adv(odw.velocity_ci_with_derivative) - np.array(od.velocity_ci)
                ).max(),
                1e-9,
                d,
            )
            cw = odw.cf_look_vector(g.ScLookVectorWithDerivative(slv), True)
            r.num(
                "cf_look_vector, value against with_derivative",
                np.abs(
                    unit(vals(cw.direction))
                    - unit(od.cf_look_vector(slv, True).direction)
                ).max(),
                1e-12,
                d,
            )
        except BaseExc as e:
            r.raised("orbit with_derivative", e, d)
        # d position / d time through TimeWithDerivative against the velocity.
        try:
            tw = g.TimeWithDerivative.time_pgs(AD(t.pgs, 0, 1))
            odw = o.orbit_data(tw)
            an = adj(odw.position_ci_with_derivative, 1)[:, 0]
            v = np.array(od.velocity_ci)
            # 1e-4: an interpolated orbit gives the derivative of its
            # interpolant, which is not exactly its interpolated velocity.
            r.num(
                "d position_ci / d time is velocity_ci, relative",
                np.abs(an - v).max() / max(np.linalg.norm(v), 1e-3),
                1e-4,
                d,
            )
        except BaseExc as e:
            r.raised("orbit time derivative", e, d)
    for t in (t0 - 10, t1 + 10) if whole else ():
        try:
            o.orbit_data(t)
            r.ok(
                "orbit_data outside the range raises",
                False,
                f"{t - t0:.6g} s from min_time, span {span:.6g}",
            )
        except BaseExc:
            r.ok("orbit_data outside the range raises", True)
    # d position / d parameter against a finite difference.
    c = copy_of(o)
    if c is None:
        return
    try:
        n = np.array(c.parameter_subset).size
    except BaseExc:
        return
    if n == 0 or n > 60:
        return
    for t in (t0 + span * 0.25, t0 + span * 0.731):
        d = f"min_time + {t - t0:.6g} s"
        try:
            c.add_identity_gradient()
            odw = c.orbit_data(g.TimeWithDerivative(t))
            an = np.vstack(
                [
                    adj(odw.position_ci_with_derivative, n),
                    grads(
                        odw.cf_look_vector(g.ScLookVectorWithDerivative(slv)).direction,
                        n,
                    ),
                ]
            )

            def f(t=t):
                od = c.orbit_data(t)
                return list(od.position_ci.position) + list(
                    od.cf_look_vector(slv).direction
                )

            r.num(
                "d (position, look vector) / d parameter against finite difference",
                jac_parameter_err(c, f, an),
                1e-4,
                d,
            )
        except BaseExc as e:
            r.raised("orbit parameter jacobian", e, d)


# ---------------------------------------------------------------------
# ImageGroundConnection


def igc_points(nl, ns):
    return [
        (0, 0),
        (0, ns - 1),
        (nl - 1, 0),
        (nl - 1, ns - 1),
        ((nl - 1) / 2, (ns - 1) / 2),
        (nl // 2, ns // 2),
        (0.3, 0.7),
        (nl / 3, ns * 0.77),
        (nl - 1.5, 0.5),
    ]


def dist_to_ray(p, origin, direction):
    u = unit(direction)
    w = np.array(p) - np.array(origin)
    return float(np.linalg.norm(w - np.dot(w, u) * u))


def igc(o, r, label):
    try:
        nl, ns = o.number_line, o.number_sample
    except BaseExc as e:
        r.raised("igc size", e)
        return
    good = []
    for ln, smp in igc_points(nl, ns):
        d = f"({ln:g}, {smp:g}) of {nl} x {ns}"
        try:
            gc = o.ground_coordinate(g.ImageCoordinate(ln, smp))
        except BaseExc as e:
            r.raised("ground_coordinate", e, d)
            continue
        try:
            ic = o.image_coordinate(gc)
            r.num(
                "image_coordinate(ground_coordinate(ic)) is ic, pixels",
                max(abs(ic.line - ln), abs(ic.sample - smp)),
                0.01,
                d,
            )
            good.append((ln, smp, gc))
        except BaseExc as e:
            r.raised("image_coordinate of its own ground point", e, d)
            continue
        try:
            ic2, ok = o.image_coordinate_with_status(gc)
            r.ok("image_coordinate_with_status succeeds on its own ground point", ok, d)
            if ok:
                r.num(
                    "image_coordinate_with_status is image_coordinate, pixels",
                    max(abs(ic2.line - ic.line), abs(ic2.sample - ic.sample)),
                    1e-3,
                    d,
                )
        except BaseExc as e:
            r.raised("image_coordinate_with_status", e, d)
        try:
            lv, pos = o.cf_look_vector(g.ImageCoordinate(ln, smp))
            cf = gc.convert_to_cf()
            r.num(
                "ground point is on the ray of cf_look_vector, m",
                dist_to_ray(cf.position, pos.position, lv.direction),
                0.5,
                d,
            )
            w = np.array(cf.position) - np.array(pos.position)
            r.ok(
                "ground point is in front of the sensor", np.dot(w, lv.direction) > 0, d
            )
            r.num(
                "cf_look_vector_lv is cf_look_vector",
                np.abs(
                    unit(o.cf_look_vector_lv(g.ImageCoordinate(ln, smp)).direction)
                    - unit(lv.direction)
                ).max(),
                1e-12,
                d,
            )
            r.num(
                "cf_look_vector_pos is cf_look_vector, m",
                np.abs(
                    np.array(o.cf_look_vector_pos(g.ImageCoordinate(ln, smp)).position)
                    - np.array(pos.position)
                ).max(),
                1e-6,
                d,
            )
        except BaseExc as e:
            r.raised("cf_look_vector", e, d)
        for h in (0.0, 1500.0):
            try:
                g2 = o.ground_coordinate_dem(g.ImageCoordinate(ln, smp), g.SimpleDem(h))
                r.num(
                    "ground_coordinate_dem is at the DEM's height, m",
                    abs(g2.height_reference_surface - h),
                    0.5,
                    f"{d}, height {h:g}",
                )
                i2 = o.image_coordinate(g2)
                r.num(
                    "image_coordinate(ground_coordinate_dem(ic)) is ic, pixels",
                    max(abs(i2.line - ln), abs(i2.sample - smp)),
                    0.01,
                    f"{d}, height {h:g}",
                )
                g3 = o.ground_coordinate_approx_height(g.ImageCoordinate(ln, smp), h)
                r.num(
                    "ground_coordinate_approx_height against ground_coordinate_dem, m",
                    g.distance(g2, g3),
                    50.0,
                    f"{d}, height {h:g}",
                )
            except BaseExc as e:
                r.raised("ground_coordinate_dem", e, f"{d}, height {h:g}")
        try:
            res = o.resolution_meter(g.ImageCoordinate(ln, smp))
            r.ok(
                "resolution_meter is positive and finite",
                res > 0 and math.isfinite(res),
                (d, res),
            )
        except BaseExc as e:
            r.raised("resolution_meter", e, d)
    if not good:
        return
    # Jacobian with the ground position against a finite difference.
    for ln, smp, gc in good[4:7] or good[:1]:
        d = f"({ln:g}, {smp:g})"
        try:
            cf = gc.convert_to_cf()
            an = np.array(o.image_coordinate_jac_cf(cf), dtype=float)
            fd = np.zeros((2, 3))
            h = 1.0
            for k in range(3):
                p = np.array(cf.position)
                p[k] += h
                a = o.image_coordinate(cf.create(p))
                p[k] -= 2 * h
                b = o.image_coordinate(cf.create(p))
                fd[:, k] = [
                    (a.line - b.line) / (2 * h),
                    (a.sample - b.sample) / (2 * h),
                ]
            r.num(
                "image_coordinate_jac_cf against finite difference",
                jac_err(an, fd),
                1e-2,
                d,
            )
        except BaseExc as e:
            r.raised("image_coordinate_jac_cf", e, d)
    # Jacobian with the parameters against a finite difference.
    c = copy_of(o)
    if c is None:
        return
    try:
        n = np.array(c.parameter_subset).size
    except BaseExc:
        return
    if n == 0 or n > 60:
        return
    for ln, smp, gc in good[4:6] or good[:1]:
        d = f"({ln:g}, {smp:g})"
        try:
            # The caller sets the gradients up (image_ground_connection.cc:150).
            c.add_identity_gradient()
            an = np.array(c.image_coordinate_jac_parm(gc), dtype=float)

            def f(gc=gc):
                ic = c.image_coordinate(gc)
                return [ic.line, ic.sample]

            r.ok(
                "image_coordinate_jac_parm has a column per parameter in the subset",
                an.shape == (2, n),
                (an.shape, n),
            )
            r.num(
                "image_coordinate_jac_parm against finite difference",
                jac_parameter_err(c, f, an),
                1e-2,
                d,
            )
        except BaseExc as e:
            r.raised("image_coordinate_jac_parm", e, d)


# ---------------------------------------------------------------------
# RasterImage


def windows(nl, ns, n=48):
    """A few windows of at most n by n: the top left corner, the middle, the
    bottom right corner."""
    wl, ws = min(n, nl), min(n, ns)
    r = {
        (0, 0, wl, ws),
        (nl - wl, ns - ws, wl, ws),
        ((nl - wl) // 2, (ns - ws) // 2, wl, ws),
    }
    return sorted(r)


def raster_image(o, r, label):
    try:
        nl, ns = o.number_line, o.number_sample
    except BaseExc as e:
        r.raised("image size", e)
        return
    r.ok("image has a size", nl > 0 and ns > 0, (nl, ns))
    if nl <= 0 or ns <= 0:
        return
    for l0, s0, wl, ws in windows(nl, ns):
        d = f"window ({l0}, {s0}) {wl} x {ws} of {nl} x {ns}"
        try:
            w = np.array(o.read(l0, s0, wl, ws))
            wd = np.array(o.read_double(l0, s0, wl, ws), dtype=float)
        except BaseExc as e:
            r.raised("read of a window", e, d)
            continue
        r.ok(
            "read returns the shape asked for",
            w.shape == (wl, ws) and wd.shape == (wl, ws),
            (d, w.shape, wd.shape),
        )
        if w.shape != (wl, ws) or wd.shape != (wl, ws):
            continue
        finite = np.isfinite(wd)
        scale = max(1.0, float(np.abs(wd[finite]).max())) if finite.any() else 1.0
        # A whole read against the same area read in pieces.
        try:
            hl, hs = max(wl // 2, 1), max(ws // 3, 1)
            parts = np.zeros_like(w)
            partd = np.zeros_like(wd)
            for a, b in ((0, hl), (hl, wl)):
                for c, e2 in ((0, hs), (hs, ws)):
                    if b > a and e2 > c:
                        parts[a:b, c:e2] = o.read(l0 + a, s0 + c, b - a, e2 - c)
                        partd[a:b, c:e2] = o.read_double(l0 + a, s0 + c, b - a, e2 - c)
            r.ok(
                "read of a window is the reads of its pieces",
                np.array_equal(parts, w),
                d,
            )
            r.ok(
                "read_double of a window is the reads of its pieces",
                np.array_equal(partd, wd, equal_nan=True),
                d,
            )
            rows = np.vstack(
                [
                    np.array(o.read_double(l0 + k, s0, 1, ws), dtype=float)
                    for k in range(min(wl, 5))
                ]
            )
            r.ok(
                "read_double row by row is the window",
                np.array_equal(rows, wd[: rows.shape[0]], equal_nan=True),
                d,
            )
        except BaseExc as e:
            r.raised("read in pieces", e, d)
        # read against read_double: the integer read of a value that is a whole number.
        whole = finite & (wd == np.round(wd)) & (np.abs(wd) < 2**31)
        r.ok(
            "read is read_double where the value is a whole number",
            np.array_equal(w[whole], wd[whole].astype(w.dtype)),
            d,
        )
        pts = [(0, 0), (wl - 1, ws - 1), (wl // 2, ws // 3), (wl // 3, ws - 1)]
        for a, b in pts:
            dd = f"({l0 + a}, {s0 + b})"
            try:
                r.ok(
                    "read of one pixel is the window's value",
                    o.read(l0 + a, s0 + b) == w[a, b],
                    (dd, w[a, b]),
                )
            except BaseExc as e:
                r.raised("read of one pixel", e, dd)
            if not finite[a, b]:
                continue
            try:
                r.num(
                    "unchecked_read_double is read_double",
                    abs(o.unchecked_read_double(l0 + a, s0 + b) - wd[a, b]) / scale,
                    0.0,
                    dd,
                )
            except BaseExc as e:
                r.raised("unchecked_read_double", e, dd)
            # interpolate needs the next line and sample.
            if l0 + a + 1 < nl and s0 + b + 1 < ns:
                try:
                    r.num(
                        "interpolate at a pixel center is read_double, relative",
                        abs(o.interpolate(float(l0 + a), float(s0 + b)) - wd[a, b])
                        / scale,
                        1e-12,
                        dd,
                    )
                    r.num(
                        "interpolate(ImageCoordinate) is interpolate(line, sample)",
                        abs(
                            o.interpolate(
                                g.ImageCoordinate(l0 + a + 0.25, s0 + b + 0.5)
                            )
                            - o.interpolate(l0 + a + 0.25, s0 + b + 0.5)
                        )
                        / scale,
                        0.0,
                        dd,
                    )
                except BaseExc as e:
                    r.raised("interpolate", e, dd)
        # Between four pixels the interpolated value is within their range.
        for a, b in ((0, 0), (wl // 2, ws // 3)):
            if a + 1 < wl and b + 1 < ws and finite[a : a + 2, b : b + 2].all():
                try:
                    v = o.interpolate(l0 + a + 0.3, s0 + b + 0.6)
                    q = wd[a : a + 2, b : b + 2]
                    expect = (q[0, 0] * 0.7 + q[1, 0] * 0.3) * 0.4 + (
                        q[0, 1] * 0.7 + q[1, 1] * 0.3
                    ) * 0.6
                    r.num(
                        "interpolate between four pixels is bilinear, relative",
                        abs(v - expect) / scale,
                        1e-9,
                        f"({l0 + a + 0.3}, {s0 + b + 0.6})",
                    )
                except BaseExc as e:
                    r.raised("interpolate between pixels", e)
        # Reading with padding, inside and over the edge.
        try:
            r.ok(
                "read_with_pad inside the image is read",
                np.array_equal(np.array(o.read_with_pad(l0, s0, wl, ws, -7)), w),
                d,
            )
            r.ok(
                "read_double_with_pad inside the image is read_double",
                np.array_equal(
                    np.array(o.read_double_with_pad(l0, s0, wl, ws, -7.5), dtype=float),
                    wd,
                    equal_nan=True,
                ),
                d,
            )
        except BaseExc as e:
            r.raised("read_with_pad", e, d)
    try:
        pad = np.array(o.read_double_with_pad(-2, -3, 5, 6, -7.5), dtype=float)
        inside = np.array(o.read_double(0, 0, min(3, nl), min(3, ns)), dtype=float)
        expect = np.full((5, 6), -7.5)
        expect[2 : 2 + inside.shape[0], 3 : 3 + inside.shape[1]] = inside
        r.ok(
            "read_double_with_pad over the top left corner",
            np.array_equal(pad, expect, equal_nan=True),
            pad.tolist()[2][:5],
        )
        pad = np.array(o.read_double_with_pad(nl - 2, ns - 2, 5, 4, -7.5), dtype=float)
        inside = np.array(
            o.read_double(max(nl - 2, 0), max(ns - 2, 0), min(2, nl), min(2, ns)),
            dtype=float,
        )
        expect = np.full((5, 4), -7.5)
        expect[2 - inside.shape[0] : 2, 2 - inside.shape[1] : 2] = inside
        r.ok(
            "read_double_with_pad over the bottom right corner",
            np.array_equal(pad, expect, equal_nan=True),
            pad.tolist()[1],
        )
    except BaseExc as e:
        r.raised("read_with_pad over the edge", e)
    for a, b, tag in (
        (nl, 0, "line"),
        (0, ns, "sample"),
        (-1, 0, "line"),
        (0, -1, "sample"),
    ):
        try:
            o.read_double(a, b, 1, 1)
            r.ok(
                "read_double of a pixel outside the image raises",
                False,
                f"({a}, {b}) of {nl} x {ns}",
            )
        except BaseExc:
            r.ok("read_double of a pixel outside the image raises", True)
    try:
        r.ok(
            "tile size is positive",
            o.number_tile_line > 0 and o.number_tile_sample > 0,
            (o.number_tile_line, o.number_tile_sample),
        )
    except BaseExc as e:
        r.raised("tile size", e)
    try:
        has_mi = o.has_map_info
    except BaseExc:
        has_mi = False
    if has_mi:
        for ln, smp in ((0, 0), (nl - 1, ns - 1), (nl / 3, ns * 0.77), (-0.5, -0.5)):
            d = f"({ln:g}, {smp:g})"
            try:
                gc = o.ground_coordinate(float(ln), float(smp))
                ic = o.coordinate(gc)
                r.num(
                    "coordinate(ground_coordinate(ic)) is ic, pixels",
                    max(abs(ic.line - ln), abs(ic.sample - smp)),
                    1e-4,
                    d,
                )
                g2 = o.map_info.ground_coordinate(float(smp), float(ln))
                r.num(
                    "image ground_coordinate is its map_info's, m",
                    g.distance(gc, g2),
                    1e-3,
                    d,
                )
            except BaseExc as e:
                r.raised("image map coordinates", e, d)


def raster_multi_band(o, r, label):
    try:
        nb = o.number_band
        im0 = o.raster_image(0)
        nl, ns = im0.number_line, im0.number_sample
    except BaseExc as e:
        r.raised("multiband size", e)
        return
    for l0, s0, wl, ws in windows(nl, ns, 24):
        d = f"window ({l0}, {s0}) {wl} x {ws}"
        try:
            w = np.array(o.read(l0, s0, wl, ws))
            wd = np.array(o.read_double(l0, s0, wl, ws), dtype=float)
            r.ok(
                "multiband read has shape (band, line, sample)",
                w.shape == (nb, wl, ws) and wd.shape == (nb, wl, ws),
                (w.shape, nb, wl, ws),
            )
            for b in range(nb):
                im = o.raster_image(b)
                r.ok(
                    "multiband read is each band's read",
                    np.array_equal(w[b], np.array(im.read(l0, s0, wl, ws))),
                    f"{d} band {b}",
                )
                r.ok(
                    "multiband read_double is each band's read_double",
                    np.array_equal(
                        wd[b],
                        np.array(im.read_double(l0, s0, wl, ws), dtype=float),
                        equal_nan=True,
                    ),
                    f"{d} band {b}",
                )
        except BaseExc as e:
            r.raised("multiband read", e, d)


# ---------------------------------------------------------------------
# Dem and Datum


def dem_points(o):
    """Ground points to test a DEM at: inside its map if it has one."""
    try:
        mi = o.map_info
        nx, ny = mi.number_x_pixel, mi.number_y_pixel
        return [
            mi.ground_coordinate(x, y)
            for x, y in (
                (nx / 2, ny / 2),
                (nx / 2 + 0.3, ny / 2 + 0.6),
                (nx / 3, ny * 0.7),
                (1.0, 1.0),
                (nx - 2.0, ny - 2.0),
            )
        ]
    except BaseExc:
        return [
            g.Geodetic(34.2, -118.1),
            g.Geodetic(-33.9, 151.2),
            g.Geodetic(0.0, 0.0),
            g.Geodetic(60.0, 179.5),
        ]


def dem(o, r, label):
    for gp in dem_points(o):
        d = f"({gp.latitude:.5f}, {gp.longitude:.5f})"
        try:
            h = o.height_reference_surface(gp)
        except BaseExc as e:
            r.raised("height_reference_surface", e, d)
            continue
        r.ok("height is finite", math.isfinite(h), (d, h))
        if not math.isfinite(h):
            continue
        try:
            sp = o.surface_point(gp)
            r.num(
                "surface_point is at the DEM's height, m",
                abs(sp.height_reference_surface - h),
                1e-6,
                d,
            )
            r.num(
                "surface_point is below or above the point, m",
                g.distance(sp, g.Geodetic(gp.latitude, gp.longitude, h)),
                1e-3,
                d,
            )
            up = g.Geodetic(gp.latitude, gp.longitude, h + 25.0)
            r.num(
                "distance_to_surface 25 m above the surface, m",
                abs(o.distance_to_surface(up) - 25.0),
                1e-6,
                d,
            )
            dn = g.Geodetic(gp.latitude, gp.longitude, h - 25.0)
            r.num(
                "distance_to_surface 25 m below the surface, m",
                abs(o.distance_to_surface(dn) + 25.0),
                1e-6,
                d,
            )
        except BaseExc as e:
            r.raised("surface_point", e, d)
        # A ray straight down, and one 30 degrees off, from 700 km.
        try:
            top = g.Geodetic(gp.latitude, gp.longitude, 700e3).convert_to_cf()
            foot = g.Geodetic(gp.latitude, gp.longitude, h).convert_to_cf()
            lv = g.CartesianFixedLookVector(
                *(np.array(foot.position) - np.array(top.position))
            )
            p = o.intersect(top, lv, 1.0)
            r.num(
                "intersect straight down is the point under the start, m",
                g.distance(p, foot),
                0.01,
                d,
            )
            east = g.Geodetic(gp.latitude, gp.longitude + 0.002, h).convert_to_cf()
            side = np.array(top.position) + 400e3 * unit(
                np.array(east.position) - np.array(foot.position)
            )
            start = top.create(side)
            lv = g.CartesianFixedLookVector(*(np.array(foot.position) - side))
            p = o.intersect(start, lv, 1.0)
            r.num(
                "intersect off nadir is on the ray, m",
                dist_to_ray(p.position, side, lv.direction),
                1e-3,
                d,
            )
            # Asked for 1 m along the ray; on rough terrain that is a few
            # decimeters in height.
            r.num(
                "intersect off nadir is on the surface, m",
                abs(o.distance_to_surface(p)),
                0.5,
                d,
            )
        except BaseExc as e:
            r.raised("intersect", e, d)
    # The height along a short line has no jump (a tile edge or a wrong row
    # shows as a step much larger than its neighbours).
    try:
        pts = dem_points(o)
        a, b = pts[0], pts[2]
        hs = np.array(
            [
                o.height_reference_surface(
                    g.Geodetic(
                        a.latitude + (b.latitude - a.latitude) * k / 400,
                        a.longitude + (b.longitude - a.longitude) * k / 400,
                    )
                )
                for k in range(401)
            ]
        )
        st = np.abs(np.diff(hs))
        med = np.median(st)
        r.ok(
            "height along a line has no step over 50 times the usual",
            st.max() <= 50 * max(med, 0.01) or st.max() < 1.0,
            f"largest step {st.max():.3f} m, median {med:.4f} m",
        )
    except BaseExc as e:
        r.raised("height along a line", e)


def datum(o, r, label):
    for lat in (-90.0, -45.0, 0.0, 34.2, 89.9, 90.0):
        try:
            a = o.undulation(g.Geodetic(lat, 180.0))
            b = o.undulation(g.Geodetic(lat, -180.0))
            c = o.undulation(g.Geodetic(lat, 179.999))
            e2 = o.undulation(g.Geodetic(lat, -179.999))
            z = o.undulation(g.Geodetic(lat, 0.0))
            r.ok(
                "undulation is finite",
                all(math.isfinite(v) for v in (a, b, c, e2, z)),
                (lat, a, b, c, e2, z),
            )
            r.num(
                "undulation at longitude 180 and -180, m",
                abs(a - b),
                1e-6,
                f"latitude {lat:g}",
            )
            r.num(
                "undulation across the date line, m",
                abs(c - e2),
                0.5,
                f"latitude {lat:g}",
            )
            if abs(lat) == 90.0:
                r.num(
                    "undulation at a pole doesn't depend on longitude, m",
                    max(abs(a - z), abs(c - z)),
                    0.01,
                    f"latitude {lat:g}",
                )
        except BaseExc as e:
            r.raised("undulation", e, f"latitude {lat:g}")


# ---------------------------------------------------------------------
# Coordinates and map projections

SEEDS = [
    (lat, lon, h)
    for lat in (0.0, 34.2, -45.0, 89.999, -89.999, 90.0, -90.0)
    for lon in (0.0, -118.1, 179.9999, -179.9999, 180.0)
    for h in (0.0, -400.0, 8000.0, 700e3)
]


def lon_diff(a, b):
    return abs((a - b + 180.0) % 360.0 - 180.0)


def geodetic_class(o, r, label):
    """Run once (for Geodetic): the Earth coordinate classes there and back."""
    for lat, lon, h in SEEDS:
        d = f"({lat:g}, {lon:g}, {h:g})"
        gd = g.Geodetic(lat, lon, h)
        try:
            cf = gd.convert_to_cf()
            r.num("Geodetic to Ecr: latitude, degrees", abs(cf.latitude - lat), 1e-9, d)
            if abs(lat) < 90:
                r.num(
                    "Geodetic to Ecr: longitude, degrees",
                    lon_diff(cf.longitude, lon),
                    1e-9,
                    d,
                )
            r.num(
                "Geodetic to Ecr: height, m",
                abs(cf.height_reference_surface - h),
                1e-6,
                d,
            )
            g2 = g.Geodetic(cf)
            r.num("Geodetic to Ecr and back, m", g.distance(g2, gd), 1e-6, d)
            gc = g.Geocentric(cf)
            r.num(
                "Ecr to Geocentric and back, m",
                np.abs(
                    np.array(gc.convert_to_cf().position) - np.array(cf.position)
                ).max(),
                1e-6,
                d,
            )
            # What the GroundCoordinate interface promises (finding 47).
            r.num(
                "Geocentric height_reference_surface is the Geodetic height, m",
                abs(gc.height_reference_surface - h),
                1e-6,
                d,
            )
            r.num(
                "Geocentric latitude property is the geodetic latitude, degrees",
                abs(gc.latitude - lat),
                1e-9,
                d,
            )
            t = g.Time.parse_time("2015-02-03T10:00:00Z")
            ci = cf.convert_to_ci(t)
            r.num(
                "Ecr to Eci and back, m",
                np.abs(
                    np.array(ci.convert_to_cf(t).position) - np.array(cf.position)
                ).max(),
                1e-6,
                d,
            )
            r.num(
                "Eci keeps the distance from the centre, m",
                abs(np.linalg.norm(ci.position) - np.linalg.norm(cf.position)),
                1e-6,
                d,
            )
        except BaseExc as e:
            r.raised("Earth coordinates", e, d)


def coordinate_converter(o, r, label):
    for lat, lon, h in SEEDS:
        d = f"({lat:g}, {lon:g}, {h:g})"
        gd = g.Geodetic(lat, lon, h)
        try:
            x, y, z = o.convert_to_coordinate(gd)
        except BaseExc as e:
            r.raised("convert_to_coordinate", e, d)
            continue
        if not all(math.isfinite(v) for v in (x, y, z)):
            r.ok("convert_to_coordinate is finite or raises", False, (d, x, y, z))
            continue
        try:
            gc = o.convert_from_coordinate(x, y, z)
            r.num(
                "convert_from_coordinate(convert_to_coordinate(gc)) is gc, m",
                # 1 mm, and 1e-8 of the height (5 mm at 700 km in a projection)
                g.distance(gc, gd) / (1 + abs(h) * 1e-5),
                1e-3,
                d,
            )
            x2, y2, z2 = o.convert_to_coordinate(gc)
            sc = max(1.0, abs(x), abs(y))
            r.num(
                "coordinates there and back, relative",
                max(abs(x2 - x), abs(y2 - y)) / sc,
                1e-9,
                d,
            )
            r.num("coordinate height there and back, m", abs(z2 - z), 1e-4, d)
            g3 = o.create(gd)
            r.num(
                "create(gc) is the same place, m",
                g.distance(g3, gd) / (1 + abs(h) * 1e-5),
                1e-3,
                d,
            )
        except BaseExc as e:
            r.raised("convert_from_coordinate", e, d)
    try:
        r.ok("is_same with itself", o.is_same(o), "")
    except BaseExc as e:
        r.raised("is_same", e)


def same_map(a, b, tol=1e-9):
    if a.number_x_pixel != b.number_x_pixel or a.number_y_pixel != b.number_y_pixel:
        return False
    ta, tb = np.array(a.transform, dtype=float), np.array(b.transform, dtype=float)
    return bool(np.all(np.abs(ta - tb) <= tol * np.maximum(1.0, np.abs(ta))))


def map_variants(o):
    r = [("", o)]
    try:
        r.append(
            (
                "subset",
                o.subset(
                    1, 2, max(o.number_x_pixel - 3, 1), max(o.number_y_pixel - 4, 1)
                ),
            )
        )
    except BaseExc:
        pass
    try:
        r.append(("scaled", o.scale(2.0, 3.0)))
    except BaseExc:
        pass
    try:
        r.append(("rotated", o.rotated_map(30.0)))
    except BaseExc:
        pass
    return r


def map_info(o0, r, label):
    for tag, o in map_variants(o0):
        try:
            nx, ny = o.number_x_pixel, o.number_y_pixel
        except BaseExc as e:
            r.raised("map size", e, tag)
            continue
        t = f"{tag} {nx} x {ny}"
        for x, y in (
            (0.0, 0.0),
            (nx - 1.0, ny - 1.0),
            (nx / 3, ny * 0.77),
            (-0.5, -0.5),
            (nx - 0.5, ny - 0.5),
        ):
            d = f"{t} ({x:g}, {y:g})"
            try:
                cx, cy = o.index_to_coordinate(x, y)
                x2, y2 = o.coordinate_to_index(cx, cy)
                r.num(
                    "coordinate_to_index(index_to_coordinate) is the index, pixels",
                    max(abs(x2 - x), abs(y2 - y)),
                    1e-6,
                    d,
                )
                gc = o.ground_coordinate(x, y)
                x3, y3 = o.coordinate(gc)
                r.num(
                    "coordinate(ground_coordinate) is the index, pixels",
                    max(abs(x3 - x), abs(y3 - y)),
                    1e-4,
                    d,
                )
            except BaseExc as e:
                r.raised("map index round trip", e, d)
        try:
            cx, cy = o.index_to_coordinate(-0.5, -0.5)
            r.num(
                "ulc is the corner of the first pixel",
                max(abs(cx - o.ulc_x), abs(cy - o.ulc_y))
                / max(1.0, abs(o.ulc_x), abs(o.ulc_y)),
                1e-12,
                t,
            )
            cx, cy = o.index_to_coordinate(nx - 0.5, ny - 0.5)
            r.num(
                "lrc is the corner of the last pixel",
                max(abs(cx - o.lrc_x), abs(cy - o.lrc_y))
                / max(1.0, abs(o.lrc_x), abs(o.lrc_y)),
                1e-12,
                t,
            )
            r.ok(
                "resolution_meter is positive and finite",
                o.resolution_meter > 0 and math.isfinite(o.resolution_meter),
                (t, o.resolution_meter),
            )
        except BaseExc as e:
            r.raised("map corners", e, t)
        # subset: pixel (i, j) of the subset is pixel (x0 + i, y0 + j).
        try:
            x0, y0 = min(2, nx - 1), min(1, ny - 1)
            sub = o.subset(x0, y0, max(nx - x0 - 1, 1), max(ny - y0 - 1, 1))
            a = sub.index_to_coordinate(0.0, 0.0)
            b = o.index_to_coordinate(float(x0), float(y0))
            sc = max(1.0, abs(b[0]), abs(b[1]))
            r.num(
                "subset pixel (0, 0) is the pixel it starts at",
                max(abs(a[0] - b[0]), abs(a[1] - b[1])) / sc,
                1e-12,
                t,
            )
            a = sub.index_to_coordinate(3.25, 1.5)
            b = o.index_to_coordinate(x0 + 3.25, y0 + 1.5)
            r.num(
                "subset pixels keep their place",
                max(abs(a[0] - b[0]), abs(a[1] - b[1])) / sc,
                1e-12,
                t,
            )
            r.ok(
                "subset of everything is the map",
                same_map(o.subset(0, 0, nx, ny), o),
                t,
            )
            r.ok(
                "intersection with a subset is the subset",
                same_map(o.intersection(sub), sub),
                t,
            )
            r.ok("union with a subset is the map", same_map(o.map_union(sub), o), t)
        except BaseExc as e:
            r.raised("map subset", e, t)
        try:
            r.ok(
                "intersection with itself is the map", same_map(o.intersection(o), o), t
            )
            r.ok("union with itself is the map", same_map(o.map_union(o), o), t)
            r.ok("scale by 1 is the map", same_map(o.scale(1.0, 1.0), o), t)
        except BaseExc as e:
            r.raised("map algebra", e, t)
        # scale: the outer corner stays, a pixel covers k pixels.
        try:
            sc2 = o.scale(2.0, 4.0)
            r.num(
                "scale keeps the upper left corner",
                max(abs(sc2.ulc_x - o.ulc_x), abs(sc2.ulc_y - o.ulc_y))
                / max(1.0, abs(o.ulc_x), abs(o.ulc_y)),
                1e-12,
                t,
            )
            a = sc2.index_to_coordinate(0.0, 0.0)
            b = o.index_to_coordinate(0.5, 1.5)
            r.num(
                "pixel (0, 0) of scale(2, 4) is centered on its 2 x 4 block",
                max(abs(a[0] - b[0]), abs(a[1] - b[1]))
                / max(1.0, abs(b[0]), abs(b[1])),
                1e-12,
                t,
            )
            back = sc2.scale(0.5, 0.25)
            ta, tb = (
                np.array(back.transform, dtype=float),
                np.array(o.transform, dtype=float),
            )
            r.num(
                "scale then the inverse scale gives the transform back",
                float(np.abs(ta - tb).max() / max(1.0, np.abs(tb).max())),
                1e-12,
                t,
            )
        except BaseExc as e:
            r.raised("map scale", e, t)
        # cover: the map made to cover points contains them.
        try:
            pts = [
                o.ground_coordinate(x, y)
                for x, y in (
                    (1.0, 1.0),
                    (nx - 2.0, 1.5),
                    (nx / 2, ny - 2.0),
                    (2.0, ny / 2),
                )
            ]
            cv = o.cover(pts)
            inside = True
            for p in pts:
                x, y = cv.coordinate(p)
                inside = (
                    inside
                    and -0.5 - 1e-6 <= x <= cv.number_x_pixel - 0.5 + 1e-6
                    and -0.5 - 1e-6 <= y <= cv.number_y_pixel - 0.5 + 1e-6
                )
            r.ok("cover contains the points it was given", inside, t)
            a = cv.index_to_coordinate(0.0, 0.0)
            ix, iy = o.coordinate_to_index(a[0], a[1])
            r.num(
                "cover keeps the pixel grid, pixels",
                max(abs(ix - round(ix)), abs(iy - round(iy))),
                1e-6,
                t,
            )
        except BaseExc as e:
            r.raised("map cover", e, t)


# ---------------------------------------------------------------------
# IgcCollection


def igc_collection(o, r, label):
    try:
        n = o.number_image
    except BaseExc as e:
        r.raised("number_image", e)
        return
    pts = []
    for i in range(min(n, 4)):
        try:
            ig = o.image_ground_connection(i)
            ic = g.ImageCoordinate(ig.number_line / 2, ig.number_sample / 2)
            gc = ig.ground_coordinate(ic)
            a, b = o.image_coordinate(i, gc), ig.image_coordinate(gc)
            r.num(
                "collection image_coordinate is the image's, pixels",
                max(abs(a.line - b.line), abs(a.sample - b.sample)),
                1e-3,
                f"image {i}",
            )
            pts.append((i, gc))
        except BaseExc as e:
            r.raised("collection image_coordinate", e, f"image {i}")
    c = copy_of(o)
    if c is None or not pts:
        return
    try:
        npar = np.array(c.parameter_subset).size
    except BaseExc:
        return
    if npar == 0 or npar > 80:
        return
    for i, gc in pts[:2]:
        try:
            c.add_identity_gradient()
            an = np.array(
                c.image_coordinate_jac_parm(i, gc.convert_to_cf()), dtype=float
            )

            def f(i=i, gc=gc):
                ic = c.image_coordinate(i, gc)
                return [ic.line, ic.sample]

            r.ok(
                "collection jac_parm has a column per parameter of the collection",
                an.shape == (2, npar),
                (an.shape, npar),
            )
            if an.shape == (2, npar):
                r.num(
                    "collection jac_parm against finite difference",
                    jac_parameter_err(c, f, an),
                    1e-2,
                    f"image {i}",
                )
        except BaseExc as e:
            r.raised("collection jac_parm", e, f"image {i}")


# ---------------------------------------------------------------------
# Time


def time_class(o, r, label):
    """Run once (for Time)."""
    T = g.Time
    for u in (
        0.0,
        1e9,
        1483228800.0,
        1483228799.5,
        63072000.0,
        -100000.0,
        1.9e9,
        1234567890.123456,
    ):
        d = f"unix {u!r}"
        try:
            t = T.time_unix(u)
            r.num("unix_time(time_unix(u)) is u, s", abs(t.unix_time() - u), 2e-6, d)
            for nm, mk in (
                ("pgs", T.time_pgs),
                ("gps", T.time_gps),
                ("j2000", T.time_j2000),
                ("et", T.time_et),
                ("acs", T.time_acs),
            ):
                t2 = mk(getattr(t, nm))
                r.num(f"time_{nm}(t.{nm}) is t, s", abs(t2 - t), 2e-6, d)
            t3 = T.parse_time(str(t))
            r.num("parse_time(str(t)) is t, s", abs(t3 - t), 2e-6, d)
            r.num("(t + 1.5) - t is 1.5, s", abs((t + 1.5) - t - 1.5), 1e-6, d)
            r.ok("t < t + 1", t < t + 1.0 and not (t + 1.0 < t), d)
            r.num(
                "gps_week and gps_week_offset give gps, s",
                abs(t.gps_week * 604800.0 + t.gps_week_offset - t.gps),
                1e-6,
                d,
            )
        except BaseExc as e:
            r.raised("time conversions", e, d)
    # Leap seconds: the last one, 2016-12-31T23:59:60.
    try:
        a, b, c = (
            T.parse_time("2016-12-31T23:59:59Z"),
            T.parse_time("2016-12-31T23:59:60Z"),
            T.parse_time("2017-01-01T00:00:00Z"),
        )
        r.num(
            "the leap second of 2016 is one second long, s",
            abs((c - b) - 1.0) + abs((b - a) - 1.0),
            1e-6,
        )
        r.ok("the leap second prints as :60", "23:59:60" in str(b), str(b))
        r.num(
            "TAI - UTC grows by one over the leap second, s",
            abs((c.gps - a.gps) - 2.0),
            1e-6,
        )
        r.num(
            "et - gps is constant (51.184 s apart at the same epoch)",
            abs((c.et - c.gps) - (a.et - a.gps)),
            1e-4,
        )
        d0, d1 = (
            T.parse_time("2015-06-30T23:59:59Z"),
            T.parse_time("2015-07-01T00:00:00Z"),
        )
        r.num("the leap second of 2015, s", abs((d1 - d0) - 2.0), 1e-6)
        e0, e1 = (
            T.parse_time("2014-06-30T23:59:59Z"),
            T.parse_time("2014-07-01T00:00:00Z"),
        )
        r.num("no leap second in 2014, s", abs((e1 - e0) - 1.0), 1e-6)
    except BaseExc as e:
        r.raised("leap seconds", e)
    for s in (
        "2015-02-03T10:00:00Z",
        "2015-02-03T10:00:00.123456Z",
        "1996-07-03T04:13:57.987654Z",
        "1980-01-06T00:00:00Z",
        "1972-01-01T00:00:00Z",
        "1965-03-01T12:00:00Z",
        "2035-12-31T23:59:59.999999Z",
    ):
        try:
            t = T.parse_time(s)
            r.ok(
                "str(parse_time(s)) is s",
                str(t) == s.replace("Z", ".000000Z") if "." not in s else str(t) == s,
                (s, str(t)),
            )
        except BaseExc as e:
            r.raised("parse_time", e, s)
    try:
        r.num(
            "GPS epoch is 1980-01-06, s",
            abs(T.parse_time("1980-01-06T00:00:00Z").gps),
            1e-6,
        )
        r.num(
            "J2000 epoch is 2000-01-01T11:58:55.816 UTC, s",
            abs(T.parse_time("2000-01-01T11:58:55.816Z").j2000),
            1e-3,
        )
        r.num(
            "PGS epoch is 1993-01-01, s",
            abs(T.parse_time("1993-01-01T00:00:00Z").pgs),
            1e-6,
        )
        r.num(
            "unix epoch is 1970-01-01, s",
            abs(T.time_unix(0.0) - T.parse_time("1970-01-01T00:00:00Z")),
            1e-6,
        )
    except BaseExc as e:
        r.raised("epochs", e)


# ---------------------------------------------------------------------
# AutoDerivative


def auto_derivative(o, r, label):
    """Run once (for AutoDerivativeDouble): every operator and function, the
    value against python's and the gradient against a finite difference."""
    one = {
        "sqrt": (g.sqrt, math.sqrt, (0.3, 2.5, 1e-8, 1e8)),
        "exp": (g.exp, math.exp, (0.3, -1.7, 0.0, 20.0)),
        "log": (g.log, math.log, (0.3, 2.5, 1e-8, 1e8)),
        "log10": (g.log10, math.log10, (0.3, 2.5, 1e-8, 1e8)),
        "sin": (g.sin, math.sin, (0.3, -1.7, 0.0, 100.0)),
        "cos": (g.cos, math.cos, (0.3, -1.7, 0.0, 100.0)),
        "tan": (g.tan, math.tan, (0.3, -1.2, 0.0)),
        "asin": (g.asin, math.asin, (0.3, -0.9, 0.0)),
        "acos": (g.acos, math.acos, (0.3, -0.9, 0.0)),
        "atan": (g.atan, math.atan, (0.3, -1.7, 0.0, 1e6)),
        "neg": (lambda x: -x, lambda x: -x, (0.3, -1.7, 0.0)),
        "x * x": (lambda x: x * x, lambda x: x * x, (0.3, -1.7, 0.0)),
        "1 / x": (lambda x: 1.0 / x, lambda x: 1.0 / x, (0.3, -1.7, 1e-8)),
        "x / 3": (lambda x: x / 3.0, lambda x: x / 3.0, (0.3, -1.7, 0.0)),
        "3 - x": (lambda x: 3.0 - x, lambda x: 3.0 - x, (0.3, -1.7, 0.0)),
        "x + 3": (lambda x: x + 3.0, lambda x: x + 3.0, (0.3, -1.7, 0.0)),
        "x ** 2": (lambda x: x**2, lambda x: x**2, (0.3, -1.7, 0.0, 2.5)),
        "x ** 3": (lambda x: x**3, lambda x: x**3, (0.3, -1.7, 0.0)),
        "x ** -1": (lambda x: x**-1, lambda x: x**-1, (0.3, -1.7)),
        "x ** 0": (lambda x: x**0, lambda x: x**0, (0.3, -1.7, 0.0)),
        "x ** 0.5": (lambda x: x**0.5, lambda x: x**0.5, (0.3, 2.5)),
        "x ** 2.0": (lambda x: x**2.0, lambda x: x**2.0, (0.3, -1.7, 0.0)),
        "2 ** x": (lambda x: 2.0**x, lambda x: 2.0**x, (0.3, -1.7, 0.0)),
        "x ** x": (lambda x: x**x, lambda x: x**x, (0.3, 2.5)),
    }
    for name, (fa, fp, xs) in one.items():
        for x in xs:
            d = f"{name} at {x!r}"
            try:
                v = fa(AD(x, 0, 1))
                want = fp(x)
                h = (
                    1e-6 * max(1.0, abs(x))
                    if abs(x) > 1e-6
                    or name
                    in (
                        "neg",
                        "x * x",
                        "x / 3",
                        "3 - x",
                        "x + 3",
                        "x ** 2",
                        "x ** 3",
                        "x ** 0",
                        "x ** 2.0",
                        "2 ** x",
                        "exp",
                        "sin",
                        "cos",
                        "tan",
                        "asin",
                        "acos",
                        "atan",
                    )
                    else abs(x) * 1e-3
                )
                fd = (fp(x + h) - fp(x - h)) / (2 * h)
            except BaseExc as e:
                r.raised("AutoDerivative function", e, d)
                continue
            val = v.value if hasattr(v, "value") else float(v)
            r.num(
                "AutoDerivative value against python, relative",
                abs(val - want) / max(1.0, abs(want)),
                1e-14,
                d,
            )
            gr = (
                np.array(v.gradient, dtype=float)
                if hasattr(v, "gradient")
                else np.zeros(0)
            )
            if gr.size != 1:
                r.ok(
                    "AutoDerivative result has a gradient of one variable",
                    abs(fd) < 1e-300,
                    (d, gr.size, fd),
                )
                continue
            r.num(
                "AutoDerivative gradient against finite difference, relative",
                abs(gr[0] - fd) / max(1.0, abs(fd)),
                1e-5,
                d,
            )
    # Two variables.
    two = {
        "x * y": (lambda x, y: x * y, lambda x, y: x * y),
        "x / y": (lambda x, y: x / y, lambda x, y: x / y),
        "x - y": (lambda x, y: x - y, lambda x, y: x - y),
        "x + y": (lambda x, y: x + y, lambda x, y: x + y),
        "x ** y": (lambda x, y: x**y, lambda x, y: x**y),
        "sin(x) * exp(y) / (x + y * y)": (
            lambda x, y: g.sin(x) * g.exp(y) / (x + y * y),
            lambda x, y: math.sin(x) * math.exp(y) / (x + y * y),
        ),
    }
    for name, (fa, fp) in two.items():
        for x, y in ((0.3, 2.5), (2.5, 0.3), (1.7, -1.2)):
            d = f"{name} at ({x}, {y})"
            try:
                v = fa(AD(x, 0, 2), AD(y, 1, 2))
                h = 1e-6
                fd = np.array(
                    [
                        (fp(x + h, y) - fp(x - h, y)) / (2 * h),
                        (fp(x, y + h) - fp(x, y - h)) / (2 * h),
                    ]
                )
                r.num(
                    "AutoDerivative value against python, relative",
                    abs(v.value - fp(x, y)) / max(1.0, abs(fp(x, y))),
                    1e-14,
                    d,
                )
                r.num(
                    "AutoDerivative gradient against finite difference, relative",
                    float(
                        np.abs(np.array(v.gradient) - fd).max()
                        / max(1.0, np.abs(fd).max())
                    ),
                    1e-5,
                    d,
                )
            except BaseExc as e:
                r.raised("AutoDerivative two variables", e, d)
    # Comparisons and a constant.
    try:
        a, b = AD(1.0, 0, 1), AD(2.0, 0, 1)
        r.ok(
            "AutoDerivative comparisons",
            a < b and not (b < a) and a <= b and a != b,
            "",
        )
        c = AD(3.0)
        r.ok(
            "an AutoDerivative made from a number is constant",
            c.is_constant and c.number_variable == 0,
            (c.is_constant, c.number_variable),
        )
        s = a + c
        r.ok(
            "constant + variable keeps the gradient",
            list(np.array(s.gradient)) == [1.0] and s.value == 4.0,
            (s.value, list(np.array(s.gradient))),
        )
    except BaseExc as e:
        r.raised("AutoDerivative comparisons", e)


CHECKS = [
    ("WithParameter", with_parameter),
    ("Camera", camera),
    ("TimeTable", time_table),
    ("Orbit", orbit),
    ("ImageGroundConnection", igc),
    ("IgcCollection", igc_collection),
    ("RasterImage", raster_image),
    ("RasterImageMultiBand", raster_multi_band),
    ("Dem", dem),
    ("Datum", datum),
    ("CoordinateConverter", coordinate_converter),
    ("MapInfo", map_info),
]
# Checks of a class as a whole, run once, on the class of that name.
ONCE = {
    "Geodetic": geodetic_class,
    "Time": time_class,
    "AutoDerivativeDouble": auto_derivative,
}


def rd(label):
    """A fresh object of one of the factory's roots."""
    return factory.root_object(label)


def extra_maps():
    """Maps the factory doesn't have: flipped, rotated, projected, 0 to 360."""
    gd = g.GeodeticConverter()
    r = [
        ("south up", g.MapInfo(gd, -118.0, 35.0, -117.0, 36.0, 40, 50)),
        ("west to the right", g.MapInfo(gd, -117.0, 36.0, -118.0, 35.0, 40, 50)),
        ("across the date line", g.MapInfo(gd, 179.5, 10.0, 180.5, 9.0, 40, 50)),
    ]
    c, sn = math.cos(math.radians(30)), math.sin(math.radians(30))
    k = 0.001
    r.append(
        (
            "rotated 30 degrees",
            g.MapInfo(
                gd, np.array([-118.0, k * c, k * sn, 35.0, k * sn, -k * c]), 40, 50
            ),
        )
    )
    try:
        r.append(
            (
                "UTM zone 11",
                g.MapInfo(
                    g.OgrCoordinateConverter(g.OgrWrapper.from_epsg(32611)),
                    400000.0,
                    3800000.0,
                    430000.0,
                    3770000.0,
                    60,
                    60,
                ),
            )
        )
    except BaseExc:
        pass
    try:
        r.append(
            (
                "0 to 360",
                g.MapInfo(g.Geodetic360Converter(), 241.0, 36.0, 242.0, 35.0, 40, 50),
            )
        )
    except BaseExc:
        pass
    return r


def extra_collections():
    """A collection of two images with parameters."""
    r = []
    try:
        a = rd("archive:golden/cxx/IgcRollingShutter.xml")
        b = rd("archive:golden/cxx/IgcRollingShutter.xml")
        p = np.array(b.parameter_subset, dtype=float)
        p[:3] += [3.0, -2.0, 1.0]  # the second image's orbit is somewhere else
        b.parameter_subset = p
        r.append(("IgcArray of two IgcRollingShutter", g.IgcArray([a, b])))
    except BaseExc:
        pass
    return r


EXTRA = {"MapInfo": extra_maps, "IgcArray": extra_collections}


def main():
    name, out = sys.argv[1:3]
    res = {}
    todo = [
        (i, f)
        for i, f in CHECKS
        if name in typed_one_bases.subclasses(i) and (not ONLY or ONLY == i)
    ]
    if name in ONCE and (not ONLY or name == ONLY):
        r = Result()
        try:
            ONCE[name](None, r, name)
        except BaseExc as e:
            r.raised(f"{name} checks stopped", e)
        res["the class"] = r.c
    if todo:
        objs = list(factory.instances(name, 4))
        if name in EXTRA:
            objs += [("made:" + lab, o) for lab, o in EXTRA[name]()]
        for label, o in objs:
            r = Result()
            for i, f in todo:
                try:
                    f(o, r, label)
                except BaseExc as e:
                    r.raised(f"{i} checks stopped", e)
            res[label] = r.c
    with open(out, "w") as fh:
        json.dump(
            {"class": name, "interfaces": [i for i, _ in todo], "objects": res},
            fh,
            indent=0,
        )


if __name__ == "__main__":
    main()
