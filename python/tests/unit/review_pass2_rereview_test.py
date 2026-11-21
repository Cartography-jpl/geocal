# The findings of the re-review of review pass 2
# (claude_notes/code_review_pass2_rereview_2026-11-18.md, sections 4 and 5),
# as tests written before the fixes (step B0 of its fix plan). Each was a
# strict xfail until its fix removed the mark (all are fixed now). Calls
# that crash the process, or read outside an array, run in a subprocess, so
# a crash is an ordinary test failure. The sanitizer build's installcheck is what shows a read
# outside an array is gone; here each test asserts the exception.
import subprocess
import sys
import weakref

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
    r = run_py(code)
    assert r.returncode == 0, (
        f"exit {r.returncode}\nstdout:\n{r.stdout}\nstderr:\n{r.stderr[-2000:]}"
    )


def each_raises(exc: str, *calls: str) -> str:
    """Code that runs each call and expects exc from it. A crash fails the
    subprocess, so does a call that returns."""
    lines = []
    for c in calls:
        lines.append(
            f"try:\n    {c}\nexcept {exc}:\n    pass\n"
            f"else:\n    raise SystemExit({c!r} + ' did not raise')\n"
        )
    return "".join(lines)


def golden(unit_test_data, name: str) -> str:
    return str(unit_test_data / "golden" / "cxx" / f"{name}.xml")


# --- 4.1: a float array written to an image is written as it is ---

FLOAT_ARRAYS = {
    "float32": lambda: np.array([[1.5, 2.5]], dtype=np.float32),
    "list": lambda: [[1.5, 2.5]],
    "float16": lambda: np.array([[1.5, 2.5]], dtype=np.float16),
    "longdouble": lambda: np.array([[1.5, 2.5]], dtype=np.longdouble),
    "big_endian": lambda: np.array([[1.5, 2.5]], dtype=">f8"),
    "negative_stride": lambda: np.array([[2.5, 1.5]])[:, ::-1],
    "float64": lambda: np.array([[1.5, 2.5]]),
}


@pytest.mark.parametrize("arr", FLOAT_ARRAYS.keys())
def test_float_image_write(arr):
    m = geocal.MemoryRasterImageFloat(1, 2)
    m.write(0, 0, FLOAT_ARRAYS[arr]())
    assert m.read_double(0, 0, 1, 2) == pytest.approx(np.array([[1.5, 2.5]]))


def test_gdal_float32_write(isolated_dir):
    f = geocal.GdalRasterImage(
        "f.tif", "GTiff", 1, 2, 1, geocal.GdalRasterImage.Float32
    )
    f.write(0, 0, np.array([[1.5, 2.5]], dtype=np.float32))
    assert f.read_double(0, 0, 1, 2) == pytest.approx(np.array([[1.5, 2.5]]))


@pytest.mark.parametrize("dtype", [np.float64, np.float32])
def test_multiband_float_write(dtype):
    mb = geocal.RasterImageMultiBandVariable()
    for _ in range(2):
        mb.add_raster_image(geocal.MemoryRasterImageFloat(1, 2))
    mb.write(0, 0, np.full((2, 1, 2), 1.5, dtype=dtype))
    for b in range(2):
        assert mb.raster_image(b).read_double(0, 0, 1, 2) == pytest.approx(1.5)


@pytest.mark.parametrize("dtype", [np.uint8, np.int16, np.int64, bool])
def test_int_image_write_int_types(dtype):
    # The conversions that stay: integer widths and bool
    m = geocal.MemoryRasterImage(1, 2)
    m.write(0, 0, np.array([[1, 1]], dtype=dtype))
    assert (m.read(0, 0, 1, 2) == 1).all()


def test_float_array_for_integer_parameter():
    # A float array for a parameter that only takes integers is a TypeError,
    # not a silent truncation
    adj = geocal.RsmAdjustableParameterB()
    with pytest.raises(TypeError):
        adj.row_power = np.array([[1.5, 0, 0]])
    t = [geocal.Time.time_j2000(0), geocal.Time.time_j2000(1)]
    with pytest.raises(TypeError):
        geocal.PiecewiseLinear(t, np.array([0.5]))


