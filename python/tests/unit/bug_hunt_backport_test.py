# Backport batch 6: the fixes of geocal 2.0 Phase 10 fix plan 1
# (claude_notes/bug_hunt_fix_plan_1.md on develop_2_0, decision D8), as tests.
# From 2.0's bug_hunt_fix1_test.py, without the findings not backported (1, 2,
# 12, 17, 18, and finding 9's NaN for a miss). (isolated_dir changes into a
# scratch directory; its value is the directory it left, so the tests use the
# current directory.) Calls that could crash the process run in a subprocess,
# so a crash is an ordinary test failure.
import os
import shutil
import subprocess
import sys
from pathlib import Path

import numpy as np
import pytest
from fixtures.require_check import require_vicar

import geocal
from geocal import (
    CartesianFixedLookVector,
    CartesianInertialLookVector,
    CcorrLsmMatcher,
    CcorrMatcher,
    DoughnutAverage,
    Eci,
    Ecr,
    Geodetic,
    ImageCoordinate,
    MemoryRasterImage,
    PlanetFixed,
    PosExportOrbit,
    RasterImageMultiBandVariable,
    SimpleDem,
    Time,
)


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


# --- 7: PosExportOrbit's first point ---


def test_pos_export_orbit_first_velocity(unit_test_data):
    """The aircraft is parked at the start of this file, so the velocity
    is about zero: finite, and the same as the next point's."""
    o = PosExportOrbit(
        str(unit_test_data / "s251_sbet_subset.txt"),
        Time.parse_time("2015-01-01T00:00:00Z"),
    )
    v0 = np.array(o.aircraft_orbit_data(o.min_time).velocity_cf)
    v1 = np.array(o.aircraft_orbit_data(o.min_time + 0.005).velocity_cf)
    assert np.all(np.isfinite(v0))
    assert np.allclose(v0, v1, atol=1e-3)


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
        (30, 2000),
        (1, 60000),
    ],
)
def test_ccorr_large_values(matcher, scale, high):
    ref, new = ccorr_pair(scale, high)
    ic, _, _, ok, diag = matcher().match(
        ref, new, ImageCoordinate(50, 50), ImageCoordinate(50, 50)
    )
    assert ok, diag
    assert abs(ic.line - 52) < 0.5 and abs(ic.sample - 53) < 0.5


# --- 9: the reference surface intersection of a look pointing away ---
# (In 1.28 a look that misses the surface still gives NaN, except for Ecr,
# which raises; geocal 2.0 raises for every class, fix plan 1 D8.)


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
assert list(VicarFile("v.img")["DBL"]) == [1.5]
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


# --- 13: a default MapInfo ---


def test_default_map_info_defined():
    check_ok(
        """
junk = [np.full(6, 123456.789) for i in range(50)]
del junk
assert np.all(np.array(MapInfo().transform) == 0), MapInfo().transform
"""
    )


# --- 3 to 6 and 15: invalid input raises ---


def test_geotiff_bad_key(isolated_dir, unit_test_data):
    shutil.copy(unit_test_data / "dem_foot.tif", Path.cwd() / "g.tif")
    check_ok(
        'f = GeotiffFile("g.tif", "r")\n'
        + each_raises("f.has_key(-1)", "f.has_key(1000000)", 'f.set_key(1, "x")'),
        cwd=os.getcwd(),
    )


@require_vicar
def test_vicar_label_long_property(isolated_dir, unit_test_data):
    shutil.copy(unit_test_data / "vicar.img", Path.cwd() / "v.img")
    check_ok(
        'f = VicarFile("v.img", VicarFile.UPDATE)\n'
        + each_raises(
            'f.label_set("x", 1, "y" * 3000)',
            'f.label_delete("x", "y" * 3000)',
            'f.label_set("x", 1, "y" * 133)',
            'f.label_delete("x", "y" * 133)',
            'f.label_int("x", "y" * 133)',
        )
        + 'f.label_set("x", 1, "y" * 132)\n'
        + 'assert list(f.label_int("x", "y" * 132)) == [1]\n',
        cwd=os.getcwd(),
    )


