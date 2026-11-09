import numpy as np
import pytest
from fixtures.require_check import require_serialize, require_vicar
from fixtures.run_bin_program import make_stereo_shelf, run_bin

import geocal


@pytest.fixture
def stereo_shelf(isolated_dir, stereo_unit_test_data):
    """Shelf with the stereo igccol, and a small 40 x 30 pixel map_info (at
    about 1 m) in the middle of the DOQ"""
    make_stereo_shelf(stereo_unit_test_data)
    ref = geocal.VicarLiteRasterImage(str(stereo_unit_test_data / "nevada_doq_aoi.img"))
    geocal.write_shelve("sqlite_shelf.db:ref", ref)
    mi = ref.map_info.subset(500, 500, 40, 30)
    geocal.write_shelve("sqlite_shelf.db:mi", mi)
    return mi


def check_projected(proj, igc):
    """Check the projected image against the original image, taking the
    nearest pixel of the original. The projection interpolates, so we can't
    expect an exact match, but the two should agree closely."""
    assert proj.number_line == 30
    assert proj.number_sample == 40
    d = proj.read_double(0, 0, proj.number_line, proj.number_sample)
    expect = np.empty_like(d)
    for i in range(d.shape[0]):
        for j in range(d.shape[1]):
            gp = igc.dem.surface_point(proj.ground_coordinate(i, j))
            ic = igc.image_coordinate(gp)
            expect[i, j] = igc.image.read_double(
                int(round(ic.line)), int(round(ic.sample)), 1, 1
            )[0, 0]
    # The image has a lot of contrast, so this fails if we are off by pixels
    assert d.std() > 20
    assert np.corrcoef(d.ravel(), expect.ravel())[0, 1] > 0.95
    assert np.median(abs(d - expect)) < 5


@require_serialize
@require_vicar
def test_igc_project_write_image(stereo_shelf):
    """Collection with index, projecting to a map_info. Use --write-image to
    go straight to a file"""
    run_bin(
        "igc_project",
        "--map-info=sqlite_shelf.db:mi",
        "--avg-factor=1",
        "--grid-spacing=1",
        "--write-image",
        "sqlite_shelf.db:igc",
        "1",
        "out.img",
    )
    out = geocal.VicarLiteRasterImage("out.img")
    assert out.map_info.ulc_x == pytest.approx(stereo_shelf.ulc_x)
    assert out.map_info.ulc_y == pytest.approx(stereo_shelf.ulc_y)
    igc = geocal.read_shelve("sqlite_shelf.db:igc").image_ground_connection(1)
    check_projected(out, igc)


@require_serialize
def test_igc_project_shelve(stereo_shelf):
    """Single igc, the output is a IgcMapProjected written to the shelf"""
    igccol = geocal.read_shelve("sqlite_shelf.db:igc")
    geocal.write_shelve("sqlite_shelf.db:igc2", igccol.image_ground_connection(2))
    run_bin(
        "igc_project",
        "--map-info=sqlite_shelf.db:mi",
        "--avg-factor=1",
        "--grid-spacing=1",
        "sqlite_shelf.db:igc2",
        "sqlite_shelf.db:proj",
    )
    proj = geocal.read_shelve("sqlite_shelf.db:proj")
    assert isinstance(proj, geocal.IgcMapProjected)
    assert proj.map_info.ulc_x == pytest.approx(stereo_shelf.ulc_x)
    check_projected(proj, igccol.image_ground_connection(2))


@require_serialize
def test_igc_project_bounding_box(stereo_shelf):
    """Use the DOQ for the bounding box, but with a coarser resolution"""
    run_bin(
        "igc_project",
        "--bounding-box=sqlite_shelf.db:ref",
        "--resolution=20",
        "--avg-factor=1",
        "--grid-spacing=5",
        "sqlite_shelf.db:igc",
        "0",
        "sqlite_shelf.db:proj",
    )
    proj = geocal.read_shelve("sqlite_shelf.db:proj")
    ref_mi = geocal.read_shelve("sqlite_shelf.db:ref").map_info
    mi = proj.map_info
    assert mi.resolution_meter == pytest.approx(20.0, rel=1e-3)
    # Covers the area of the reference (to within a pixel of the original
    # extent), but at the lower resolution.
    assert mi.number_x_pixel == pytest.approx(
        ref_mi.number_x_pixel * ref_mi.resolution_meter / 20.0, abs=2
    )
    assert mi.number_y_pixel == pytest.approx(
        ref_mi.number_y_pixel * ref_mi.resolution_meter / 20.0, abs=2
    )
    assert mi.ulc_x == pytest.approx(ref_mi.ulc_x, abs=1e-3)


@require_serialize
def test_igc_project_default_cover(stereo_shelf):
    """Without any map info, we cover the image on the CIB-01 grid, at the
    requested resolution."""
    run_bin(
        "igc_project",
        "--resolution=30",
        "--grid-spacing=20",
        "sqlite_shelf.db:igc",
        "0",
        "sqlite_shelf.db:proj",
    )
    proj = geocal.read_shelve("sqlite_shelf.db:proj")
    igc = geocal.read_shelve("sqlite_shelf.db:igc").image_ground_connection(0)
    assert proj.map_info.resolution_meter == pytest.approx(30.0, rel=0.01)
    # Image is roughly 1 km x 1 km
    assert 25 < proj.number_line < 80
    assert 25 < proj.number_sample < 80
    # And the projected data covers the middle of the original image
    ic = geocal.ImageCoordinate(igc.number_line / 2, igc.number_sample / 2)
    pt = proj.coordinate(igc.ground_coordinate(ic))
    assert 0 < pt.line < proj.number_line
    assert 0 < pt.sample < proj.number_sample


@require_serialize
def test_igc_project_dem(stereo_shelf):
    """Replacing the DEM with a flat one changes the projection. The center of
    the projected image sees a different part of the original image."""
    geocal.write_shelve("sqlite_shelf.db:flat", geocal.SimpleDem(2500.0))
    for dem_args, name in (([], "proj1"), (["--dem=sqlite_shelf.db:flat"], "proj2")):
        run_bin(
            "igc_project",
            "--map-info=sqlite_shelf.db:mi",
            "--avg-factor=1",
            "--grid-spacing=1",
            *dem_args,
            "sqlite_shelf.db:igc",
            "0",
            f"sqlite_shelf.db:{name}",
        )
    p1 = geocal.read_shelve("sqlite_shelf.db:proj1")
    p2 = geocal.read_shelve("sqlite_shelf.db:proj2")
    gp = p2.igc_original.ground_coordinate(geocal.ImageCoordinate(100, 100))
    assert gp.height_reference_surface == pytest.approx(2500.0)
    d1 = p1.read_double(0, 0, 30, 40)
    d2 = p2.read_double(0, 0, 30, 40)
    assert abs(d1 - d2).mean() > 5
