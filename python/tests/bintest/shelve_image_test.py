import subprocess

import numpy.testing as npt
from fixtures.require_check import require_serialize

import geocal


@require_serialize
def test_shelve_image(isolated_dir, stereo_unit_test_data):
    """Create simple GDAL based image."""
    fname = str(stereo_unit_test_data / "nevada_doq_aoi.img")
    subprocess.check_call(["shelve_image", fname, "sqlite_shelf.db:ref_image"])
    img = geocal.read_shelve("sqlite_shelf.db:ref_image")
    expect = geocal.GdalRasterImage(fname)
    assert img.number_line == expect.number_line
    assert img.number_sample == expect.number_sample
    npt.assert_array_equal(img.read_all(), expect.read_all())
    assert img.map_info.number_x_pixel == expect.map_info.number_x_pixel


@require_serialize
def test_shelve_image_subset_scale(isolated_dir, stereo_unit_test_data):
    """Subset and scale the image."""
    fname = str(stereo_unit_test_data / "nevada_doq_aoi.img")
    subprocess.check_call(
        [
            "shelve_image",
            "--subset",
            "10",
            "20",
            "30",
            "40",
            "--scale=2.0",
            fname,
            "sqlite_shelf.db:sub",
        ]
    )
    img = geocal.read_shelve("sqlite_shelf.db:sub")
    assert img.number_line == 30
    assert img.number_sample == 40
    full = geocal.GdalRasterImage(fname).read_all()
    npt.assert_allclose(img.read_all(), 2.0 * full[10:40, 20:60])


@require_serialize
def test_shelve_image_average(isolated_dir, stereo_unit_test_data):
    """Average 2x2 pixels."""
    fname = str(stereo_unit_test_data / "nevada_doq_aoi.img")
    subprocess.check_call(["shelve_image", "--average=2", fname, "sqlite_shelf.db:avg"])
    img = geocal.read_shelve("sqlite_shelf.db:avg")
    full = geocal.GdalRasterImage(fname).read_all().astype(float)
    nl, ns = img.number_line, img.number_sample
    assert nl == full.shape[0] // 2
    assert ns == full.shape[1] // 2
    expect = full[: 2 * nl, : 2 * ns].reshape(nl, 2, ns, 2).mean(axis=(1, 3))
    npt.assert_allclose(img.read_double(0, 0, nl, ns), expect, atol=1.0)
