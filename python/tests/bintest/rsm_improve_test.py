import numpy as np
import pytest
from fixtures.require_check import require_pynitf, require_serialize, require_vicar
from fixtures.run_bin_program import make_glas_image, make_rsm_image, run_bin

import geocal

# Shift we put in the tie points relative to the RSM. rsm_improve should
# find a RSM adjustment that removes this.
DL = 2.0
DS = -1.5


def make_improve_data(stereo_unit_test_data, local_rc):
    """RSM image, and GCP tie points that are all offset by (DL, DS) from where
    the RSM puts them."""
    igc0 = make_rsm_image(stereo_unit_test_data, "img1.img", 1, local_rc=local_rc)
    dem = igc0.dem
    geocal.write_shelve("sqlite_shelf.db:dem", dem)
    img = geocal.VicarLiteRasterImage("img1.img")
    igc = geocal.RsmImageGroundConnection(img.rsm, dem, img, "RSM Image")
    tpcol = geocal.TiePointCollection()
    for k, (ln, smp) in enumerate(
        [(ln, smp) for ln in range(100, 1600, 300) for smp in range(100, 1700, 300)]
    ):
        gp = dem.surface_point(igc.ground_coordinate(geocal.ImageCoordinate(ln, smp)))
        ic = igc.image_coordinate(gp)
        tp = geocal.TiePoint(1)
        tp.id = k + 1
        tp.is_gcp = True
        tp.ground_location = geocal.Ecr(gp)
        tp.image_coordinate(
            0, geocal.ImageCoordinate(ic.line + DL, ic.sample + DS), 0.1, 0.1
        )
        tpcol.append(tp)
    geocal.write_shelve("tp.xml", tpcol)
    return igc, dem, tpcol


@pytest.fixture
def improve_data(isolated_dir, stereo_unit_test_data):
    return make_improve_data(stereo_unit_test_data, False)


@pytest.fixture
def improve_data_lc(isolated_dir, stereo_unit_test_data):
    return make_improve_data(stereo_unit_test_data, True)


def check_improved(igc, dem, tpcol, fname, tol):
    """The improved RSM predicts the tie point locations"""
    img = geocal.VicarLiteRasterImage(fname)
    assert img.has_rsm
    igc2 = geocal.RsmImageGroundConnection(img.rsm, dem, img, "improved")
    for tp in tpcol:
        ic = tp.image_coordinate(0)
        ic2 = igc2.image_coordinate(tp.ground_location)
        assert ic2.line == pytest.approx(ic.line, abs=tol)
        assert ic2.sample == pytest.approx(ic.sample, abs=tol)
    return img


@require_serialize
@require_vicar
def test_rsm_improve(improve_data):
    igc, dem, tpcol = improve_data
    r = run_bin("rsm_improve", "img1.img", "sqlite_shelf.db:dem", "tp.xml", "out.img")
    assert "Initial data:" in r.stdout
    assert "Improved data:" in r.stdout
    img = check_improved(igc, dem, tpcol, "out.img", 0.01)
    # The improvement is the shift, it is not something far away from
    # the original RSM.
    for ln, smp in ((10, 10), (800, 900), (1500, 1600)):
        gp = dem.surface_point(igc.ground_coordinate(geocal.ImageCoordinate(ln, smp)))
        igc2 = geocal.RsmImageGroundConnection(img.rsm, dem, img, "improved")
        ic = igc.image_coordinate(gp)
        ic2 = igc2.image_coordinate(gp)
        assert ic2.line - ic.line == pytest.approx(DL, abs=0.1)
        assert ic2.sample - ic.sample == pytest.approx(DS, abs=0.1)
    # Image data is a copy of the original
    orig = geocal.VicarLiteRasterImage("img1.img")
    assert np.array_equal(
        img.read_double(500, 500, 20, 20), orig.read_double(500, 500, 20, 20)
    )
    # The original image keeps its RSM
    check_improved(igc, dem, [], "img1.img", 1)
    ic = igc.image_coordinate(tpcol[0].ground_location)
    ic0 = tpcol[0].image_coordinate(0)
    assert ic0.line - ic.line == pytest.approx(DL, abs=0.01)
    # And the intermediate files from sba are there
    for f in ("out_igccol_initial.xml", "out_igccol_sba.xml", "out_tp_sba.xml"):
        assert geocal.read_shelve(f) is not None


@require_serialize
@require_vicar
@pytest.mark.parametrize("option", ["--ground-correction", "--ground-rotation"])
def test_rsm_improve_ground_options(improve_data_lc, option):
    """Other kinds of RSM adjustment. These can't represent the shift as
    exactly as the image correction does, but should still do a good job."""
    igc, dem, tpcol = improve_data_lc
    run_bin(
        "rsm_improve", option, "img1.img", "sqlite_shelf.db:dem", "tp.xml", "out.img"
    )
    check_improved(igc, dem, tpcol, "out.img", 0.5)


@require_serialize
@require_vicar
def test_rsm_improve_overwrite_output(improve_data):
    """An existing output file is replaced"""
    igc, dem, tpcol = improve_data
    for _ in range(2):
        run_bin("rsm_improve", "img1.img", "sqlite_shelf.db:dem", "tp.xml", "out.img")
    check_improved(igc, dem, tpcol, "out.img", 0.01)


@require_serialize
@require_vicar
@require_pynitf
@pytest.mark.parametrize(
    "extra", [[], ["--number-position-breakpoint=2", "--number-attitude-breakpoint=1"]]
)
def test_rsm_improve_glas_gfm(isolated_dir, extra):
    """For a GLAS/GFM, the orbit is adjusted. The tie points are offset from
    the igc, and the improved igc should match the tie points."""
    make_glas_image("glas.img")
    dem = geocal.SimpleDem()
    geocal.write_shelve("sqlite_shelf.db:dem", dem)
    img = geocal.VicarLiteRasterImage("glas.img")
    igc = img.igc_glas_gfm
    igc.image = img
    igc.dem = dem
    tpcol = geocal.TiePointCollection()
    k = 0
    for ln in range(40, 230, 60):
        for smp in range(40, 230, 60):
            gp = igc.ground_coordinate(geocal.ImageCoordinate(ln, smp))
            ic = igc.image_coordinate(gp)
            k += 1
            tp = geocal.TiePoint(1)
            tp.id = k
            tp.is_gcp = True
            tp.ground_location = geocal.Ecr(gp)
            tp.image_coordinate(
                0, geocal.ImageCoordinate(ic.line + DL, ic.sample + DS), 0.1, 0.1
            )
            tpcol.append(tp)
    geocal.write_shelve("tp.xml", tpcol)
    r = run_bin(
        "rsm_improve", *extra, "glas.img", "sqlite_shelf.db:dem", "tp.xml", "out.img"
    )
    assert "Improved data:" in r.stdout
    out = geocal.VicarLiteRasterImage("out.img")
    assert out.has_igc_glas_gfm
    igc2 = out.igc_glas_gfm
    igc2.image = out
    igc2.dem = dem
    for tp in tpcol:
        ic = tp.image_coordinate(0)
        ic2 = igc2.image_coordinate(tp.ground_location)
        assert ic2.line == pytest.approx(ic.line, abs=0.02)
        assert ic2.sample == pytest.approx(ic.sample, abs=0.02)
    # Image data is unchanged
    assert np.array_equal(
        out.read_double(0, 0, 10, 256), img.read_double(0, 0, 10, 256)
    )
