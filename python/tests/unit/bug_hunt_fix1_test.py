# The findings of Phase 10's cheap steps (claude_notes/bug_hunt_findings.md,
# findings 1 to 20), as tests written before the fixes (step C0 of
# claude_notes/bug_hunt_fix_plan_1.md). Each starts as a strict xfail; its fix
# removes the mark. (isolated_dir changes into a scratch directory; its value
# is the directory it left, so the tests use the current directory.) Calls that can crash the process, or read freed memory,
# run in a subprocess, so a crash is an ordinary test failure; the sanitizer
# build's installcheck shows a use after free is gone.
import multiprocessing
import os
import pickle
import shutil
import subprocess
import sys
from pathlib import Path

import numpy as np
import pytest

import geocal
from geocal import (
    CartesianFixedLookVector,
    CartesianInertialLookVector,
    CcorrLsmMatcher,
    CcorrMatcher,
    DoughnutAverage,
    Ecr,
    Eci,
    Geodetic,
    ImageCoordinate,
    MapInfo,
    MemoryRasterImage,
    MemoryRasterImageFloat,
    PlanetFixed,
    PosExportOrbit,
    QuickBirdTimeTable,
    RasterImageMultiBandVariable,
    SimpleDem,
    Time,
)
from fixtures.require_check import require_vicar

fix1 = pytest.mark.xfail(strict=True, reason="Phase 10 fix plan 1, not fixed yet")


def run_py(
    code: str, cwd: str | None = None, timeout: float = 300
) -> subprocess.CompletedProcess:
    """Run code after "import numpy as np; from geocal import *" in a new
    python process."""
    pre = "import gc\nimport numpy as np\nfrom geocal import *\n"
    return subprocess.run(
        [sys.executable, "-c", pre + code],
        check=False,
        capture_output=True,
        text=True,
        timeout=timeout,
        cwd=cwd,
    )


def check_ok(code: str, cwd: str | None = None, timeout: float = 300) -> None:
    try:
        r = run_py(code, cwd, timeout)
    except subprocess.TimeoutExpired as e:
        raise AssertionError(f"no result after {timeout} s (a hang)") from e
    assert r.returncode == 0, (
        f"exit {r.returncode}\nstdout:\n{r.stdout}\nstderr:\n{r.stderr[-2000:]}"
    )


def each_raises(*calls: str) -> str:
    """Code that runs each call and expects a python exception from it (not
    a crash, and not a return)."""
    lines = []
    for c in calls:
        lines.append(
            f"try:\n    {c}\nexcept (RuntimeError, ValueError, IndexError, TypeError):\n"
            f"    pass\nelse:\n    raise SystemExit({c!r} + ' did not raise')\n"
        )
    return "".join(lines)


# --- 1, 2: an object that holds a C++ reference to another ---

MATERIAL_DETECT = """
def mk():
    m = MemoryRasterImage(20, 30)
    m.write(0, 0, np.arange(600, dtype=np.int32).reshape(20, 30))
    return m
ib = IbisFile("md.ibis", 10, ["FULL", "FULL"] + ["DOUB"] * 8)
ib.close()
def md():
    return MaterialDetect(mk(), mk(), RasterImageMultiBandVariable([mk(), mk()]),
        np.array([1.0]), np.array([1.0]), np.array([1], dtype=np.int32), "md.ibis", 1.0)
keep = md()
"""


@fix1
def test_material_detect_image_outlives_it(isolated_dir):
    check_ok(
        MATERIAL_DETECT
        + """
want = keep.closest_material_raster_image.read(1, 1)
want_band = keep.material_raster_image.raster_image(0).read(1, 1)
r = md().closest_material_raster_image
band = md().material_raster_image.raster_image(0)
gc.collect()
junk = [mk() for i in range(50)]
assert r.read(1, 1) == want, (r.read(1, 1), want)
assert band.read(1, 1) == want_band, (band.read(1, 1), want_band)
""",
        cwd=os.getcwd(),
    )


@fix1
def test_tile_iterator_keeps_image_alive():
    img = MemoryRasterImage(20, 30)
    ref = __import__("weakref").ref(img)
    it = geocal.RasterImageTileIterator(img)
    del img
    import gc

    gc.collect()
    assert ref() is not None
    it.next()
    assert it.number_line > 0


# --- 7: PosExportOrbit's first point ---


@fix1
def test_pos_export_orbit_first_velocity(unit_test_data):
    o = PosExportOrbit(
        str(unit_test_data / "s251_sbet_subset.txt"),
        Time.parse_time("2015-01-01T00:00:00Z"),
    )
    v0 = np.array(o.aircraft_orbit_data(o.min_time).velocity_cf)
    v1 = np.array(o.aircraft_orbit_data(o.min_time + 0.02).velocity_cf)
    assert np.all(np.isfinite(v0))
    assert np.linalg.norm(v0) > 1.0
    assert np.linalg.norm(v0 - v1) < 0.05 * np.linalg.norm(v1)


