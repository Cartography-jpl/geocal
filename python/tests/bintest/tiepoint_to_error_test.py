import re

import pytest
from fixtures.require_check import require_serialize
from fixtures.run_bin_program import make_stereo_shelf, run_bin

import geocal


@require_serialize
def test_tiepoint_to_error(isolated_dir, stereo_unit_test_data):
    """Make GCP tie points whose image locations are exactly 2 lines off the
    prediction. The program should report that each image had one match
    per GCP with a DEM height, with a CE90 of 2 pixels in meters."""
    make_stereo_shelf(stereo_unit_test_data)
    dem = geocal.read_shelve("sqlite_shelf.db:dem_initial")
    igccol = geocal.read_shelve("sqlite_shelf.db:igc")
    mi = dem.map_info
    tpcol = geocal.TiePointCollection()
    # Pixels well inside the DEM, and all also seen by all 3 images
    pixels = [(1000, 1000), (500, 500), (1500, 1200), (800, 1300)]
    gps = [
        mi.ground_coordinate(x, y, geocal.SimpleDem(dem.elevation(y, x)))
        for x, y in pixels
    ]
    for gp in gps:
        tp = geocal.TiePoint(igccol.number_image)
        tp.is_gcp = True
        tp.ground_location = gp
        for i in range(igccol.number_image):
            ic = igccol.image_coordinate(i, gp)
            tp.image_coordinate(i, geocal.ImageCoordinate(ic.line + 2, ic.sample))
        tpcol.append(tp)
    # A GCP outside the DEM, which should be dropped
    tp = geocal.TiePoint(igccol.number_image)
    tp.is_gcp = True
    tp.ground_location = mi.ground_coordinate(-100, -100, geocal.SimpleDem(0))
    tpcol.append(tp)
    geocal.write_shelve("sqlite_shelf.db:tpcol", tpcol)
    r = run_bin(
        "tiepoint_to_error",
        "sqlite_shelf.db:tpcol",
        "sqlite_shelf.db:dem_initial",
        "sqlite_shelf.db:igc",
    )
    assert f"{len(pixels)} gcps out of {len(pixels) + 1} had elevation data" in r.stdout
    ce90 = re.findall(r"90% CE:\s+(\S+)", r.stdout)
    assert len(ce90) == 3
    for i in range(3):
        assert f"Igc {i + 1} had {len(pixels)} matches" in r.stdout
        # All errors are 2 lines, so the CE90 (largest of 4 values) is 2 pixels
        # of ground size, and the pixel size depends on the location.
        igc = igccol.image_ground_connection(i)
        expected = max(
            2 * igc.resolution_meter(igccol.image_coordinate(i, gp)) for gp in gps
        )
        assert float(ce90[i]) == pytest.approx(expected, rel=1e-6)
