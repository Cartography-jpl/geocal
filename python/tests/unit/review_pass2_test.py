# The confirmed findings of review pass 2
# (claude_notes/code_review_pass2_2026-11-18.md, section 3), as tests written
# before the fixes (step R0 of its fix plan). Each is a strict xfail until its
# fix removes the mark. Calls that crash the process run in a subprocess, so
# a crash is an ordinary test failure.
import gc
import os
import subprocess
import sys

import numpy as np
import pytest

import geocal


def run_py(code: str) -> subprocess.CompletedProcess:
    """Run code after "import numpy as np; from geocal import *" in a new
    python process."""
    pre = "import numpy as np\nfrom geocal import *\n"
    return subprocess.run(
        [sys.executable, "-c", pre + code],
        check=False,
        capture_output=True,
        text=True,
        timeout=300,
    )


def check_no_crash(code: str) -> None:
    """The code ends normally (a python exception it catches itself is fine),
    with no crash."""
    r = run_py(code)
    assert r.returncode == 0, (
        f"exit {r.returncode}\nstdout:\n{r.stdout}\nstderr:\n{r.stderr[-2000:]}"
    )


def each_raises_runtime_error(*calls: str) -> str:
    """Code that runs each call and expects a RuntimeError (the C++
    Exception) from it. A crash fails the subprocess, so does a call that
    returns."""
    lines = []
    for c in calls:
        lines.append(
            f"try:\n    {c}\nexcept RuntimeError:\n    pass\n"
            f"else:\n    raise SystemExit({c!r} + ' did not raise')\n"
        )
    return "".join(lines)


def golden(unit_test_data, name: str) -> str:
    return str(unit_test_data / "golden" / "cxx" / f"{name}.xml")


# --- 3.1: a returned array keeps its object alive only if it is a view ---


def test_returned_copy_does_not_keep_file_open(isolated_dir):
    f = geocal.GdalRasterImage(
        "x.img", "ENVI", 100, 100, 1, geocal.GdalRasterImage.Int16
    )
    d = f.read(0, 0, 1, 1)  # noqa: F841 (held on purpose)
    f.write(0, 0, np.full((100, 100), 7, dtype=np.int32))
    f = None
    gc.collect()
    raw = np.fromfile("x.img", dtype=np.int16)
    assert (raw == 7).sum() == 10000


def test_returned_copy_no_reference(isolated_dir):
    f = geocal.MemoryRasterImage(10, 10)
    n = sys.getrefcount(f)
    d = f.read(0, 0, 2, 2)  # noqa: F841 (held on purpose)
    assert sys.getrefcount(f) == n


def test_returned_view_keeps_object_alive():
    """The other half of 3.1: an array that is a view of memory the object
    frees itself (here a std::array member and an FFTW buffer) still keeps
    the object alive (binding_triage_test.py has the freed memory case)."""
    ln, smp, x, y, z = fit_data()
    r = geocal.RsmLowOrderPolynomial()
    r.fit_data(ln, smp, x, y, z)
    n = sys.getrefcount(r)
    p = r.parameter_line
    assert sys.getrefcount(r) == n + 1
    expect = np.array(p)
    r = None
    gc.collect()
    junk = [np.full(10, 7.0) for _ in range(200)]
    assert p == pytest.approx(expect)
    del junk
    f = geocal.Fftw2dForward(4, 4)
    n = sys.getrefcount(f)
    out = f.data_out  # noqa: F841 (held on purpose)
    assert sys.getrefcount(f) == n + 1


# --- 3.2 and 3.3: least squares fits with non-finite or empty input ---


def fit_data():
    x = np.linspace(0, 1, 20)
    y = np.linspace(0, 2, 20) ** 2
    z = np.linspace(0, 3, 20) ** 3
    ln = 3 * x + 2 * y + z + 1.0
    smp = x - y + 5.0
    return ln, smp, x, y, z


