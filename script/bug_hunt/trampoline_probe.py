"""Plan section 8.4 (a): python subclasses of the classes with a trampoline.

Usage: py.sh python trampoline_probe.py [class ...]      (results on stdout)

Nine classes can be subclassed in python (NB_TRAMPOLINE in their binding
file). For each one tried here a python subclass is made that holds a real
C++ object of the class and passes every function the trampoline can
dispatch (the NB_OVERRIDE names, read from the binding file) on to it,
noting each call. The subclass object is then given to C++ code that uses
the class (an image ground connection built on a python camera or orbit, a
projection of a python image ground connection, ...), and the same code is
run on the real object:

  same      the results agree (the largest difference is printed)
  WRONG     they differ, or the python object fails where the real one works
  called    the override names C++ reached in python: the dispatch works
  never     the names nothing here made C++ call (not tested)

A second subclass overrides only what the class says is pure, to see that
the rest falls back to the C++ base (finding 24 was this for
Camera.number_band).
"""

import os
import re
import sys
import traceback

import geocal
import numpy as np

REPO = os.environ["BH_REPO"]
T0 = geocal.Time.parse_time("2015-02-03T10:00:00Z")


def override_names(nb_file):
    """python name -> is it pure, from the NB_OVERRIDE lines of a binding file."""
    with open(os.path.join(REPO, "lib", nb_file)) as fh:
        txt = fh.read()
    r = {}
    for kind, name in re.findall(r"(NB_OVERRIDE\w*)\(\s*\"?([A-Za-z_0-9]+)\"?", txt):
        r[name] = r.get(name, False) or "PURE" in kind
    return r


def delegating(base, nb_file, init, skip=()):
    """A subclass of base that passes every override on to self.real."""
    names = override_names(nb_file)
    called = {}

    def make(n):
        if n.startswith("_v_"):
            p = n[3:]

            def f(self, *a):
                called[n] = called.get(n, 0) + 1
                if a:
                    setattr(self.real, p, a[0])
                    return None
                return getattr(self.real, p)
        else:

            def f(self, *a):
                called[n] = called.get(n, 0) + 1
                return getattr(self.real, n)(*a)

        return f

    body = {
        n: make(n)
        for n in names
        if n not in ("add_observer", "remove_observer", "notify_update")
        and n not in skip
    }

    def __init__(self, real):
        self.real = real
        init(self, base, real)

    body["__init__"] = __init__
    return type("Py" + base.__name__, (base,), body), names, called


def num(x):
    """A result as a flat array of numbers."""
    if x is None:
        return np.array([])
    if isinstance(x, (bool, int, float)):
        return np.array([float(x)])
    if isinstance(x, np.ndarray):
        return x.astype(float).ravel()
    if isinstance(x, (tuple, list)):
        return np.concatenate([num(y) for y in x]) if len(x) else np.array([])
    if isinstance(x, geocal.ImageCoordinate):
        return np.array([x.line, x.sample])
    if isinstance(x, geocal.FrameCoordinate):
        return np.array([x.line, x.sample])
    if isinstance(x, geocal.GroundCoordinate):
        return np.array(geocal.Ecr(x).position)
    if isinstance(x, geocal.Time):
        return np.array([x.pgs])
    if hasattr(x, "look_vector"):
        return np.array(x.look_vector)
    if hasattr(x, "position"):
        return np.array(x.position)
    if hasattr(x, "todense"):
        return np.asarray(x.todense()).ravel()
    return np.array([float(len(str(x)))])


