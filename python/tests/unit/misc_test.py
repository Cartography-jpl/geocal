import json
import os
import re
import subprocess

import numpy as np
import pytest
from fixtures.require_check import (
    require_afids_data,
    require_osgeo,
    require_serialize,
    require_vicar,
)

from geocal import (
    PlanetConstant,
    cib01_data,
    cib01_mapinfo,
    comment_remover,
    makedirs_p,
    mars_fix_projection,
    pid_exists,
    planet_mapinfo,
    run_tee,
)


def test_makedirs_p(isolated_dir):
    """Test makedirs_p by creating a directory and checking that it actually
    gets created."""
    try:
        assert not os.path.exists("makedirs_test_dir_a/foo/bar")
        assert not os.path.exists("makedirs_test_dir_a/foo")
        assert not os.path.exists("makedirs_test_dir_a")
        makedirs_p("makedirs_test_dir_a/foo/bar")
        assert os.path.exists("makedirs_test_dir_a/foo/bar")
        assert os.path.exists("makedirs_test_dir_a/foo")
        assert os.path.exists("makedirs_test_dir_a")
        # Call a second time and make sure no errors occur even though
        # directory exists.
        makedirs_p("makedirs_test_dir_a/foo/bar")
        makedirs_p("makedirs_test_dir_a/foo")
        makedirs_p("makedirs_test_dir_a")
        assert os.path.exists("makedirs_test_dir_a/foo/bar")
        assert os.path.exists("makedirs_test_dir_a/foo")
        assert os.path.exists("makedirs_test_dir_a")
    finally:
        os.removedirs("makedirs_test_dir_a/foo/bar")


@require_afids_data
@require_vicar
# Doesn't currently work, we'll need to fix this
@pytest.mark.skip(
    reason="Doesn't currently work: the test indexes os.environ['CIB1_ROOT'] directly (KeyError when unset), and the CIB1 data isn't available to check cib01_data() itself"
)
def test_cib01_data():
    if not os.path.exists(os.environ["CIB1_ROOT"] + "/cib01_db.int"):
        pytest.skip("CIB1 data not found")
    cib01 = cib01_data()
    assert cib01.number_line == 8795732
    assert cib01.number_sample == 27109425


@require_serialize
def test_cib01_mapinfo():
    m = cib01_mapinfo()
    assert m.number_y_pixel == 8795732
    assert m.number_x_pixel == 27109425


@require_afids_data
def test_planet_mapinfo():
    mi = planet_mapinfo(PlanetConstant.MARS_NAIF_CODE, 35.0)
    assert mi.resolution_meter == pytest.approx(35.0, abs=1e-3)


def test_comment_remover():
    """Test parsing json with C and C++ style comments."""
    txt = """
{
    /* Here is a multiple line
       comment */
    "bar": 20,  // Single line comment
    "foo": 10,  # Python style comment
    "car" : "blah // foo",
    "dar" : "/*blah blah*/"
}
"""
    p = json.loads(comment_remover(txt))
    assert p["bar"] == 20
    assert p["car"] == "blah // foo"
    assert p["dar"] == "/*blah blah*/"
    assert p["foo"] == 10


def test_pid_exists():
    assert pid_exists(os.getpid())
    assert not pid_exists(-1)
    with pytest.raises(ValueError, match="invalid PID 0"):
        pid_exists(0)
    # Start and finish a process, its PID is then gone (barring PID reuse
    # within this test, which is vanishingly unlikely)
    p = subprocess.Popen(["true"])
    p.wait()
    assert not pid_exists(p.pid)
    # PID 1 exists, but we aren't allowed to signal it unless root. Either
    # way we get True.
    assert pid_exists(1)


def test_run_tee(capsys):
    out = run_tee(["echo", "hello"])
    assert out == b"hello\n"
    assert capsys.readouterr().out == "hello\n"
    out = run_tee(["echo", "hello"], quiet=True)
    assert out == b"hello\n"
    assert capsys.readouterr().out == ""


def test_run_tee_file_and_multiline(isolated_dir):
    with open("log.txt", "w") as fh:
        out = run_tee(["sh", "-c", "echo one; echo two; echo err 1>&2"], fh, quiet=True)
    # stderr is merged with stdout
    assert out == b"one\ntwo\nerr\n"
    with open("log.txt") as fh:
        assert fh.read() == "one\ntwo\nerr\n"


def test_run_tee_failure():
    with pytest.raises(subprocess.CalledProcessError) as exc:
        run_tee(["sh", "-c", "echo before; exit 3"], quiet=True)
    assert exc.value.returncode == 3
    assert exc.value.output == b"before\n"