# --- 4.2: python subclasses of the director classes, and abstract bases ---


@pytest.mark.parametrize(
    "cls", ["IgcCollection", "OrbitCorrection", "CalcRasterMultiBand"]
)
def test_director_subclass_constructible(cls):
    base = getattr(geocal, cls)

    def init(self):
        base.__init__(self)

    sub = type("Sub", (base,), {"__init__": init})
    assert isinstance(sub(), base)


@pytest.mark.parametrize(
    "cls", ["IgcCollection", "OrbitCorrection", "CalcRasterMultiBand"]
)
def test_director_base_not_constructible(cls):
    with pytest.raises(TypeError):
        getattr(geocal, cls)()


def test_calc_raster_multi_band_with_args_not_constructible():
    with pytest.raises(TypeError):
        geocal.CalcRasterMultiBand(geocal.MemoryRasterImage(3, 3), 2, 4, 4, 4)


# --- 4.3, 4.4: weak references and new attributes ---


def objects():
    return {
        "Time": geocal.Time.time_j2000(0),
        "Geodetic": geocal.Geodetic(1, 2),
        "MemoryRasterImage": geocal.MemoryRasterImage(2, 2),
        "AutoDerivativeDouble": geocal.AutoDerivativeDouble(1.0),
        "ScLookVector": geocal.ScLookVector(1, 0, 0),
        "CartesianFixedLookVector": geocal.CartesianFixedLookVector(1, 0, 0),
        "Vector_Time": geocal.Vector_Time(),
        "TiePointCollection": geocal.TiePointCollection(),
    }


@pytest.mark.parametrize("name", objects().keys())
def test_weak_reference(name):
    o = objects()[name]
    r = weakref.ref(o)
    assert r() is o


@pytest.mark.parametrize("name", objects().keys())
def test_new_attribute(name):
    o = objects()[name]
    o.review_note = 1
    assert o.review_note == 1


def test_every_class_weak_referenceable_with_attributes():
    """Every bound class, the rules library's own (Range, rational_int)
    included, takes weak references and new attributes (from
    cxx-python-skeleton's rules_behavior_test.py, which found the two)."""
    import enum
    import inspect

    import geocal_cxx._bindings as b

    missing = [
        name
        for name, cls in inspect.getmembers(b, inspect.isclass)
        if cls.__module__ == b.__name__
        and not issubclass(cls, (BaseException, enum.Enum))
        and (cls.__weakrefoffset__ == 0 or cls.__dictoffset__ == 0)
    ]
    assert missing == []


# --- 4.5: the star import doesn't export modules ---


def test_star_import_no_modules():
    names = getattr(
        geocal, "__all__", [n for n in dir(geocal) if not n.startswith("_")]
    )
    stdlib = [n for n in names if n in sys.stdlib_module_names]
    assert stdlib == []
    stray = [
        n for n in ("jsonpickle", "Any", "Path", "annotations", "mname") if n in names
    ]
    assert stray == []


# --- 4.6: the pass 2 fixes without a test ---


def test_orbit_quaternion_list_null_point():
    check_no_crash(each_raises("RuntimeError", "OrbitQuaternionList([None])"))


@pytest.mark.parametrize(
    "cls",
    [
        "RsmAdjustableParameterA",
        "RsmAdjustableParameterB",
        "RsmDirectCovarianceA",
        "RsmIndirectCovarianceB",
    ],
)
def test_default_rsm_naif_code_setter(cls):
    check_no_crash(each_raises("RuntimeError", f"{cls}().naif_code = 499"))


# --- 4.7: hash, read only std::array, override returning the wrong type ---


@pytest.mark.parametrize(
    "make",
    [
        lambda: geocal.AutoDerivativeDouble(1.0),
        lambda: geocal.Quaternion_double(1, 0, 0, 0),
        lambda: geocal.TimeWithDerivative(geocal.Time.time_j2000(0)),
        lambda: geocal.Vector_Time(),
        lambda: geocal.Vector_ImageCoordinate(),
    ],
    ids=[
        "AutoDerivativeDouble",
        "Quaternion_double",
        "TimeWithDerivative",
        "Vector_Time",
        "Vector_ImageCoordinate",
    ],
)
def test_value_equal_classes_unhashable(make):
    with pytest.raises(TypeError):
        hash(make())


