import subprocess

import numpy as np
from fixtures.require_check import require_serialize, require_vicar

import geocal


@require_serialize
@require_vicar
def test_dem_generate(isolated_dir, stereo_unit_test_data):
    """Run dem_generate on a small area of the stereo pair, and compare the
    height we get to the DEM that was used to create the data."""
    d = stereo_unit_test_data
    demin = geocal.VicarLiteDem(str(d / "nevada_elv_aoi.img"), True)
    igc1 = geocal.VicarImageGroundConnection(str(d / "10MAY21-1.img"), demin)
    igc2 = geocal.VicarImageGroundConnection(str(d / "10MAY21-2.img"), demin)
    # Raw WV2 data which hasn't been corrected for misregistration, so
    # correct the RPC to coregister (same as dem_generate_test.py)
    igc2.rpc.line_offset -= -0.949821385786
    igc2.rpc.sample_offset -= -0.97417620076
    geocal.write_shelve("s.db:igc", geocal.IgcArray([igc1, igc2]))
    subprocess.check_call(
        [
            "shelve_image",
            "--subset",
            "20",
            "20",
            "60",
            "60",
            str(d / "aoi.img"),
            "s.db:aoi",
        ]
    )
    subprocess.check_call(
        ["dem_generate", "--map-info=s.db:aoi", "s.db:igc", "0", "1", "s.db:dem_out"]
    )
    dem_gen = geocal.read_shelve("s.db:dem_out")
    mi = geocal.read_shelve("s.db:aoi").map_info
    assert dem_gen.number_band == 2
    data = dem_gen.read_double(0, 0, 60, 60)
    assert data.shape == (2, 60, 60)
    good = data[0] > -9000
    assert good.sum() > 100
    # Linear interpolation fills in more than the sparse height
    assert (data[1] > -9000).sum() >= good.sum()
    # Heights agree with the DEM used for the data
    diffs = []
    for line, samp in zip(*np.nonzero(good)):
        gp = mi.ground_coordinate(float(samp), float(line))
        diffs.append(abs(data[0, line, samp] - demin.height_reference_surface(gp)))
    assert np.mean(diffs) < 10.0
    assert max(diffs) < 50.0