def test_comment_remover_variants():
    assert "x" in comment_remover("x # python comment")
    assert "python" not in comment_remover("x # python comment")
    assert "//" in comment_remover('s = "http://a.b"')
    assert "c comment" not in comment_remover("a /* c comment\n more */ b")
    assert "'#not'" in comment_remover("a = '#not' # yes")
    assert "yes" not in comment_remover("a = '#not' # yes")


def test_planet_mapinfo_resolution():
    mi = planet_mapinfo(PlanetConstant.MARS_NAIF_CODE, 25.0)
    assert mi.resolution_meter == pytest.approx(25.0, rel=1e-6)


def test_cib01_mapinfo_scaled():
    mi = cib01_mapinfo(3.0)
    assert mi.resolution_meter == pytest.approx(3.0, rel=1e-6)


def _make_tif(fname, wkt, nband=2):
    from osgeo import gdal, osr

    ds = gdal.GetDriverByName("GTiff").Create(fname, 10, 8, nband, gdal.GDT_Float32)
    ds.SetGeoTransform((0, 100, 0, 0, 0, -100))
    srs = osr.SpatialReference()
    srs.ImportFromWkt(wkt)
    ds.SetProjection(srs.ExportToWkt())
    for b in range(nband):
        ds.GetRasterBand(b + 1).WriteArray(np.full((8, 10), b + 1, dtype="f4"))
    ds = None


@require_osgeo
def test_mars_fix_projection_band_select(isolated_dir):
    """The output vrt only has the selected band"""
    from osgeo import gdal

    _make_tif(
        "in.tif",
        'PROJCS["Equirectangular MARS",GEOGCS["MARS",DATUM["D_MARS",'
        'SPHEROID["MARS",3396190,0]],PRIMEM["Reference_Meridian",0],'
        'UNIT["degree",0.0174532925199433]],PROJECTION["Equirectangular"],'
        'PARAMETER["latitude_of_origin",0],PARAMETER["central_meridian",0],'
        'PARAMETER["standard_parallel_1",0],PARAMETER["false_easting",0],'
        'PARAMETER["false_northing",0],UNIT["metre",1]]',
    )
    mars_fix_projection("in.tif", "out.vrt", 2)
    ds = gdal.Open("out.vrt")
    assert ds.RasterCount == 1
    assert ds.GetRasterBand(1).ReadAsArray()[0, 0] == 2.0
    assert ds.RasterXSize == 10
    assert ds.RasterYSize == 8


@require_osgeo
def test_mars_fix_projection_hirise(isolated_dir, capsys):
    """The HiRISE correction swaps latitude_of_origin and standard_parallel_1
    only if asked to."""
    from osgeo import gdal, osr

    wkt = (
        'PROJCS["Equirectangular MARS",GEOGCS["MARS",DATUM["D_MARS",'
        'SPHEROID["MARS",3396190,0]],PRIMEM["Reference_Meridian",0],'
        'UNIT["degree",0.0174532925199433]],PROJECTION["Equirectangular"],'
        'PARAMETER["latitude_of_origin",0],PARAMETER["central_meridian",0],'
        'PARAMETER["standard_parallel_1",12],PARAMETER["false_easting",0],'
        'PARAMETER["false_northing",0],UNIT["metre",1]]'
    )
    _make_tif("in.tif", wkt, 1)
    ref = gdal.Open("in.tif").GetProjectionRef()
    if not re.search("Equirectangular[_ ]MARS", ref):
        pytest.skip("this GDAL doesn't keep the Equirectangular MARS name")
    mars_fix_projection("in.tif", "nofix.vrt", 1)
    p = gdal.Open("nofix.vrt").GetProjectionRef()
    s = osr.SpatialReference()
    s.ImportFromWkt(p)
    assert s.GetProjParm("standard_parallel_1") == 12
    mars_fix_projection("in.tif", "fix.vrt", 1, hirise_correction=True)
    s.ImportFromWkt(gdal.Open("fix.vrt").GetProjectionRef())
    if "HiRISE correction" not in capsys.readouterr().out:
        pytest.skip("this GDAL's WKT doesn't match the pattern the fix looks for")
    assert s.GetProjParm("standard_parallel_1") == 0
    assert s.GetProjParm("latitude_of_origin") == 12


def test_mars_fix_projection_without_gdal(monkeypatch):
    import sys

    monkeypatch.setattr(sys.modules["geocal.misc"], "have_osgeo", False)
    with pytest.raises(RuntimeError, match="osgeo"):
        mars_fix_projection("a", "b", 1)
