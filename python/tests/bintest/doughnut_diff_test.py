import subprocess

import numpy as np
import numpy.testing as npt
import pytest
from fixtures.require_check import require_serialize
from osgeo import gdal

import geocal

# Image size, constant offset between the two images, and a spike we add to
# the second image.
_N = 40
_OFFSET = 7.0
_SPIKE = (22, 28)
_SPIKE_VAL = 50.0
_GORE = (20, 20)


def _write_tif(fname, d):
    drv = gdal.GetDriverByName("GTiff")
    ds = drv.Create(fname, d.shape[1], d.shape[0], 1, gdal.GDT_Float32)
    ds.GetRasterBand(1).WriteArray(d.astype(np.float32))
    ds.FlushCache()
    ds = None


def _setup_images(with_gore):
    rng = np.random.default_rng(10)
    a = rng.integers(10, 200, size=(_N, _N)).astype(float)
    b = a + _OFFSET
    b[_SPIKE] += _SPIKE_VAL
    if with_gore:
        a[_GORE] = 0
        b[_GORE] = 0
    _write_tif("img1.tif", a)
    _write_tif("img2.tif", b)
    return a, b


def _expected_pandif(window, doughnut):
    """Hand calculation for the pandif of image 2 = image 1 + constant + one
    spike. The doughnut averages differ by exactly the spike divided by the
    number of points in the average, everywhere else the difference of the
    averages is the constant offset so cancels with the image difference."""
    hw = window // 2
    hd = doughnut // 2
    exp = np.zeros((_N, _N))
    # The spike point itself is never in its own doughnut average
    exp[_SPIKE] = _SPIKE_VAL
    for r in range(_N):
        for s in range(_N):
            dr = abs(r - _SPIKE[0])
            ds = abs(s - _SPIKE[1])
            if (dr, ds) == (0, 0):
                continue
            in_window = dr <= hw and ds <= hw
            in_doughnut = dr <= hd and ds <= hd
            if in_window and not in_doughnut:
                # Number of points in this pixel's average, clipped at the
                # image edge
                rr = np.arange(max(r - hw, 0), min(r + hw, _N - 1) + 1)
                ss = np.arange(max(s - hw, 0), min(s + hw, _N - 1) + 1)
                n = 0
                for r2 in rr:
                    for s2 in ss:
                        if abs(r2 - r) > hd or abs(s2 - s) > hd:
                            n += 1
                exp[r, s] = -_SPIKE_VAL / n
    return exp


@require_serialize
def test_doughnut_diff(isolated_dir):
    _setup_images(False)
    for i in (1, 2):
        subprocess.check_call(["shelve_image", f"img{i}.tif", f"s.db:img{i}"])
    subprocess.check_call(["doughnut_diff", "s.db:img1", "s.db:img2", "s.db:pandiff"])
    res = geocal.read_shelve("s.db:pandiff").read_double(0, 0, _N, _N)
    npt.assert_allclose(res, _expected_pandif(11, 5), atol=1e-4)


@require_serialize
def test_doughnut_diff_sizes_and_cvdnorm(isolated_dir):
    """Different window and doughnut size, and also the second output."""
    _a, b = _setup_images(False)
    for i in (1, 2):
        subprocess.check_call(["shelve_image", f"img{i}.tif", f"s.db:img{i}"])
    subprocess.check_call(
        [
            "doughnut_diff",
            "--window-size=7",
            "--doughnut-size=3",
            "s.db:img1",
            "s.db:img2",
            "s.db:pandiff",
            "s.db:both",
        ]
    )
    exp = _expected_pandif(7, 3)
    pd = geocal.read_shelve("s.db:pandiff").read_double(0, 0, _N, _N)
    npt.assert_allclose(pd, exp, atol=1e-4)
    both = geocal.read_shelve("s.db:both")
    assert both.number_band == 2
    d = both.read_double(0, 0, _N, _N)
    npt.assert_allclose(d[0], exp, atol=1e-4)
    # cvdnorm is the second image minus the pandif
    npt.assert_allclose(d[1], b - exp, atol=1e-3)


def _run_gore(allow):
    _setup_images(True)
    for i in (1, 2):
        subprocess.check_call(["shelve_image", f"img{i}.tif", f"s.db:img{i}"])
    cmd = ["doughnut_diff", "s.db:img1", "s.db:img2", "s.db:out"]
    if not allow:
        cmd.insert(1, "--disallow-gore")
    subprocess.check_call(cmd)
    return geocal.read_shelve("s.db:out").read_double(0, 0, _N, _N)


@require_serialize
def test_doughnut_diff_gore(isolated_dir):
    """By default a point with value 0 in the window is just excluded from
    the average."""
    allow = _run_gore(True)
    # A point with the gore in the window (outside the doughnut) and the
    # spike also in the window (outside the doughnut). The gore is excluded,
    # so the spike is spread over the remaining 95 points.
    npt.assert_allclose(allow[20, 25], -_SPIKE_VAL / 95, atol=1e-4)
    # The gore pixel itself is 0 in both images, which gives 0
    assert allow[_GORE] == 0
    npt.assert_allclose(allow[_SPIKE], _SPIKE_VAL, atol=1e-4)


# DoughnutAverage::calc (lib/CartLab/doughnut_average.cc) tests
# "any(input_data == 0)" over the whole padded array rather than the
# window, so with Allow_gore false every average is 0.
@pytest.mark.xfail(
    strict=True,
    reason="DoughnutAverage with Allow_gore false zeros every point, "
    "the any() test covers the whole array not the window",
)
@require_serialize
def test_doughnut_diff_disallow_gore(isolated_dir):
    dis = _run_gore(False)
    # With gore disallowed the average of a window that includes the gore is 0
    # for both images, so we just get the difference between the images.
    npt.assert_allclose(dis[20, 25], _OFFSET, atol=1e-4)
    # Away from the gore the average is unchanged, and the spike gives
    # the same result as before.
    npt.assert_allclose(dis[_SPIKE], _SPIKE_VAL, atol=1e-4)
    npt.assert_allclose(dis[30, 30], 0, atol=1e-4)
