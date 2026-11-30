# Fix plan 2 (claude_notes/bug_hunt_fix_plan_2.md), step P13: invalid input,
# the cheap checks (findings 33, 35, 42, 45, 56's six sizes and shapes, 140's
# percentile, 156's mixed sizes, and 185's and 186's small ones that python
# reaches). Each test is a strict xfail until its fix removes the mark; the
# assertion is the right answer (a python exception for an invalid argument).
# Calls that can crash or hang run in a subprocess.
import subprocess
import sys

import numpy as np
import pytest
from fixtures.require_check import require_vicar

import geocal


def run_py(code: str, timeout: int = 120) -> subprocess.CompletedProcess:
    pre = "import numpy as np\nfrom geocal import *\n"
    return subprocess.run(
        [sys.executable, "-c", pre + code],
        check=False,
        capture_output=True,
        text=True,
        timeout=timeout,
    )


def assert_raises_cleanly(r: subprocess.CompletedProcess) -> None:
    """The child printed RAISED (a python exception), no crash."""
    assert r.returncode == 0, (
        f"exit {r.returncode}\nstdout:\n{r.stdout}\nstderr:\n{r.stderr[-1500:]}"
    )
    assert "RAISED" in r.stdout, r.stdout


def raises_code(call: str, setup: str = "") -> str:
    return (
        setup
        + "try:\n"
        + "".join(f"    {ln}\n" for ln in call.splitlines())
        + "except (RuntimeError, ValueError, TypeError):\n"
        + "    print('RAISED')\n"
        + "else:\n"
        + "    print('NO ERROR')\n"
    )


# --- 33: area_any_masked with no lines ---


@pytest.mark.xfail(
    strict=True, reason="finding 33: area_any_masked of an area with no lines"
)
def test_f33_area_any_masked_no_lines():
    r = run_py(
        "m = MemoryRasterImage(10, 10)\n"
        "m.write(0, 0, np.zeros((10, 10), dtype=np.int32))\n"
        "try:\n"
        "    res = ImageMaskImage(m).area_any_masked(0, 0, 0, 1)\n"
        "except RuntimeError:\n"
        "    print('RAISED')\n"
        "else:\n"
        "    print('RESULT', res)\n"
    )
    # An empty area has nothing masked (False), or is an error: not a crash
    assert r.returncode == 0, f"exit {r.returncode}\n{r.stderr[-800:]}"
    assert "RESULT False" in r.stdout or "RAISED" in r.stdout, r.stdout


# --- 35: Dem.intersect with a resolution of 0 never returns ---


@pytest.mark.xfail(
    strict=True, reason="finding 35: Dem.intersect with a resolution of 0 hangs"
)
@pytest.mark.parametrize("res", ["0.0", "float('nan')"])
def test_f35_dem_intersect_resolution(res):
    setup = (
        "cf = Geodetic(45, 15, 700e3).convert_to_cf()\n"
        "p = np.array(cf.position)\n"
        "lv = CartesianFixedLookVector(*(-p / np.linalg.norm(p)))\n"
        "assert abs(SimpleDem(100).intersect(cf, lv, 30)"
        ".height_reference_surface - 100) < 1\n"
    )
    r = run_py(raises_code(f"SimpleDem(100).intersect(cf, lv, {res})", setup), 15)
    assert_raises_cleanly(r)


# --- 42: SpiceKeplerOrbit range unchecked ---


@pytest.mark.xfail(
    strict=True, reason="finding 42: SpiceKeplerOrbit.orbit_data doesn't check range"
)
def test_f42_spice_kepler_orbit_range(isolated_dir, unit_test_data):
    src = unit_test_data / "golden" / "cxx" / "SpiceKeplerOrbit.xml"
    with open("a.xml", "w") as fh:
        fh.write(
            src.read_text().replace("@GEOCAL_TEST_DATA@/", str(unit_test_data) + "/")
        )
    o = geocal.read_shelve("a.xml")
    o.orbit_data(o.min_time + 1)
    with pytest.raises(RuntimeError):
        o.orbit_data(o.min_time - 10)
    with pytest.raises(RuntimeError):
        o.orbit_data(o.max_time + 10)


# --- 45: SubRasterImage and VicarLiteRasterImage reads unchecked ---


