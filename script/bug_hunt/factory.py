"""Real objects of the bound classes, for the Phase 10 probes.

The same code runs with geocal 2.0 (nanobind) and geocal 1.28 (SWIG), so a
probe can make the same object in both and compare what they do.

An object comes from one of four places:

* an archive: the golden archives and the other serialized objects in
  unit_test_data;
* the table of the python tests, python/tests/swig_smoke_table.py, which
  has a constructor call for every class that can be constructed;
* BUILD below: more objects of a class where it has modes that behave
  differently (the table has one object per class);
* another object: a property of one of the above (an Igc's camera, an
  Ipi's orbit). These are found once by factory_index.py and kept in an
  index file per version, $BH_WORK/factory_index_<version>.json.

instances(name) returns [(label, object), ...] for a class name: objects
whose class is exactly that class. Each call makes new objects, so a probe
may change them. Files a class may write to are copied to the current
directory first; run in a scratch directory.
"""

import builtins
import glob
import inspect
import json
import os
import pathlib
import shutil
import sys

import geocal

BaseExc = builtins.BaseException
try:
    import geocal_cxx  # noqa: F401

    VERSION = "2.0"
except ImportError:
    VERSION = "1.28"

REPO = os.environ.get("BH_REPO") or os.path.dirname(
    os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
)
U = REPO + "/unit_test_data/"
TESTS = REPO + "/python/tests"
WORK = os.environ.get("BH_WORK") or os.path.join(
    os.path.dirname(REPO), "geocal-build", "bug_hunt"
)
INDEX = os.path.join(WORK, f"factory_index_{VERSION}.json")
BOUND = ("geocal_cxx", "geocal_swig")


def is_bound(c):
    return (
        inspect.isclass(c)
        and (getattr(c, "__module__", None) or "").split(".")[0] in BOUND
    )


def bound_classes():
    """{name: class} of the C++ classes this version of geocal has."""
    return {
        n: c
        for n, c in vars(geocal).items()
        if is_bound(c) and not n.startswith("_") and c.__name__ == n
    }


def cp(f):
    """Copy a unit test file to the current directory; return the copy's name."""
    shutil.copy(U + f, ".")
    return os.path.basename(f)


def mem(nline=10, nsamp=10):
    m = geocal.MemoryRasterImage(nline, nsamp)
    for i in range(nline):
        for j in range(nsamp):
            m.write(i, j, i * nsamp + j)
    return m


g = geocal
# Class name -> list of (label, function making the object).
BUILD = {
    "GdalRasterImage": [
        (
            "dem_foot.tif update",
            lambda: g.GdalRasterImage(cp("dem_foot.tif"), 1, 4, True),
        )
    ],
    "MemoryRasterImage": [
        ("10x10 ramp", mem),
        ("1x1", lambda: mem(1, 1)),
        ("3x7", lambda: mem(3, 7)),
    ],
    "Quaternion_double": [
        ("general", lambda: g.Quaternion_double(0.5, 0.5, -0.5, 0.5))
    ],
    "OgrWrapper": [
        ("utm 12n", lambda: g.OgrWrapper.from_epsg(32612)),
        ("utm 55s", lambda: g.OgrWrapper.from_epsg(32755)),
        ("wgs84", lambda: g.OgrWrapper.from_epsg(4326)),
    ],
    "OgrCoordinate": [
        (
            "utm 12n",
            lambda: g.OgrCoordinate(g.OgrWrapper.from_epsg(32612), 500000, 4000000, 10),
        )
    ],
    "Geodetic": [
        ("north pole", lambda: g.Geodetic(90, 0, 0)),
        ("date line", lambda: g.Geodetic(-10, 180, 0)),
        ("below ellipsoid", lambda: g.Geodetic(31.5, 35.5, -420.0)),
    ],
    "Ecr": [("on z axis", lambda: g.Ecr(0, 0, 6356752.3142))],
    "Time": [
        ("leap second", lambda: g.Time.parse_time("2016-12-31T23:59:60Z")),
        ("1965", lambda: g.Time.parse_time("1965-03-01T00:00:00Z")),
    ],
    "ImageCoordinate": [("negative", lambda: g.ImageCoordinate(-0.5, -0.5))],
    "DemMapInfoOffset": [
        ("dem_foot+10", lambda: g.DemMapInfoOffset(g.GdalDem(U + "dem_foot.tif"), 10.0))
    ],
}

