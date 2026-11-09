import glob
import os
import subprocess

import pytest
from fixtures.require_check import (
    require_hdf5,
    require_raid,
    require_vicar,
    require_vicarb,
)

import geocal

# airmspi_dem needs a triple of AirMSPI Level 2 HDF files (two off nadir views
# and a nadir view of the same area) on the raid. We only look for them there,
# so this is skipped elsewhere. Note that this test hasn't been verified on a
# machine that has the data.
_files = sorted(glob.glob("/raid3/test_data/AirMSPI_*.hdf"))


@pytest.mark.long_test
@require_raid
@require_hdf5
@require_vicar
@require_vicarb
@pytest.mark.skipif(len(_files) < 3, reason="need 3 AirMSPI files in /raid3/test_data")
def test_airmspi_dem(isolated_dir):
    subprocess.check_call(
        [
            "airmspi_dem",
            "--avg-level=3",
            _files[0],
            _files[1],
            _files[2],
            "airmspi_dem_out",
        ]
    )
    # Resolution is 10 m * 2^3
    assert os.path.exists("airmspi_dem_out/dem_generated_80m.img")
    assert os.path.exists("airmspi_dem_out/dem_generated_80m.tif")
    assert os.path.exists("airmspi_dem_out/dem_generated_80m_nofill.tif")
    dem = geocal.read_shelve("airmspi_dem_out/airmspi_dem.db:dem")
    assert dem is not None