def compare(label, ops, real, py, names, called):
    worst, bad = 0.0, []
    for oname, op in ops:
        try:
            want = num(op(real))
        except Exception as e:  # noqa: BLE001  every exception is a result
            print(
                f"   {oname}: the real object fails: {str(e).splitlines()[-1][:100]} (skipped)"
            )
            continue
        try:
            got = num(op(py))
        except Exception as e:  # noqa: BLE001
            bad.append(
                f"{oname}: {type(e).__name__}: {str(e).strip().splitlines()[-1][:160]}"
            )
            continue
        if want.shape != got.shape:
            bad.append(f"{oname}: shape {got.shape} for {want.shape}")
            continue
        d = float(np.abs(want - got).max()) if want.size else 0.0
        scale = float(np.abs(want).max()) if want.size else 1.0
        if d > 1e-6 * max(scale, 1.0):
            bad.append(f"{oname}: differs by {d:.3g} (values up to {scale:.3g})")
        worst = max(worst, d / max(scale, 1.0))
    never = sorted(n for n in names if n not in called and "observer" not in n)
    print(
        f"{label}: {len(ops)} operations, largest relative difference {worst:.2e};"
        f" {'same' if not bad else 'WRONG'}"
    )
    for b in bad:
        print("   WRONG", b)
    print(
        "   called:",
        ", ".join(f"{n} x{c}" for n, c in sorted(called.items())) or "nothing",
    )
    print("   never:", ", ".join(never) or "nothing")


def camera():
    return geocal.QuaternionCamera(
        geocal.quat_rot("x", 0.02),
        64,
        64,
        2e-3,
        2e-3,
        2.85e1,
        geocal.FrameCoordinate(32, 30),
    )


def orbit():
    return geocal.KeplerOrbit(T0 - 100, T0 + 100)


DEM = geocal.SimpleDem(100)
ICS = [geocal.ImageCoordinate(a, b) for a in (0, 10.5, 63) for b in (0, 31.25, 63)]


def igc_ops(make):
    """Operations on an OrbitDataImageGroundConnection made by make(x)."""

    def gc(o, ic):
        return make(o).ground_coordinate(ic)

    ops = [
        (f"ground_coordinate {ic.line},{ic.sample}", lambda o, ic=ic: gc(o, ic))
        for ic in ICS
    ]
    ops += [
        (
            f"image_coordinate {ic.line},{ic.sample}",
            lambda o, ic=ic: make(o).image_coordinate(make(o).ground_coordinate(ic)),
        )
        for ic in ICS[:4]
    ]
    ops += [
        ("resolution_meter", lambda o: make(o).resolution_meter()),
        (
            "image_coordinate_jac_cf",
            lambda o: make(o).image_coordinate_jac_cf(
                geocal.Ecr(make(o).ground_coordinate(ICS[4]))
            ),
        ),
        (
            "image_coordinate_jac_parm",
            lambda o: make(o).image_coordinate_jac_parm(
                make(o).ground_coordinate(ICS[4])
            ),
        ),
        ("cf_look_vector", lambda o: make(o).cf_look_vector_lv(ICS[4])),
        (
            "number_line, sample, band",
            lambda o: (make(o).number_line, make(o).number_sample, make(o).number_band),
        ),
        ("footprint_resolution", lambda o: make(o).footprint_resolution(10, 10)),
        ("print", lambda o: len(str(make(o))) > 0),
    ]
    return ops