@require_vicar
def test_vicar_lite_dem_out_of_range(unit_test_data):
    f = unit_test_data / "Stereo" / "nevada_elv_aoi.img"
    check_ok(
        f'd = VicarLiteDem("{f}")\n'
        + each_raises(
            "d.elevation(1000000, 1)", "d.elevation(-1, 1)", "d.elevation(1, -1)"
        )
    )


def test_memory_raster_image_zero_tile_lines():
    check_ok(
        "m = MemoryRasterImage(20, 30)\n"
        + each_raises("MemoryRasterImage(m, 0, 1)", "MemoryRasterImage(m, 1, 0)"),
        timeout=30,
    )


# --- more, written with the fixes ---

POS_HEADER = "time lat lon\n"


def pos_line(t: float, lat: float) -> str:
    # time, 4 unused, lat, lon, h, roll, pitch, heading
    return f"{t} 0 0 0 0 {lat} -118.0 1000.0 0.5 0.5 10.0"


def test_pos_export_orbit_same_time_raises(isolated_dir):
    with open("p.txt", "w") as fh:
        fh.write(POS_HEADER + pos_line(1.0, 34.0) + "\n" + pos_line(1.0, 34.001) + "\n")
    with pytest.raises(RuntimeError, match="same time"):
        PosExportOrbit("p.txt", Time.parse_time("2015-01-01T00:00:00Z"))


def test_pos_export_orbit_no_final_newline(isolated_dir):
    lines = [pos_line(1.0 + i, 34.0 + 0.001 * i) for i in range(3)]
    with open("p.txt", "w") as fh:
        fh.write(POS_HEADER + "\n".join(lines))
    o = PosExportOrbit("p.txt", Time.parse_time("2015-01-01T00:00:00Z"))
    assert o.max_time - o.min_time == pytest.approx(2.0)
    v0 = np.array(o.aircraft_orbit_data(o.min_time).velocity_cf)
    v1 = np.array(o.aircraft_orbit_data(o.min_time + 1.0).velocity_cf)
    assert np.allclose(v0, v1, atol=1e-6)


def test_geotiff_string_on_short_key(isolated_dir, unit_test_data):
    shutil.copy(unit_test_data / "dem_foot.tif", Path.cwd() / "g.tif")
    check_ok(
        'f = GeotiffFile("g.tif", "r")\n'
        + each_raises('f.set_key(GeotiffFile.GeographicTypeGeoKey, "text")'),
        cwd=os.getcwd(),
    )


@require_vicar
def test_material_detect_band_out_of_range(isolated_dir):
    check_ok(
        """
def mk():
    return MemoryRasterImage(20, 30)
ib = IbisFile("md.ibis", 1, ["FULL", "FULL"] + ["DOUB"] * 8)
ib[0, 0] = 1
ib[0, 1] = 5
ib.close()
"""
        + each_raises(
            "MaterialDetect(mk(), mk(), RasterImageMultiBandVariable([mk(), mk()]),"
            " np.array([1.0]), np.array([1.0]), np.array([1], dtype=np.int32),"
            ' "md.ibis", 1.0)'
        ),
        cwd=os.getcwd(),
    )


def test_tie_point_collect_use_intersection_raises():
    with pytest.raises(ValueError, match="use_intersection"):
        geocal.TiePointCollect(None, use_intersection=True)


# --- Backport batch 7: geocal 2.0 Phase 10 fix batches 2, 2b and 2c (findings
# --- 23, 26, 28, 29 and the sizes from their reviews). Not backported: 21
# --- (a new method name), 22 and 27 (error messages only), 30 (2.0 only).


