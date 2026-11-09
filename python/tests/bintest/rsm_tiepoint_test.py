import os

import numpy as np
import pytest
from conftest import long_test
from fixtures.require_check import (
    require_serialize,
    require_vicar,
    require_vicar_gdalplugin,
    require_vicarb,
)
from fixtures.run_bin_program import make_rsm_image, run_bin

import geocal


@pytest.fixture
def tiepoint_data(isolated_dir, stereo_unit_test_data):
    igc0 = make_rsm_image(stereo_unit_test_data, "img1.img", 1)
    geocal.write_shelve("sqlite_shelf.db:dem", igc0.dem)
    return igc0.dem, str(stereo_unit_test_data / "nevada_doq_aoi.img")


def check_tpcol(tpcol, dem, ref_fname):
    """Tie points are GCPs from the reference image. They should be where the
    RSM says they are (the matching can't be perfect, so allow a pixel or
    so) and inside the reference image."""
    assert len(tpcol) >= 10
    ref = geocal.VicarLiteRasterImage(ref_fname)
    img = geocal.VicarLiteRasterImage("img1.img")
    igc = geocal.RsmImageGroundConnection(img.rsm, dem, img, "RSM Image")
    diff = []
    for tp in tpcol:
        assert tp.is_gcp
        assert tp.number_image == 1
        ic = ref.coordinate(tp.ground_location)
        assert 0 <= ic.line < ref.number_line
        assert 0 <= ic.sample < ref.number_sample
        # Height is from the DEM
        assert tp.ground_location.height_reference_surface == pytest.approx(
            dem.surface_point(tp.ground_location).height_reference_surface, abs=1
        )
        ic_rsm = igc.image_coordinate(tp.ground_location)
        ic_tp = tp.image_coordinate(0)
        diff.append((ic_tp.line - ic_rsm.line, ic_tp.sample - ic_rsm.sample))
    diff = np.abs(np.array(diff))
    assert np.median(diff, axis=0).max() < 2
    assert diff.max() < 8


@require_serialize
@require_vicar
@require_vicarb
@require_vicar_gdalplugin
def test_rsm_tiepoint(tiepoint_data):
    dem, ref_fname = tiepoint_data
    run_bin(
        "rsm_tiepoint",
        "--fftgrid=(6, 6)",
        "--number-process=2",
        "img1.img",
        "sqlite_shelf.db:dem",
        ref_fname,
        "sqlite_shelf.db:tpcol",
    )
    # Default name of the projected file
    proj = geocal.VicarLiteRasterImage("img1_proj.img")
    ref = geocal.VicarLiteRasterImage(ref_fname)
    assert proj.map_info.ulc_x == pytest.approx(ref.map_info.ulc_x, abs=1e-3)
    check_tpcol(geocal.read_shelve("sqlite_shelf.db:tpcol"), dem, ref_fname)


@long_test
@require_serialize
@require_vicar
@require_vicarb
@require_vicar_gdalplugin
def test_rsm_tiepoint_proj_name_skip_projection(tiepoint_data):
    """Project to a given name, and then redo the matching with the
    projection already there."""
    dem, ref_fname = tiepoint_data
    args = [
        "--fftgrid=(5, 5)",
        "--proj-file-name=mine.img",
        "img1.img",
        "sqlite_shelf.db:dem",
        ref_fname,
        "sqlite_shelf.db:tpcol",
    ]
    run_bin("rsm_tiepoint", *args)
    assert os.path.exists("mine.img")
    assert not os.path.exists("img1_proj.img")
    t0 = os.path.getmtime("mine.img")
    check_tpcol(geocal.read_shelve("sqlite_shelf.db:tpcol"), dem, ref_fname)
    run_bin("rsm_tiepoint", "--skip-projection", "--verbose", *args)
    assert os.path.getmtime("mine.img") == t0
    check_tpcol(geocal.read_shelve("sqlite_shelf.db:tpcol"), dem, ref_fname)


@require_serialize
@require_vicar
@require_vicarb
@require_vicar_gdalplugin
def test_rsm_tiepoint_no_rsm(tiepoint_data, stereo_unit_test_data):
    """Image with only a RPC doesn't work"""
    _dem, ref_fname = tiepoint_data
    r = run_bin(
        "rsm_tiepoint",
        "--skip-projection",
        "--proj-file-name=" + str(stereo_unit_test_data / "10MAY21-1.img"),
        str(stereo_unit_test_data / "10MAY21-1.img"),
        "sqlite_shelf.db:dem",
        ref_fname,
        "sqlite_shelf.db:tpcol",
        check=False,
    )
    assert r.returncode != 0
    assert "doesn't have GLAS or RSM" in r.stderr
