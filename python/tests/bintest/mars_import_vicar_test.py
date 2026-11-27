import os
import subprocess

import numpy as np
import numpy.testing as npt
import pytest
from fixtures.require_check import require_vicar_gdalplugin

import geocal

gdal = pytest.importorskip("osgeo.gdal")
osr = pytest.importorskip("osgeo.osr")

_WKT = (
    'PROJCS["Equirectangular MARS",GEOGCS["MARS",DATUM["D_MARS",'
    'SPHEROID["MARS",3396190,0]],PRIMEM["Reference_Meridian",0],'
    'UNIT["degree",0.0174532925199433]],PROJECTION["Equirectangular"],'
    'PARAMETER["latitude_of_origin",0],PARAMETER["central_meridian",0],'
    'PARAMETER["standard_parallel_1",0],PARAMETER["false_easting",0],'
    'PARAMETER["false_northing",0],UNIT["metre",1]]'
)


def _make_mars_tif(fname):
    """Small 2 band image, with the first band 10 * line + sample and the
    second band that + 100."""
    ds = gdal.GetDriverByName("GTiff").Create(fname, 10, 8, 2, gdal.GDT_Float32)
    ds.SetGeoTransform((-5000.0, 100, 0, 4000.0, 0, -100))
    srs = osr.SpatialReference()
    srs.ImportFromWkt(_WKT)
    ds.SetProjection(srs.ExportToWkt())
    line, samp = np.mgrid[0:8, 0:10]
    d = (10 * line + samp).astype("f4")
    ds.GetRasterBand(1).WriteArray(d)
    ds.GetRasterBand(2).WriteArray(d + 100)
    ds = None
    return d


@require_vicar_gdalplugin
def test_mars_import_vicar(isolated_dir):
    d = _make_mars_tif("in.tif")
    subprocess.check_call(["mars_import_vicar", "in.tif", "out.img"])
    # The intermediate VRT file is removed, and the image is VICAR
    assert not os.path.exists("out.vrt")
    assert geocal.VicarFile.is_vicar_file("out.img")
    f = geocal.VicarLiteRasterImage("out.img")
    assert f.number_line == 8
    assert f.number_sample == 10
    npt.assert_array_equal(f.read_all(), d)
    # Map projection is kept
    mi = f.map_info
    npt.assert_allclose(mi.resolution_meter, 100.0)
    ulc = mi.ground_coordinate(0, 0)
    # Center of the first pixel, the file's upper left edge is -5000, 4000
    npt.assert_allclose(ulc.x, -5000.0 + 50, atol=1e-6)
    npt.assert_allclose(ulc.y, 4000.0 - 50, atol=1e-6)


@require_vicar_gdalplugin
def test_mars_import_vicar_band(isolated_dir):
    d = _make_mars_tif("in.tif")
    subprocess.check_call(["mars_import_vicar", "--band=2", "in.tif", "out.img"])
    f = geocal.VicarLiteRasterImage("out.img")
    assert gdal.Open("out.img").RasterCount == 1
    npt.assert_array_equal(f.read_all(), d + 100)