@pytest.mark.xfail(
    strict=True, reason="finding 45: SubRasterImage reads outside its size"
)
@pytest.mark.parametrize("args", [(4, 0, 1, 1), (-1, -1, 1, 1), (0, 4, 1, 1)])
def test_f45_sub_raster_image_read_outside(args):
    m = geocal.MemoryRasterImage(20, 20)
    m.write(0, 0, np.arange(400, dtype=np.int32).reshape(20, 20))
    s = geocal.SubRasterImage(m, 5, 5, 4, 4)
    with pytest.raises(RuntimeError):
        s.read_double(*args)
    with pytest.raises(RuntimeError):
        s.read(*args)


@require_vicar
@pytest.mark.xfail(
    strict=True, reason="finding 45: VicarLiteRasterImage reads outside its size"
)
def test_f45_vicar_lite_read_outside(isolated_dir):
    f = geocal.VicarRasterImage("v.img", "BYTE", 10, 10)
    f.write(0, 0, np.zeros((10, 10), dtype=np.int32))
    f.close()
    img = geocal.VicarLiteRasterImage("v.img")
    with pytest.raises(RuntimeError):
        img.read_double(10, 0, 1, 1)
    with pytest.raises(RuntimeError):
        img.read_double(0, 10, 1, 1)


# --- 56: the six confirmed sizes and shapes ---


@pytest.mark.xfail(
    strict=True, reason="finding 56: SubRasterImage with a negative size"
)
def test_f56_sub_raster_image_negative_size():
    m = geocal.MemoryRasterImage(20, 20)
    with pytest.raises(RuntimeError):
        geocal.SubRasterImage(m, 5, 5, -3, 4)


@pytest.mark.xfail(strict=True, reason="finding 56: SpotOrbit with no points aborts")
def test_f56_spot_orbit_no_points():
    r = run_py(raises_code("SpotOrbit([], np.zeros((0, 6)), [], np.zeros((0, 3)))"))
    assert_raises_cleanly(r)


@pytest.mark.xfail(
    strict=True, reason="finding 56: OrbitArray with no points is a segfault"
)
def test_f56_orbit_array_no_points():
    r = run_py(
        raises_code(
            "o = OrbitArray_EciTod_TimeJ2000(np.empty(0), np.empty((0, 3)),\n"
            "    np.empty((0, 3)), np.empty(0), np.empty((0, 4)))\n"
            "o.min_time"
        )
    )
    assert_raises_cleanly(r)


@require_vicar
@pytest.mark.xfail(
    strict=True, reason="finding 56: GdalRasterImage copy of a band that isn't there"
)
def test_f56_gdal_copy_missing_band(isolated_dir, unit_test_data):
    r = run_py(
        raises_code(
            f"src = GdalRasterImage({str(unit_test_data / 'cib_sample.img')!r})\n"
            "GdalRasterImage('copy.tif', 'GTiff', src, '', False, 5)"
        )
    )
    assert_raises_cleanly(r)


# --- 140: a percentile of 100 ---


@pytest.mark.xfail(
    strict=True, reason="finding 140: bad pixel detection refuses a percentile of 100"
)
@pytest.mark.parametrize("percentile", [100.0, 99.98])
def test_f140_bad_pixel_percentile_100(percentile):
    rng = np.random.default_rng(1)
    img = rng.normal(1000, 5, (40, 50))
    for ln, sm in ((5, 7), (20, 20), (33, 41)):
        img[ln, sm] += 500
    det = geocal.LinearGradientBadPixelDetection(percentile=percentile)
    ref = det._bad_pixel_detection_python(img)
    res = geocal.linear_gradient_bad_pixel_detection(img, 7, percentile)
    assert np.array_equal(res, ref)


# --- 156: mixed sizes in AutoDerivative and ArrayAd ---

AD_CASES = {
    "add_2_3": "AD(1.0, 0, 2) + AD(2.0, 2, 3)",
    "add_3_2": "AD(1.0, 2, 3) + AD(2.0, 0, 2)",
    "mul_3_2": "AD(1.0, 2, 3) * AD(2.0, 0, 2)",
    "arrayad_mixed": "ArrayAd_double_1((AD(1.0, 0, 2), AD(2.0, 2, 3), AD(3.0)))",
    "ctor_rank": "ArrayAd_double_1(3, 4, 2)",
}


