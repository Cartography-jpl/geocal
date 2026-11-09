import numpy as np
import pytest
from fixtures.require_check import require_pynitf, require_serialize, require_vicar
from fixtures.run_bin_program import (
    make_glas_image,
    make_rsm_image,
    run_bin,
    small_map_file,
)

import geocal


@pytest.fixture
def rsm_data(isolated_dir, stereo_unit_test_data):
    """Stereo image 1 as a VICAR file with a RSM, the DEM shelved, and a small
    file with the output map info."""
    igc = make_rsm_image(stereo_unit_test_data, "img1.img", 1)
    dem = geocal.VicarLiteDem(str(stereo_unit_test_data / "nevada_elv_aoi.img"), True)
    geocal.write_shelve("sqlite_shelf.db:dem", dem)
    mi = small_map_file(stereo_unit_test_data, "mi.img")
    return igc, dem, mi


def compare_to_igc(fname, igc, dem, nline=None, nsamp=None):
    """Compare projected data to the original image, using the original RPC
    based igc (the RSM is a fit to this, so there are small differences).
    Takes the nearest pixel of the original, the projection interpolates so we
    can't expect an exact match."""
    out = geocal.VicarLiteRasterImage(fname)
    d = out.read_double(0, 0, out.number_line, out.number_sample)
    expect = np.zeros_like(d)
    for i in range(d.shape[0]):
        for j in range(d.shape[1]):
            gp = dem.surface_point(out.ground_coordinate(i, j))
            ic = igc.image_coordinate(gp)
            if (
                0 <= ic.line < igc.number_line - 1
                and 0 <= ic.sample < igc.number_sample - 1
            ):
                expect[i, j] = igc.image.read_double(
                    int(round(ic.line)), int(round(ic.sample)), 1, 1
                )[0, 0]
    return out, d, expect


@require_serialize
@require_vicar
def test_rsm_project_map_info(rsm_data):
    igc, dem, mi = rsm_data
    run_bin(
        "rsm_project",
        "--map-info=mi.img",
        "--grid-spacing=1",
        "img1.img",
        "sqlite_shelf.db:dem",
        "out.img",
    )
    out, d, expect = compare_to_igc("out.img", igc, dem)
    assert (out.number_line, out.number_sample) == (
        mi.number_y_pixel,
        mi.number_x_pixel,
    )
    assert out.map_info.ulc_x == pytest.approx(mi.ulc_x)
    assert d.std() > 20
    assert np.corrcoef(d.ravel(), expect.ravel())[0, 1] > 0.95
    assert np.median(abs(d - expect)) < 8


@require_serialize
@require_vicar
def test_rsm_project_options(rsm_data):
    """Other data type, several processes and small tiles"""
    igc, dem, _mi = rsm_data
    run_bin(
        "rsm_project",
        "--map-info=mi.img",
        "--vicar-type=DOUB",
        "--number-process=2",
        "--process-number-line=20",
        "--process-number-sample=25",
        "--avg-factor=1",
        "--verbose",
        "img1.img",
        "sqlite_shelf.db:dem",
        "out.img",
    )
    _out, d, expect = compare_to_igc("out.img", igc, dem)
    assert np.corrcoef(d.ravel(), expect.ravel())[0, 1] > 0.95
    # DOUB output has non-integer values from the interpolation
    assert np.any(d != np.round(d))


@require_serialize
@require_vicar
def test_rsm_project_bounding_box(rsm_data, stereo_unit_test_data):
    """Bounding box of the DOQ, at lower resolution"""
    _igc, _dem, _ = rsm_data
    ref_fname = str(stereo_unit_test_data / "nevada_doq_aoi.img")
    run_bin(
        "rsm_project",
        f"--bounding-box={ref_fname}",
        "--resolution=20",
        "--grid-spacing=10",
        "img1.img",
        "sqlite_shelf.db:dem",
        "out.img",
    )
    out = geocal.VicarLiteRasterImage("out.img")
    ref_mi = geocal.VicarLiteRasterImage(ref_fname).map_info
    assert out.map_info.resolution_meter == pytest.approx(20, rel=0.01)
    assert out.map_info.ulc_x == pytest.approx(ref_mi.ulc_x, abs=1e-3)
    assert out.number_sample == pytest.approx(
        ref_mi.number_x_pixel * ref_mi.resolution_meter / 20, abs=2
    )
    d = out.read_double(0, 0, out.number_line, out.number_sample)
    assert d.std() > 20


@require_serialize
@require_vicar
def test_rsm_project_cover_image(rsm_data, stereo_unit_test_data):
    """The cover image gives the projection, but the area is chosen to cover
    the image."""
    ref_fname = str(stereo_unit_test_data / "nevada_doq_aoi.img")
    run_bin(
        "rsm_project",
        f"--cover-image={ref_fname}",
        "--resolution=20",
        "--grid-spacing=10",
        "img1.img",
        "sqlite_shelf.db:dem",
        "out.img",
    )
    out = geocal.VicarLiteRasterImage("out.img")
    assert out.map_info.resolution_meter == pytest.approx(20, rel=0.01)
    # The 10MAY21 images are about 1 km on a side
    assert 20 < out.number_line < 90
    assert 20 < out.number_sample < 90
    d = out.read_double(0, 0, out.number_line, out.number_sample)
    assert (d != 0).sum() > 0.5 * d.size