def do_camera():
    cls, names, called = delegating(
        geocal.Camera,
        "GeoCalCore/Interface/camera_nb.cc",
        lambda s, b, r: b.__init__(s),
    )
    real = camera()
    py = cls(camera())

    def make(c):
        return geocal.OrbitDataImageGroundConnection(
            orbit(), T0, c, DEM, geocal.MemoryRasterImage(64, 64)
        )

    ops = igc_ops(make)
    ops += [
        (
            "Camera.frame_coordinate",
            lambda c: geocal.Camera.frame_coordinate(
                c, geocal.ScLookVector(0.01, 0.02, 1), 0
            ),
        ),
        (
            "Camera.sc_look_vector",
            lambda c: geocal.Camera.sc_look_vector(c, geocal.FrameCoordinate(3, 4), 0),
        ),
        (
            "Camera.frame_line_coordinate",
            lambda c: geocal.Camera.frame_line_coordinate(
                c, geocal.ScLookVector(0.01, 0.02, 1), 0
            ),
        ),
        ("Camera.integration_time", lambda c: geocal.Camera.integration_time(c, 0)),
        ("Camera.number_band", lambda c: geocal.Camera.number_band.fget(c)),
        ("Camera.parameter", lambda c: geocal.Camera.parameter.fget(c)),
        ("Camera.parameter_subset", lambda c: geocal.Camera.parameter_subset.fget(c)),
        ("Camera.parameter_mask", lambda c: geocal.Camera.parameter_mask.fget(c)),
        (
            "Camera.parameter_name",
            lambda c: len(list(geocal.Camera.parameter_name.fget(c))),
        ),
    ]
    compare("Camera (delegating to a QuaternionCamera)", ops, real, py, names, called)

    # Only what is pure.
    class Pure(geocal.Camera):
        def __init__(self, r):
            super().__init__()
            self.r = r

        def number_line(self, band):
            return self.r.number_line(band)

        def number_sample(self, band):
            return self.r.number_sample(band)

        def frame_coordinate(self, sl, band):
            return self.r.frame_coordinate(sl, band)

        def frame_coordinate_with_derivative(self, sl, band):
            return self.r.frame_coordinate_with_derivative(sl, band)

        def sc_look_vector(self, fc, band):
            return self.r.sc_look_vector(fc, band)

        def sc_look_vector_with_derivative(self, fc, band):
            return self.r.sc_look_vector_with_derivative(fc, band)

    ops2 = [o for o in igc_ops(make) if "jac_parm" not in o[0]]
    ops2 += [
        ("number_band", lambda c: c.number_band),
        ("parameter", lambda c: len(c.parameter) * 0),
        ("integration_time", lambda c: c.integration_time(0)),
        (
            "frame_line_coordinate",
            lambda c: c.frame_line_coordinate(geocal.ScLookVector(0.01, 0.02, 1), 0),
        ),
    ]
    compare("Camera (only the pure functions)", ops2, real, Pure(camera()), {}, {})


def do_orbit():
    cls, names, called = delegating(
        geocal.Orbit,
        "GeoCalCore/Interface/orbit_nb.cc",
        lambda s, b, r: b.__init__(s, r.min_time, r.max_time),
    )
    real = orbit()
    py = cls(orbit())

    def make(o):
        return geocal.OrbitDataImageGroundConnection(
            o, T0, camera(), DEM, geocal.MemoryRasterImage(64, 64)
        )

    ops = igc_ops(make)
    tw = geocal.TimeWithDerivative(T0 + 1.5)
    ops += [
        (
            "Orbit.orbit_data",
            lambda o: geocal.Orbit.orbit_data(o, T0 + 1.5).position_ci,
        ),
        (
            "Orbit.orbit_data with derivative",
            lambda o: geocal.Orbit.orbit_data(o, tw).position_ci,
        ),
        ("Orbit.position_ci", lambda o: geocal.Orbit.position_ci(o, T0 + 1.5)),
        ("Orbit.position_cf", lambda o: geocal.Orbit.position_cf(o, T0 + 1.5)),
        (
            "Orbit.cf_look_vector",
            lambda o: geocal.Orbit.cf_look_vector(
                o, T0 + 1.5, geocal.ScLookVector(0, 0, 1)
            ),
        ),
        (
            "Orbit.reference_surface_intersect_approximate",
            lambda o: geocal.Orbit.reference_surface_intersect_approximate(
                o, T0 + 1.5, camera(), geocal.FrameCoordinate(3, 4)
            ),
        ),
        ("Orbit.parameter", lambda o: geocal.Orbit.parameter.fget(o)),
        (
            "OrbitDataImageGroundConnection on a time table (Ipi)",
            lambda o: geocal.Ipi(
                o,
                geocal.QuaternionCamera(
                    geocal.Quaternion_double(1, 0, 0, 0),
                    1,
                    64,
                    2e-3,
                    2e-3,
                    2.85e1,
                    geocal.FrameCoordinate(0, 32),
                ),
                0,
                T0,
                T0 + 1,
                geocal.ConstantSpacingTimeTable(T0, T0 + 1, 0.01),
            ).time(geocal.Geodetic(-21.5, 149.0, 100))[0],
        ),
    ]
    compare("Orbit (delegating to a KeplerOrbit)", ops, real, py, names, called)

    class Pure(geocal.Orbit):
        def __init__(self, r):
            super().__init__(r.min_time, r.max_time)
            self.r = r

        def orbit_data(self, t):
            return self.r.orbit_data(t)

    ops2 = [o for o in igc_ops(make) if "jac_parm" not in o[0]]
    ops2 += [
        ("position_ci", lambda o: o.position_ci(T0 + 1.5)),
        ("min_time", lambda o: o.min_time),
    ]
    compare("Orbit (only orbit_data)", ops2, real, Pure(orbit()), {}, {})


