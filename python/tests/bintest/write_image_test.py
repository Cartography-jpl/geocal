import subprocess

import numpy.testing as npt
from fixtures.require_check import require_serialize, require_vicar

import geocal


@require_serialize
@require_vicar
def test_shelve_image(isolated_dir, stereo_unit_test_data):
    subprocess.check_call(
        [
            "shelve_image",
            str(stereo_unit_test_data / "nevada_doq_aoi.img"),
            "sqlite_shelf.db:ref_image",
        ]
    )
    subprocess.check_call(
        [
            "write_image",
            "--no-data-value=0",
            "--vicar-type=DOUB",
            "sqlite_shelf.db:ref_image",
            "test.img",
        ]
    )
    # Check the result. The data is converted to the requested type, and the
    # map information is carried along.
    out = geocal.VicarLiteRasterImage("test.img")
    expect = geocal.GdalRasterImage(str(stereo_unit_test_data / "nevada_doq_aoi.img"))
    assert out.number_line == expect.number_line
    assert out.number_sample == expect.number_sample
    npt.assert_array_equal(out.read_all(), expect.read_all())
    assert out.file.label_string("NODATA") != ""
    npt.assert_allclose(float(out.file.label_string("NODATA")), 0.0)
    assert out.has_map_info
    npt.assert_allclose(
        out.map_info.resolution_meter, expect.map_info.resolution_meter, rtol=1e-8
    )


@require_serialize
@require_vicar
def test_write_image_subset_scale_tiles(isolated_dir, stereo_unit_test_data):
    """Subset and scale an image, and write in tiles with two processes."""
    subprocess.check_call(
        [
            "shelve_image",
            str(stereo_unit_test_data / "nevada_doq_aoi.img"),
            "sqlite_shelf.db:ref_image",
        ]
    )
    subprocess.check_call(
        [
            "write_image",
            "--subset",
            "5",
            "7",
            "30",
            "40",
            "--scale=0.5",
            "--vicar-type=REAL",
            "--number-process=2",
            "--process-number-line=11",
            "--process-number-sample=13",
            "sqlite_shelf.db:ref_image",
            "test2.img",
        ]
    )
    out = geocal.VicarLiteRasterImage("test2.img")
    full = geocal.GdalRasterImage(
        str(stereo_unit_test_data / "nevada_doq_aoi.img")
    ).read_all()
    assert out.number_line == 30
    assert out.number_sample == 40
    npt.assert_allclose(out.read_double(0, 0, 30, 40), 0.5 * full[5:35, 7:47])