# --- 8: CcorrMatcher's sums overflow int ---


def ccorr_pair(scale: int, high: int = 2000):
    rng = np.random.default_rng(1)
    base = rng.integers(0, high, size=(100, 100))
    ref = MemoryRasterImage(100, 100)
    new = MemoryRasterImage(100, 100)
    ref.write(0, 0, (base * scale).astype(np.int32))
    new.write(0, 0, (np.roll(base, (2, 3), axis=(0, 1)) * scale).astype(np.int32))
    return ref, new


@pytest.mark.parametrize("matcher", [CcorrMatcher, CcorrLsmMatcher])
@pytest.mark.parametrize(
    "scale,high",
    [
        (1, 2000),
        pytest.param(30, 2000, marks=fix1),
        pytest.param(1, 60000, marks=fix1),
    ],
)
def test_ccorr_large_values(matcher, scale, high):
    ref, new = ccorr_pair(scale, high)
    ic, _, _, ok, diag = matcher().match(
        ref, new, ImageCoordinate(50, 50), ImageCoordinate(50, 50)
    )
    assert ok, diag
    assert abs(ic.line - 52) < 0.5 and abs(ic.sample - 53) < 0.5


# --- 9: the reference surface intersection of a look that misses ---


@fix1
@pytest.mark.parametrize(
    "make",
    [
        lambda: (Eci(7078137.0, 0, 0), CartesianInertialLookVector(0, 1, 0)),
        lambda: (PlanetFixed(4000000.0, 0, 0, 499), CartesianFixedLookVector(0, 1, 0)),
    ],
    ids=["Eci", "PlanetFixed"],
)
def test_surface_intersect_miss_raises(make):
    p, lv = make()
    with pytest.raises(RuntimeError):
        p.reference_surface_intersect_approximate(lv, 0)


@fix1
@pytest.mark.parametrize(
    "make",
    [
        lambda: (Ecr(Geodetic(0, 0, 700000)), CartesianFixedLookVector(1, 0, 0)),
        lambda: (Eci(7078137.0, 0, 0), CartesianInertialLookVector(1, 0, 0)),
        lambda: (PlanetFixed(4000000.0, 0, 0, 499), CartesianFixedLookVector(1, 0, 0)),
    ],
    ids=["Ecr", "Eci", "PlanetFixed"],
)
def test_surface_intersect_looking_away_raises(make):
    p, lv = make()
    with pytest.raises(RuntimeError):
        p.reference_surface_intersect_approximate(lv, 0)


@pytest.mark.parametrize("obs_height", [100.0, 5000.0, 20000.0])
@pytest.mark.parametrize("dem_height", [0.0, 2000.0, 4000.0])
def test_dem_intersect_below_max_height(obs_height, dem_height):
    """Review R1 of the fix plan: Dem.intersect asks for the surface at
    Max_height (9000 m), which an aircraft below it is inside. That has to
    keep working when finding 9 is fixed."""
    if obs_height <= dem_height:
        pytest.skip("observer below the surface")
    dem = SimpleDem(dem_height)
    p = Ecr(Geodetic(30, 40, obs_height))
    down = Ecr(Geodetic(30, 40, 0))
    pos = np.array(p.position)
    lv = CartesianFixedLookVector(*(np.array(down.position) - pos))
    g = dem.intersect(p, lv, 1.0)
    assert abs(Geodetic(g).height_reference_surface - dem_height) < 1.0
    assert abs(Geodetic(g).latitude - 30) < 1e-4


# --- 10: DoughnutAverage.cvdnorm band 0 ---


def doughnut():
    def mk(off):
        m = MemoryRasterImage(20, 30)
        m.write(0, 0, np.arange(600, dtype=np.int32).reshape(20, 30) + off)
        return m

    return DoughnutAverage(
        RasterImageMultiBandVariable([mk(100), mk(5000)]), 5, 3, True
    )


@fix1
def test_doughnut_cvdnorm_band0_raises():
    check_ok(
        """
def mk(off):
    m = MemoryRasterImage(20, 30)
    m.write(0, 0, np.arange(600, dtype=np.int32).reshape(20, 30) + off)
    return m
d = DoughnutAverage(RasterImageMultiBandVariable([mk(100), mk(5000)]), 5, 3, True)
"""
        + each_raises("d.cvdnorm(0, 5, 5, 1, 2)")
    )


@fix1
def test_doughnut_cvdnorm_band2():
    """D2: bands are 1 based, so band 2 is allowed: the second input band,
    without the doughnut difference band 1 gets."""
    d = doughnut()
    r = d.cvdnorm(2, 5, 5, 1, 2)
    assert r.shape == (1, 2)


# --- 11: a decimal comma locale ---