@pytest.mark.parametrize("bad", ["-01", "-99"])
@pytest.mark.parametrize("which", ["x", "y"])
def test_rsm_grid_tre_negative_size(rsm_grid, bad, which):
    s = rsm_grid.tre_string()
    # The base's 120 characters, then 49 to the number of z planes (3
    # characters), 6 numbers of 21, 2 of 9, 2 of 2, 2 of 1, and 8 per z
    # plane after the first: then the number of x and y points (3 each).
    nz = int(s[169:172])
    at = 322 + 8 * (nz - 1) + (0 if which == "x" else 3)
    assert int(s[at : at + 3]) > 0
    with pytest.raises(RuntimeError) as e:
        geocal.RsmGrid.read_tre_string(s[:at] + bad + s[at + 3 :])
    assert "bad_alloc" not in str(e.value)
    assert geocal.RsmGrid.read_tre_string(s).number_z == nz


def test_rsm_grid_tre_no_z_planes(rsm_grid):
    s = rsm_grid.tre_string()
    assert int(s[169:172]) > 0
    for bad, msg in [
        ("000", "RSM grid TRE has no z planes"),
        ("-01", "Negative number of z planes in TRE: -1"),
    ]:
        with pytest.raises(RuntimeError, match=msg):
            geocal.RsmGrid.read_tre_string(s[:169] + bad + s[172:])


@pytest.mark.parametrize(
    "bad,name",
    [
        ("-01001-01", "number of rows of sections"),
        ("-01-01001", "number of rows of sections"),
        ("003-01-03", "number of columns of sections"),
    ],
)
def test_rsm_multi_section_tre_negative_count(rsm_ms_polynomial, bad, name):
    # The first of these crashed
    o = rsm_ms_polynomial
    s = o.tre_string()
    nr, nc = o.number_row_section, o.number_col_section
    field = f"{nr:03d}{nc:03d}{nr * nc:03d}"
    at = s.find(field)
    assert at > 0 and s.find(field, at + 1) < 0
    with pytest.raises(RuntimeError, match=f"Negative {name} in TRE"):
        geocal.RsmMultiSection.read_tre_string(s[:at] + bad + s[at + 9 :])
    assert geocal.RsmMultiSection.read_tre_string(s).tre_string() == s


@pytest.fixture
def rsm_id(rsm_rational_polynomial):
    return geocal.RsmId(rsm_rational_polynomial, geocal.GeodeticRadianConverter())


def rsm_a_tre(cls, igc_rpc, rsm_id):
    """The TRE of cls with the image correction (20 parameters) on, and
    where its 36 parameter index fields start (after the counts, the image
    list of RSMDCA, and 12 numbers of 21 characters)."""
    c = getattr(geocal, cls)(igc_rpc, rsm_id, "triang-id")
    c.activate_image_correction()
    s = c.tre_string()
    if cls == "RsmAdjustableParameterA":
        at = 162
    else:
        at = 170 + 82 * int(s[162:165])
    at += 12 * 21
    assert [s[at + 2 * i : at + 2 * i + 2] for i in range(3)] == ["01", "02", "03"]
    return s, at


@pytest.mark.parametrize(
    "cls,at,width,name",
    [
        ("RsmDirectCovarianceA", 160, 2, "number of parameters"),
        ("RsmDirectCovarianceA", 162, 3, "number of images"),
        ("RsmDirectCovarianceA", 165, 5, "total number of parameters"),
        ("RsmAdjustableParameterA", 160, 2, "number of parameters"),
    ],
)
def test_rsm_a_tre_negative_count(igc_rpc, rsm_id, cls, at, width, name):
    s, _ = rsm_a_tre(cls, igc_rpc, rsm_id)
    bad = "-" + "0" * (width - 2) + "1"
    assert int(s[at : at + width]) >= 0
    with pytest.raises(RuntimeError, match=f"Negative {name} in TRE: -1"):
        getattr(geocal, cls).read_tre_string(s[:at] + bad + s[at + width :])


