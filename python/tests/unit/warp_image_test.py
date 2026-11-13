# There is also a test in tie_point_collect_picmtch_test that exercises this
# function with tie points found by image matching. This test uses tie points
# computed from the ground truth (igc projection), so we can check the output
# image independently.
import shutil
import subprocess

import numpy as np
import pytest
from fixtures.require_check import (
    require_vicar,
    require_vicar_gdalplugin,
    require_vicarb,
)

from geocal import (
    ImageCoordinate,
    TiePoint,
    TiePointCollection,
    VicarLiteRasterImage,
    read_shelve,
    warp_image,
)


def _projected_input(stereo_dir):
    """gtwarpxd needs map projected input, so use the surface projected
    version of the first stereo image (converted to VICAR)."""
    subprocess.check_call(
        [
            "gdal_translate",
            "-q",
            "-of",
            "VICAR",
            str(stereo_dir / "10MAY21-1_projected.tif"),
            "proj1.img",
        ]
    )
    return VicarLiteRasterImage("proj1.img")


def _tpcol(inp, ref):
    """Tie points on a grid of the reference image, with image coordinates
    in the input image from its map info (the 'truth')."""
    tpcol = TiePointCollection()
    n = 0
    for line in range(60, ref.number_line - 40, 80):
        for samp in range(60, ref.number_sample - 40, 80):
            gp = ref.ground_coordinate(ImageCoordinate(line, samp))
            tp = TiePoint(1)
            tp.id = n
            n += 1
            tp.ground_location = gp.convert_to_cf()
            tp.is_gcp = True
            tp.image_coordinate(0, inp.coordinate(gp), 0.1, 0.1)
            tpcol.append(tp)
    return tpcol


@require_vicarb
@require_vicar_gdalplugin
@require_vicar
def test_warp_image(isolated_dir, stereo_unit_test_data):
    d = stereo_unit_test_data
    inp = _projected_input(d)
    ref = VicarLiteRasterImage(str(d / "aoi.img"))
    tpcol = _tpcol(inp, ref)
    assert len(tpcol) > 20
    warp_image(
        "proj1.img",
        "warped.img",
        str(d / "aoi.img"),
        tpcol,
        nah=20,
        nav=20,
        tpgrid_out="grid.xml",
        interp="bilin",
        log_file="warp.log",
        run_dir_name="warp_run",
    )
    _check_warp("warped.img", inp, ref)
    # Grid output is a tie point collection
    grid = read_shelve("grid.xml")
    assert len(grid) > 0


def _check_warp(fname, inp, ref):
    """The tie points are exact, so the warp should reproduce the input
    image at the same ground location, apart from interpolation
    differences. (Before the distortion table was fixed, the correlation
    was about 0.)"""
    out = VicarLiteRasterImage(fname)
    assert out.number_line == ref.number_line
    assert out.number_sample == ref.number_sample
    got = []
    expect = []
    for line in range(150, ref.number_line - 150, 41):
        for samp in range(150, ref.number_sample - 150, 41):
            gp = ref.ground_coordinate(ImageCoordinate(line, samp))
            expect.append(inp.interpolate(inp.coordinate(gp)))
            got.append(float(out.read(line, samp, 1, 1)[0, 0]))
    assert len(got) > 50
    got = np.array(got)
    expect = np.array(expect)
    assert np.corrcoef(got, expect)[0, 1] > 0.95
    assert np.mean(np.abs(got - expect)) < 0.1 * np.std(expect)


@require_vicarb
@require_vicar_gdalplugin
@require_vicar
def test_warp_image_polyfit(isolated_dir, stereo_unit_test_data):
    d = stereo_unit_test_data
    inp = _projected_input(d)
    ref = VicarLiteRasterImage(str(d / "aoi.img"))
    tpcol = _tpcol(inp, ref)
    warp_image(
        "proj1.img",
        "warped2.img",
        str(d / "aoi.img"),
        tpcol,
        nah=10,
        nav=10,
        polyfit="quad",
        interp="bilin",
    )
    _check_warp("warped2.img", inp, ref)