TOKEN = "@GEOCAL_TEST_DATA@/"
# Files in unit_test_data that end in .xml and aren't archives.
NOT_ARCHIVE = ("spot6_multi_meta.xml", "spot6_pan_meta.xml")


def archive_files():
    """The serialized objects in unit_test_data, relative to it."""
    r = []
    for pat in ("golden/cxx/*.xml", "golden/python/*.xml", "*.xml"):
        r += sorted(glob.glob(U + pat))
    return [f[len(U) :] for f in r if os.path.basename(f) not in NOT_ARCHIVE]


def read_archive(f):
    """Read an archive of unit_test_data. The golden archives name their
    data files with a token for the directory, as golden_archive_test.cc
    writes them; a copy with the real directory is read."""
    if TESTS not in sys.path:
        sys.path.append(TESTS)  # the python golden archives hold classes of the tests
    with open(U + f, "rb") as fh:
        txt = fh.read()
    if TOKEN.encode() not in txt:
        return geocal.read_shelve(U + f)
    tmp = "factory_" + f.replace("/", "_")
    with open(tmp, "wb") as fh:
        fh.write(txt.replace(TOKEN.encode(), U.encode()))
    try:
        return geocal.read_shelve(tmp)
    finally:
        os.remove(tmp)


class Ctx:
    """What an entry of the test table gets, without pytest: the unit test
    data, a scratch directory, and the fixtures of python/tests/fixtures
    called as plain functions."""

    def __init__(self):
        self.data = pathlib.Path(U)
        self.tmp_path = pathlib.Path(".").absolute()
        self._fx = {
            "unit_test_data": self.data,
            "tmp_path": self.tmp_path,
            "isolated_dir": self.tmp_path,
        }

    def fx(self, name):
        if name not in self._fx:
            import importlib
            import pkgutil

            import fixtures

            for mi in pkgutil.iter_modules(fixtures.__path__):
                try:
                    importlib.import_module("fixtures." + mi.name)
                except BaseExc:
                    pass
            f = None
            for m in list(sys.modules.values()):
                if (getattr(m, "__name__", "") or "").startswith(
                    "fixtures"
                ) and hasattr(m, name):
                    f = getattr(m, name)
                    break
            if f is None:
                raise KeyError("no fixture " + name)
            fn = (
                f._get_wrapped_function()
                if hasattr(f, "_get_wrapped_function")
                else getattr(f, "__wrapped__", f)
            )
            r = fn(*[self.fx(a) for a in inspect.signature(fn).parameters])
            if inspect.isgenerator(r):
                r = next(r)
            self._fx[name] = r
        return self._fx[name]


def _vector_from_list_128():
    """1.28's Vector_X classes of objects can't be made from a list (triage
    row 72); the table does that. Give them a constructor that can."""
    for n, c in list(vars(geocal).items()):
        if not (n.startswith("Vector_") and is_bound(c)):
            continue

        def init(self, lst=None, _c=c):
            _c.__init__(self)
            for x in lst or []:
                self.push_back(x)

        setattr(
            geocal, n, type(n, (c,), {"__init__": init, "__module__": c.__module__})
        )


_table = None
TABLE_ERROR = None