@pytest.mark.parametrize("cls", ["RsmAdjustableParameterA", "RsmDirectCovarianceA"])
@pytest.mark.parametrize(
    "field,value,msg",
    [
        (
            0,
            "99",
            "Parameter index 99 in TRE is not in 1 to the number of parameters, 20",
        ),
        (0, "-1", "Parameter index -1 in TRE is not in 1"),
        (0, "00", "TRE has 19 parameter indexes for 20 parameters"),
        (1, "01", "Parameter index 1 is used twice in TRE"),
        (1, "  ", "TRE has 19 parameter indexes for 20 parameters"),
        (25, "05", "Parameter index 5 is used twice in TRE"),
    ],
)
def test_rsm_a_tre_parameter_index(igc_rpc, rsm_id, cls, field, value, msg):
    # An index past the number of parameters was used to read and write
    # outside an array.
    s, at = rsm_a_tre(cls, igc_rpc, rsm_id)
    p = at + 2 * field
    read = getattr(geocal, cls).read_tre_string
    with pytest.raises(RuntimeError, match=msg):
        read(s[:p] + value + s[p + 2 :])
    assert read(s).tre_string() == s


def test_rsm_direct_covariance_a_tre_large_size(igc_rpc, rsm_id):
    # 99999 asked for an 80 GB array
    s, _ = rsm_a_tre("RsmDirectCovarianceA", igc_rpc, rsm_id)
    with pytest.raises(RuntimeError, match="TRE is too short for its covariance"):
        geocal.RsmDirectCovarianceA.read_tre_string(s[:165] + "99999" + s[170:])


def test_vicar_lite_file_eol_label_past_2gb(isolated_dir):
    # A sparse file of 50000 x 50000 bytes with a second label after the
    # data (EOL=1). The data size was an int product, which overflowed, so
    # the second label wasn't found.
    lab = "LBLSIZE=200"
    for k, v in [
        ("FORMAT", "'BYTE'"),
        ("TYPE", "'IMAGE'"),
        ("ORG", "'BSQ'"),
        ("NL", 50000),
        ("NS", 50000),
        ("NB", 1),
        ("NLB", 0),
        ("NBB", 0),
        ("RECSIZE", 50000),
        ("EOL", 1),
    ]:
        lab += f"  {k}={v}"
    eol = "LBLSIZE=60  PASTEND='found'"
    with open("big.img", "wb") as f:
        f.write(lab.ljust(200).encode())
        f.seek(200 + 50000 * 50000)
        f.write(eol.ljust(60).encode())
    f = geocal.VicarLiteFile("big.img")
    assert f.number_line == 50000
    assert f.label_string("PASTEND") == "found"


@require_vicar
def test_material_detect_unknown_class(isolated_dir):
    # It returned an image of zeros, which reads as a perfect match
    def mk():
        m = MemoryRasterImage(20, 30)
        m.write(0, 0, np.arange(600, dtype=np.int32).reshape(20, 30))
        return m

    ib = geocal.IbisFile("md.ibis", 4, ["FULL", "FULL"] + ["DOUB"] * 8)
    for i, (cid, mean) in enumerate([(6, 10.0), (6, 10.0), (5, 50.0), (5, 50.0)]):
        ib[i, 0] = 1
        ib[i, 1] = 2
        ib[i, 2] = cid
        ib[i, 3] = mean
        ib[i, 4] = 1.0
    ib.close()
    md = geocal.MaterialDetect(
        mk(),
        mk(),
        RasterImageMultiBandVariable([mk(), mk()]),
        np.array([1.0, 1.0]),
        np.array([1.0, 1.0]),
        np.array([2, 1], dtype=np.int32),
        "md.ibis",
        1.0,
    )
    with pytest.raises(RuntimeError, match="Unknown class id 77. The classes are"):
        md.material_dif(0, 0, 20, 30, 77)
    assert md.material_dif(0, 0, 20, 30, 5).shape == (20, 30)