def real_igc():
    img = geocal.MemoryRasterImage(64, 64)
    img.write(0, 0, (np.arange(64 * 64, dtype=np.int32).reshape(64, 64) * 7) % 1000)
    return geocal.OrbitDataImageGroundConnection(orbit(), T0, camera(), DEM, img)


def do_igc():
    cls, names, called = delegating(
        geocal.ImageGroundConnection,
        "GeoCalCore/Interface/image_ground_connection_nb.cc",
        lambda s, b, r: b.__init__(s, r.dem, r.image, None, "python"),
    )
    real = real_igc()
    py = cls(real_igc())
    mi = real.cover(geocal.cib01_mapinfo(60.0))

    def proj(o):
        p = geocal.IgcMapProjected(mi, o, 1, 1, False)
        return p.read_double(0, 0, p.number_line, p.number_sample)

    b = geocal.ImageGroundConnection
    g = real.ground_coordinate(ICS[4])
    ops = [
        ("IgcMapProjected", proj),
        (
            "IgcArray.image_coordinate",
            lambda o: geocal.IgcArray([o]).image_coordinate(0, g),
        ),
        (
            "IgcArray.ground_coordinate",
            lambda o: geocal.IgcArray([o]).ground_coordinate(0, ICS[4]),
        ),
        (
            "IgcArray.image_coordinate_jac_cf",
            lambda o: geocal.IgcArray([o]).image_coordinate_jac_cf(0, geocal.Ecr(g)),
        ),
        (
            "IgcArray.image_coordinate_jac_parm",
            lambda o: geocal.IgcArray([o]).image_coordinate_jac_parm(0, geocal.Ecr(g)),
        ),
        (
            "IgcSimulated",
            lambda o: geocal.IgcSimulated(
                o, geocal.MemoryRasterImage(mi), 1, False
            ).read_double(0, 0, 8, 8),
        ),
        (
            "ImageGroundConnectionCopy.ground_coordinate",
            lambda o: geocal.ImageGroundConnectionCopy(o).ground_coordinate(ICS[4]),
        ),
        (
            "OffsetImageGroundConnection",
            lambda o: geocal.OffsetImageGroundConnection(o, 1.5, 2.5).image_coordinate(
                g
            ),
        ),
        ("base.ground_coordinate", lambda o: b.ground_coordinate(o, ICS[4])),
        (
            "base.ground_coordinate_approx_height",
            lambda o: b.ground_coordinate_approx_height(o, ICS[4], 200.0),
        ),
        ("base.image_coordinate", lambda o: b.image_coordinate(o, g)),
        (
            "base.image_coordinate_with_status",
            lambda o: b.image_coordinate_with_status(o, g),
        ),
        ("base.cf_look_vector_lv", lambda o: b.cf_look_vector_lv(o, ICS[4])),
        ("base.cf_look_vector_pos", lambda o: b.cf_look_vector_pos(o, ICS[4])),
        ("base.resolution_meter", lambda o: b.resolution_meter(o)),
        ("base.footprint_resolution", lambda o: b.footprint_resolution(o, 10, 10)),
        (
            "base.image_coordinate_jac_cf",
            lambda o: b.image_coordinate_jac_cf(o, geocal.Ecr(g)),
        ),
        ("base.image_coordinate_jac_parm", lambda o: b.image_coordinate_jac_parm(o, g)),
        (
            "base.number_line, sample, band",
            lambda o: (
                b.number_line.fget(o),
                b.number_sample.fget(o),
                b.number_band.fget(o),
            ),
        ),
        ("base.has_time, pixel_time", lambda o: b.has_time.fget(o)),
        ("base.parameter", lambda o: b.parameter.fget(o)),
        (
            "base.cover",
            lambda o: (
                b.cover(o, geocal.cib01_mapinfo(60.0)).number_x_pixel,
                b.cover(o, geocal.cib01_mapinfo(60.0)).number_y_pixel,
            ),
        ),
        ("print", lambda o: len(str(geocal.IgcArray([o]))) > 0),
    ]
    compare(
        "ImageGroundConnection (delegating to an OrbitDataImageGroundConnection)",
        ops,
        real,
        py,
        names,
        called,
    )

    class Pure(geocal.ImageGroundConnection):
        def __init__(self, r):
            super().__init__(r.dem, r.image, None, "python")
            self.r = r

        def image_coordinate(self, gc):
            return self.r.image_coordinate(gc)

        def ground_coordinate_dem(self, ic, dem):
            return self.r.ground_coordinate_dem(ic, dem)

        def cf_look_vector_arr(self, ln, smp, nline, nsamp, nsubl, nsubs, nint):
            return self.r.cf_look_vector_arr(ln, smp, nline, nsamp, nsubl, nsubs, nint)

    ops2 = [
        ("IgcMapProjected", proj),
        ("ground_coordinate", lambda o: o.ground_coordinate(ICS[4])),
        (
            "ground_coordinate_approx_height",
            lambda o: o.ground_coordinate_approx_height(ICS[4], 200.0),
        ),
        ("image_coordinate_with_status", lambda o: o.image_coordinate_with_status(g)),
        ("resolution_meter", lambda o: o.resolution_meter()),
        ("image_coordinate_jac_cf", lambda o: o.image_coordinate_jac_cf(geocal.Ecr(g))),
        ("number_line, number_sample", lambda o: (o.number_line, o.number_sample)),
        ("cover", lambda o: (o.cover(geocal.cib01_mapinfo(60.0)).number_x_pixel,)),
        (
            "IgcArray.image_coordinate",
            lambda o: geocal.IgcArray([o]).image_coordinate(0, g),
        ),
    ]
    compare(
        "ImageGroundConnection (three functions only)",
        ops2,
        real,
        Pure(real_igc()),
        {},
        {},
    )


