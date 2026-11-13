from geocal import AirMspiIgc, ImageCoordinate
from fixtures.require_check import require_raid, require_hdf5
import pickle
import numpy.testing as npt
import pytest
import os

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


# Synthetic AirMSPI like HDF 5 file.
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


# view_azimuth used to swap the line and sample weights when interpolating
@require_hdf5
def test_synthetic_view_azimuth_interpolation(synthetic_hdf):
    igc = AirMspiIgc(synthetic_hdf)
    # Halfway between 355 and 5 degrees (across 0/360) in the line direction
    a = igc.view_azimuth(ImageCoordinate(16.5, 4))
    npt.assert_almost_equal((a + 180) % 360 - 180, 0.0, 3)
    npt.assert_almost_equal(igc.view_azimuth(ImageCoordinate(15.5, 4)), 352.5, 3)