def test_std_array_property_read_only():
    e = geocal.Ecr(1, 2, 3)
    with pytest.raises(ValueError):
        e.position[0] = 5
    with pytest.raises(ValueError):
        geocal.ScLookVector(1, 0, 0).look_vector[0] = 5


def test_override_wrong_type_names_it():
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
            return geocal.ImageCoordinate(1, 2)  # should be a tuple

    off = geocal.OffsetImageGroundConnection(MyIgc(), 0, 0, 10, 10)
    with pytest.raises(TypeError, match="image_coordinate_with_status"):
        off.image_coordinate_with_status(geocal.Geodetic(1, 2))


# --- 5: sizes, indexes and counts that weren't checked ---

SIZE_CALLS = [
    "read_shelve(G['Rpc']).image_coordinate(np.ones(3), np.ones(2000), np.ones(3))",
    "read_shelve(G['Rpc']).image_coordinate(np.ones((2, 3)), np.ones((2, 3)), np.ones((3, 3)))",
    "read_shelve(G['MapInfo']).index_to_coordinate(np.ones(3), np.ones(3000))",
    "read_shelve(G['MapInfo']).coordinate_to_index(np.ones(3), np.ones(30), np.ones(3), np.ones(3))",
    "read_shelve(G['RsmRationalPolynomial']).fit_data(np.ones((3, 3)), 1, 1, 1, 1)",
    "read_shelve(G['Rsm']).compare_data(np.ones((3, 3)))",
    "read_shelve(G['Rsm']).compare_data_dist(np.ones((3, 3)))",
    "setattr(read_shelve(G['CameraRadialDistortionAndTransform']), 'ccd_cen', np.ones(3000))",
    "setattr(read_shelve(G['CameraRadialDistortionAndTransform']), 't_m', np.ones((30, 30)))",
    "setattr(Fft2dForward(4, 4), 'data_in', np.ones((300, 300)))",
    "setattr(Fft2dBackward(4, 4), 'data_in', np.ones((300, 300), dtype=complex))",
    "MemoryRasterImageFloat(-1, 1, 1.0)",
    "AirMspiNavData(np.ones(3), SimpleDatum(), True)",
]

INDEX_CALLS = [
    "MeasuredTimeTable([Time.time_j2000(i) for i in range(3)]).time_list(-1)",
    "read_shelve(G['MemoryDem']).elevation(-1, 0)",
    "read_shelve(G['MemoryDem']).elevation(1000000, 1)",
    "GdalDem(DEM).elevation(-1, 1)",
    "read_shelve(G['IpiImageGroundConnection']).cf_look_vector_arr(1, 1000000, 1, 1, 1, 1, 1)",
    "read_shelve(G['IpiImageGroundConnection']).cf_look_vector_arr(1, -1, 1, 1, 1, 1, 1)",
    "MemoryRasterImageFloat(4, 4).write(2147483647, 1, np.ones((3, 3)))",
]

COUNT_CALLS = [
    "read_shelve(G['Rsm']).mapping_matrix(read_shelve(G['RsmImageGroundConnection']), 0.0, 100.0, 3, 3, 3, True)",
    "read_shelve(G['Rsm']).mapping_matrix(read_shelve(G['AveragedImageGroundConnection']), 1.0, 100.0, 2, 2, -5)",
    "Rpc.generate_rpc(read_shelve(G['AveragedImageGroundConnection']), 1.0, 100.0, 0, 20, 20)",
    "IgcRayCaster(read_shelve(G['AveragedImageGroundConnection']), 0)",
    "IgcRayCaster(read_shelve(G['AveragedImageGroundConnection']), 1, 0, -1, 2, 0.0)",
    "RsmMultiSection(1, 1, 1, -1, read_shelve(G['RsmGrid']))",
    "ConstantSpacingFrameletTimeTable(Time.time_j2000(0), Time.time_j2000(10), 1, 0.0)",
    "LocalRectangularCoordinate(LocalRcParameter(), Ecr(1, 2, 3))",
    # From the sanitizer rerun of the probe (B5), and the plain one
    "Fft2dForward(0, 4)",
    "Fft2dBackward(4, -1)",
    (
        "ConstantSpacingFrameletTimeTable(Time.time_j2000(0), Time.time_j2000(10), 1,"
        " float('nan'))"
    ),
    (
        "IgcRayCaster(read_shelve(G['AveragedImageGroundConnection']), 1, 0, -1, 2,"
        " 1e-300, 1.0, 0, -1, False, 1.0)"
    ),
    (
        "IgcRayCaster(read_shelve(G['AveragedImageGroundConnection']), 1, 0, -1, 2,"
        " 0.0, 1.0, 0, -1, False, 1.0)"
    ),
]