LOCALE_LABEL = """
import locale, os, shutil, sys
locale.setlocale(locale.LC_ALL, "de_DE.UTF-8")
assert locale.localeconv()["decimal_point"] == ","
from geocal import VicarFile
shutil.copy(sys.argv[1], "v.img")
v = VicarFile("v.img", VicarFile.UPDATE)
v.label_set("DBL", 1.5)
v.close()
txt = open("v.img", "rb").read(4000).decode("latin-1")
assert "DBL=1.5" in txt, txt[txt.find("DBL="):txt.find("DBL=") + 12]
assert VicarFile("v.img")["DBL"] == 1.5
"""


def comma_locale_dir(tmp: Path) -> Path | None:
    """Build a de_DE locale in tmp with localedef, as locale_number_test.cc
    does. None if that doesn't work here."""
    if shutil.which("localedef") is None:
        return None
    d = tmp / "locale"
    d.mkdir()
    subprocess.run(
        ["localedef", "-i", "de_DE", "-f", "UTF-8", str(d / "de_DE.UTF-8")],
        check=False,
        capture_output=True,
    )
    if not (d / "de_DE.UTF-8").exists():
        return None
    return d


@require_vicar
@fix1
def test_vicar_label_decimal_comma_locale(isolated_dir, unit_test_data):
    d = comma_locale_dir(Path.cwd())
    if d is None:
        pytest.skip("can't build a de_DE locale here")
    env = dict(os.environ, LOCPATH=str(d))
    r = subprocess.run(
        [sys.executable, "-c", LOCALE_LABEL, str(unit_test_data / "vicar.img")],
        check=False,
        capture_output=True,
        text=True,
        env=env,
        cwd=os.getcwd(),
    )
    assert r.returncode == 0, r.stderr[-2000:]


# --- 12: a library error can be pickled ---


def library_error() -> BaseException:
    try:
        Time.parse_time("not a time")
    except RuntimeError as e:
        return e
    raise AssertionError("did not raise")


@fix1
def test_library_error_pickles():
    e = library_error()
    e2 = pickle.loads(pickle.dumps(e))
    assert type(e2) is RuntimeError
    assert str(e2) == str(e)
    assert hasattr(e2, "cpp_exception")


def _parse_bad(x):
    return Time.parse_time("not a time")


@fix1
def test_library_error_through_pool():
    with multiprocessing.get_context("fork").Pool(2) as p:
        with pytest.raises(RuntimeError, match="not a time"):
            p.map(_parse_bad, [1, 2])


# --- 13: a default MapInfo ---


@fix1
def test_default_map_info_defined():
    check_ok(
        """
junk = [np.full(6, 123456.789) for i in range(50)]
del junk
assert np.all(np.array(MapInfo().transform) == 0), MapInfo().transform
"""
    )


# --- 17, 18: the API ---


@fix1
def test_quickbird_time_table_time(unit_test_data):
    tt = QuickBirdTimeTable(
        str(unit_test_data / "06JAN06033849-P1BS-005545519120_01_P001.IMD")
    )
    t, fc = tt.time(ImageCoordinate(10, 20))
    assert isinstance(t, Time)
    assert fc.sample == pytest.approx(20)


@fix1
@pytest.mark.parametrize("val", [1.5, np.float64(2.5), np.float32(3.5)])
def test_write_one_pixel_float(val):
    m = MemoryRasterImageFloat(2, 2)
    m.write(0, 0, val)
    assert m.read_double(0, 0, 1, 1)[0, 0] == float(val)


def test_write_one_pixel_int_unchanged():
    m = MemoryRasterImage(2, 2)
    m.write(0, 0, 7)
    assert m.read(0, 0) == 7


# --- 3 to 6 and 15: invalid input raises ---


@fix1
def test_geotiff_bad_key(isolated_dir, unit_test_data):
    shutil.copy(unit_test_data / "dem_foot.tif", Path.cwd() / "g.tif")
    check_ok(
        'f = GeotiffFile("g.tif", "r")\n'
        + each_raises("f.has_key(-1)", "f.has_key(1000000)", 'f.set_key(1, "x")'),
        cwd=os.getcwd(),
    )


@require_vicar
@fix1
def test_vicar_label_long_property(isolated_dir, unit_test_data):
    shutil.copy(unit_test_data / "vicar.img", Path.cwd() / "v.img")
    check_ok(
        'f = VicarFile("v.img", VicarFile.UPDATE)\n'
        + each_raises(
            'f.label_set("x", 1, "y" * 3000)', 'f.label_delete("x", "y" * 3000)'
        ),
        cwd=os.getcwd(),
    )


@require_vicar
@fix1
def test_vicar_lite_dem_out_of_range(unit_test_data):
    f = unit_test_data / "Stereo" / "nevada_elv_aoi.img"
    check_ok(
        f'd = VicarLiteDem("{f}")\n'
        + each_raises(
            "d.elevation(1000000, 1)", "d.elevation(-1, 1)", "d.elevation(1, -1)"
        )
    )


@fix1
def test_memory_raster_image_zero_tile_lines():
    check_ok(
        "m = MemoryRasterImage(20, 30)\n"
        + each_raises("MemoryRasterImage(m, 0, 1)", "MemoryRasterImage(m, 1, 0)"),
        timeout=30,
    )
