import os
import subprocess

import numpy as np
import pytest
from fixtures.require_check import require_hdf5, require_serialize

import geocal

_NL = 40
_NS = 50


@pytest.fixture
def airmspi_hdf(isolated_dir):
    """Small synthetic AirMSPI like HDF 5 file, see also air_mspi_igc_test."""
    h5py = pytest.importorskip("h5py")
    rng = np.random.default_rng(1)
    fname = os.path.abspath("airmspi_synth.h5")
    with h5py.File(fname, "w") as f:
        g = f.create_group("HDFEOS/GRIDS/555nm_band/Data_Fields")
        g.create_dataset("I", data=rng.random((_NL, _NS)).astype("f4"))
        mask = np.ones((_NL, _NS), dtype="u1")
        mask[0:5, :] = 0
        mask[:, 0:3] = 0
        g.create_dataset("I.mask", data=mask)
        g.create_dataset("View_zenith", data=np.full((_NL, _NS), 30.0, dtype="f4"))
        g.create_dataset("View_azimuth", data=np.full((_NL, _NS), 326.0, dtype="f4"))
    return fname


# The AirMspiIgc pickle fails, see test_synthetic_pickle in air_mspi_igc_test.py.
# shelve_airmspi_igc, and so airmspi_dem, writes it with pickle.
@pytest.mark.xfail(
    strict=True,
    reason="pickling AirMspiIgc fails in __getstate__ on self.title",
)
@require_hdf5
@require_serialize
def test_shelve_airmspi_igc(airmspi_hdf):
    subprocess.check_call(
        [
            "shelve_airmspi_igc",
            "--ellipsoid-height=12.0",
            airmspi_hdf,
            "Test Title",
            "s.db:igc",
        ]
    )
    igc = geocal.read_shelve("s.db:igc")
    assert igc.title == "Test Title"
    assert igc.dem.h == 12.0
    assert igc.number_line == _NL - 5
    assert igc.number_sample == _NS - 3
