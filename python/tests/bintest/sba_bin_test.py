import subprocess

import numpy as np
from fixtures.require_check import require_serialize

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
