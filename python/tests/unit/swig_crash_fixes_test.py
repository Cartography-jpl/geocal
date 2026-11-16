# Python crashes fixed in the C++ classes (backported from develop_2_0,
# triage #61-#64).
import numpy as np
import pytest

import geocal


def test_is_geodetic_360_no_map_info():
    # Used to segfault (null MapInfo)
    assert not geocal.MemoryRasterImage(10, 12).is_geodetic_360


def test_calc_raster_data_on_cxx_class():
    # The data property on a C++ CalcRaster (not derived in python) used to
    # segfault. It is the scratch array that calc fills in.
    img = geocal.MemoryRasterImage(10, 12)
    s = geocal.ScaleImage(img, 2.0)
    assert s.data.shape == (0, 0)
    s.read(0, 0, 2, 3)
    assert s.data.shape[0] > 0
    # Same for CalcRasterMultiBand
    mb = geocal.RasterImageMultiBandVariable()
    mb.add_raster_image(img)
    smb = geocal.ScaleImageMultiBand(mb, 2.0)
    assert smb.data.shape == (0, 0, 0)


def test_memory_dem_elevation_data():
    # elevation_data used to be an opaque boost::multi_array pointer
    # (unusable, and heap corruption)
    mi = geocal.MapInfo(geocal.GeodeticConverter(), -120, 35, -119.9, 34.9, 10, 12)
    d = geocal.MemoryDem(geocal.SimpleDatum(), mi)
    a = d.elevation_data.copy()
    assert a.shape == (12, 10)
    a[3, 4] = 7.5
    d.elevation_data = a
    assert d.elevation(3, 4) == 7.5
    assert d.elevation_data[3, 4] == 7.5
    with pytest.raises(RuntimeError, match="needs to be 12 x 10"):
        d.elevation_data = np.ones((3, 4))


def test_boost_array_argument_wrong_type():
    # An argument that can't be made into a numpy array used to give a
    # SystemError (the typemap returned NULL with no python error set).
    p = geocal.RsmPolynomial(3, 3, 3)
    p.set_rpc_coeff([float(i) for i in range(20)])
    p.set_rpc_coeff(np.arange(20.0))
    v = geocal.Array_double_20()
    with pytest.raises(TypeError, match="20 numbers"):
        p.set_rpc_coeff(v)
    with pytest.raises(TypeError):
        p.set_rpc_coeff("not an array")
