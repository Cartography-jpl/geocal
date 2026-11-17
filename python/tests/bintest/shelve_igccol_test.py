import subprocess

from fixtures.require_check import require_serialize

from geocal import read_shelve


@require_serialize
def test_shelve_igccol(isolated_dir, stereo_unit_test_data):
    """Create a simple GDAL based Igc, and then make sure we can read it"""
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
    igccol = read_shelve("igc.xml")
    assert igccol.number_image == 3
    assert igccol.title(1) == "Image 2"
