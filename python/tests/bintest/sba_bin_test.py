import os
import subprocess

import numpy as np
import pytest
from fixtures.require_check import require_serialize, require_vicar
from fixtures.run_bin_program import make_stereo_shelf, make_stereo_tpcol, run_bin

import geocal


@require_serialize
def test_sba(isolated_dir, stereo_unit_test_data):
    """Create a simple GDAL based Igc, collect tie points on it, and run an
    SBA."""
    subprocess.check_call(
        [
            "shelve_dem",
            str(stereo_unit_test_data / "nevada_elv_aoi.img"),
            "dem_initial.xml",
        ]
    )
    subprocess.check_call(
        [
            "shelve_igccol",
            "--rpc-line-fit=0",
            "--rpc-sample-fit=0",
            "igc.xml",
            "dem_initial.xml",
            str(stereo_unit_test_data / "10MAY21-1.img"),
            "Image 1",
            str(stereo_unit_test_data / "10MAY21-2.img"),
            "Image 2",
            str(stereo_unit_test_data / "10MAY21-3.img"),
            "Image 3",
        ]
    )
    subprocess.check_call(
        [
            "tp_collect",
            "--number-x",
            "10",
            "--number-y",
            "10",
            "igc.xml",
            "tpcol.xml",
        ]
    )
    subprocess.check_call(
        [
            "sba",
            "igc.xml",
            "tpcol.xml",
            "igc_sba.xml",
            "tpcol_sba.xml",
        ]
    )
    igc = geocal.read_shelve("igc_sba.xml")
    tpcol = geocal.read_shelve("tpcol_sba.xml")
    dem = igc.dem(0)
    sba = geocal.SimultaneousBundleAdjustment(igc, tpcol, dem)
    v = sba.sba_eq(sba.parameter)
    chisq = np.inner(v, v) / (len(v) - len(sba.parameter))
    print(chisq)
    assert chisq < 2.5


@require_serialize
@require_vicar
@pytest.mark.xfail(strict=True, reason="review pass 2, 3.10")
def test_sba_save_and_log(isolated_dir, stereo_unit_test_data):
    """The --save-sba, --log-file and --verbose options (sba used pickle and
    sys without importing them)."""
    make_stereo_shelf(stereo_unit_test_data)
    igccol = geocal.read_shelve("igc.xml")
    dem = geocal.read_shelve("dem_initial.xml")
    geocal.write_shelve("tpcol.xml", make_stereo_tpcol(igccol, dem))
    run_bin(
        "sba",
        "--save-sba=sba_save",
        "--log-file=sba.log",
        "--verbose",
        "igc.xml",
        "tpcol.xml",
        "igc_sba.xml",
        "tpcol_sba.xml",
    )
    assert os.path.exists("sba_save_initial.pkl")
    assert os.path.getsize("sba.log") > 0