def real_col():
    orb = geocal.OrbitOffsetCorrection(geocal.KeplerOrbit(T0 - 100, T0 + 100))
    orb.insert_attitude_time_point(T0 - 2)
    orb.insert_attitude_time_point(T0 + 3)
    col = geocal.IgcCollectionOrbitData(orb, camera(), DEM)
    for k in range(3):
        col.add_image(geocal.MemoryRasterImage(64, 64), T0 + 0.05 * k, f"i{k}")
    return col


def sba_call(col, tpcol, fn):
    s = geocal.SimultaneousBundleAdjustment(col, tpcol, DEM)
    return getattr(s, fn)(s.parameter)


def do_igc_collection():
    cls, names, called = delegating(
        geocal.IgcCollection,
        "GeoCalCore/Interface/igc_collection_nb.cc",
        lambda s, b, r: b.__init__(s),
    )
    real = real_col()
    py = cls(real_col())
    g = real.ground_coordinate(1, ICS[4])
    b = geocal.IgcCollection

    def tp(o):
        col = geocal.TiePointCollection()
        t = geocal.TiePoint(3)
        for k in range(3):
            t.image_coordinate(k, real.image_coordinate(k, g), 0.1, 0.1)
        t.ground_location = geocal.Ecr(g)
        col.append(t)
        return col

    ops = [
        ("base.number_image", lambda o: b.number_image.fget(o)),
        ("base.image_coordinate", lambda o: b.image_coordinate(o, 1, g)),
        ("base.ground_coordinate", lambda o: b.ground_coordinate(o, 1, ICS[4])),
        (
            "base.ground_coordinate_dem",
            lambda o: b.ground_coordinate_dem(o, 1, ICS[4], DEM),
        ),
        (
            "base.image_coordinate_jac_cf",
            lambda o: b.image_coordinate_jac_cf(o, 1, geocal.Ecr(g)),
        ),
        (
            "base.image_coordinate_jac_parm",
            lambda o: b.image_coordinate_jac_parm(o, 1, geocal.Ecr(g)),
        ),
        ("base.title", lambda o: len(b.title(o, 1))),
        ("base.parameter_subset", lambda o: b.parameter_subset.fget(o)),
        (
            "base.image_ground_connection",
            lambda o: b.image_ground_connection(o, 2).ground_coordinate(ICS[4]),
        ),
        ("base.subset", lambda o: b.subset(o, [0, 2]).number_image),
        (
            "collinearity_residual",
            lambda o: tp(o).collinearity_residual(o, [geocal.Ecr(g)], 1),
        ),
        (
            "SimultaneousBundleAdjustment.sba_eq",
            lambda o: sba_call(o, tp(o), "sba_eq"),
        ),
        (
            "SimultaneousBundleAdjustment.sba_jacobian",
            lambda o: sba_call(o, tp(o), "sba_jacobian"),
        ),
        ("print", lambda o: len(str(o)) > 0),
    ]
    compare(
        "IgcCollection (delegating to an IgcCollectionOrbitData)",
        ops,
        real,
        py,
        names,
        called,
    )