@require_serialize
@require_vicar
def test_rsm_project_default_map(rsm_data):
    """Without a map option, use the CIB-01 map covering the image. Negative
    resolution means use the image resolution at the center."""
    run_bin(
        "rsm_project",
        "--resolution=-1",
        "--grid-spacing=10",
        "img1.img",
        "sqlite_shelf.db:dem",
        "out.img",
    )
    out = geocal.VicarLiteRasterImage("out.img")
    # Image 1 is about 0.6 m resolution
    assert 0.4 < out.map_info.resolution_meter < 0.9
    assert out.number_line > 1000
    d = out.read_double(0, 0, out.number_line, out.number_sample)
    assert (d != 0).sum() > 0.5 * d.size


@require_serialize
@require_vicar
def test_rsm_project_mosaic(rsm_data, stereo_unit_test_data):
    """Mosaic of 2 images, the first one is on top where they overlap"""
    igc, dem, _ = rsm_data
    igc2 = make_rsm_image(stereo_unit_test_data, "img2.img", 2)
    # Map covering the center of the DOQ, which both images see.
    small_map_file(stereo_unit_test_data, "mi.img", 400, 400, 80, 60)
    for order, name in (((1, 2), "out12.img"), ((2, 1), "out21.img")):
        run_bin(
            "rsm_project",
            "--mosaic",
            "--map-info=mi.img",
            "--grid-spacing=1",
            "--avg-factor=1",
            "sqlite_shelf.db:dem",
            name,
            *[f"img{i}.img" for i in order],
        )
    d12 = geocal.VicarLiteRasterImage("out12.img")
    d21 = geocal.VicarLiteRasterImage("out21.img")
    assert (d12.number_line, d12.number_sample) == (60, 80)
    a = d12.read_double(0, 0, 60, 80)
    b = d21.read_double(0, 0, 60, 80)
    # Both images cover the area, so the order of the images matters. The
    # data should be similar to the single image projection.
    assert not np.array_equal(a, b)
    for res, igc_top in ((a, igc), (b, igc2)):
        expect = np.zeros_like(res)
        for i in range(res.shape[0]):
            for j in range(res.shape[1]):
                gp = dem.surface_point(d12.ground_coordinate(i, j))
                ic = igc_top.image_coordinate(gp)
                expect[i, j] = igc_top.image.read_double(
                    int(round(ic.line)), int(round(ic.sample)), 1, 1
                )[0, 0]
        assert np.corrcoef(res.ravel(), expect.ravel())[0, 1] > 0.95


@require_serialize
@require_vicar
def test_rsm_project_no_rsm(rsm_data, stereo_unit_test_data):
    """The Stereo image has a RPC but not a RSM or GLAS/GFM"""
    r = run_bin(
        "rsm_project",
        "--map-info=mi.img",
        str(stereo_unit_test_data / "10MAY21-1.img"),
        "sqlite_shelf.db:dem",
        "out.img",
        check=False,
    )
    assert r.returncode != 0
    assert "doesn't have GLAS or RSM" in r.stderr


@require_serialize
@require_vicar
def test_rsm_project_conflicting_options(rsm_data, stereo_unit_test_data):
    ref_fname = str(stereo_unit_test_data / "nevada_doq_aoi.img")
    r = run_bin(
        "rsm_project",
        "--map-info=mi.img",
        f"--bounding-box={ref_fname}",
        "img1.img",
        "sqlite_shelf.db:dem",
        "out.img",
        check=False,
    )
    assert r.returncode != 0
    assert "Can only specify one of" in r.stderr


@require_serialize
@require_vicar
def test_rsm_project_bad_vicar_type(rsm_data):
    r = run_bin(
        "rsm_project",
        "--map-info=mi.img",
        "--vicar-type=BOGUS",
        "img1.img",
        "sqlite_shelf.db:dem",
        "out.img",
        check=False,
    )
    assert r.returncode != 0
    assert "Unknown vicar type" in r.stderr


@require_serialize
@require_vicar
@require_pynitf
def test_rsm_project_glas_gfm(isolated_dir):
    """A file with a GLAS/GFM is projected by ray casting"""
    make_glas_image("glas.img")
    geocal.write_shelve("sqlite_shelf.db:dem", geocal.SimpleDem())
    run_bin(
        "rsm_project",
        "--resolution=-1",
        "--number-process=2",
        "--process-number-line=100",
        "glas.img",
        "sqlite_shelf.db:dem",
        "out.img",
    )
    out = geocal.VicarLiteRasterImage("out.img")
    img = geocal.VicarLiteRasterImage("glas.img")
    igc = img.igc_glas_gfm
    igc.image = img
    igc.dem = geocal.SimpleDem()
    # Resolution is the one at the center of the image
    assert out.map_info.resolution_meter == pytest.approx(
        igc.resolution_meter(), rel=0.02
    )
    d = out.read_double(0, 0, out.number_line, out.number_sample)
    assert (d != 0).sum() > 0.5 * d.size
    # The image is a ramp, with value the sample number. Check the projected
    # value is the sample of the original at that location (to within the
    # averaging done by the ray casting), away from the edges.
    ncheck = 0
    for i in range(0, out.number_line, 7):
        for j in range(0, out.number_sample, 7):
            if d[i, j] == 0:
                continue
            ic = igc.image_coordinate(out.ground_coordinate(i, j))
            if 5 < ic.line < 250 and 5 < ic.sample < 250:
                assert d[i, j] == pytest.approx(ic.sample, abs=3)
                ncheck += 1
    assert ncheck > 100
