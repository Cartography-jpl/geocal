import os
import subprocess
from pathlib import Path

import numpy as np
import pytest
import scipy.ndimage as ndi
from fixtures.require_check import (
    require_vicar,
    require_vicar_gdalplugin,
    require_vicarb,
)
from fixtures.vicar_func import require_picmtch5

gdal = pytest.importorskip("osgeo.gdal")
osr = pytest.importorskip("osgeo.osr")

# Use the programs from the source tree, rather than relying on them being
# installed. Mostly this is so the VICAR procs called (gtproj2) are the ones in
# this tree.
bin_dir = Path(__file__).parent.parent.parent / "bin"

_WKT = (
    'PROJCS["Equirectangular MARS",GEOGCS["MARS",DATUM["D_MARS",'
    'SPHEROID["MARS",3396190,0]],PRIMEM["Reference_Meridian",0],'
    'UNIT["degree",0.0174532925199433]],PROJECTION["Equirectangular"],'
    'PARAMETER["latitude_of_origin",0],PARAMETER["central_meridian",0],'
    'PARAMETER["standard_parallel_1",0],PARAMETER["false_easting",0],'
    'PARAMETER["false_northing",0],UNIT["metre",1]]'
)

_N = 600
_SHIFT = (3, 2)


def _make_tif(fname, arr):
    ds = gdal.GetDriverByName("GTiff").Create(
        fname, arr.shape[1], arr.shape[0], 1, gdal.GDT_Int16
    )
    ds.SetGeoTransform((0.0, 100.0, 0, 60000.0, 0, -100.0))
    srs = osr.SpatialReference()
    srs.ImportFromWkt(_WKT)
    ds.SetProjection(srs.ExportToWkt())
    ds.GetRasterBand(1).WriteArray(arr)
    ds = None


def _read(fname):
    ds = gdal.Open(fname)
    return ds.ReadAsArray().astype(float)


@pytest.fixture
def mars_images(vicarb_env):
    """Reference image, and the same area (random but smooth texture) shifted
    by a few pixels. mars_nest should undo the shift."""
    os.environ["TAE_PATH"] = str(bin_dir) + ":" + os.environ["TAE_PATH"]
    rng = np.random.default_rng(5)
    big = ndi.gaussian_filter(rng.normal(size=(_N + 60, _N + 60)), 2.0)
    big = (1000 + 400 * big / big.std()).astype("i2")
    _make_tif("ref.tif", big[20 : 20 + _N, 20 : 20 + _N])
    ls, ss = _SHIFT
    _make_tif("img.tif", big[20 + ls : 20 + ls + _N, 20 + ss : 20 + ss + _N])
    # A second band, with a different image but the same shift
    big2 = (3000 - big.astype("i4")).astype("i2")
    _make_tif("img2.tif", big2[20 + ls : 20 + ls + _N, 20 + ss : 20 + ss + _N])
    return big, big2


_opts = ["--fftsize=128", "--fftgrid=(5,5)", "--magnify=2", "--magmin=1", "--nah=20"]
_opts += ["--nav=20"]


def _error(a, b):
    # Ignore the edges, where we don't have data. The shifted image has
    # no data (value 0) where it doesn't overlap the reference.
    sl = (slice(10, -10), slice(10, -10))
    good = (a != 0)[sl] & (b != 0)[sl]
    assert good.mean() > 0.8
    return np.abs(a - b)[sl][good].mean()


@pytest.mark.long_test
@require_vicarb
@require_vicar
@require_vicar_gdalplugin
@require_picmtch5
def test_mars_nest(mars_images):
    big, _ = mars_images
    subprocess.check_call(
        ["mars_nest", *_opts, "ref.tif", "ref", "10m", "img.tif", "img", "10m"]
    )
    ref = _read("ref_10m.img")
    img = _read("img_10m.img")
    corr = _read("img_corr_10m.img")
    assert ref.shape == img.shape == corr.shape == (_N, _N)
    # Reference is just a copy of the data, in VICAR
    np.testing.assert_array_equal(ref, big[20 : 20 + _N, 20 : 20 + _N])
    # Before the correction the images are offset from each other, afterwards
    # they agree (apart from interpolation errors)
    before = _error(img, ref)
    after = _error(corr, ref)
    assert before > 0.5 * ref.std()
    assert after < 0.25 * before
    assert os.path.exists("img_10m_tpcol.xml")
    assert os.path.exists("img_10m_tpgrid.bin")

    # Now correct a second band, using the tie points of the first so the
    # image matching is skipped.
    subprocess.check_call(
        [
            "mars_nest",
            *_opts,
            "ref.tif",
            "ref",
            "10m",
            "img_10m_tpcol.xml",
            "img2.tif",
            "img2",
            "10m",
        ]
    )
    # Second image is the first with values 3000 - x, so it is corrected by
    # the same transformation.
    corr2 = _read("img2_corr_10m.img")
    assert _error(3000 - corr, corr2) < 0.1 * corr.std()
