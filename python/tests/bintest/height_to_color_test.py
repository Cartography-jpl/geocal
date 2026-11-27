import os

import matplotlib.pyplot as plt
import numpy as np
import pytest
from fixtures.require_check import require_vicar
from fixtures.run_bin_program import run_bin

import geocal

gdal = pytest.importorskip("osgeo.gdal")


def make_heights(fname, nline=40, nsamp=50):
    """Heights as a ramp across the samples from below vmin to above vmax,
    with a couple of nodata pixels"""
    mi = geocal.cib01_mapinfo(100.0).subset(1000, 1000, nsamp, nline)
    img = geocal.VicarRasterImage(fname, mi, "DOUB")
    d = np.tile(np.linspace(400, 750, nsamp), (nline, 1))
    d[3, 4] = -9999
    d[10, 20] = -9999
    img.write(0, 0, d)
    img.close()
    return d


@require_vicar
def test_height_to_color(isolated_dir):
    d = make_heights("heights.img")
    run_bin("height_to_color", "--vmin=450", "--vmax=700", "heights")
    ds = gdal.Open("heights_erdas.img")
    assert ds.GetDriver().ShortName == "HFA"
    assert ds.RasterCount == 3
    rgb = np.stack([ds.GetRasterBand(i + 1).ReadAsArray() for i in range(3)])
    # Color is the jet color map scaled between vmin and vmax (values outside
    # clip to the end colors), with nodata as 0.
    expect = np.round(plt.cm.jet((d - 450.0) / 250.0) * 255).astype(int)
    for i in range(3):
        e = expect[:, :, i].copy()
        e[d < -9998] = 0
        assert np.array_equal(rgb[i], e)
    assert np.all(rgb[:, 3, 4] == 0)
    assert np.all(rgb[:, 10, 20] == 0)
    # Left end is dark blue, right end is dark red
    assert tuple(rgb[:, 0, 0]) == (0, 0, 128)
    assert tuple(rgb[:, 0, -1]) == (128, 0, 0)
    # Intermediate files are cleaned up
    assert not os.path.exists("heights_b1.img")
    assert os.path.exists("heights.img")


@require_vicar
def test_height_to_color_default_range(isolated_dir):
    """Default range is 450 to 700"""
    make_heights("heights.img")
    run_bin("height_to_color", "heights")
    ds = gdal.Open("heights_erdas.img")
    r = ds.GetRasterBand(1).ReadAsArray()
    assert r.shape == (40, 50)
    assert ds.GetRasterBand(3).ReadAsArray()[0, 0] == pytest.approx(128)