def test_fit_with_nan_raises():
    ln, smp, x, y, z = fit_data()
    x[3] = np.nan
    r = geocal.RsmLowOrderPolynomial()
    with pytest.raises(RuntimeError):
        r.fit_data(ln, smp, x, y, z)


@pytest.mark.parametrize(
    "call",
    [
        "Rpc().fit_all([], [], [], [], [])",
        "RsmLowOrderPolynomial().fit_data([], [], [], [], [])",
        "read_shelve(GOLDEN_RRP).fit_data([], [], [], [], [])",
    ],
)
def test_fit_with_empty_input_raises(unit_test_data, call):
    code = f"GOLDEN_RRP = {golden(unit_test_data, 'RsmRationalPolynomial')!r}\n"
    check_no_crash(code + each_raises_runtime_error(call))


# --- 3.4: a mask set to None is an empty mask, never a null one ---


@pytest.mark.parametrize(
    "cls", ["ScaleImageGroundConnection", "ImageGroundConnectionCopy"]
)
@pytest.mark.parametrize("mask", ["image_mask", "ground_mask"])
def test_mask_none_prints(unit_test_data, cls, mask):
    check_no_crash(
        f"o = read_shelve({golden(unit_test_data, cls)!r})\n"
        f"o.{mask} = None\n"
        "str(o)\n"
        f"assert o.{mask} is not None\n"
    )


# --- 3.5: the abstract bases can't be constructed, their subclasses can ---

ABSTRACT_BASES = ["ImageGroundConnection", "Camera", "Orbit", "CalcRaster"]


@pytest.mark.parametrize("cls", ABSTRACT_BASES)
def test_abstract_base_not_constructible(cls):
    with pytest.raises(TypeError):
        getattr(geocal, cls)()


@pytest.mark.parametrize("cls", ABSTRACT_BASES)
def test_abstract_base_subclass_constructible(cls):
    sub = type("Sub", (getattr(geocal, cls),), {})
    assert isinstance(sub(), getattr(geocal, cls))


# --- 3.6: a python override of image_coordinate_with_status ---


def test_image_coordinate_with_status_override():
    class MyIgc(geocal.ImageGroundConnection):
        def __init__(self):
            super().__init__(
                geocal.SimpleDem(), geocal.MemoryRasterImage(10, 10), None, "t"
            )

        def image_coordinate(self, gc):
            return geocal.ImageCoordinate(1, 2)

        def ground_coordinate_dem(self, ic, dem):
            return geocal.Geodetic(10, 20)

        def image_coordinate_with_status(self, gc):
            return geocal.ImageCoordinate(5, 6), True

    off = geocal.OffsetImageGroundConnection(MyIgc(), 0, 0, 10, 10)
    ic, status = off.image_coordinate_with_status(geocal.Geodetic(1, 2))
    assert (ic.line, ic.sample) == (5, 6)
    assert status


# --- 3.7: calls on an object in its default state ---


@pytest.mark.xfail(strict=True, reason="review pass 2, 3.7")
@pytest.mark.parametrize(
    "calls",
    [
        pytest.param(
            [
                "str(MapInfo())",
                "MapInfo().resolution_meter",
                "MapInfo().resolution_x",
                "MapInfo().resolution_y",
                "MapInfo().ground_coordinate(0, 0)",
                "MapInfo().change_to_geodetic()",
                "MapInfo().change_to_geodetic360()",
            ],
            id="MapInfo",
        ),
        pytest.param(
            [
                "MemoryRasterImage(2, 2).change_to_geodetic()",
                "MemoryRasterImage(2, 2).change_to_geodetic360()",
            ],
            id="raster_without_map_info",
        ),
        pytest.param(
            [
                "LocalRectangularCoordinate().latitude",
                "LocalRectangularCoordinate().longitude",
                "LocalRectangularCoordinate().height_reference_surface",
                "LocalRectangularCoordinate().convert_to_cf()",
                "LocalRectangularCoordinate().naif_code()",
            ],
            id="LocalRectangularCoordinate",
        ),
        pytest.param(
            [
                "GdalBase().map_info",
                "GdalBase().linear_unit_name",
                "GdalBase().linear_unit_scale",
            ],
            id="GdalBase",
        ),
        pytest.param(
            [
                "RsmAdjustableParameterA().naif_code",
                "RsmAdjustableParameterB().naif_code",
                "RsmDirectCovarianceA().naif_code",
                "RsmIndirectCovarianceB().naif_code",
            ],
            id="rsm_naif_code",
        ),
    ],
)
def test_default_state_calls_raise(calls):
    check_no_crash(each_raises_runtime_error(*calls))


