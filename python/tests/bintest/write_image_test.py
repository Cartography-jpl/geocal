import os
import subprocess

import numpy.testing as npt
import pytest
from fixtures.require_check import require_serialize, require_vicar
from fixtures.run_bin_program import run_bin

import geocal


@require_serialize
@require_vicar
def test_shelve_image(isolated_dir, stereo_unit_test_data):
    subprocess.check_call(
        [
            "shelve_image",
            str(stereo_unit_test_data / "nevada_doq_aoi.img"),
            "ref_image.bin",
        ]
    )
    subprocess.check_call(
        [
            "write_image",
            "--no-data-value=0",
            "--vicar-type=DOUB",
            "ref_image.bin",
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
            "ref_image.bin",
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
            "ref_image.bin",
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


@require_serialize
@require_vicar
def test_write_image_gnu_parallel(isolated_dir, stereo_unit_test_data):
    """--gnu-parallel doesn't process, it writes the jobs to a job directory
    and a script to run them. Run the jobs with shelve_job_run, like the
    script does."""
    run_bin(
        "shelve_image",
        str(stereo_unit_test_data / "nevada_doq_aoi.img"),
        "ref_image.bin",
    )
    r = run_bin(
        "write_image",
        "--gnu-parallel",
        "--process-number-line=600",
        "--process-number-sample=600",
        "ref_image.bin",
        "test.img",
    )
    assert "test.sh" in r.stdout
    assert os.path.isdir("test_jobs")
    jobs = sorted(os.listdir("test_jobs"))
    assert len(jobs) > 1
    assert "job_0.pkl" in jobs
    with open("test.sh") as fh:
        assert "shelve_job_run" in fh.read()
    for i in range(len(jobs)):
        run_bin("shelve_job_run", "test_jobs", str(i))
    out = geocal.VicarLiteRasterImage("test.img")
    expect = geocal.GdalRasterImage(str(stereo_unit_test_data / "nevada_doq_aoi.img"))
    npt.assert_array_equal(out.read_all(), expect.read_all())


@require_serialize
@require_vicar
@pytest.mark.xfail(strict=True, reason="review pass 2, 3.10")
def test_write_image_log_verbose(isolated_dir, stereo_unit_test_data):
    """--log-file with --verbose (write_image used sys without importing it)."""
    run_bin(
        "shelve_image",
        str(stereo_unit_test_data / "nevada_doq_aoi.img"),
        "ref_image.bin",
    )
    run_bin(
        "write_image",
        "--log-file=write_image.log",
        "--verbose",
        "ref_image.bin",
        "test.img",
    )
    assert os.path.exists("test.img")
