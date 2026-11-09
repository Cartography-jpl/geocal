import os
import pickle

import numpy.testing as npt
import pytest
from fixtures.require_check import require_hdf5, require_raid

from geocal import AirMspiIgc, ImageCoordinate

test_data = "/raid3/test_data/AirMSPI_ER2_Hanford_GRP_ELLIPSOID_20130118_174900Z_286F_F01_V001.hdf"


@require_raid
@require_hdf5
def test_air_mspi_igc():
    # We can  only do this if data is available. If it isn't, just skip
    # the test.
    if not os.path.exists(test_data):
        pytest.skip("Don't have test data for air_mspi_igc")
    igc = AirMspiIgc(test_data)
    t = pickle.dumps(igc)
    igc2 = pickle.loads(t)
    npt.assert_almost_equal(
        igc.view_zenith(ImageCoordinate(500, 600)), 30.021980285644531, 5
    )
    npt.assert_almost_equal(
        igc2.view_zenith(ImageCoordinate(500, 600)), 30.021980285644531, 5
    )
    npt.assert_almost_equal(
        igc.view_azimuth(ImageCoordinate(500, 600)), 326.30319213867188, 5
    )
    npt.assert_almost_equal(
        igc.view_azimuth(ImageCoordinate(500, 600)), 326.30319213867188, 5
    )
    ic = igc.image_coordinate(igc.ground_coordinate(ImageCoordinate(500, 600)))
    npt.assert_almost_equal(ic.line, 500, 1)
    npt.assert_almost_equal(ic.sample, 600, 1)


# Synthetic AirMSPI like HDF 5 file. GDAL doesn't georeference the HDF-EOS 5
# grid we create (real files are read through the HDF 4 driver or have more
# metadata), so the tests replace the image with a georeferenced
# MemoryRasterImage where the ground location matters.
_NL = 40
_NS = 50


@pytest.fixture
def synthetic_hdf(isolated_dir):
    h5py = pytest.importorskip("h5py")
    import numpy as np

    rng = np.random.default_rng(1)
    fname = os.path.abspath("airmspi_synth.h5")
    with h5py.File(fname, "w") as f:
        g = f.create_group("HDFEOS/GRIDS/555nm_band/Data_Fields")
        g.create_dataset("I", data=rng.random((_NL, _NS)).astype("f4"))
        mask = np.ones((_NL, _NS), dtype="u1")
        # Mask the first 5 lines and 3 samples (0 is masked)
        mask[0:5, :] = 0
        mask[:, 0:3] = 0
        g.create_dataset("I.mask", data=mask)
        g.create_dataset("View_zenith", data=np.full((_NL, _NS), 30.0, dtype="f4"))
        az = np.full((_NL, _NS), 326.0, dtype="f4")
        # A ramp across the 0/360 degree boundary in lines 20-23
        az[20:24, :] = np.array([350.0, 355.0, 5.0, 10.0], dtype="f4")[:, None]
        g.create_dataset("View_azimuth", data=az)
    return fname


@require_hdf5
def test_synthetic_basic(synthetic_hdf):
    igc = AirMspiIgc(synthetic_hdf, title="Test", ellipsoid_height=12.0)
    # Subset to the unmasked region
    assert igc.bounding_box == [5, 3, _NL - 5, _NS - 3]
    assert igc.number_line == _NL - 5
    assert igc.number_sample == _NS - 3
    assert igc.title == "Test"
    assert igc.dem.h == 12.0
    s = str(igc)
    assert "AirMspiIgc" in s
    assert "Group name:       555nm_band" in s
    assert "Ellipsoid Height: 12.000000" in s
    # Data is scaled to 16 bit
    ic = ImageCoordinate(2, 2)
    v = igc.image.interpolate(ic)
    assert 0 <= v <= 32767


@require_hdf5
def test_synthetic_view_angles(synthetic_hdf):
    igc = AirMspiIgc(synthetic_hdf)
    npt.assert_almost_equal(igc.view_zenith(ImageCoordinate(3, 4)), 30.0, 5)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(3, 4)), 326.0, 4)
    # Subset starts at line 5, so file line 20 is image line 15. The ramp
    # crosses 0/360 (lines 20-23 hold 350, 355, 5, 10 in the file)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(15, 4)), 350.0, 3)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(16, 4)), 355.0, 3)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(17, 4)), 5.0, 3)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(18, 4)), 10.0, 3)
    # Masked data (the mask is not inside the subset, but the data outside
    # gets -999 through the image mask)
    assert igc.view_zenith(ImageCoordinate(-2, 4)) == -999
    assert igc.view_azimuth(ImageCoordinate(-2, 4)) == -999


@pytest.mark.xfail(
    strict=True,
    reason="AirMspiIgc.view_azimuth weights pt[1] (line, sample+1) by the line "
    "fraction and pt[2] (line+1, sample) by the sample fraction, so line and "
    "sample are swapped when interpolating",
)
@require_hdf5
def test_synthetic_view_azimuth_interpolation(synthetic_hdf):
    igc = AirMspiIgc(synthetic_hdf)
    # Halfway between 355 and 5 degrees (across 0/360) in the line direction
    a = igc.view_azimuth(ImageCoordinate(16.5, 4))
    npt.assert_almost_equal((a + 180) % 360 - 180, 0.0, 3)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(15.5, 4)), 352.5, 3)