# --- 3.8 and 3.9: empty input and a None the C++ doesn't take ---


X38 = pytest.mark.xfail(strict=True, reason="review pass 2, 3.8")


@pytest.mark.parametrize(
    "call",
    [
        pytest.param("MeasuredTimeTable([])", marks=X38),
        pytest.param("OrbitQuaternionList([])", marks=X38),
        pytest.param("VicarArgument([])", marks=X38),
        # Fixed by R2 (linear_least_squares checks for an empty matrix)
        "read_shelve(GOLDEN_RMS).fit_start(np.zeros((0, 0)))",
    ],
)
def test_empty_input_raises(unit_test_data, call):
    code = f"GOLDEN_RMS = {golden(unit_test_data, 'RsmMultiSection')!r}\n"
    check_no_crash(code + each_raises_runtime_error(call))


@pytest.mark.xfail(strict=True, reason="review pass 2, 3.9")
def test_tie_point_data_array_none():
    # After the fix None isn't accepted (TypeError) or the C++ throws
    # (RuntimeError); either way no crash.
    check_no_crash(
        "try:\n    TiePointCollection().data_array(None)\n"
        "except (TypeError, RuntimeError):\n    pass\n"
        "else:\n    raise SystemExit('did not raise')\n"
    )


# --- 3.11: a failed .json shelve write keeps the old file ---


class NoPickle:
    def __reduce__(self):
        raise RuntimeError("can't be pickled")


def test_failed_json_write_keeps_old_file(isolated_dir):
    geocal.write_shelve("x.json", [1, 2, 3])
    n = os.path.getsize("x.json")
    with pytest.raises(RuntimeError):
        geocal.write_shelve("x.json", NoPickle())
    assert os.path.getsize("x.json") == n
    assert geocal.read_shelve("x.json") == [1, 2, 3]


def test_json_write_permissions_and_link(isolated_dir):
    """The .json write goes through a temporary file (3.11), with the rules
    of the C++ archive writes: a replaced file keeps its permissions, a
    symbolic link's target is replaced."""
    geocal.write_shelve("x.json", [1])
    os.chmod("x.json", 0o640)
    geocal.write_shelve("x.json", [2])
    assert os.stat("x.json").st_mode & 0o777 == 0o640
    os.symlink("x.json", "link.json")
    geocal.write_shelve("link.json", [3])
    assert os.path.islink("link.json")
    assert geocal.read_shelve("x.json") == [3]
    assert sorted(os.listdir(".")) == ["link.json", "x.json"]


# --- 3.12: the star import doesn't replace Exception or export modules ---


@pytest.mark.xfail(strict=True, reason="review pass 2, 3.12")
def test_star_import_keeps_builtin_exception():
    check_no_crash(
        "try:\n    raise ValueError('x')\nexcept Exception:\n    pass\n"
        "assert GeoCalException is not Exception\n"
    )


def test_star_import_no_standard_modules():
    # The names "from geocal import *" gives
    names = getattr(
        geocal, "__all__", [n for n in dir(geocal) if not n.startswith("_")]
    )
    mods = ["os", "re", "math", "glob", "subprocess", "tempfile", "typing"]
    assert [m for m in mods if m in names] == []