def table():
    """The test table: {class name: function of a Ctx}. Empty, with the
    reason in TABLE_ERROR, if this version of geocal can't import it."""
    global _table, TABLE_ERROR
    if _table is None:
        _table = {}
        if VERSION == "1.28":
            # py128.sh gives the table of the last SWIG commit and 1.28's own tests
            # (for the fixtures); the table in the tree needs the nanobind bindings.
            for d in (os.environ.get("BH_TESTS_128"), os.environ.get("BH_TABLE_128")):
                if d and d not in sys.path:
                    sys.path.insert(0, d)
            _vector_from_list_128()
        elif TESTS not in sys.path:
            sys.path.insert(0, TESTS)
        try:
            import swig_smoke_infra
            import swig_smoke_table  # noqa: F401

            _table = {n: e.make for n, e in swig_smoke_infra.TABLE.items()}
        except BaseExc as e:
            TABLE_ERROR = f"{type(e).__name__}: {e}"
    return _table


def roots():
    """[(label, class name or None, function making the object)]: the objects that
    don't come from another object. The class name is None for an archive
    (it isn't known until the file is read)."""
    r = [("archive:" + f, None, (lambda f=f: read_archive(f))) for f in archive_files()]
    for n, fn in sorted(table().items()):
        r.append(("table:" + n, n, (lambda fn=fn: fn(Ctx()))))
    for n, lst in sorted(BUILD.items()):
        for lab, fn in lst:
            r.append((f"build:{n}:{lab}", n, fn))
    return r


def root_object(label):
    for lab, _, fn in roots():
        if lab == label:
            return fn()
    raise KeyError(label)


def children(o):
    """[(name, value)] of the bound objects a bound object gives through its
    properties, and the first elements of the sequences among them."""
    r = []
    for n in sorted(dir(type(o))):
        if n.startswith("_"):
            continue
        if not isinstance(inspect.getattr_static(type(o), n, None), property):
            continue
        try:
            v = getattr(o, n)
        except BaseExc:
            continue
        if is_bound(type(v)):
            r.append((n, v))
        elif isinstance(v, (list, tuple)):
            for i, x in enumerate(v[:2]):
                if is_bound(type(x)):
                    r.append((f"{n}[{i}]", x))
    return r


def follow(o, path):
    for p in path:
        if "[" in p:
            n, i = p[:-1].split("[")
            o = getattr(o, n)[int(i)]
        else:
            o = getattr(o, p)
    return o


_index = None


def index():
    """{class name: [[root label, [property, ...]], ...]}, from factory_index.py."""
    global _index
    if _index is None:
        _index = {}
        if os.path.exists(INDEX):
            with open(INDEX) as fh:
                _index = json.load(fh)
    return _index


# The objects that others were taken from. An object got through a property
# should keep what it came from alive, but not every one does (finding 1,
# MaterialDetect), and a probe of something else shouldn't trip over that.
_keep = []


def instances(name, limit=4, drop_root=None):
    """[(label, object)] of objects whose class is exactly `name`. Without the
    index file only the archives named for the class and BUILD are used.
    An object taken from another object keeps that one alive, unless
    drop_root: that is the test of whether it can live alone. BH_DROP_ROOT=1
    in the environment makes that the default, so a whole probe runs on
    objects whose parents are gone."""
    if drop_root is None:
        drop_root = os.environ.get("BH_DROP_ROOT") == "1"
    idx = index()
    r = []
    if name in idx:
        for lab, path in idx[name][:limit]:
            try:
                root = root_object(lab)
                o = follow(root, path)
            except BaseExc:
                continue
            if path and not drop_root:
                _keep.append(root)
            if type(o).__name__ == name:
                r.append((lab + "".join("." + p for p in path), o))
        return r
    for lab, n, fn in roots():
        if n == name or (
            n is None and os.path.basename(lab).split(".")[0].rstrip("_") == name
        ):
            try:
                o = fn()
            except BaseExc:
                continue
            if type(o).__name__ == name:
                r.append((lab, o))
    return r[:limit]


def instance(name):
    """One object of the class: from the factory, else default constructed, else None."""
    r = instances(name, 1)
    if r:
        return r[0][1]
    try:
        return bound_classes()[name]()
    except BaseExc:
        return None
