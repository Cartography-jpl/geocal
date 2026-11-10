import os
import subprocess

import numpy.testing as npt
from fixtures.require_check import require_serialize

import geocal

# Simple test to see if we have AFIDS data available. We check for the
# presence of one of the AFIDS environment variables, and if there
# assume we have the data
have_srtm_data = "ELEV_ROOT" in os.environ and os.path.exists(os.environ["ELEV_ROOT"])


@require_serialize
def test_shelve_dem(isolated_dir, stereo_unit_test_data):
    """Create simple GDAL based DEM."""
    subprocess.check_call(
        [
            "shelve_dem",
            str(stereo_unit_test_data / "nevada_elv_aoi.img"),
            "sqlite_shelf.db:dem_initial",
        ]
    )
    if have_srtm_data and geocal.VicarFile.vicar_available():
        subprocess.check_call(["shelve_dem", "--srtm", "sqlite_shelf.db:dem_srtm"])
    subprocess.check_call(
        ["shelve_dem", "--constant-dem=10", "sqlite_shelf.db:dem_constant"]
    )
    # Check what was stored. The initial DEM gives the heights of the file
    dem = geocal.read_shelve("sqlite_shelf.db:dem_initial")
    img = geocal.GdalRasterImage(str(stereo_unit_test_data / "nevada_elv_aoi.img"))
    for line, samp in [(10, 20), (50, 60), (100, 30)]:
        gp = img.ground_coordinate(geocal.ImageCoordinate(line, samp))
        npt.assert_allclose(
            dem.height_reference_surface(gp), img.read(line, samp, 1, 1)[0, 0]
        )
    # A constant DEM is the same everywhere
    dem = geocal.read_shelve("sqlite_shelf.db:dem_constant")
    npt.assert_allclose(
        dem.height_reference_surface(geocal.Geodetic(36.0, -115.0, 0)), 10.0
    )
    npt.assert_allclose(
        dem.height_reference_surface(geocal.Geodetic(-20.0, 30.0, 0)), 10.0
    )