def do_calc_raster():
    names = override_names("GeoCalCore/Implementation/calc_raster_nb.cc")
    called = {}
    src = (np.arange(40 * 50, dtype=np.int32).reshape(40, 50) * 3) % 500

    class PyCalc(geocal.CalcRaster):
        def __init__(self):
            super().__init__(40, 50, 7, 9)

        def calc(self, lstart, sstart):
            called["calc"] = called.get("calc", 0) + 1
            d = self.data
            d[:, :] = (
                src[lstart : lstart + d.shape[0], sstart : sstart + d.shape[1]] * 1.5
            )

    real = geocal.MemoryRasterImage(40, 50)
    real.write(0, 0, src)
    scaled = geocal.ScaleImage(real, 1.5)
    ops = [
        ("read_double all", lambda o: o.read_double(0, 0, 40, 50)),
        ("read_double a window over tiles", lambda o: o.read_double(5, 6, 20, 30)),
        ("one pixel", lambda o: o.read_double(39, 49, 1, 1)),
        (
            "SubRasterImage",
            lambda o: geocal.SubRasterImage(o, 3, 4, 20, 25).read_double(0, 0, 20, 25),
        ),
        ("interpolate", lambda o: o.interpolate(10.5, 20.25)),
        ("size", lambda o: (o.number_line, o.number_sample)),
    ]
    compare(
        "CalcRaster (python calc against ScaleImage)",
        ops,
        scaled,
        PyCalc(),
        names,
        called,
    )


def do_orbit_correction():
    # Finding 93: the constructor that takes the uncorrected orbit isn't
    # bound, so a subclass has nothing to correct and can't be compared.
    class PyCorr(geocal.OrbitCorrection):
        def __init__(self, o):
            super().__init__(o)

    try:
        PyCorr(orbit())
        print(
            "OrbitCorrection: a subclass can be made with its orbit (finding 93 fixed: add the comparison)"
        )
    except TypeError as e:
        print(
            "OrbitCorrection: WRONG a subclass can't be given the uncorrected orbit:",
            " ".join(str(e).split())[:150],
        )


CLASSES = {
    "Camera": do_camera,
    "Orbit": do_orbit,
    "ImageGroundConnection": do_igc,
    "IgcCollection": do_igc_collection,
    "CalcRaster": do_calc_raster,
    "OrbitCorrection": do_orbit_correction,
}

if __name__ == "__main__":
    for nm in sys.argv[1:] or list(CLASSES):
        try:
            CLASSES[nm]()
        except Exception as e:  # noqa: BLE001
            traceback.print_exc()
            print(f"{nm}: the probe stopped: {type(e).__name__}")
        sys.stdout.flush()
    print(
        "not tried here: WithParameter, CalcRasterMultiBand, RsmIndirectCovariance"
        " (with_parameter_test.py, swig_geometry_methods_test.py cover the first two)"
    )
