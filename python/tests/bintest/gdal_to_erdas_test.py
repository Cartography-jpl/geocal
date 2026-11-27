import numpy as np
import pytest
from fixtures.require_check import require_osgeo
from fixtures.run_bin_program import run_bin

import geocal

try:
    from osgeo import gdal
except ImportError:
    # The tests that use gdal are marked require_osgeo
    pass


def make_tif(fname, value_offset, nline=300, nsamp=200):
    """Write a small GeoTIFF, with values that depend on position. Value 0 is
    left out (except at the first pixel) since that is the nodata value."""
    mi = geocal.cib01_mapinfo(100.0).subset(1000, 1000, nsamp, nline)
    img = geocal.GdalRasterImage(fname, "GTiff", mi, 1, geocal.GdalRasterImage.Byte)
    ln, smp = np.mgrid[0:nline, 0:nsamp]
    data = (ln + 2 * smp + value_offset) % 250 + 1
    data[0, 0] = 0
    img.write(0, 0, data.astype(np.int32))
    img.flush()
    return data


@require_osgeo
def test_gdal_to_erdas(isolated_dir):
    data = make_tif("in.tif", 0)
    run_bin("gdal_to_erdas", "in.tif", "out.img")
    ds = gdal.Open("out.img")
    assert ds.GetDriver().ShortName == "HFA"
    assert ds.RasterCount == 1
    assert (ds.RasterYSize, ds.RasterXSize) == data.shape
    band = ds.GetRasterBand(1)
    assert band.GetNoDataValue() == 0
    assert np.array_equal(band.ReadAsArray(), data)
    # Statistics are calculated
    md = band.GetMetadata()
    assert float(md["STATISTICS_MAXIMUM"]) == data.max()
    assert float(md["STATISTICS_MINIMUM"]) == data[data > 0].min()
    # And so is the image pyramid
    assert band.GetOverviewCount() > 0
    # Georeference is preserved
    ref = gdal.Open("in.tif")
    assert ds.GetGeoTransform() == pytest.approx(ref.GetGeoTransform())


@require_osgeo
def test_gdal_to_erdas_multiple_band(isolated_dir):
    data = [make_tif(f"in{i}.tif", 40 * i) for i in range(3)]
    run_bin(
        "gdal_to_erdas", "--multiple-band", "out.img", "in0.tif", "in1.tif", "in2.tif"
    )
    ds = gdal.Open("out.img")
    assert ds.GetDriver().ShortName == "HFA"
    assert ds.RasterCount == 3
    for i in range(3):
        assert np.array_equal(ds.GetRasterBand(i + 1).ReadAsArray(), data[i])


def test_gdal_to_erdas_missing_input(isolated_dir):
    r = run_bin("gdal_to_erdas", "nothere.tif", "out.img", check=False)
    assert r.returncode != 0
