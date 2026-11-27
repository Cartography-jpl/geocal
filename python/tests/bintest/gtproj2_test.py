import os
from pathlib import Path

import numpy as np
import numpy.testing as npt
import pytest
from fixtures.require_check import require_vicar, require_vicarb
from fixtures.vicar_func import vicarb_run

from geocal import (
    Geodetic,
    GeodeticConverter,
    IbisFile,
    MapInfo,
    OgrCoordinateConverter,
    OgrWrapper,
    VicarRasterImage,
)

osr = pytest.importorskip("osgeo.osr")

# Use the programs from the source tree, rather than relying on them being
# installed.
bin_dir = Path(__file__).parent.parent.parent / "bin"

# Geodetic image: 100 x 100 pixels of 0.001 degree. UTM image: 50 x 50 pixels
# of 100 m
_NGEO = 100
_NUTM = 50
_GEO_UL = (-118.0, 36.0)
_UTM_PIXEL = 100.0


@pytest.fixture
def gtproj2_env(vicarb_env):
    os.environ["TAE_PATH"] = str(bin_dir) + ":" + os.environ["TAE_PATH"]
    mi1 = MapInfo(GeodeticConverter(), -118.0, 36.0, -117.9, 35.9, _NGEO, _NGEO)
    oc = OgrCoordinateConverter(OgrWrapper.from_epsg(32611))
    ulc = oc.convert_to_coordinate(Geodetic(36.0, -118.0))
    mi2 = MapInfo(
        oc,
        ulc[0],
        ulc[1],
        ulc[0] + _NUTM * _UTM_PIXEL,
        ulc[1] - _NUTM * _UTM_PIXEL,
        _NUTM,
        _NUTM,
    )
    for fname, mi in (("geo.img", mi1), ("utm.img", mi2)):
        f = VicarRasterImage(fname, mi, "HALF")
        f.write(0, 0, np.zeros((mi.number_y_pixel, mi.number_x_pixel), dtype=np.int16))
        f.close()
    return ulc


def _utm(lon, lat):
    """Independent conversion to UTM zone 11N, using osr directly"""
    src = osr.SpatialReference()
    src.ImportFromEPSG(4326)
    src.SetAxisMappingStrategy(osr.OAMS_TRADITIONAL_GIS_ORDER)
    tgt = osr.SpatialReference()
    tgt.ImportFromEPSG(32611)
    tgt.SetAxisMappingStrategy(osr.OAMS_TRADITIONAL_GIS_ORDER)
    ct = osr.CoordinateTransformation(src, tgt)
    return np.array(
        [ct.TransformPoint(float(x), float(y))[:2] for x, y in zip(lon, lat)]
    )


@require_vicarb
@require_vicar
def test_gtproj2_map(gtproj2_env):
    """Convert map coordinates from geodetic to UTM, with x, y and z"""
    lon = np.array([-117.95, -118.0, -117.93, -117.91])
    lat = np.array([35.95, 36.0, 35.92, 35.99])
    elv = np.array([10.0, 0.0, 25.0, -5.0])
    d = np.zeros((4, 6))
    d[:, 0] = lon
    d[:, 1] = lat
    d[:, 2] = elv
    IbisFile.create("t.ibis", d)
    vicarb_run("gtproj2 (t.ibis,geo.img,utm.img) incol=(1,2,3) outcol=(4,5,6)")
    f = IbisFile("t.ibis")
    res = np.array(f[:, :])
    # Input is unchanged
    npt.assert_allclose(res[:, 0:3], d[:, 0:3])
    npt.assert_allclose(res[:, 3:5], _utm(lon, lat), atol=1e-3)
    # No datum shift or vertical conversion in this case
    npt.assert_allclose(res[:, 5], elv, atol=1e-6)


@require_vicarb
@require_vicar
def test_gtproj2_map_xy_and_back(gtproj2_env):
    """Use only x and y (so no z column), and then convert back to geodetic
    as a round trip."""
    lon = np.array([-117.95, -117.92])
    lat = np.array([35.95, 35.97])
    d = np.zeros((2, 4))
    d[:, 0] = lon
    d[:, 1] = lat
    IbisFile.create("t.ibis", d)
    vicarb_run("gtproj2 (t.ibis,geo.img,utm.img) incol=(1,2) outcol=(3,4)")
    res = np.array(IbisFile("t.ibis")[:, :])
    npt.assert_allclose(res[:, 2:4], _utm(lon, lat), atol=1e-3)
    d2 = np.zeros((2, 4))
    d2[:, 0:2] = res[:, 2:4]
    IbisFile.create("t2.ibis", d2)
    vicarb_run("gtproj2 (t2.ibis,utm.img,geo.img) incol=(1,2) outcol=(3,4)")
    res2 = np.array(IbisFile("t2.ibis")[:, :])
    npt.assert_allclose(res2[:, 2], lon, atol=1e-9)
    npt.assert_allclose(res2[:, 3], lat, atol=1e-9)


@require_vicarb
@require_vicar
def test_gtproj2_z_in_first_column(gtproj2_env):
    """z column is the first column in the file, which is index 0 in the
    program."""
    lon = np.array([-117.95])
    lat = np.array([35.95])
    d = np.zeros((1, 5))
    d[0, :] = [12.0, lon[0], lat[0], 0, 0]
    IbisFile.create("t.ibis", d)
    vicarb_run("gtproj2 (t.ibis,geo.img,utm.img) incol=(2,3,1) outcol=(4,5)")
    res = np.array(IbisFile("t.ibis")[:, :])
    npt.assert_allclose(res[:, 3:5], _utm(lon, lat), atol=1e-3)


@require_vicarb
@require_vicar
def test_gtproj2_image(gtproj2_env):
    """Convert image coordinates (line, sample) in one image to the other,
    using VICAR 1 based coordinates."""
    ulc = gtproj2_env
    # 0 based line and sample in the geodetic image
    line = np.array([10.0, 20.0, 40.0])
    samp = np.array([5.0, 50.0, 70.0])
    d = np.zeros((3, 4))
    d[:, 0] = line + 1
    d[:, 1] = samp + 1
    IbisFile.create("t.ibis", d)
    vicarb_run(
        "gtproj2 (t.ibis,geo.img,utm.img) incol=(1,2) outcol=(3,4) coordtype=IMAGE"
    )
    res = np.array(IbisFile("t.ibis")[:, :])
    # Hand calculation of the expected values. The map info corners are the
    # upper left edge of the upper left pixel, and an image coordinate
    # (0, 0) is the center of that pixel (so half a pixel in).
    lon = _GEO_UL[0] + (samp + 0.5) * 0.001
    lat = _GEO_UL[1] - (line + 0.5) * 0.001
    utm = _utm(lon, lat)
    exp_samp = (utm[:, 0] - ulc[0]) / _UTM_PIXEL - 0.5
    exp_line = (ulc[1] - utm[:, 1]) / _UTM_PIXEL - 0.5
    npt.assert_allclose(res[:, 2], exp_line + 1, atol=1e-3)
    npt.assert_allclose(res[:, 3], exp_samp + 1, atol=1e-3)
