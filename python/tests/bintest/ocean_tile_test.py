import subprocess

import numpy.testing as npt
import pytest
from fixtures.require_check import require_osgeo

import geocal

try:
    from osgeo import gdal
except ImportError:
    # The tests that use gdal are marked require_osgeo
    pass


def _check_int16(fname):
    ds = gdal.Open(fname)
    assert ds.GetRasterBand(1).DataType == gdal.GDT_Int16


@require_osgeo
def test_srtm_90m_create_ocean_tile(isolated_dir):
    subprocess.check_call(["srtm_90m_create_ocean_tile", "n33w135"])
    fname = "n33w135_L2.tif"
    f = geocal.GdalRasterImage(fname)
    assert f.number_line == 1201
    assert f.number_sample == 1201
    d = f.read_all()
    assert not d.any()
    _check_int16(fname)
    # 1200 pixels per degree, with pixel centers on the integer degree
    # corners of the tile (the upper left tile corner is lat 34, lon -135 for
    # the "n33w135" name, which is the lower left corner).
    mi = f.map_info
    ulc = mi.ground_coordinate(0, 0)
    lrc = mi.ground_coordinate(1200, 1200)
    npt.assert_allclose(ulc.longitude, -135, atol=1e-9)
    npt.assert_allclose(ulc.latitude, 34, atol=1e-9)
    npt.assert_allclose(lrc.longitude, -134, atol=1e-9)
    npt.assert_allclose(lrc.latitude, 33, atol=1e-9)


def test_srtm_90m_south_east(isolated_dir):
    """Check the sign handling of south and east tile names."""
    subprocess.check_call(["srtm_90m_create_ocean_tile", "s12e045"])
    mi = geocal.GdalRasterImage("s12e045_L2.tif").map_info
    ulc = mi.ground_coordinate(0, 0)
    lrc = mi.ground_coordinate(1200, 1200)
    npt.assert_allclose(ulc.longitude, 45, atol=1e-9)
    npt.assert_allclose(ulc.latitude, -11, atol=1e-9)
    npt.assert_allclose(lrc.longitude, 46, atol=1e-9)
    npt.assert_allclose(lrc.latitude, -12, atol=1e-9)


@pytest.mark.parametrize(
    "prog", ["srtm_90m_create_ocean_tile", "usgs_create_ocean_tile"]
)
def test_ocean_tile_bad_name(isolated_dir, prog):
    res = subprocess.run([prog, "bad"], capture_output=True, check=False)
    assert res.returncode != 0
    assert b"Coordinate is not in the right format" in res.stderr


@require_osgeo
def test_usgs_create_ocean_tile(isolated_dir):
    subprocess.check_call(["usgs_create_ocean_tile", "n33w135"])
    fname = "n33w135_10m.tif"
    f = geocal.GdalRasterImage(fname)
    # 10800 pixels per degree, plus a 6 pixel border all around
    assert f.number_line == 10812
    assert f.number_sample == 10812
    d = f.read_all()
    assert not d.any()
    _check_int16(fname)
    # Unlike SRTM the pixel edges (not centers) are on the integer degrees, so
    # the tile edge is at pixel coordinate 5.5.
    mi = f.map_info
    ulc = mi.ground_coordinate(5.5, 5.5)
    lrc = mi.ground_coordinate(5.5 + 10800, 5.5 + 10800)
    npt.assert_allclose(ulc.longitude, -135, atol=1e-9)
    npt.assert_allclose(ulc.latitude, 33, atol=1e-9)
    npt.assert_allclose(lrc.longitude, -134, atol=1e-9)
    npt.assert_allclose(lrc.latitude, 32, atol=1e-9)