@pytest.mark.xfail(
    strict=True,
    reason="pickling AirMspiIgc fails in __getstate__ on self.title "
    "(SWIG _v_title called on the Python derived object)",
)
@require_hdf5
def test_synthetic_pickle(synthetic_hdf):
    igc = AirMspiIgc(synthetic_hdf, title="Pickled", ellipsoid_height=3.0)
    igc2 = pickle.loads(pickle.dumps(igc))
    assert igc2.title == "Pickled"
    assert igc2.dem.h == 3.0
    assert igc2.number_line == igc.number_line
    assert igc2.group_name == igc.group_name
    assert igc2.data_scale == igc.data_scale


@require_hdf5
def test_synthetic_look_vector_and_round_trip(synthetic_hdf):
    """With a georeferenced image, check the look vector direction and
    ground_coordinate/image_coordinate consistency"""
    import math

    import numpy as np

    from geocal import Ecr, Geodetic, GeodeticConverter, MapInfo, MemoryRasterImage

    igc = AirMspiIgc(synthetic_hdf, ellipsoid_height=0.0)
    mi = MapInfo(GeodeticConverter(), -118.0, 36.0, -117.9, 35.9, _NS - 3, _NL - 5)
    igc.image = MemoryRasterImage(mi)
    ic = ImageCoordinate(20, 30)
    gp = igc.ground_coordinate(ic)
    gp2 = igc.image.ground_coordinate(ic)
    assert gp.latitude == pytest.approx(gp2.latitude, abs=1e-8)
    assert gp.longitude == pytest.approx(gp2.longitude, abs=1e-8)
    # Look vector: points from the satellite down. In local north, east, down
    # coordinates it has down component cos(zenith) and horizontal component
    # of sin(zenith), pointing away from the direction of the satellite
    # (azimuth 326 here is where the satellite is, seen from the ground).
    lv = igc.cf_look_vector_lv(ic).look_vector
    lat = math.radians(gp.latitude)
    lon = math.radians(gp.longitude)
    e = np.array([-math.sin(lon), math.cos(lon), 0])
    n = np.array(
        [
            -math.sin(lat) * math.cos(lon),
            -math.sin(lat) * math.sin(lon),
            math.cos(lat),
        ]
    )
    u = np.array(
        [
            math.cos(lat) * math.cos(lon),
            math.cos(lat) * math.sin(lon),
            math.sin(lat),
        ]
    )
    lv = np.array(lv) / np.linalg.norm(lv)
    zen = math.radians(30.0)
    az = math.radians(326.0)
    assert lv.dot(u) == pytest.approx(-math.cos(zen), abs=1e-6)
    assert lv.dot(n) == pytest.approx(-math.sin(zen) * math.cos(az), abs=1e-6)
    assert lv.dot(e) == pytest.approx(-math.sin(zen) * math.sin(az), abs=1e-6)
    # Position is the point on the surface
    assert isinstance(igc.cf_look_vector_pos(ic), Ecr)
    # Round trip
    ic2 = igc.image_coordinate(igc.ground_coordinate(ic))
    assert ic2.line == pytest.approx(20, abs=0.1)
    assert ic2.sample == pytest.approx(30, abs=0.1)
    # Masked pixels have no look vector
    with pytest.raises(RuntimeError, match="Masked data"):
        igc.cf_look_vector_lv(ImageCoordinate(-2, 4))
    # A point we can't find raises
    with pytest.raises(RuntimeError):
        igc.image_coordinate(Geodetic(-30.0, 100.0, 0.0))


@require_hdf5
def test_synthetic_ground_coordinate_dem(synthetic_hdf):
    """Intersecting with a DEM at a different height than the igc surface"""
    from geocal import GeodeticConverter, MapInfo, MemoryRasterImage, SimpleDem

    igc = AirMspiIgc(synthetic_hdf)
    mi = MapInfo(GeodeticConverter(), -118.0, 36.0, -117.9, 35.9, _NS - 3, _NL - 5)
    igc.image = MemoryRasterImage(mi)
    ic = ImageCoordinate(20, 30)
    g0 = igc.ground_coordinate_dem(ic, SimpleDem(0.0))
    assert g0.height_reference_surface == pytest.approx(0.0, abs=1e-3)
    g1 = igc.ground_coordinate_dem(ic, SimpleDem(500.0))
    assert g1.height_reference_surface == pytest.approx(500.0, abs=1e-3)


def test_requires_hdf(monkeypatch):
    import sys

    mod = sys.modules["geocal.air_mspi_igc"]
    monkeypatch.setattr(mod, "have_hdf", False)
    with pytest.raises(RuntimeError, match="HDF"):
        AirMspiIgc("nothing.h5")
