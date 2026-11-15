import os
import subprocess

import pytest
from fixtures.require_check import (
    require_hdf5,
    require_vicar,
    require_vicarb,
)

import geocal

# airmspi_dem needs a triple of AirMSPI Level 2 HDF files (two off nadir views
# and a nadir view of the same area), in the order <image_1> <image_nadir>
# <image_2>. We use the ELLIPSOID product (not TERRAIN) of the Hanford
# granule: the 28.6 degree forward view, the nadir view, and the 28.6 degree
# aft view. The airmspi_test_data fixture skips the test if the afids data
# isn't available.
_view_names = [
    "AirMSPI_ER2_GRP_ELLIPSOID_20130118_174900Z_CA-Hanford_286F_F01_V005.hdf",
    "AirMSPI_ER2_GRP_ELLIPSOID_20130118_174953Z_CA-Hanford_000N_F01_V005.hdf",
    "AirMSPI_ER2_GRP_ELLIPSOID_20130118_175046Z_CA-Hanford_286A_F01_V005.hdf",
]


# Runs on rifle with the afids data (2026-11-15), and fails in its first step:
# shelve_airmspi_igc pickles an AirMspiIgc, which fails on self.title
# (bug triage #59, Phase 6). Not strict, since the program may then hit more.
@pytest.mark.xfail(
    strict=False,
    reason="AirMspiIgc pickle fails on title (bug_triage_2026-11.md #59, Phase 6)",
)
@pytest.mark.long_test
@require_hdf5
@require_vicar
@require_vicarb
def test_airmspi_dem(isolated_dir, airmspi_test_data):
    files = [airmspi_test_data / n for n in _view_names]
    for f in files:
        if not f.exists():
            pytest.skip(f"Missing AirMSPI file {f}")
    subprocess.check_call(
        [
            "airmspi_dem",
            "--avg-level=3",
            str(files[0]),
            str(files[1]),
            str(files[2]),
            "airmspi_dem_out",
        ]
    )
    # Resolution is 10 m * 2^3
    assert os.path.exists("airmspi_dem_out/dem_generated_80m.img")
    assert os.path.exists("airmspi_dem_out/dem_generated_80m.tif")
    assert os.path.exists("airmspi_dem_out/dem_generated_80m_nofill.tif")
    dem = geocal.read_shelve("airmspi_dem_out/dem.bin")
    assert dem is not None