@pytest.mark.xfail(
    strict=True, reason="finding 156: AutoDerivative of mixed sizes isn't checked"
)
@pytest.mark.parametrize("case", sorted(AD_CASES))
def test_f156_mixed_variable_counts(case):
    r = run_py(raises_code(AD_CASES[case], setup="AD = AutoDerivativeDouble\n"))
    assert_raises_cleanly(r)


# --- 185: the small ones python reaches (see also P11's tests) ---


@pytest.mark.xfail(
    strict=True, reason="finding 185: ArrayAd cols and depth of a rank without them"
)
def test_f185_array_ad_cols_depth_rank():
    r = run_py(
        "a1 = ArrayAd_double_1(3, 2)\n"
        "a2 = ArrayAd_double_2(3, 4, 2)\n"
        "def ok(f):\n"
        "    try:\n"
        "        v = f()\n"
        "    except Exception:\n"
        "        return True\n"
        "    return False\n"
        "# rank 1 has rows, rank 2 rows and cols, the rest is an error\n"
        "print('R1', a1.rows, ok(lambda: a1.cols), ok(lambda: a1.depth))\n"
        "print('R2', a2.rows, a2.cols, ok(lambda: a2.depth))\n"
    )
    assert r.returncode == 0, r.stderr[-800:]
    assert "R1 3 True True" in r.stdout and "R2 3 4 True" in r.stdout, r.stdout


@pytest.mark.xfail(
    strict=True, reason="finding 185: SBA with a gcp_sigma of 0 is ZeroDivisionError"
)
@pytest.mark.parametrize("kw", [{"gcp_sigma": 0.0}, {"dem_sigma": 0.0}])
def test_f185_sba_sigma_zero(kw):
    t = geocal.Time.parse_time("2015-02-03T10:00:00Z")
    orb = geocal.KeplerOrbit(t - 100, t + 100)
    cam = geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1024,
        1024,
        2e-3,
        2e-3,
        2.85e3,
        geocal.FrameCoordinate(512, 512),
    )
    dem = geocal.SimpleDem(100)
    igcs = [
        geocal.OrbitDataImageGroundConnection(
            orb.orbit_data(t + dt), cam, dem, geocal.MemoryRasterImage(1024, 1024)
        )
        for dt in (0.0, 0.5)
    ]
    igccol = geocal.IgcArray(igcs)
    gp = igcs[0].ground_coordinate(geocal.ImageCoordinate(300.25, 400.75))
    tp = geocal.TiePoint(2)
    tp.ground_location = geocal.Ecr(gp)
    tp.is_gcp = True
    for i in range(2):
        ic = igcs[i].image_coordinate(gp)
        tp.image_coordinate(i, geocal.ImageCoordinate(ic.line + 0.5, ic.sample), 0.1)
    tpcol = geocal.TiePointCollection()
    tpcol.append(tp)
    # Right: a clear error at construction, or finite residual and jacobian
    # (the point held); never ZeroDivisionError or NaN
    try:
        sba = geocal.SimultaneousBundleAdjustment(igccol, tpcol, dem, **kw)
    except (ValueError, RuntimeError):
        return
    p = sba.parameter
    eq = np.asarray(sba.sba_eq(p))
    jac = sba.sba_jacobian(p)
    jac = jac.toarray() if hasattr(jac, "toarray") else np.asarray(jac)
    assert np.all(np.isfinite(eq))
    assert np.all(np.isfinite(jac))


# --- 186: MaterialDetect indexes three arrays by the largest size ---


@require_vicar
@pytest.mark.xfail(
    strict=True, reason="finding 186: MaterialDetect indexes arrays by the largest size"
)
def test_f186_material_detect_array_sizes(isolated_dir):
    ib = geocal.IbisFile("md.ibis", 10, ["FULL", "FULL"] + ["DOUB"] * 8)
    for i in range(10):
        ib[i, 0] = 1
        ib[i, 1] = 2
    ib.close()

    def mk():
        m = geocal.MemoryRasterImage(20, 30)
        for i in range(20):
            for j in range(30):
                m.write(i, j, i + j)
        return m

    mul = geocal.RasterImageMultiBandVariable([mk(), mk()])
    # Two thresholds but one class priority: the class ids run over the larger
    with pytest.raises(RuntimeError):
        md = geocal.MaterialDetect(
            mk(),
            mk(),
            mul,
            np.array([1.0, 1.0]),
            np.array([1.0, 1.0]),
            np.array([1], dtype=np.int32),
            "md.ibis",
            1.0,
        )
        md.read_all()