def golden_dict(unit_test_data) -> str:
    g = unit_test_data / "golden" / "cxx"
    return (
        "import pathlib\n"
        f"G = {{p.stem: str(p) for p in pathlib.Path({str(g)!r}).glob('*.xml')}}\n"
        f"DEM = {str(unit_test_data / 'dem_foot.tif')!r}\n"
    )


@pytest.mark.parametrize("call", SIZE_CALLS + INDEX_CALLS + COUNT_CALLS)
def test_unchecked_call_raises(unit_test_data, call):
    check_no_crash(golden_dict(unit_test_data) + each_raises("RuntimeError", call))


def test_mapping_matrix_says_why(unit_test_data):
    # The diagnostic (here the Igc has no parameters) used to be swallowed
    # by the catch(...) of Ignore_igc_error_in_fit, then the empty jacobian
    # was read
    check_no_crash(
        golden_dict(unit_test_data) + "try:\n"
        "    read_shelve(G['Rsm']).mapping_matrix(read_shelve(G['RsmImageGroundConnection']),"
        " 0.0, 100.0, 3, 3, 3, True)\n"
        "except RuntimeError as e:\n"
        "    assert 'nonempty jacobian' in str(e), str(e)\n"
        "else:\n"
        "    raise SystemExit('did not raise')\n"
    )


@pytest.mark.parametrize("rank", [1, 2, 3, 4])
def test_array_ad_index(rank):
    shape = ", ".join(["3"] * rank)
    good = ", ".join(["0"] * (rank - 1))
    idx = (good + ", " if good else "") + "5"
    check_no_crash(
        f"a = ArrayAd_double_{rank}({shape}, 1)\n"
        + each_raises(
            "IndexError",
            f"a.read({idx})",
            f"a.write({idx}, AutoDerivativeDouble(2.0))",
            f"a.read({idx.replace('5', '-1')})",
        )
    )


def test_array_ad_reference_itself():
    check_no_crash(
        "a = ArrayAd_double_1(np.ones(3))\n"
        "a.reference(a)\n"
        "assert (a.value == 1).all()\n"
    )


# Decision 4: the VICAR library aborts the process for a file name of 2048
# characters or more; geocal checks it first. (A VicarArgument VICAR
# itself rejects still exits the process: left, as decided.)
VICAR_LONG_NAME = [
    "VicarFile(LONG)",
    "VicarRasterImage(LONG)",
    "VicarDem(LONG)",
    "IbisFile(LONG)",
    "DatumGeoid96(LONG)",
    "VicarFile(1, VicarFile.READ, LONG)",
    "VicarRasterImage(1, 1, VicarFile.READ, LONG)",
    (
        "MaterialDetect(m, m, RasterImageMultiBandVariable([m, m]), np.ones(3),"
        " np.ones(3), np.ones(3, dtype=np.int32), LONG, 1.0)"
    ),
]


@pytest.mark.parametrize("call", VICAR_LONG_NAME)
def test_vicar_long_file_name(call):
    check_no_crash(
        "LONG = 'y' * 3000\nm = MemoryRasterImage(4, 4)\n"
        + each_raises("RuntimeError", call)
    )


def test_ibis_file_no_columns(isolated_dir):
    check_no_crash(each_raises("RuntimeError", "IbisFile('x.int', 1, [], 'COLUMN')"))
